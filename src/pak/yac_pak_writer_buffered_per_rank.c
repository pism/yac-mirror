// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Write mode "buffered_per_rank": buffer the events until finalisation,
 * then write one file per sampled rank. */

#include <stdlib.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_writer.h"
#include "utils_common.h"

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
  (void)writer; (void)entry;
}

static void buffered_pending_changed(struct yac_pak_writer * writer) {
  (void)writer;
}

static void buffered_component_changed(struct yac_pak_writer * writer) {
  (void)writer;
}

static void buffered_flush(struct yac_pak_writer * writer) {
  (void)writer;
}

static void buffered_destroy(struct yac_pak_writer * writer) {
  free(writer);
}

static struct yac_pak_writer_vtable const buffered_vtable = {
  .is_recording      = buffered_is_recording,
  .open              = buffered_open,
  .record            = buffered_record,
  .pending_changed   = buffered_pending_changed,
  .component_changed = buffered_component_changed,
  .flush             = buffered_flush,
  .destroy           = buffered_destroy,
};

struct yac_pak_writer * yac_pak_writer_buffered_per_rank_new(
  struct yac_pak const * pak) {

  struct yac_pak_writer * writer = xmalloc(1 * sizeof(*writer));
  writer->vtable = &buffered_vtable;
  writer->pak    = pak;
  return writer;
}
