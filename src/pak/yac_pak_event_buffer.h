// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_EVENT_BUFFER_H
#define YAC_PAK_EVENT_BUFFER_H

#include <mpi.h>
#include <stdlib.h>

#include "yac_pak_internal.h"

/**
 * The finished events a write mode holds until it flushes them.
 *
 * Shared by the two buffered write modes; the unbuffered one has no buffer
 * at all.
 */
typedef struct {
  yac_pak_trace_entry_t * events;
  size_t count;
  size_t capacity;
} yac_pak_event_buffer_t;

/**
 * Set up an event buffer.
 *
 * \param[out] buffer   Buffer to set up
 * \param[in]  comm     Communicator
 * \param[in]  capacity Number of events to make room for; if not positive,
 *                      YAC_PAK_TRACE_CAPACITY decides
 *
 * \remark Reading YAC_PAK_TRACE_CAPACITY is collective on `comm`, so
 *         `capacity` has to be positive on either every rank or none. Every
 *         caller in YAC passes a compile-time constant.
 */
void yac_pak_event_buffer_init(
  yac_pak_event_buffer_t * buffer, MPI_Comm comm, int capacity);

/**
 * Release an event buffer.
 *
 * \param[in,out] buffer Buffer to release
 */
void yac_pak_event_buffer_free(yac_pak_event_buffer_t * buffer);

/**
 * Append one finished event, growing the buffer if it is full.
 *
 * \param[in,out] buffer Buffer to append to
 * \param[in]     entry  Event to append
 */
void yac_pak_event_buffer_add(
  yac_pak_event_buffer_t * buffer, yac_pak_trace_entry_t const * entry);

/**
 * Drop the events, keeping the memory for the next round.
 *
 * \param[in,out] buffer Buffer to empty
 */
void yac_pak_event_buffer_clear(yac_pak_event_buffer_t * buffer);

#endif // YAC_PAK_EVENT_BUFFER_H
