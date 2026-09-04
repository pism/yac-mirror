// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_FORMAT_H
#define YAC_PAK_FORMAT_H

#include <stdio.h>

#include "yac_pak_internal.h"
#include "yac_pak_strbuf.h"

/* The single definition of the trace file format: the comment header, one
 * event row and trace_metadata.json. Every write mode renders through this
 * file, so that their output cannot drift apart. What the layout looks like
 * is documented for users in doc/src/tracing.dox ("YAC PAK Tracing Guide").
 *
 * Included only by the writers, which are the only callers of everything
 * below. It stays a module of its own rather than moving into them, because
 * the format is what a tool reading a trace has to agree with, not an
 * implementation detail of any one write mode. */

/**
 * Clock reference and component identity of one rank of a trace file.
 *
 * A trace file carries one of these per rank whose events it holds, so that
 * the timestamps of its rows can be placed on a common clock.
 */
typedef struct {
  //! rank the entry describes
  int rank;
  //! `MPI_Wtime()` on that rank when its tracing started
  double wtime_ref;
  //! Unix epoch time in seconds on that rank at the same instant
  double epoch_ref;
  //! rank within its component, -1 before the component is known
  int comp_rank;
  //! size of that component, -1 before the component is known
  int comp_size;
} yac_pak_rank_ref_t;

/**
 * Clock reference and component identity of the local rank.
 *
 * \param[in] pak YAC PAK object
 * \return What the local rank contributes to the header of a trace file
 */
yac_pak_rank_ref_t yac_pak_rank_ref_local(struct yac_pak const * pak);

/**
 * Append the comment header and the column names of a trace file.
 *
 * A file gets one `# rank_meta` line per rank whose events it holds, so that
 * a per-rank file and the `trace_io<i>.csv` of `buffered_per_io_rank` share
 * one layout: the per-rank write modes simply pass a single rank. Reading a
 * trace therefore takes no knowledge of the write mode, and no header line
 * identifies a file among its siblings.
 *
 * \param[in,out] str           Growing string
 * \param[in]     pak           YAC PAK object
 * \param[in]     mode          Write mode the calling writer implements,
 *                               for the `write_mode` line
 * \param[in]     flush_dur     Flush duration to report, negative to omit it
 * \param[in]     rank_refs     Ranks whose events the file holds
 * \param[in]     num_rank_refs Number of entries in `rank_refs`
 */
void yac_pak_format_header(
  yac_pak_strbuf_t * str, struct yac_pak const * pak,
  yac_pak_trace_write_mode_t mode, double flush_dur,
  yac_pak_rank_ref_t const * rank_refs, size_t num_rank_refs);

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
 * Write trace_metadata.json (rank 0 only).
 *
 * The members every write mode reports are built here; a writer that has
 * more to say passes them in `extra`.
 *
 * \param[in] pak   YAC PAK object
 * \param[in] mode  Write mode the calling writer implements, for the
 *                  `write_mode` member
 * \param[in] extra Members the calling writer reports on top of those,
 *                  each starting with ",\n  " because they follow one;
 *                  NULL or empty for none. Not released here.
 */
void yac_pak_format_metadata_write(
  struct yac_pak const * pak, yac_pak_trace_write_mode_t mode,
  yac_pak_strbuf_t const * extra);

#endif // YAC_PAK_FORMAT_H
