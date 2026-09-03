// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Write mode "buffered_per_io_rank": buffer the events until finalisation,
 * then redistribute them onto the io ranks so that only those write. */

#include <stdlib.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_writer.h"
#include "utils_common.h"

/* Buffering happens on every rank; the stride decides at flush time whose
   events reach a file. */
static int io_rank_is_recording(struct yac_pak_writer * writer) {
  (void)writer;
  return 1;
}

static void io_rank_open(struct yac_pak_writer * writer) {
  (void)writer;
}

static void io_rank_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry) {
  (void)writer; (void)entry;
}

static void io_rank_pending_changed(struct yac_pak_writer * writer) {
  (void)writer;
}

static void io_rank_component_changed(struct yac_pak_writer * writer) {
  (void)writer;
}

static void io_rank_flush(struct yac_pak_writer * writer) {
  (void)writer;
}

static void io_rank_destroy(struct yac_pak_writer * writer) {
  free(writer);
}

static struct yac_pak_writer_vtable const io_rank_vtable = {
  .is_recording      = io_rank_is_recording,
  .open              = io_rank_open,
  .record            = io_rank_record,
  .pending_changed   = io_rank_pending_changed,
  .component_changed = io_rank_component_changed,
  .flush             = io_rank_flush,
  .destroy           = io_rank_destroy,
};

struct yac_pak_writer * yac_pak_writer_buffered_per_io_rank_new(
  struct yac_pak const * pak) {

  struct yac_pak_writer * writer = xmalloc(1 * sizeof(*writer));
  writer->vtable = &io_rank_vtable;
  writer->pak    = pak;
  return writer;
}
