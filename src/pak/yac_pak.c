// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/*
 * YAC PAK - YAC Performance Analysis Kit
 * Lightweight per-rank event tracing tool
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <time.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_config.h"
#include "yac_pak.h"
#include "yac_pak_config.h"
#include "yac_pak_format.h"
#include "yac_pak_writer.h"
#include "yac_pak_strbuf.h"
#include "yac_pak_internal.h"
#include "yac_assert.h"
#include "yac_mpi_common.h"
#include "yac_mpi_internal.h"
#include "ensure_array_size.h"
#include "utils_core.h"
#include "utils_common.h"
#include "io_utils.h"

/* ------------------------------------------------------------------ */
/* Static helpers                                                     */
/* ------------------------------------------------------------------ */

/* Setup-phase lifecycle events (gated by YAC_PAK_TRACE_SETUP, independently
 * of the coupling trace level). */
static int event_type_is_setup(yac_pak_event_type_t type) {
  return (type == YAC_PAK_EVENT_TYPE_INIT) ||
         (type == YAC_PAK_EVENT_TYPE_DEF_COMP) ||
         (type == YAC_PAK_EVENT_TYPE_SYNC_DEF) ||
         (type == YAC_PAK_EVENT_TYPE_ENDDEF) ||
         (type == YAC_PAK_EVENT_TYPE_FINALIZE);
}

char const * yac_pak_get_component_name(struct yac_pak const * pak) {
  return pak->component_name ? pak->component_name : "yac_pak_unknown";
}

/**
 * Store a string in one of the fixed-size fields of an event.
 *
 * \param[out] dst      Destination field
 * \param[in]  dst_size Size of the destination field, including the null byte
 * \param[in]  string   String to store (NULL is stored as an empty string)
 * \param[in]  name     Name of the field, for the error message
 */
static void set_event_string(
  char * dst, size_t dst_size, char const * string, char const * name) {

  if (string == NULL) {
    dst[0] = '\0';
    return;
  }

  size_t const len = strlen(string);
  YAC_ASSERT_F(
    len < dst_size, "%s \"%s\" is too long (maximum is %zu characters)",
    name, string, dst_size - 1);
  memcpy(dst, string, len + 1);
}

/**
 * Fill an event with the metadata of a trace call.
 *
 * \param[out] info      Event to fill
 * \param[in]  rank      Rank recording the event
 * \param[in]  field     Field name (may be NULL)
 * \param[in]  component Component name (may be NULL)
 * \param[in]  grid      Grid name (may be NULL)
 * \param[in]  type      Event type
 * \param[in]  put_idx   Per-put index
 * \param[in]  datetime  Datetime of the coupling step (may be NULL)
 * \param[in]  action    Coupling action
 */
static void set_event_info(
  yac_pak_event_info_t * info, int rank,
  char const * field, char const * component, char const * grid,
  yac_pak_event_type_t type, int put_idx, char const * datetime, int action) {

  set_event_string(info->field, sizeof(info->field), field, "field name");
  set_event_string(
    info->component, sizeof(info->component), component, "component name");
  set_event_string(info->grid, sizeof(info->grid), grid, "grid name");
  set_event_string(
    info->datetime, sizeof(info->datetime), datetime, "datetime");
  info->rank    = rank;
  info->type    = (int)type;
  info->put_idx = put_idx;
  info->action  = action;
}

/* Whether the stride selects this rank: within the component once it is
   known, in the communicator before that */
static int compute_rank_sampled(struct yac_pak const * pak) {
  int const rank = (pak->comp_rank >= 0) ? pak->comp_rank : pak->rank;
  return (rank % pak->trace_stride) == 0;
}

/* the trace directory and the component name are what a path is built
   from; both are only known to yac_pak.c, so it holds the adapters */
static char * build_output_path_per_rank(
    struct yac_pak const * pak, char const * suffix, int rank) {
  return
    yac_pak_output_path_per_rank(
      pak->output_dir ? pak->output_dir : ".", yac_pak_get_component_name(pak),
      rank, suffix);
}

