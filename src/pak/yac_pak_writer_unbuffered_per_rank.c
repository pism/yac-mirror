// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Write mode "unbuffered_per_rank": write each row as its event ends, and
 * keep a companion .open file listing the events in progress. */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_writer_internal.h"
#include "yac_pak_config.h"
#include "yac_pak_format.h"
#include "yac_assert.h"
#include "utils_common.h"

/* The trace file is kept open for the whole run; the companion file lists
   the events currently in progress, so that a run that hangs says what it
   is stuck in. Both exist only on a sampled rank. */
struct unbuffered_writer {
  struct yac_pak_writer base;
  FILE * trace_file;
  FILE * pending_file;
  char * trace_file_path;
  char * pending_file_path;
  /** so that rewrite_trace_header can find the rows behind it */
  size_t trace_file_header_len;
  /** the row of the event that just ended; reused, so that recording an
      event allocates nothing */
  yac_pak_strbuf_t row;
  /** the whole content of the companion file; reused for the same reason,
      it being rewritten on every event start and end */
  yac_pak_strbuf_t pending_content;
};

/* the mode this file implements; a trace it writes is labelled with it */
static yac_pak_trace_write_mode_t const write_mode =
  YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK;

static char * build_path(
  struct unbuffered_writer const * self, char const * suffix) {

  struct yac_pak const * pak = self->base.pak;
  return
    yac_pak_output_path_per_rank(
      pak->output_dir, yac_pak_get_component_name(pak), pak->rank,
      pak->size, suffix);
}

/**
 * Rewrite the companion/debug file listing the events in progress.
 *
 * The file is rewritten from scratch on every event start and end, so it
 * always shows what this rank is doing right now. If the run hangs, its
 * contents are the operations it is stuck in, a clean shutdown removes it.
 */
static void rewrite_pending_file(struct unbuffered_writer * self) {
  struct yac_pak const * pak = self->base.pak;

  YAC_ASSERT(
    self->pending_file,
    "no .open file (only write mode \"unbuffered_per_rank\" has one)");

  yac_pak_rank_ref_t const rank_ref = yac_pak_rank_ref_local(pak);
  yac_pak_strbuf_t * content = &self->pending_content;
  yac_pak_strbuf_reset(content);
  yac_pak_format_header(content, pak, write_mode, -1.0, &rank_ref, 1);
  for (size_t i = 0; i < pak->pending_capacity; ++i) {
    if (!pak->pending_events[i].in_use) continue;
    yac_pak_trace_entry_t const entry =
      {.tstart = pak->pending_events[i].tstart,
       .tend   = 0.0,
       .info   = pak->pending_events[i].info};
    yac_pak_format_row(content, &entry, 1);
  }

  rewind(self->pending_file);
  fwrite(content->buf, 1, content->len, self->pending_file);
  fflush(self->pending_file);

  /* Stale rows here would look like a rank being stuck in an event */
  long const len = ftell(self->pending_file);
  YAC_ASSERT_F(
    len >= 0, "could not determine the size of '%s': %s",
    self->pending_file_path, strerror(errno));
  int const rc = ftruncate(fileno(self->pending_file), (off_t)len);
  YAC_ASSERT_F(
    rc == 0, "could not truncate '%s': %s",
    self->pending_file_path, strerror(errno));
}

/**
 * Rename an open file to the current component name. The descriptor keeps
 * pointing at the same file.
 *
 * \param[in]     self   This writer
 * \param[in,out] path   Path of the file, updated to the new name
 * \param[in]     suffix File name suffix, e.g. ".csv"
 */
static void rename_file(
  struct unbuffered_writer const * self, char ** path, char const * suffix) {

  char * new_path = build_path(self, suffix);

  YAC_ASSERT_F(
    rename(*path, new_path) == 0, "could not rename '%s' to '%s': %s",
    *path, new_path, strerror(errno));
  free(*path);
  *path = new_path;
}

