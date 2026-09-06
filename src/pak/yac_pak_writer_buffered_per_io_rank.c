// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Write mode "buffered_per_io_rank": buffer the events until finalisation,
 * then redistribute them onto the io ranks so that only those write. */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_writer_internal.h"
#include "yac_pak_config.h"
#include "yac_pak_event_buffer.h"
#include "yac_pak_format.h"
#include "yac_assert.h"
#include "yac_mpi_common.h"
#include "yac_mpi_internal.h"
#include "utils_common.h"
#include "io_utils.h"

/**
 * Timings and sizes of a flush, reported in trace_metadata.json.
 *
 * All values are the maximum over the ranks, and \c sync is measured
 * separately from \c exchange, because at finalisation the ranks reach the
 * flush at very different times and that wait would otherwise be counted as
 * communication.
 */
typedef struct {
  double sync;     //!< waiting for all ranks to reach the flush
  double exchange; //!< redistributing the events onto the io ranks
  double render;   //!< building the rows on an io rank
  double write;    //!< writing them to disk on an io rank
  //! events received by the io rank that received the most
  size_t max_io_events;
  //! events of all ranks
  size_t num_events;
  //! how many ranks wrote them
  int num_io_ranks;
} yac_pak_flush_stats_t;

/* The io ranks are the same for the whole run, so they are determined once
   in the constructor, together with the datatype the events travel in. */
struct io_rank_writer {
  struct yac_pak_writer base;
  yac_pak_event_buffer_t events;
  /** the ranks that write; the position in this list addresses a rank
      during the redistribution and names the file it writes */
  int * io_ranks;
  int num_io_ranks;
  int io_rank_idx;
  MPI_Datatype trace_entry_dt;
};

/* the mode this file implements; a trace it writes is labelled with it */
static yac_pak_trace_write_mode_t const write_mode =
  YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK;

/**
 * Build the MPI datatype of a completed event.
 *
 * \param[in] comm Communicator
 * \return Committed datatype; the caller has to free it
 */
static MPI_Datatype get_trace_entry_mpi_datatype(MPI_Comm comm) {

  yac_pak_trace_entry_t dummy = {0};
  MPI_Datatype entry_dt;
  enum {NUM_MEMBERS = 6};
  int const array_of_blocklengths[NUM_MEMBERS] =
    {2, (int)sizeof(dummy.info.field), (int)sizeof(dummy.info.component),
     (int)sizeof(dummy.info.grid), (int)sizeof(dummy.info.datetime), 4};
  MPI_Aint array_of_displacements[NUM_MEMBERS];
  {
    MPI_Aint base_addr;
    void const * const members[NUM_MEMBERS] =
      {&(dummy.tstart), &(dummy.info.field), &(dummy.info.component),
       &(dummy.info.grid), &(dummy.info.datetime), &(dummy.info.rank)};
    yac_mpi_call(MPI_Get_address(&dummy, &base_addr), comm);
    for (int i = 0; i < NUM_MEMBERS; ++i) {
      yac_mpi_call(
        MPI_Get_address(members[i], &array_of_displacements[i]), comm);
      array_of_displacements[i] -= base_addr;
    }
  }
  const MPI_Datatype array_of_types[NUM_MEMBERS] =
    {MPI_DOUBLE, MPI_CHAR, MPI_CHAR, MPI_CHAR, MPI_CHAR, MPI_INT};
  yac_mpi_call(
    MPI_Type_create_struct(
      NUM_MEMBERS, array_of_blocklengths, array_of_displacements,
      array_of_types, &entry_dt), comm);
  return yac_create_resized(entry_dt, sizeof(dummy), comm);
}

/**
 * Clock reference and component identity of every rank of the run.
 *
 * \param[in] pak YAC PAK object
 * \return One entry per rank, indexed by rank; the caller has to free it
 *
 * \remark Collective on the communicator of `pak`.
 */