static size_t get_open_event_idx(struct yac_pak * pak) {
  size_t open_event_idx = SIZE_MAX;

  for (size_t i = 0;
       (i < pak->pending_capacity) && (open_event_idx == SIZE_MAX); ++i)
    if (!pak->pending_events[i].in_use)
      open_event_idx = i;

  if (open_event_idx == SIZE_MAX) {
    size_t const old_cap = pak->pending_capacity;
    ENSURE_ARRAY_SIZE(pak->pending_events, pak->pending_capacity,
                      old_cap + 1);
    memset(
      pak->pending_events + old_cap, 0,
      (pak->pending_capacity - old_cap) * sizeof(*pak->pending_events));
    for (size_t i = old_cap; i < pak->pending_capacity; ++i) {
      pak->pending_events[i].info.type    = (int)YAC_PAK_EVENT_TYPE_INIT;
      pak->pending_events[i].info.put_idx = -1;
      pak->pending_events[i].info.action  = -1;
      pak->pending_events[i].level        = YAC_PAK_TRACE_LEVEL_OFF;
    }
    open_event_idx = old_cap;
  }

  return open_event_idx;
}

/* ------------------------------------------------------------------ */
/* Write mode "unbuffered_per_rank"                                   */
/* ------------------------------------------------------------------ */

/**
 * Rewrite the companion/debug file listing the events in progress.
 *
 * The file is rewritten from scratch on every event start and end, so it
 * always shows what this rank is doing right now. If the run hangs, its
 * contents are the operations it is stuck in, a clean shutdown removes it.
 */
static void rewrite_open_file(struct yac_pak * pak) {

  YAC_ASSERT(
    pak->open_file,
    "no .open file (only write mode \"unbuffered_per_rank\" has one)");

  yac_pak_strbuf_t content = {0};
  yac_pak_format_header(&content, pak, -1.0);
  for (size_t i = 0; i < pak->pending_capacity; ++i) {
    if (!pak->pending_events[i].in_use) continue;
    yac_pak_trace_entry_t const entry =
      {.tstart = pak->pending_events[i].tstart,
       .tend   = 0.0,
       .info   = pak->pending_events[i].info};
    yac_pak_format_row(&content, &entry, 1);
  }

  rewind(pak->open_file);
  fwrite(content.buf, 1, content.len, pak->open_file);
  free(content.buf);
  fflush(pak->open_file);

  /* Stale rows here would look like a rank being stuck in an event */
  long const len = ftell(pak->open_file);
  YAC_ASSERT_F(
    len >= 0, "could not determine the size of '%s': %s",
    pak->open_file_path, strerror(errno));
  int const rc = ftruncate(fileno(pak->open_file), (off_t)len);
  YAC_ASSERT_F(
    rc == 0, "could not truncate '%s': %s",
    pak->open_file_path, strerror(errno));
}

/**
 * Rename an open file to the current component name. The descriptor keeps
 * pointing at the same file.
 *
 * \param[in]     pak    YAC PAK object
 * \param[in,out] path   Path of the file, updated to the new name
 * \param[in]     suffix File name suffix, e.g. ".csv"
 */
static void rename_open_file(
  struct yac_pak const * pak, char ** path, char const * suffix) {

  char * new_path = build_output_path_per_rank(pak, suffix, pak->rank);

  YAC_ASSERT_F(
    rename(*path, new_path) == 0, "could not rename '%s' to '%s': %s",
    *path, new_path, strerror(errno));
  free(*path);
  *path = new_path;
}

/**
 * Take the component name from the first event that carries one.
 *
 * Later events may name a different component (a rank can serve several);
 * only the first one names the files. The component of an individual event
 * is always in its own "component" column.
 *
 * In write mode "unbuffered_per_rank" the files were created before any
 * component was defined, they still carry the placeholder name and are
 * renamed here.
 */
static void set_component_name(
  struct yac_pak * pak, char const * component) {

  if (pak->component_name) return;
  /* setup events (yac_init, yac_enddef, ...) carry no component name */
  if (!component) return;
  YAC_ASSERT(component[0] != '\0', "empty component name is not supported");

  pak->component_name = xstrdup(component);

  /* only write mode "unbuffered_per_rank" has files open here and only
   * those still carry the placeholder name */
  if (!pak->trace_file) return;

  rename_open_file(pak, &pak->trace_file_path, ".csv");
  rename_open_file(pak, &pak->open_file_path, ".open");
}

