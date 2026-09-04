// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Picks the writer of a write mode and dispatches to it. The only file
 * besides the writers themselves that sees how one is built. */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_writer_internal.h"
#include "yac_pak_config.h"
#include "yac_assert.h"

struct yac_pak_writer * yac_pak_writer_new(
  struct yac_pak const * pak, int capacity) {

  yac_pak_trace_write_mode_t const mode =
    yac_pak_trace_write_mode_from_env(pak->comm);

  switch (mode) {
    case YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK:
      return yac_pak_writer_buffered_per_rank_new(pak, capacity);
    case YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK:
      return yac_pak_writer_unbuffered_per_rank_new(pak, capacity);
    case YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK:
      return yac_pak_writer_buffered_per_io_rank_new(pak, capacity);
    YAC_UNREACHABLE_DEFAULT_F("no writer for write mode %d", (int)mode);
  };
  return NULL;
}

void yac_pak_writer_delete(struct yac_pak_writer * writer) {
  writer->vtable->destroy(writer);
}

yac_pak_trace_write_mode_t yac_pak_writer_mode(
  struct yac_pak_writer * writer) {
  return writer->vtable->mode(writer);
}

int yac_pak_writer_is_recording(struct yac_pak_writer * writer) {
  return writer->vtable->is_recording(writer);
}

void yac_pak_writer_open(struct yac_pak_writer * writer) {
  writer->vtable->open(writer);
}

void yac_pak_writer_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry) {
  writer->vtable->record(writer, entry);
}

void yac_pak_writer_pending_changed(struct yac_pak_writer * writer) {
  writer->vtable->pending_changed(writer);
}

void yac_pak_writer_component_changed(struct yac_pak_writer * writer) {
  writer->vtable->component_changed(writer);
}

void yac_pak_writer_flush(struct yac_pak_writer * writer) {
  writer->vtable->flush(writer);
}
