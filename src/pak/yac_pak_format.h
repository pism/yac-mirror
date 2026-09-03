// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_FORMAT_H
#define YAC_PAK_FORMAT_H

#include <stdio.h>

#include "yac_pak_internal.h"
#include "yac_pak_strbuf.h"

/**
 * Timings and sizes of a flush, reported in trace_metadata.json.
 *
 * In write mode "buffered_per_io_rank" all values are the maximum over the
 * ranks, and \c sync is measured separately from \c exchange, because at
 * finalisation the ranks reach the flush at very different times and that
 * wait would
 * otherwise be counted as communication. In the other write modes only
 * \c render and \c write are set and they are the values of rank 0; a
 * negative value is omitted from the file.
 */
typedef struct {
  double sync;     //!< waiting for all ranks to reach the flush
  double exchange; //!< redistributing the events onto the io ranks
  double render;   //!< building the rows on an io rank
  double write;    //!< writing them to disk on an io rank
  //! events received by the io rank that received the most
  size_t max_io_events;
  //! events of all ranks
  size_t num_events;
  //! how many ranks wrote them
  int num_io_ranks;
} yac_pak_flush_stats_t;

/**
 * Append the comment header and the column names of a per-rank trace file.
 *
 * \param[in,out] str       Growing string
 * \param[in]     pak       YAC PAK object
 * \param[in]     flush_dur Flush duration to report, negative to omit it
 */
void yac_pak_format_header(
  yac_pak_strbuf_t * str, struct yac_pak const * pak, double flush_dur);

/**
 * Append the comment header and the column names of an io rank trace file.
 *
 * \param[in,out] str        Growing string
 * \param[in]     pak        YAC PAK object
 * \param[in]     flush_dur    Time spent rendering the rows, negative to
 *                             omit it
 * \param[in]     io_rank_idx  Position of this io rank in the list of them
 * \param[in]     num_io_ranks Number of io ranks
 * \param[in]     rank_refs    wtime_ref/epoch_ref pair of every rank
 * \param[in]     events       Events of this file, ordered by rank
 * \param[in]     num_events   Number of entries in \p events
 */
void yac_pak_format_header_io_rank(
  yac_pak_strbuf_t * str, struct yac_pak const * pak, double flush_dur,
  int io_rank_idx, int num_io_ranks,
  double const * rank_refs, yac_pak_trace_entry_t const * events,
  size_t num_events);

/**
 * Append one event row.
 *
 * \param[in,out] str         Growing string
 * \param[in]     entry       Event to render
 * \param[in]     in_progress Event has started but not ended: the tend and
 *                            duration columns are left empty
 */
void yac_pak_format_row(
  yac_pak_strbuf_t * str, yac_pak_trace_entry_t const * entry,
  int in_progress);

/**
 * Write one event row to a stream.
 *
 * \param[in] out         Output stream
 * \param[in] entry       Event to write
 * \param[in] in_progress Event has started but not ended
 */
void yac_pak_format_write_row(
  FILE * out, yac_pak_trace_entry_t const * entry, int in_progress);

/**
 * Write trace_metadata.json (rank 0 only).
 *
 * \param[in] pak   YAC PAK object
 * \param[in] stats Timings of the flush, NULL if none were taken
 */
void yac_pak_format_write_metadata(
  struct yac_pak const * pak, yac_pak_flush_stats_t const * stats);

#endif // YAC_PAK_FORMAT_H