static void open_unbuffered_files(struct yac_pak * pak) {

  pak->trace_file_path = build_output_path_per_rank(pak, ".csv", pak->rank);
  /* "w+": rewrite_unbuffered_header reads the rows back */
  pak->trace_file = fopen(pak->trace_file_path, "w+");
  YAC_ASSERT_F(
    pak->trace_file, "could not open '%s': %s",
    pak->trace_file_path, strerror(errno));
  yac_pak_strbuf_t header = {0};
  yac_pak_format_header(&header, pak, -1.0);
  fwrite(header.buf, 1, header.len, pak->trace_file);
  pak->trace_file_header_len = header.len;
  free(header.buf);
  fflush(pak->trace_file);

  pak->open_file_path = build_output_path_per_rank(pak, ".open", pak->rank);
  pak->open_file = fopen(pak->open_file_path, "w");
  YAC_ASSERT_F(
    pak->open_file, "could not open '%s': %s",
    pak->open_file_path, strerror(errno));
  rewrite_open_file(pak);
}

/* The header was written before the component was known, so it reports the
   communicator stride and no component. The rows written since are kept. */
static void rewrite_unbuffered_header(struct yac_pak * pak) {

  YAC_ASSERT(pak->trace_file, "no open trace file");

  long const end = (fflush(pak->trace_file), ftell(pak->trace_file));
  YAC_ASSERT_F(
    end >= 0, "could not determine the size of '%s': %s",
    pak->trace_file_path, strerror(errno));

  size_t const rows_len = (size_t)end - pak->trace_file_header_len;
  char * rows = NULL;
  if (rows_len > 0) {
    rows = xmalloc(rows_len);
    YAC_ASSERT_F(
      fseek(pak->trace_file, (long)pak->trace_file_header_len, SEEK_SET) == 0,
      "could not seek in '%s': %s", pak->trace_file_path, strerror(errno));
    YAC_ASSERT_F(
      fread(rows, 1, rows_len, pak->trace_file) == rows_len,
      "could not read back '%s': %s", pak->trace_file_path, strerror(errno));
  }

  yac_pak_strbuf_t header = {0};
  yac_pak_format_header(&header, pak, -1.0);
  rewind(pak->trace_file);
  fwrite(header.buf, 1, header.len, pak->trace_file);
  if (rows_len > 0) fwrite(rows, 1, rows_len, pak->trace_file);
  pak->trace_file_header_len = header.len;
  free(header.buf);
  free(rows);
  fflush(pak->trace_file);

  YAC_ASSERT_F(
    ftruncate(
      fileno(pak->trace_file), (off_t)(pak->trace_file_header_len + rows_len))
      == 0,
    "could not truncate '%s': %s", pak->trace_file_path, strerror(errno));
}

static void discard_unbuffered_files(struct yac_pak * pak) {

  if (pak->trace_file) { fclose(pak->trace_file); pak->trace_file = NULL; }
  if (pak->open_file) { fclose(pak->open_file); pak->open_file = NULL; }
  if (pak->trace_file_path) remove(pak->trace_file_path);
  if (pak->open_file_path) remove(pak->open_file_path);
  free(pak->trace_file_path); pak->trace_file_path = NULL;
  free(pak->open_file_path); pak->open_file_path = NULL;
}