static void open_files(struct unbuffered_writer * self) {
  struct yac_pak const * pak = self->base.pak;

  self->trace_file_path = build_path(self, ".csv");
  /* "w+": rewrite_trace_header reads the rows back */
  self->trace_file = fopen(self->trace_file_path, "w+");
  YAC_ASSERT_F(
    self->trace_file, "could not open '%s': %s",
    self->trace_file_path, strerror(errno));
  yac_pak_rank_ref_t const rank_ref = yac_pak_rank_ref_local(pak);
  yac_pak_strbuf_t header = {0};
  yac_pak_format_header(&header, pak, write_mode, -1.0, &rank_ref, 1);
  fwrite(header.buf, 1, header.len, self->trace_file);
  self->trace_file_header_len = header.len;
  free(header.buf);
  fflush(self->trace_file);

  self->pending_file_path = build_path(self, ".open");
  self->pending_file = fopen(self->pending_file_path, "w");
  YAC_ASSERT_F(
    self->pending_file, "could not open '%s': %s",
    self->pending_file_path, strerror(errno));
  rewrite_pending_file(self);
}

/* The header was written before the component was known, so it reports the
   communicator stride and no component. The rows written since are kept. */
static void rewrite_trace_header(struct unbuffered_writer * self) {
  struct yac_pak const * pak = self->base.pak;

  YAC_ASSERT(self->trace_file, "no open trace file");

  long const end = (fflush(self->trace_file), ftell(self->trace_file));
  YAC_ASSERT_F(
    end >= 0, "could not determine the size of '%s': %s",
    self->trace_file_path, strerror(errno));

  size_t const rows_len = (size_t)end - self->trace_file_header_len;
  char * rows = NULL;
  if (rows_len > 0) {
    rows = xmalloc(rows_len);
    YAC_ASSERT_F(
      fseek(self->trace_file, (long)self->trace_file_header_len, SEEK_SET) == 0,
      "could not seek in '%s': %s", self->trace_file_path, strerror(errno));
    YAC_ASSERT_F(
      fread(rows, 1, rows_len, self->trace_file) == rows_len,
      "could not read back '%s': %s", self->trace_file_path, strerror(errno));
  }

  yac_pak_rank_ref_t const rank_ref = yac_pak_rank_ref_local(pak);
  yac_pak_strbuf_t header = {0};
  yac_pak_format_header(&header, pak, write_mode, -1.0, &rank_ref, 1);
  rewind(self->trace_file);
  fwrite(header.buf, 1, header.len, self->trace_file);
  if (rows_len > 0) fwrite(rows, 1, rows_len, self->trace_file);
  self->trace_file_header_len = header.len;
  free(header.buf);
  free(rows);
  fflush(self->trace_file);

  YAC_ASSERT_F(
    ftruncate(
      fileno(self->trace_file), (off_t)(self->trace_file_header_len + rows_len))
      == 0,
    "could not truncate '%s': %s", self->trace_file_path, strerror(errno));
}

static void discard_files(struct unbuffered_writer * self) {

  if (self->trace_file) {
    fclose(self->trace_file); self->trace_file = NULL; }
  if (self->pending_file) {
    fclose(self->pending_file); self->pending_file = NULL; }
  if (self->trace_file_path) remove(self->trace_file_path);
  if (self->pending_file_path) remove(self->pending_file_path);
  free(self->trace_file_path); self->trace_file_path = NULL;
  free(self->pending_file_path); self->pending_file_path = NULL;
}


/* Having files is what makes a rank record: they are opened for a sampled
   rank and discarded again if a component makes it unsampled. */
static int unbuffered_is_recording(struct yac_pak_writer * writer) {
  return ((struct unbuffered_writer *)writer)->trace_file != NULL;
}

/* The event is already in the pending events of the YAC PAK object, which
   is what the companion file is rendered from, so it is rewritten as it
   stands. A writer that appended the row instead would take it from here. */
static void unbuffered_event_started(
  struct yac_pak_writer * writer, yac_pak_pending_event_t const * event) {
  struct unbuffered_writer * self = (struct unbuffered_writer *)writer;
  (void)event;
  if (self->pending_file) rewrite_pending_file(self);
}

/* Appends the row and makes it visible at once: a trace that ends in a hang
   is the one this mode exists for, so nothing may sit in a buffer.
   The file can be absent here: DEF_COMP stays open across
   yac_pak_set_component, which may close it. */
