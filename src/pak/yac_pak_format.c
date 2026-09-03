// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Single definition of the trace file format: the comment header, the column
 * names, one event row, and trace_metadata.json. Every write mode renders
 * through this file, so that their output cannot drift apart. */

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_config.h"
#include "yac_pak_format.h"
#include "yac_assert.h"
#include "utils_common.h"
#include "io_utils.h"

DEF_NAME_TYPE_PAIRS(
  yac_pak_event_type_pairs,
  DEF_NAME_TYPE_PAIR(INIT,     YAC_PAK_EVENT_TYPE_INIT),
  DEF_NAME_TYPE_PAIR(DEF_COMP, YAC_PAK_EVENT_TYPE_DEF_COMP),
  DEF_NAME_TYPE_PAIR(SYNC_DEF, YAC_PAK_EVENT_TYPE_SYNC_DEF),
  DEF_NAME_TYPE_PAIR(ENDDEF,   YAC_PAK_EVENT_TYPE_ENDDEF),
  DEF_NAME_TYPE_PAIR(FINALIZE, YAC_PAK_EVENT_TYPE_FINALIZE),
  DEF_NAME_TYPE_PAIR(GET,      YAC_PAK_EVENT_TYPE_GET),
  DEF_NAME_TYPE_PAIR(AGET,     YAC_PAK_EVENT_TYPE_AGET),
  DEF_NAME_TYPE_PAIR(PUT,      YAC_PAK_EVENT_TYPE_PUT),
  DEF_NAME_TYPE_PAIR(REGION,   YAC_PAK_EVENT_TYPE_REGION),
  DEF_NAME_TYPE_PAIR(UPDATE,   YAC_PAK_EVENT_TYPE_UPDATE),
  DEF_NAME_TYPE_PAIR(WAIT,     YAC_PAK_EVENT_TYPE_WAIT))

static char const * event_type_to_str(yac_pak_event_type_t type) {
  char const * name =
    yac_name_type_pair_get_name(
      yac_pak_event_type_pairs,
      (size_t)yac_pak_event_type_pairs_size,
      (int)type);
  return name ? name : "UNKNOWN";
}


/**
 * Append the column names of a trace file.
 *
 * \param[in,out] str Growing string
 */
static void append_trace_columns(yac_pak_strbuf_t * str) {

  yac_pak_strbuf_appendf(
    str,
    "rank\tfield\tcomponent\tgrid\ttype"
    "\tput_idx\tdatetime\taction"
    "\ttstart\ttend\tduration\n");
}

/**
 * Append the comment header and the column names of a per-rank trace file.
 *
 * \param[in,out] str       Growing string
 * \param[in]     pak       YAC PAK object
 * \param[in]     flush_dur Flush duration to report, negative to omit it
 */
void yac_pak_format_header(
  yac_pak_strbuf_t * str, struct yac_pak const * pak, double flush_dur) {

  yac_pak_strbuf_appendf(
    str,
    "# yac_pak_version=v" YAC_PAK_VERSION_STRING "\n"
    "# write_mode=%s\n"
    "# wtime_ref=%.9f\n"
    "# epoch_ref=%.9f\n",
    yac_pak_trace_write_mode_name(pak->trace_write_mode),
    pak->trace_init_wtime, pak->trace_init_epoch);
  if (pak->trace_flush_time && (flush_dur >= 0.0))
    yac_pak_strbuf_appendf(str, "# flush_duration_s=%.6f\n", flush_dur);
  yac_pak_strbuf_appendf(str, "# trace_stride=%d\n", pak->trace_stride);
  if (pak->comp_size > 0)
    yac_pak_strbuf_appendf(
      str, "# component_rank=%d\n# component_size=%d\n",
      pak->comp_rank, pak->comp_size);
  append_trace_columns(str);
}

/**
 * Append the comment header and the column names of an io rank trace file.
 *
 * Such a file holds the events of many ranks, so the clock reference of a
 * single rank cannot go into the header. Instead every contributing rank
 * gets a "# rank_meta" line, which is the layout that a merged trace file
 * uses as well.
 *
 * \param[in,out] str        Growing string
 * \param[in]     pak        YAC PAK object
 * \param[in]     flush_dur  Time spent rendering the rows, negative to omit
 * \param[in]     rank_refs  wtime_ref/epoch_ref pair of every rank
 * \param[in]     events     Events of this file, ordered by rank
 * \param[in]     num_events Number of entries in \p events
 */
void yac_pak_format_header_io_rank(
  yac_pak_strbuf_t * str, struct yac_pak const * pak, double flush_dur,
  int io_rank_idx, int num_io_ranks,
  double const * rank_refs, yac_pak_trace_entry_t const * events,
  size_t num_events) {

  yac_pak_strbuf_appendf(
    str,
    "# yac_pak_version=v" YAC_PAK_VERSION_STRING "\n"
    "# write_mode=%s\n"
    "# io_rank_idx=%d\n"
    "# num_io_ranks=%d\n"
    "# trace_stride=%d\n",
    yac_pak_trace_write_mode_name(pak->trace_write_mode),
    io_rank_idx, num_io_ranks, pak->trace_stride);
  if (pak->trace_flush_time && (flush_dur >= 0.0))
    yac_pak_strbuf_appendf(str, "# flush_duration_s=%.6f\n", flush_dur);

  // the events are ordered by rank, so a new rank starts a new block
  for (size_t i = 0; i < num_events; ++i) {
    int const rank = events[i].info.rank;
    if ((i > 0) && (rank == events[i-1].info.rank)) continue;
    yac_pak_strbuf_appendf(
      str, "# rank_meta rank=%d wtime_ref=%.9f epoch_ref=%.9f\n",
      rank, rank_refs[2 * (size_t)rank], rank_refs[2 * (size_t)rank + 1]);
  }

  append_trace_columns(str);
}

