// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_WRITER_H
#define YAC_PAK_WRITER_H

#include "yac_pak_internal.h"

/**
 * @brief What puts the rows of a trace on disk.
 *
 * One implementation per YAC_PAK_TRACE_WRITE_MODE value, in the file that
 * carries the mode's name. Everything that differs between the modes lives
 * behind this table, so that yac_pak.c records events without knowing which
 * mode is in force.
 *
 * Construction has two phases, because the modes need to act on either side
 * of the trace directory:
 *
 *  - The constructor may do collectives and may abort, but must not touch
 *    the filesystem. It runs before the trace directory is created, so that
 *    a configuration error cannot leave a stray directory behind.
 *  - `open` runs once the directory exists and the stride, the sampling flag
 *    and the clock references are final. A writer takes its file resources
 *    here, never in its constructor.
 *
 * The write mode is uniform across the communicator (it is read collectively;
 * see yac_pak_trace_write_mode_from_env), which is what licenses a
 * constructor to do collectives at all.
 *
 * `flush` is collective in write mode "buffered_per_io_rank". The caller must
 * therefore never gate the call on local state: each implementation decides
 * for itself whether it has anything to do. Gating it on, say, a local event
 * count hangs exactly the ranks that recorded nothing.
 *
 * The `pak` back-pointer is a read channel, not a namespace: a writer reads
 * the values it needs and owns everything it writes.
 */
struct yac_pak_writer_vtable {

  //! the mode this writer implements, as YAC_PAK_TRACE_WRITE_MODE spells it
  yac_pak_trace_write_mode_t mode;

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
 */
struct yac_pak_writer {
  struct yac_pak_writer_vtable const * vtable;
  /** the object the writer reads its configuration and clocks from */
  struct yac_pak const * pak;
};

/**
 * Build the writer of the write mode of \p pak.
 *
 * \param[in] pak      YAC PAK object, with its write mode already read
 * \param[in] capacity  Events to make room for, if the mode buffers any;
 *                      not positive lets YAC_PAK_TRACE_CAPACITY decide
 * \return The writer; the caller has to destroy it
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

#endif // YAC_PAK_WRITER_H