static void unbuffered_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry) {
  struct unbuffered_writer * self = (struct unbuffered_writer *)writer;
  if (!self->trace_file) return;
  yac_pak_strbuf_reset(&self->row);
  yac_pak_format_row(&self->row, entry, 0);
  fwrite(self->row.buf, 1, self->row.len, self->trace_file);
  fflush(self->trace_file);
  /* The event has left the events in progress, so the companion file has to
     stop listing it. The one that was never among them, the complete event
     of yac_pak_trace_record, renders the same file again. */
  rewrite_pending_file(self);
}

/**
 * Bring the files in line with a component that has just become known.
 *
 * Whether this rank has files answers what it was before: they exist on a
 * sampled rank and nowhere else. The component also changes the basis the
 * stride counts on, so a rank can gain or lose its files here.
 *
 * \param[in,out] writer This writer
 */
static void unbuffered_set_component(struct yac_pak_writer * writer) {

  struct unbuffered_writer * self = (struct unbuffered_writer *)writer;
  int const had_files  = (self->trace_file != NULL);
  int const is_sampled = writer->pak->trace_rank_sampled;

  if (had_files && is_sampled) {
    // still sampled: rename the files and correct their header
    rename_file(self, &self->trace_file_path, ".csv");
    rename_file(self, &self->pending_file_path, ".open");
    rewrite_trace_header(self);
    rewrite_pending_file(self);
  } else if (had_files) {
    // no longer sampled: discard what was written so far
    discard_files(self);
  } else if (is_sampled) {
    // newly sampled: start its files here
    open_files(self);
  }
}

static void unbuffered_flush(struct yac_pak_writer * writer) {
  (void)writer;
}

/* Keeps the trace file and removes the companion one: an .open file left
   behind is what says a run did not shut down cleanly. */
static void unbuffered_destroy(struct yac_pak_writer * writer) {

  struct unbuffered_writer * self = (struct unbuffered_writer *)writer;
  struct yac_pak const * pak = writer->pak;

  if (self->trace_file) {
    fclose(self->trace_file);
    self->trace_file = NULL;
    if (pak->trace_verbose && (pak->rank == 0))
      fprintf(stderr,
        "[%s] YAC PAK: per-rank traces written to %s/*.csv\n",
        yac_pak_get_component_name(pak), pak->output_dir);
  }
  if (self->pending_file) {
    fclose(self->pending_file);
    self->pending_file = NULL;
    remove(self->pending_file_path);
  }
  free(self->trace_file_path);
  free(self->pending_file_path);
  free(self->row.buf);
  free(self->pending_content.buf);
  free(self);
}

static struct yac_pak_writer_vtable const unbuffered_vtable = {
  .is_recording      = unbuffered_is_recording,
  .event_started     = unbuffered_event_started,
  .record            = unbuffered_record,
  .set_component     = unbuffered_set_component,
  .flush             = unbuffered_flush,
  .destroy           = unbuffered_destroy,
};

struct yac_pak_writer * yac_pak_writer_unbuffered_per_rank_new(
  struct yac_pak const * pak, int capacity) {

  (void)capacity;  /* this mode buffers nothing */

  struct unbuffered_writer * self = xmalloc(1 * sizeof(*self));
  self->base.vtable           = &unbuffered_vtable;
  self->base.pak              = pak;
  self->trace_file            = NULL;
  self->pending_file          = NULL;
  self->trace_file_path       = NULL;
  self->pending_file_path     = NULL;
  self->trace_file_header_len = 0;
  self->row                   = (yac_pak_strbuf_t){0};
  self->pending_content       = (yac_pak_strbuf_t){0};

  /* This mode writes while the run is going, so its files have to exist from
     the start. No component is defined yet, so they start out under the
     placeholder name and are renamed by unbuffered_set_component. */
  if (pak->trace_rank_sampled) open_files(self);

  /* this mode has no flush of its own to report */
  if (pak->rank == 0)
    yac_pak_format_metadata_write(pak, write_mode, NULL);

  return &self->base;
}