static yac_pak_rank_ref_t * gather_rank_refs(struct yac_pak const * pak) {

  yac_pak_rank_ref_t const local_ref = yac_pak_rank_ref_local(pak);
  size_t const size = (size_t)pak->size;

  /* the clocks and the component identity travel in two gathers of a
     built-in type, which is less to maintain than a datatype of their own
     and happens once per flush */
  double const local_clocks[2] = {local_ref.wtime_ref, local_ref.epoch_ref};
  int const local_comp[2] = {local_ref.comp_rank, local_ref.comp_size};
  double * clocks = xmalloc(2 * size * sizeof(*clocks));
  int * comp = xmalloc(2 * size * sizeof(*comp));
  yac_mpi_call(
    MPI_Allgather(
      local_clocks, 2, MPI_DOUBLE, clocks, 2, MPI_DOUBLE, pak->comm),
    pak->comm);
  yac_mpi_call(
    MPI_Allgather(local_comp, 2, MPI_INT, comp, 2, MPI_INT, pak->comm),
    pak->comm);

  yac_pak_rank_ref_t * rank_refs = xmalloc(size * sizeof(*rank_refs));
  for (size_t i = 0; i < size; ++i)
    rank_refs[i] =
      (yac_pak_rank_ref_t)
        {.rank      = (int)i,
         .wtime_ref = clocks[2 * i],
         .epoch_ref = clocks[2 * i + 1],
         .comp_rank = comp[2 * i],
         .comp_size = comp[2 * i + 1]};

  free(comp);
  free(clocks);

  return rank_refs;
}

/**
 * Pick the ranks whose events a file holds out of the references of all.
 *
 * \param[in]  events        Events of this file, ordered by rank
 * \param[in]  num_events    Number of entries in `events`
 * \param[in]  all_rank_refs Reference of every rank, indexed by rank
 * \param[in]  size          Number of ranks of the run
 * \param[out] num_rank_refs Number of entries in the returned array
 * \return The references of the contributing ranks, in the order in which
 *         `events` holds them; the caller has to free it
 */
static yac_pak_rank_ref_t * collect_rank_refs(
  yac_pak_trace_entry_t const * events, size_t num_events,
  yac_pak_rank_ref_t const * all_rank_refs, int size,
  size_t * num_rank_refs) {

  /* the events are ordered by rank, so no rank starts more than one block
     and there are never more of them than ranks */
  yac_pak_rank_ref_t * rank_refs = xmalloc((size_t)size * sizeof(*rank_refs));
  size_t count = 0;

  for (size_t i = 0; i < num_events; ++i) {
    int const rank = events[i].info.rank;
    if ((i > 0) && (rank == events[i-1].info.rank)) continue;
    rank_refs[count++] = all_rank_refs[rank];
  }

  *num_rank_refs = count;

  return rank_refs;
}

/**
 * Write the trace file of one io rank.
 *
 * \param[in] self          This writer
 * \param[in] pak           YAC PAK object
 * \param[in] rows          Rendered rows of the received events
 * \param[in] rank_refs     Ranks whose events this file holds
 * \param[in] num_rank_refs Number of entries in `rank_refs`
 * \param[in] render_dur    Time spent rendering `rows`
 *
 * \remark As in the other write modes, a flush replaces the file of an
 *         earlier one; a flush without any event keeps it.
 */
static void write_io_rank_trace_file(
  struct io_rank_writer const * self, struct yac_pak const * pak,
  yac_pak_strbuf_t const * rows,
  yac_pak_rank_ref_t const * rank_refs, size_t num_rank_refs,
  double render_dur) {

  char * filepath =
    yac_pak_output_path_io_rank(
      pak->output_dir, self->io_rank_idx, self->num_io_ranks);

  FILE * file_out = fopen(filepath, "w");
  YAC_ASSERT_F(
    file_out, "could not open '%s': %s", filepath, strerror(errno));

  yac_pak_strbuf_t header = {0};
  yac_pak_format_header(
    &header, pak, write_mode, render_dur, rank_refs, num_rank_refs);
  fwrite(header.buf, 1, header.len, file_out);
  if (rows->len > 0) fwrite(rows->buf, 1, rows->len, file_out);
  fclose(file_out);

  free(header.buf);
  free(filepath);
}

/**
 * Remove the file of an io rank that received no events.
 *
 * The block partition leaves a slice empty whenever there are fewer events
 * than io ranks, and which io ranks that hits moves with the number of
 * events. A file this flush does not overwrite still holds the events of an
 * earlier one, and a flush replaces what an earlier one wrote, so it goes.
 * There need not be one, hence a failure to remove one is no error.
 *
 * \param[in] self This writer
 * \param[in] pak  YAC PAK object
 */
static void remove_io_rank_trace_file(
  struct io_rank_writer const * self, struct yac_pak const * pak) {

  char * filepath =
    yac_pak_output_path_io_rank(
      pak->output_dir, self->io_rank_idx, self->num_io_ranks);
  remove(filepath);
  free(filepath);
}

/**
 * Redistribute the buffered events onto the io ranks and let those write.
 *
 * \param[in,out] writer This writer
 *
 * \remark Collective on the communicator of the YAC PAK object. Every rank
 *         has to reach it, also one that recorded nothing, so this must not
 *         be skipped on local state.
 */
