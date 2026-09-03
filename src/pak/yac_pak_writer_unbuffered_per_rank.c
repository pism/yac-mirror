// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Write mode "unbuffered_per_rank": write each row as its event ends, and
 * keep a companion .open file listing the events in progress. */

#include <stdlib.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_writer.h"
#include "utils_common.h"

/* A rank the stride does not sample has no files, so nothing it records
   could go anywhere. */
static int unbuffered_is_recording(struct yac_pak_writer * writer) {
  return writer->pak->trace_rank_sampled;
}

static void unbuffered_open(struct yac_pak_writer * writer) {
  (void)writer;
}

static void unbuffered_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry) {
  (void)writer; (void)entry;
}

static void unbuffered_pending_changed(struct yac_pak_writer * writer) {
  (void)writer;
}

static void unbuffered_component_changed(struct yac_pak_writer * writer) {
  (void)writer;
}

static void unbuffered_flush(struct yac_pak_writer * writer) {
  (void)writer;
}

static void unbuffered_destroy(struct yac_pak_writer * writer) {
  free(writer);
}

static struct yac_pak_writer_vtable const unbuffered_vtable = {
  .is_recording      = unbuffered_is_recording,
  .open              = unbuffered_open,
  .record            = unbuffered_record,
  .pending_changed   = unbuffered_pending_changed,
  .component_changed = unbuffered_component_changed,
  .flush             = unbuffered_flush,
  .destroy           = unbuffered_destroy,
};

struct yac_pak_writer * yac_pak_writer_unbuffered_per_rank_new(
  struct yac_pak const * pak) {

  struct yac_pak_writer * writer = xmalloc(1 * sizeof(*writer));
  writer->vtable = &unbuffered_vtable;
  writer->pak    = pak;
  return writer;
}
