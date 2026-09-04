// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Write mode "buffered_per_rank": buffer the events until finalisation,
 * then write one file per sampled rank. */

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
#include "utils_common.h"

struct buffered_writer {
  struct yac_pak_writer base;
  yac_pak_event_buffer_t events;
};


/* Buffering happens on every rank; the stride decides at flush time whose
   events reach a file. */
static int buffered_is_recording(struct yac_pak_writer * writer) {
  (void)writer;
  return 1;
}

static void buffered_open(struct yac_pak_writer * writer) {
  (void)writer;
}

static void buffered_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry) {
  yac_pak_event_buffer_add(
    &((struct buffered_writer *)writer)->events, entry);
}

static void buffered_pending_changed(struct yac_pak_writer * writer) {
  (void)writer;
}

static void buffered_component_changed(struct yac_pak_writer * writer) {
  (void)writer;
}

/**
 * Write one file per sampled rank, replacing the file of an earlier flush.
 *
 * \param[in,out] writer This writer
 *
 * \remark Local: a rank with nothing buffered writes nothing at all, not
 *         even the metadata of an empty flush.
 */
static void buffered_flush(struct yac_pak_writer * writer) {

  struct buffered_writer * self = (struct buffered_writer *)writer;
  struct yac_pak const * pak = writer->pak;

  if (self->events.count == 0) return;

  /* rank 0 reports what its own flush cost; negative means "omit" */
  double render_s = -1.0, write_s = -1.0;

  if (pak->trace_rank_sampled) {
    double const t_flush_start = MPI_Wtime();
    yac_pak_strbuf_t rows = {0};
    for (size_t i = 0; i < self->events.count; ++i)
      yac_pak_format_row(&rows, &self->events.events[i], 0);
    double const flush_dur = MPI_Wtime() - t_flush_start;
    if (pak->rank == 0) render_s = flush_dur;

    double const t_write_start = MPI_Wtime();
    char * filepath =
      yac_pak_output_path_per_rank(
        pak->output_dir, yac_pak_get_component_name(pak), pak->rank,
        pak->size, ".csv");
    FILE * file_out = fopen(filepath, "w");
    YAC_ASSERT_F(
      file_out, "could not open '%s': %s", filepath,  strerror(errno));
    if (pak->trace_verbose && (pak->rank == 0))
      fprintf(stderr,
        "[%s] YAC PAK: Writing per-rank traces to %s/*.csv\n",
        yac_pak_get_component_name(pak), pak->output_dir);

    yac_pak_rank_ref_t const rank_ref = yac_pak_rank_ref_local(pak);
    yac_pak_strbuf_t header = {0};
    yac_pak_format_header(&header, pak, flush_dur, &rank_ref, 1);
    fwrite(header.buf, 1, header.len, file_out);
    if (rows.len > 0) fwrite(rows.buf, 1, rows.len, file_out);
    fclose(file_out);
    if (pak->rank == 0) write_s = MPI_Wtime() - t_write_start;
    free(header.buf);
    free(rows.buf);
    free(filepath);
  }

  /* metadata JSON by rank 0 */
  if (pak->rank == 0) {
    yac_pak_strbuf_t meta = {0};
    yac_pak_format_metadata_begin(&meta, pak);
    if (pak->trace_flush_time && (render_s >= 0.0))
      yac_pak_strbuf_appendf(
        &meta, ",\n  \"flush_duration_s_rank0\": %.6f", render_s);
    if (pak->trace_flush_time && (write_s >= 0.0))
      yac_pak_strbuf_appendf(
        &meta, ",\n  \"flush_write_s_rank0\": %.6f", write_s);
    yac_pak_format_metadata_write(pak, &meta);
  }

  yac_pak_event_buffer_clear(&self->events);
}

static void buffered_destroy(struct yac_pak_writer * writer) {
  struct buffered_writer * self = (struct buffered_writer *)writer;
  yac_pak_event_buffer_free(&self->events);
  free(self);
}

static yac_pak_trace_write_mode_t buffered_mode(
  struct yac_pak_writer * writer) {
  (void)writer;
  return YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK;
}

static struct yac_pak_writer_vtable const buffered_vtable = {
  .mode              = buffered_mode,
  .is_recording      = buffered_is_recording,
  .open              = buffered_open,
  .record            = buffered_record,
  .pending_changed   = buffered_pending_changed,
  .component_changed = buffered_component_changed,
  .flush             = buffered_flush,
  .destroy           = buffered_destroy,
};

struct yac_pak_writer * yac_pak_writer_buffered_per_rank_new(
  struct yac_pak const * pak, int capacity) {

  struct buffered_writer * self = xmalloc(1 * sizeof(*self));
  self->base.vtable = &buffered_vtable;
  self->base.pak    = pak;
  yac_pak_event_buffer_init(&self->events, pak->comm, capacity);
  return &self->base;
}
