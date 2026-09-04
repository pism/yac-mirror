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
 * behind the routines below, so that yac_pak.c records events without
 * knowing which mode is in force.
 *
 * The type is opaque here: how a writer is built is visible only to
 * yac_pak_writer.c and to the implementations themselves, through
 * yac_pak_writer_internal.h.
 *
 * Construction has two phases, because the modes need to act on either side
 * of the trace directory:
 *
 *  - yac_pak_writer_new may do collectives and may abort, but does not touch
 *    the filesystem. It runs before the trace directory is created, so that
 *    a configuration error cannot leave a stray directory behind.
 *  - yac_pak_writer_open runs once the directory exists and the stride, the
 *    sampling flag and the clock references are final. A writer takes its
 *    file resources there, never in its constructor.
 *
 * The write mode is uniform across the communicator (it is read collectively;
 * see yac_pak_trace_write_mode_from_env), which is what licenses a
 * constructor to do collectives at all.
 */
struct yac_pak_writer;

/**
 * Build the writer of a write mode.
 *
 * \param[in] pak      YAC PAK object the writer reads its configuration from
 * \param[in] mode     Write mode to build the writer of
 * \param[in] capacity Events to make room for, if the mode buffers any;
 *                     not positive lets YAC_PAK_TRACE_CAPACITY decide
 * \return The writer; the caller has to delete it
 *
 * \remark Collective on the communicator of \p pak.
 */
struct yac_pak_writer * yac_pak_writer_new(
  struct yac_pak const * pak, yac_pak_trace_write_mode_t mode, int capacity);

/**
 * Release everything the writer owns.
 *
 * \param[in,out] writer Writer to delete
 */
void yac_pak_writer_delete(struct yac_pak_writer * writer);

/**
 * Mode \p writer implements, for the name a trace is labelled with.
 *
 * \param[in] writer This writer
 * \return The write mode
 */
yac_pak_trace_write_mode_t yac_pak_writer_mode(
  struct yac_pak_writer * writer);

/**
 * Whether events recorded on this rank reach a file at all.
 *
 * \param[in] writer This writer
 * \return Non-zero if recording an event is worth the effort
 */
int yac_pak_writer_is_recording(struct yac_pak_writer * writer);

/**
 * Let the writer take its file resources.
 *
 * \param[in,out] writer This writer
 *
 * \remark The trace directory exists and the stride, the sampling flag and
 *         the clock references are final by the time this is called.
 */
void yac_pak_writer_open(struct yac_pak_writer * writer);

/**
 * Hand one finished event to the writer.
 *
 * \param[in,out] writer This writer
 * \param[in]     entry  Event to record
 */
void yac_pak_writer_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry);

/**
 * Tell the writer that the set of events in progress changed.
 *
 * \param[in,out] writer This writer
 */
void yac_pak_writer_pending_changed(struct yac_pak_writer * writer);

/**
 * Tell the writer that the component name, and with it the stride basis,
 * became known.
 *
 * \param[in,out] writer This writer
 */
void yac_pak_writer_component_changed(struct yac_pak_writer * writer);

/**
 * Write out what was recorded so far.
 *
 * \param[in,out] writer This writer
 *
 * \remark Collective in write mode "buffered_per_io_rank". Never gate this
 *         call on local state: each implementation decides for itself
 *         whether it has anything to do, and gating it on, say, a local
 *         event count hangs exactly the ranks that recorded nothing.
 */
void yac_pak_writer_flush(struct yac_pak_writer * writer);

#endif // YAC_PAK_WRITER_H
