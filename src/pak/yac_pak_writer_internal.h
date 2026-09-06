// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_WRITER_INTERNAL_H
#define YAC_PAK_WRITER_INTERNAL_H

#include "yac_pak_writer.h"

/**
 * @brief Virtual function table of a writer.
 *
 * One entry per routine of yac_pak_writer.h, which is where the contract of
 * each is documented. Included only by yac_pak_writer.c, which dispatches
 * through it, and by the concrete writers, which fill it in; to everyone
 * else a writer is opaque.
 */
struct yac_pak_writer_vtable {

  //! whether events recorded on this rank reach a file at all
  int  (*is_recording)     (struct yac_pak_writer * writer);

  //! an event started and is now in progress
  void (*event_started)    (struct yac_pak_writer * writer,
                            yac_pak_pending_event_t const * event);

  //! take one finished event; it has already left the events in progress
  void (*record)           (struct yac_pak_writer * writer,
                            yac_pak_trace_entry_t const * entry);

  //! take the component, and with it the final stride basis; called once
  void (*set_component)(struct yac_pak_writer * writer);

  //! write out what was recorded; never gate this call on local state
  void (*flush)            (struct yac_pak_writer * writer);

  //! release everything the writer owns
  void (*destroy)          (struct yac_pak_writer * writer);
};

/**
 * Base of every writer; the concrete writers embed it as their first member.
 *
 * The `pak` back-pointer is a read channel, not a namespace: a writer reads
 * the values it needs and owns everything it writes.
 */
struct yac_pak_writer {
  struct yac_pak_writer_vtable const * vtable;
  /** the object the writer reads its configuration and clocks from */
  struct yac_pak const * pak;
};

/**
 * Build the writer of one write mode.
 *
 * Called by yac_pak_writer_new alone, which is what picks between them.
 *
 * \param[in] pak      YAC PAK object the writer reads its configuration from
 * \param[in] capacity Events to make room for, if the mode buffers any;
 *                     not positive lets YAC_PAK_TRACE_CAPACITY decide
 * \return The writer; the caller has to delete it
 *
 * \remark Collective on the communicator of \p pak. The trace directory
 *         exists and the stride, the sampling flag and the clock references
 *         are final by the time this is called, so a writer takes its file
 *         resources here.
 */
struct yac_pak_writer * yac_pak_writer_buffered_per_rank_new(
  struct yac_pak const * pak, int capacity);

/** \copydoc yac_pak_writer_buffered_per_rank_new */
struct yac_pak_writer * yac_pak_writer_unbuffered_per_rank_new(
  struct yac_pak const * pak, int capacity);

/** \copydoc yac_pak_writer_buffered_per_rank_new */
struct yac_pak_writer * yac_pak_writer_buffered_per_io_rank_new(
  struct yac_pak const * pak, int capacity);

#endif // YAC_PAK_WRITER_INTERNAL_H
