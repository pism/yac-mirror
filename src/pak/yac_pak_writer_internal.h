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

  //! the mode this writer implements
  yac_pak_trace_write_mode_t (*mode)(struct yac_pak_writer * writer);

  //! whether events recorded on this rank reach a file at all
  int  (*is_recording)     (struct yac_pak_writer * writer);

  //! take the file resources; the trace directory now exists
  void (*open)             (struct yac_pak_writer * writer);

  //! take one finished event
  void (*record)           (struct yac_pak_writer * writer,
                            yac_pak_trace_entry_t const * entry);

  //! the set of events in progress changed
  void (*pending_changed)  (struct yac_pak_writer * writer);

  //! the component name, and with it the stride basis, became known
  void (*component_changed)(struct yac_pak_writer * writer);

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
 * \remark Collective on the communicator of \p pak.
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
