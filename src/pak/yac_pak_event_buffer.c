// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <string.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_event_buffer.h"
#include "yac_pak_config.h"
#include "ensure_array_size.h"
#include "utils_common.h"

void yac_pak_event_buffer_init(
  yac_pak_event_buffer_t * buffer, MPI_Comm comm, int capacity) {

  buffer->count = 0;
  buffer->capacity =
    (capacity > 0)
      ? (size_t)capacity
      : (size_t)yac_getenv_int(
          YAC_PAK_TRACE_CAPACITY_ENV, YAC_PAK_TRACE_CAPACITY_DEFAULT,
          YAC_PAK_TRACE_CAPACITY_MIN, comm);
  buffer->events = xcalloc(buffer->capacity, sizeof(*buffer->events));
}

void yac_pak_event_buffer_free(yac_pak_event_buffer_t * buffer) {
  free(buffer->events);
  buffer->events = NULL;
  buffer->count = 0;
  buffer->capacity = 0;
}

void yac_pak_event_buffer_add(
  yac_pak_event_buffer_t * buffer, yac_pak_trace_entry_t const * entry) {

  if (buffer->count >= buffer->capacity) {
    size_t const old_capacity = buffer->capacity;
    ENSURE_ARRAY_SIZE(buffer->events, buffer->capacity, buffer->count + 1);
    memset(
      buffer->events + old_capacity, 0,
      (buffer->capacity - old_capacity) * sizeof(*buffer->events));
  }
  buffer->events[buffer->count++] = *entry;
}

void yac_pak_event_buffer_clear(yac_pak_event_buffer_t * buffer) {
  /* a released buffer has no events to clear, and memset does not take a
     null pointer even for a length of zero */
  if (buffer->count > 0)
    memset(buffer->events, 0, buffer->count * sizeof(*buffer->events));
  buffer->count = 0;
}