static void release_open_event(struct yac_pak * pak, size_t handle) {
  pak->pending_events[handle].in_use = 0;
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

/* The one place that knows all three write modes; everywhere else the
   writer answers for its own mode. */
static struct yac_pak_writer * make_writer(
  struct yac_pak const * pak, int capacity) {
  switch (pak->trace_write_mode) {
    default:
    case YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK:
      return yac_pak_writer_buffered_per_rank_new(pak, capacity);
    case YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK:
      return yac_pak_writer_unbuffered_per_rank_new(pak, capacity);
    case YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK:
      return yac_pak_writer_buffered_per_io_rank_new(pak, capacity);
  }
}

struct yac_pak * yac_pak_new(MPI_Comm comm, int capacity) {
  YAC_ASSERT(comm != MPI_COMM_NULL, "comm must not be MPI_COMM_NULL");

  // return NULL if tracing is not enabled
  if (!yac_getenv_bool(YAC_PAK_TRACE_ENV, 0, comm)) return NULL;

  struct yac_pak * pak = xmalloc(1 * sizeof(*pak));

  pak->comm = comm;
  yac_mpi_call(MPI_Comm_rank(comm, &pak->rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &pak->size), comm);

  pak->num_timers = 0;
  pak->cap_timers = 0;
  pak->timers = NULL;

  pak->output_dir = NULL;
  pak->trace_stride = 1;
  pak->trace_flush_time = 1;
  pak->trace_rank_sampled = 0;
  pak->trace_verbose = 0;

  pak->trace_write_mode = YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK;
  pak->writer           = NULL;
  pak->trace_file       = NULL;
  pak->open_file        = NULL;
  pak->trace_file_path  = NULL;
  pak->open_file_path   = NULL;

  pak->pending_events   = NULL;
  pak->pending_capacity = 0;

  pak->trace_enabled = 1;
  // default 1: YAC_PAK_TRACE=1 records the PUT/GET/AGET events
  pak->trace_level = yac_getenv_int(YAC_PAK_TRACE_LEVEL_ENV, 1, 0, pak->comm);
  pak->setup_trace_enabled =
    yac_getenv_bool(YAC_PAK_TRACE_SETUP_ENV, 0, pak->comm);

  pak->component_name = NULL;
  pak->comp_rank = -1;
  pak->comp_size = -1;

  pak->trace_flush_time =
    yac_getenv_bool(YAC_PAK_TRACE_FLUSH_TIME_ENV, 1, pak->comm);
  pak->trace_verbose =
    yac_getenv_bool(YAC_PAK_TRACE_VERBOSE_ENV, 0, pak->comm);

  // 0 means "no coupling events" (setup-phase events are still
  // recorded if YAC_PAK_TRACE_SETUP=1); 1 = PUT/GET/AGET, 2 = + nested regions.
  YAC_ASSERT_F(
    (pak->trace_level >= 0) && (pak->trace_level <= YAC_PAK_TRACE_LEVEL_MAX),
    YAC_PAK_TRACE_LEVEL_ENV " must be between 0 and %d, but "
    YAC_PAK_TRACE_LEVEL_ENV "=%d was specified",
    YAC_PAK_TRACE_LEVEL_MAX, pak->trace_level);

  // before the trace directory, so that an invalid write mode does not
  // leave one behind
  pak->trace_write_mode = yac_pak_trace_write_mode_from_env(pak->comm);

  /* before the trace directory as well: a writer may abort while setting
     itself up, and must not touch the filesystem until "open" */
  pak->writer = make_writer(pak, capacity);

  pak->output_dir =
    yac_pak_config_make_trace_dir(
      pak->comm, pak->rank, pak->size, pak->trace_verbose);

  pak->config_output_path =
    yac_getenv_bool(YAC_PAK_TRACE_CONFIG_ENV, 0, pak->comm) ?
      yac_file_path_join(pak->output_dir, "coupling_config.yaml", NULL) : NULL;

  pak->trace_stride =
    yac_getenv_int(YAC_PAK_TRACE_STRIDE_ENV, 1, 1, pak->comm);
  pak->trace_rank_sampled = compute_rank_sampled(pak);

  {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    pak->trace_init_wtime = MPI_Wtime();
    pak->trace_init_epoch = (double)ts.tv_sec + ts.tv_nsec * 1e-9;
  }

  /* the trace directory exists and the stride, the sampling flag and the
     clock references are final, so the writer may take its files now */
  pak->writer->vtable->open(pak->writer);

  /* The unbuffered write mode writes while the run is going, so its files
   * have to exist from the start. The component name is only known once the
   * first event carries one, so they start out under the placeholder name
   * and are renamed later (see set_component_name). */
  if ((pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) &&
      pak->trace_rank_sampled)
    open_unbuffered_files(pak);

  if ((pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) &&
      (pak->rank == 0))
    yac_pak_format_write_metadata(pak, NULL);

  return pak;
}

void yac_pak_delete(struct yac_pak * pak) {
  if (!pak) return;

  if (pak->trace_enabled) {
    if (pak->pending_events) {
      for (size_t i = 0; i < pak->pending_capacity; ++i)
        if (pak->pending_events[i].in_use)
          yac_pak_trace_stop(pak, (int)i);
    }
    /* unconditional: the collective flush has to be entered by every rank,
       also by one that recorded nothing, and a writer with nothing to do
       returns without writing anything */
    if (yac_getenv_bool(YAC_PAK_TRACE_AUTOFLUSH_ENV, 1, pak->comm))
      pak->writer->vtable->flush(pak->writer);

    if (pak->trace_file) {
      fclose(pak->trace_file);
      pak->trace_file = NULL;
      if (pak->trace_verbose && (pak->rank == 0))
        fprintf(stderr,
          "[%s] YAC PAK: per-rank traces written to %s/*.csv\n",
          yac_pak_get_component_name(pak),
          pak->output_dir ? pak->output_dir : ".");
    }
    if (pak->open_file) {
      fclose(pak->open_file);
      pak->open_file = NULL;
      remove(pak->open_file_path);
    }
  }

  /* after the flush, and ahead of the strings a writer reads while it
     reports what it wrote */
  pak->writer->vtable->destroy(pak->writer);
  pak->writer = NULL;

  yac_pak_timers_free(pak);

  free(pak->pending_events);

  free(pak->component_name);
  free(pak->output_dir);
  free(pak->config_output_path);
  free(pak->trace_file_path);
  free(pak->open_file_path);
  free(pak);
}

/* ------------------------------------------------------------------ */
/* Tracing                                                             */
/* ------------------------------------------------------------------ */

int yac_pak_trace_is_enabled(struct yac_pak const * pak) {
 return pak && pak->trace_enabled;
}

int yac_pak_setup_trace_is_enabled(struct yac_pak const * pak) {
  return pak && pak->trace_enabled && pak->setup_trace_enabled;
}

int yac_pak_region_trace_is_enabled(
  struct yac_pak const * pak, yac_pak_trace_level_t level) {
  // region events are coupling events: gated by the coupling-level
  // threshold (`level` is the event category, not the nesting depth).
  if (!pak || !pak->trace_enabled) return 0;
  // a rank whose events would reach no file is not worth instrumenting
  // (matches yac_pak_trace_start_ex)
  if (!pak->writer->vtable->is_recording(pak->writer)) return 0;
  return (int)level <= pak->trace_level;
}

char const * yac_pak_get_config_output_path(struct yac_pak const * pak) {
  return pak ? pak->config_output_path : NULL;
}

void yac_pak_set_component(
  struct yac_pak * pak, char const * comp_name,
  int comp_rank, int comp_size) {

  if (!pak) return;
  YAC_ASSERT_F(
    !pak->component_name,
    "component name was already set to '%s'", pak->component_name);
  YAC_ASSERT(
    comp_name && (comp_name[0] != '\0'),
    "invalid component name (has to be a non-empty string)");
  YAC_ASSERT_F(
    (comp_size > 0) && (comp_rank >= 0) && (comp_rank < comp_size),
    "invalid component rank %d for component size %d", comp_rank, comp_size);
  pak->component_name = yac_string_dup(comp_name);
  pak->comp_rank = comp_rank;
  pak->comp_size = comp_size;

  /* the stride basis changes here, so the sampled ranks can change */
  int const was_sampled = pak->trace_rank_sampled;
  int const is_sampled = compute_rank_sampled(pak);
  pak->trace_rank_sampled = is_sampled;

  /* only the unbuffered mode already has files, under the placeholder name */
  if (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) {
    if (was_sampled) {
      if (is_sampled) {
        // still sampled: rename the files and correct their header
        rename_open_file(pak, &pak->trace_file_path, ".csv");
        rename_open_file(pak, &pak->open_file_path, ".open");
        rewrite_unbuffered_header(pak);
        rewrite_open_file(pak);
      } else {
        // no longer sampled: discard what was written so far
        discard_unbuffered_files(pak);
      }
    } else if (is_sampled) {
      // newly sampled: start its files here
      open_unbuffered_files(pak);
    }
  }
}

int yac_pak_trace_start_setup(struct yac_pak * pak,
                              char const * name, yac_pak_event_type_t type) {
  // level is ignored for setup-type events (gated by YAC_PAK_TRACE_SETUP)
  return yac_pak_trace_start_ex(
    pak, name, NULL, NULL, type, -1, NULL, -1, YAC_PAK_TRACE_LEVEL_OFF);
}

int yac_pak_trace_record(struct yac_pak * pak,
                         char const * field, char const * component,
                         char const * grid, yac_pak_event_type_t type,
                         double tstart, double tend) {
  if (!pak) return -1;
  if (!pak->trace_enabled || !pak->setup_trace_enabled) return -1;
  set_component_name(pak, component);

  yac_pak_trace_entry_t entry = {.tstart = tstart, .tend = tend};
  set_event_info(
    &entry.info, pak->rank, field, component, grid, type, -1, NULL, -1);
  pak->writer->vtable->record(pak->writer, &entry);

  return 0;
}

int yac_pak_trace_start_ex(struct yac_pak * pak,
                           char const * field,
                           char const * component,
                           char const * grid,
                           yac_pak_event_type_t type,
                           int put_idx,
                           char const * datetime,
                           int action,
                           yac_pak_trace_level_t level) {
  if (!pak) return -1;
  if (event_type_is_setup(type)) {
    if (!pak->trace_enabled || !pak->setup_trace_enabled) return -1;
  } else if (!yac_pak_region_trace_is_enabled(pak, level)) {
    return -1;
  }
  set_component_name(pak, component);

  /* after set_component_name, which is where a writer may gain its files */
  if (!pak->writer->vtable->is_recording(pak->writer)) return -1;

  size_t const event_idx = get_open_event_idx(pak);
  set_event_info(
    &pak->pending_events[event_idx].info, pak->rank,
    field, component, grid, type, put_idx, datetime, action);
  pak->pending_events[event_idx].level  = level;
  pak->pending_events[event_idx].tstart = MPI_Wtime();
  pak->pending_events[event_idx].in_use = 1;

  if (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK)
    rewrite_open_file(pak);

  return (int)event_idx;
}

int yac_pak_trace_stop(struct yac_pak * pak, int handle) {
  if (!pak) return -1;
  if (handle < 0) return -1;
  if ((size_t)handle >= pak->pending_capacity) return -1;
  if (!pak->pending_events[handle].in_use) return -1;
  double const tend = MPI_Wtime();

  yac_pak_trace_entry_t const entry =
    {.tstart = pak->pending_events[handle].tstart,
     .tend   = tend,
     .info   = pak->pending_events[handle].info};
  pak->writer->vtable->record(pak->writer, &entry);

  pak->pending_events[handle].info = (yac_pak_event_info_t){0};
  release_open_event(pak, (size_t)handle);

  if ((pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) &&
      pak->open_file)
    rewrite_open_file(pak);

  return 0;
}

/**
 * Write the trace file of one io rank.
 *
 * \param[in] pak        YAC PAK object
 * \param[in] rows       Rendered rows of the received events
 * \param[in] events     Received events, ordered by rank
 * \param[in] num_events Number of entries in \p events
 * \param[in] rank_refs  wtime_ref/epoch_ref pair of every rank
 * \param[in] render_dur Time spent rendering \p rows
 *
 * \remark As in the other write modes, a flush replaces the file of an
 *         earlier one; a flush without any event keeps it.
 */
int yac_pak_flush_trace(struct yac_pak * pak) {
  if (!pak) return -1;
  pak->writer->vtable->flush(pak->writer);
  return 0;
}