static void io_rank_flush(struct yac_pak_writer * writer) {

  struct io_rank_writer * self = (struct io_rank_writer *)writer;
  struct yac_pak const * pak = writer->pak;

  /* the "flush" block of trace_metadata.json is the only consumer of the
   * timings below, so with YAC_PAK_TRACE_FLUSH_TIME=0 the barrier and the
   * reduction that produce them are pure overhead; the flush itself needs
   * no synchronisation beyond the exchange
   * (the setting is read collectively, so this is uniform) */
  int const measure = pak->trace_flush_time;

  double t_sync = 0.0;
  if (measure) {
    // the ranks reach the flush at very different times; keeping that wait
    // out of the exchange is what makes the reported exchange time
    // meaningful
    t_sync = MPI_Wtime();
    yac_mpi_call(MPI_Barrier(pak->comm), pak->comm);
  }

  double const t_exchange = MPI_Wtime();

  // a rank that the stride does not select contributes no events
  size_t const send_count = pak->trace_rank_sampled ? self->events.count : 0;

  yac_pak_trace_entry_t * events = NULL;
  size_t num_events = 0, global_count = 0;
  yac_block_redist(
    pak->comm, self->io_ranks, self->num_io_ranks, self->io_rank_idx,
    self->events.events, send_count, self->trace_entry_dt,
    (void **)&events, &num_events, &global_count);

  yac_pak_flush_stats_t stats =
    {.sync          = measure ? (t_exchange - t_sync) : 0.0,
     .exchange      = MPI_Wtime() - t_exchange,
     .render        = 0.0,
     .write         = 0.0,
     .max_io_events = num_events,
     .num_events    = global_count,
     .num_io_ranks  = self->num_io_ranks};

  // clock reference of every rank, so that the timestamps of a file holding
  // several ranks can be placed on a common clock
  // (the event count is the same on all ranks, so this branch is uniform)
  yac_pak_rank_ref_t * all_rank_refs =
    (global_count > 0) ? gather_rank_refs(pak) : NULL;

  // nothing was recorded anywhere: leave the files of an earlier flush alone
  if ((global_count > 0) && (self->io_rank_idx >= 0)) {

    if (num_events > 0) {

      size_t num_rank_refs;
      yac_pak_rank_ref_t * rank_refs =
        collect_rank_refs(
          events, num_events, all_rank_refs, pak->size, &num_rank_refs);

      double const t_render = MPI_Wtime();
      yac_pak_strbuf_t rows = {0};
      for (size_t i = 0; i < num_events; ++i)
        yac_pak_format_row(&rows, &events[i], 0);
      stats.render = MPI_Wtime() - t_render;

      double const t_write = MPI_Wtime();
      write_io_rank_trace_file(
        self, pak, &rows, rank_refs, num_rank_refs, stats.render);
      stats.write = MPI_Wtime() - t_write;

      free(rows.buf);
      free(rank_refs);

    } else {

      /* an empty slice has nothing to put in a file but a header, and no
         header line says anything a reader needs; its events are in the
         files of the io ranks that did receive some */
      remove_io_rank_trace_file(self, pak);
    }
  }

  free(all_rank_refs);
  free(events);

  if (pak->trace_verbose && (pak->rank == 0)) {
    if (global_count > 0)
      fprintf(stderr,
        "YAC PAK: %zu event(s) written to %s/trace_io*.csv by %d io rank(s)\n",
        global_count, pak->output_dir, self->num_io_ranks);
    else
      fprintf(stderr,
        "YAC PAK: no events recorded, %s/ left unchanged\n",
        pak->output_dir);
  }

  /* nothing was recorded anywhere: the metadata of an earlier flush would
   * only be replaced by one describing a flush that wrote no file, so it is
   * left alone just like the trace files themselves
   * (global_count is the same on all ranks, so skipping the reduction below
   *  is uniform) */
  if (global_count == 0) return;

  // report the maximum of every phase, so that the slowest rank is visible
  if (measure) {
    double reduce_buffer[5] =
      {stats.sync, stats.exchange, stats.render, stats.write,
       (double)stats.max_io_events};
    if (pak->rank == 0) {
      yac_mpi_call(
        MPI_Reduce(
          MPI_IN_PLACE, reduce_buffer, 5, MPI_DOUBLE, MPI_MAX, 0, pak->comm),
        pak->comm);
      stats.sync          = reduce_buffer[0];
      stats.exchange      = reduce_buffer[1];
      stats.render        = reduce_buffer[2];
      stats.write         = reduce_buffer[3];
      stats.max_io_events = (size_t)reduce_buffer[4];
    } else {
      yac_mpi_call(
        MPI_Reduce(
          reduce_buffer, NULL, 5, MPI_DOUBLE, MPI_MAX, 0, pak->comm),
        pak->comm);
    }
  }

  if (pak->rank == 0) {
    yac_pak_strbuf_t extra = {0};
    yac_pak_strbuf_appendf(
      &extra,
      ",\n  \"num_io_ranks\": %d,\n"
      "  \"num_events\": %zu,\n"
      "  \"bytes_per_event\": %zu",
      stats.num_io_ranks, stats.num_events,
      sizeof(yac_pak_trace_entry_t));
    if (pak->trace_flush_time)
      yac_pak_strbuf_appendf(
        &extra,
        ",\n  \"flush\": {\n"
        "    \"sync_max_s\": %.6f,\n"
        "    \"exchange_max_s\": %.6f,\n"
        "    \"render_max_s\": %.6f,\n"
        "    \"write_max_s\": %.6f,\n"
        "    \"max_events_per_io_rank\": %zu\n"
        "  }",
        stats.sync, stats.exchange, stats.render, stats.write,
        stats.max_io_events);
    yac_pak_format_metadata_write(pak, write_mode, &extra);
    free(extra.buf);
  }

  yac_pak_event_buffer_clear(&self->events);
}

