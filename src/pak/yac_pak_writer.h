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
 * A writer is built in one step: yac_pak_writer_new runs once the trace
 * directory exists and the stride, the sampling flag and the clock
 * references are final, so a writer takes its file resources right in its
 * constructor.
 *
 * The write mode is uniform across the communicator (it is read collectively;
 * see yac_pak_trace_write_mode_from_env), which is what licenses a
 * constructor to do collectives at all.
 */
struct yac_pak_writer;

/**
 * Build the writer that YAC_PAK_TRACE_WRITE_MODE asks for.
 *
 * \param[in] pak      YAC PAK object the writer reads its configuration from
 * \param[in] capacity Events to make room for, if the mode buffers any;
 *                     not positive lets YAC_PAK_TRACE_CAPACITY decide
 * \return The writer; the caller has to delete it
 *
 * \remark Collective on the communicator of \p pak, and aborts if
 *         YAC_PAK_TRACE_WRITE_MODE names no mode. Call it only once the
 *         trace directory exists and the stride, the sampling flag and the
 *         clock references are final: a writer may open files here.
 */
struct yac_pak_writer * yac_pak_writer_new(
  struct yac_pak const * pak, int capacity);

/**
 * Release everything the writer owns.
 *
 * \param[in,out] writer Writer to delete
 */
void yac_pak_writer_delete(struct yac_pak_writer * writer);

/**
 * Whether events recorded on this rank may still reach a file.
 *
 * "May still", because a write mode that buffers cannot answer before
 * yac_pak_set_component: the stride counts within the component, so a rank
 * the communicator stride drops can turn out to be one the component stride
 * selects. Such a writer therefore records until the basis is settled and
 * only then reports what the stride decided.
 *
 * \param[in] writer This writer
 * \return Non-zero if recording an event is worth the effort
 */
int yac_pak_writer_is_recording(struct yac_pak_writer * writer);

/**
 * Tell the writer that an event has started and is now in progress.
 *
 * Only a writer that shows the events in progress has anything to do here;
 * the ones that write finished rows alone leave it empty.
 *
 * \param[in,out] writer This writer
 * \param[in]     event  Event that just started
 */
void yac_pak_writer_event_started(
  struct yac_pak_writer * writer, yac_pak_pending_event_t const * event);

/**
 * Hand one finished event to the writer.
 *
 * The event has left the set of events in progress by the time this is
 * called, so a writer that shows that set can bring it up to date here.
 * The one event that never entered the set is the one yac_pak_trace_record
 * hands over complete; the set is then unchanged rather than shortened.
 *
 * \param[in,out] writer This writer
 * \param[in]     entry  Event to record
 */
void yac_pak_writer_record(
  struct yac_pak_writer * writer, yac_pak_trace_entry_t const * entry);

/**
 * Give the writer the component, and with it the final stride basis.
 *
 * Called once, from yac_pak_set_component, which itself may be called only
 * once: a writer takes the component it names for the rest of the run.
 *
 * \param[in,out] writer This writer
 */
void yac_pak_writer_set_component(struct yac_pak_writer * writer);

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
