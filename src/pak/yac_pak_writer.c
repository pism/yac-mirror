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

  struct yac_pak_writer * writer = NULL;

  switch (mode) {
    case YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK:
      writer = yac_pak_writer_buffered_per_rank_new(pak, capacity);
      break;
    case YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK:
      writer = yac_pak_writer_unbuffered_per_rank_new(pak, capacity);
      break;
    case YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK:
      writer = yac_pak_writer_buffered_per_io_rank_new(pak, capacity);
      break;
    YAC_UNREACHABLE_DEFAULT_F("no writer for write mode %d", (int)mode);
  };
  return writer;
}

void yac_pak_writer_delete(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->destroy,
    "vtable or destroy function must not be NULL");
  writer->vtable->destroy(writer);
}

int yac_pak_writer_is_recording(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->is_recording,
    "vtable or is_recording function must not be NULL");
  return writer->vtable->is_recording(writer);
}

void yac_pak_writer_event_started(
  struct yac_pak_writer * writer, yac_pak_pending_event_t const * event) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->event_started,
    "vtable or event_started function must not be NULL");
  writer->vtable->event_started(writer, event);
}

void yac_pak_writer_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->record,
    "vtable or record function must not be NULL");
  writer->vtable->record(writer, entry);
}

void yac_pak_writer_set_component(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->set_component,
    "vtable or set_component function must not be NULL");
  writer->vtable->set_component(writer);
}

void yac_pak_writer_flush(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->flush,
    "vtable or flush function must not be NULL");
  writer->vtable->flush(writer);
}