/* Whether the stride still leaves this rank's events a file to reach.
   Until yac_pak_set_component the basis of the stride can still change, so
   an unsampled rank has to keep recording: it may yet be one the component
   stride selects, and then its setup phase has to be there. Once the
   component is known the answer is final. */
static int io_rank_is_recording(struct yac_pak_writer * writer) {
  struct yac_pak const * pak = writer->pak;
  return (pak->comp_rank < 0) || pak->trace_rank_sampled;
}

/* Only a finished event ever reaches a file here, so an event starting is
   nothing this mode has to act on. */
static void io_rank_event_started(
  struct yac_pak_writer * writer, yac_pak_pending_event_t const * event) {
  (void)writer;
  (void)event;
}

static void io_rank_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry) {
  struct io_rank_writer * self = (struct io_rank_writer *)writer;
  /* An event open across yac_pak_set_component, as the DEF_COMP one is,
     ends up here even on a rank the stride has just dropped. The flush
     would discard it, and adding it would allocate the buffer again. */
  if (!io_rank_is_recording(writer)) return;
  yac_pak_event_buffer_add(&self->events, entry);
}

/* The component settles the stride, and yac_pak_set_component is the only
   caller, so a rank it does not select is now known never to write. What it
   buffered while the answer was still open cannot reach a file, and neither
   can anything it would record from here on, so the buffer goes rather than
   being carried to the flush that would discard it. */
static void io_rank_set_component(struct yac_pak_writer * writer) {
  struct io_rank_writer * self = (struct io_rank_writer *)writer;
  if (!writer->pak->trace_rank_sampled)
    yac_pak_event_buffer_free(&self->events);
}

static void io_rank_destroy(struct yac_pak_writer * writer) {
  struct io_rank_writer * self = (struct io_rank_writer *)writer;
  yac_pak_event_buffer_free(&self->events);
  free(self->io_ranks);
  if (self->trace_entry_dt != MPI_DATATYPE_NULL)
    yac_mpi_call(
      MPI_Type_free(&self->trace_entry_dt), writer->pak->comm);
  free(self);
}

static struct yac_pak_writer_vtable const io_rank_vtable = {
  .is_recording      = io_rank_is_recording,
  .event_started     = io_rank_event_started,
  .record            = io_rank_record,
  .set_component     = io_rank_set_component,
  .flush             = io_rank_flush,
  .destroy           = io_rank_destroy,
};

struct yac_pak_writer * yac_pak_writer_buffered_per_io_rank_new(
  struct yac_pak const * pak, int capacity) {

  struct io_rank_writer * self = xmalloc(1 * sizeof(*self));
  self->base.vtable = &io_rank_vtable;
  self->base.pak    = pak;
  yac_get_io_ranks(
    pak->comm, &self->io_rank_idx, &self->io_ranks, &self->num_io_ranks);
  self->trace_entry_dt = get_trace_entry_mpi_datatype(pak->comm);
  yac_pak_event_buffer_init(&self->events, pak->comm, capacity);
  return &self->base;
}
