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

yac_pak_trace_write_mode_t yac_pak_writer_mode(
  struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->mode,
    "vtable or mode function must not be NULL");
  return writer->vtable->mode(writer);
}

int yac_pak_writer_is_recording(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->is_recording,
    "vtable or is_recording function must not be NULL");
  return writer->vtable->is_recording(writer);
}

void yac_pak_writer_open(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->open,
    "vtable or open function must not be NULL");
  writer->vtable->open(writer);
}

void yac_pak_writer_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->record,
    "vtable or record function must not be NULL");
  writer->vtable->record(writer, entry);
}

void yac_pak_writer_pending_changed(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->pending_changed,
    "vtable or pending_changed function must not be NULL");
  writer->vtable->pending_changed(writer);
}

void yac_pak_writer_component_changed(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->component_changed,
    "vtable or component_changed function must not be NULL");
  writer->vtable->component_changed(writer);
}

void yac_pak_writer_flush(struct yac_pak_writer * writer) {
  YAC_ASSERT(writer, "writer must not be NULL");
  YAC_ASSERT(
    writer->vtable && writer->vtable->flush,
    "vtable or flush function must not be NULL");
  writer->vtable->flush(writer);
}