/**
 * Append one event row.
 *
 * Single definition of the row format, so that the per-rank, the unbuffered
 * and the per-io-rank write path cannot drift apart. The rank is taken from
 * the event, because an io rank file holds the events of several ranks.
 *
 * \param[in,out] str         Growing string
 * \param[in]     entry       Event to render
 * \param[in]     in_progress Event has started but not ended: the tend and
 *                            duration columns are left empty
 */
void yac_pak_format_row(
  yac_pak_strbuf_t * str, yac_pak_trace_entry_t const * entry,
  int in_progress) {

  char const * t =
    event_type_to_str((yac_pak_event_type_t)entry->info.type);

  yac_pak_strbuf_appendf(
    str,
    in_progress?
      "%d\t%s\t%s\t%s\t%s\t%d\t%s\t%d\t%.9f\t\t\n":
      "%d\t%s\t%s\t%s\t%s\t%d\t%s\t%d\t%.9f\t%.9f\t%.9f\n",
    entry->info.rank, entry->info.field, entry->info.component,
    entry->info.grid, t, entry->info.put_idx, entry->info.datetime,
    entry->info.action, entry->tstart, entry->tend,
    entry->tend - entry->tstart);
}

/**
 * Write one event row to a stream.
 *
 * \param[in] out         Output stream
 * \param[in] entry       Event to write
 * \param[in] in_progress Event has started but not ended
 */
void yac_pak_format_write_row(
  FILE * out, yac_pak_trace_entry_t const * entry, int in_progress) {

  yac_pak_strbuf_t row = {0};
  yac_pak_format_row(&row, entry, in_progress);
  fwrite(row.buf, 1, row.len, out);
  free(row.buf);
}

/**
 * Write trace_metadata.json (rank 0 only).
 *
 * \param[in] pak   YAC PAK object
 * \param[in] stats Timings of the flush, NULL if none were taken
 */
void yac_pak_format_write_metadata(
  struct yac_pak const * pak, yac_pak_flush_stats_t const * stats) {

  char * trace_metadata_path =
    yac_file_path_join(pak->output_dir, "trace_metadata.json", NULL);
  FILE * trace_metadata_file = fopen(trace_metadata_path, "w");
  YAC_ASSERT_F(
    trace_metadata_file, "could not open '%s': %s",
    trace_metadata_path, strerror(errno));

  char const * write_mode =
    yac_pak_trace_write_mode_name(pak->trace_write_mode);

  yac_pak_strbuf_t meta = {0};
  yac_pak_strbuf_appendf(
    &meta,
    "{\n"
    "  \"yac_pak_version\": \"v" YAC_PAK_VERSION_STRING "\",\n"
    "  \"yac_version\": \"v" YAC_VERSION "\",\n"
    "  \"mpi_size\": %d,\n"
    "  \"write_mode\": \"%s\",\n"
    "  \"trace_stride\": %d,\n"
    "  \"init_epoch_sec\": %.9f,\n"
    "  \"wtime_ref_rank0\": %.9f",
    pak->size, write_mode, pak->trace_stride,
    pak->trace_init_epoch, pak->trace_init_wtime);
  if (stats == NULL) {
    // nothing to report
  } else if (
    pak->trace_write_mode != YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK) {
    if (pak->trace_flush_time && (stats->render >= 0.0))
      yac_pak_strbuf_appendf(
        &meta, ",\n  \"flush_duration_s_rank0\": %.6f", stats->render);
    if (pak->trace_flush_time && (stats->write >= 0.0))
      yac_pak_strbuf_appendf(
        &meta, ",\n  \"flush_write_s_rank0\": %.6f", stats->write);
  } else {
    yac_pak_strbuf_appendf(
      &meta,
      ",\n  \"num_io_ranks\": %d,\n"
      "  \"num_events\": %zu,\n"
      "  \"bytes_per_event\": %zu",
      stats->num_io_ranks, stats->num_events, sizeof(yac_pak_trace_entry_t));
    if (pak->trace_flush_time)
      yac_pak_strbuf_appendf(
        &meta,
        ",\n  \"flush\": {\n"
        "    \"sync_max_s\": %.6f,\n"
        "    \"exchange_max_s\": %.6f,\n"
        "    \"render_max_s\": %.6f,\n"
        "    \"write_max_s\": %.6f,\n"
        "    \"max_events_per_io_rank\": %zu\n"
        "  }",
        stats->sync, stats->exchange, stats->render, stats->write,
        stats->max_io_events);
  }
  yac_pak_strbuf_appendf(&meta, "\n}\n");

  fwrite(meta.buf, 1, meta.len, trace_metadata_file);
  fclose(trace_metadata_file);
  free(meta.buf);
  free(trace_metadata_path);
}

