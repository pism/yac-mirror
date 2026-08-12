// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* Single definition of the trace file format: the comment header, the column
 * names, one event row, and trace_metadata.json. Every write mode renders
 * through this file, so that their output cannot drift apart. */

#include <stdio.h>
#include <stdlib.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_config.h"
#include "yac_pak_format.h"
#include "yac_pak_file.h"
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

DEF_NAME_TYPE_PAIRS(
  yac_pak_action_pairs,
  DEF_NAME_TYPE_PAIR(NONE,         YAC_PAK_ACTION_NONE),
  DEF_NAME_TYPE_PAIR(REDUCTION,    YAC_PAK_ACTION_REDUCTION),
  DEF_NAME_TYPE_PAIR(COUPLING,     YAC_PAK_ACTION_COUPLING),
  DEF_NAME_TYPE_PAIR(OUT_OF_BOUND, YAC_PAK_ACTION_OUT_OF_BOUND))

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

yac_pak_rank_ref_t yac_pak_rank_ref_local(struct yac_pak const * pak) {

  return
    (yac_pak_rank_ref_t)
      {.rank      = pak->rank,
       .wtime_ref = pak->trace_init_wtime,
       .epoch_ref = pak->trace_init_epoch,
       .comp_rank = pak->comp_rank,
       .comp_size = pak->comp_size};
}

void yac_pak_format_header(
  yac_pak_strbuf_t * str, struct yac_pak const * pak,
  yac_pak_trace_write_mode_t mode, double flush_dur,
  yac_pak_rank_ref_t const * rank_refs, size_t num_rank_refs) {

  yac_pak_strbuf_appendf(
    str,
    "# yac_pak_version=v" YAC_PAK_VERSION_STRING "\n"
    "# write_mode=%s\n"
    "# trace_stride=%d\n",
    yac_pak_trace_write_mode_name(mode),
    pak->trace_stride);
  if (pak->trace_flush_time && (flush_dur >= 0.0))
    yac_pak_strbuf_appendf(str, "# flush_duration_s=%.6f\n", flush_dur);

  for (size_t i = 0; i < num_rank_refs; ++i) {
    yac_pak_strbuf_appendf(
      str, "# rank_meta rank=%d wtime_ref=%.9f epoch_ref=%.9f",
      rank_refs[i].rank, rank_refs[i].wtime_ref, rank_refs[i].epoch_ref);
    // the component is unknown until yac_pak_set_component
    if (rank_refs[i].comp_size > 0)
      yac_pak_strbuf_appendf(
        str, " component_rank=%d component_size=%d",
        rank_refs[i].comp_rank, rank_refs[i].comp_size);
    yac_pak_strbuf_appendf(str, "\n");
  }

  append_trace_columns(str);
}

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

void yac_pak_format_metadata_write(
  struct yac_pak const * pak, yac_pak_trace_write_mode_t mode,
  yac_pak_strbuf_t const * extra) {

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
    pak->size, yac_pak_trace_write_mode_name(mode),
    pak->trace_stride, pak->trace_init_epoch, pak->trace_init_wtime);

  yac_pak_strbuf_appendf(&meta, ",\n  \"event_types\": {");
  for (int i = 0; i < yac_pak_event_type_pairs_size; ++i)
    yac_pak_strbuf_appendf(
      &meta, "%s\n    \"%d\": \"%s\"",
      i ? "," : "",
      yac_pak_event_type_pairs[i].type,
      yac_pak_event_type_pairs[i].name);
  yac_pak_strbuf_appendf(&meta, "\n  }");

  yac_pak_strbuf_appendf(&meta, ",\n  \"action_types\": {");
  for (int i = 0; i < yac_pak_action_pairs_size; ++i)
    yac_pak_strbuf_appendf(
      &meta, "%s\n    \"%d\": \"%s\"",
      i ? "," : "",
      yac_pak_action_pairs[i].type,
      yac_pak_action_pairs[i].name);
  yac_pak_strbuf_appendf(&meta, "\n  }");

  /* a strbuf is null-terminated at its length, so "%s" takes the members
     as they are; passing them as the format would read a value as one */
  if (extra && (extra->len > 0))
    yac_pak_strbuf_appendf(&meta, "%s", extra->buf);
  yac_pak_strbuf_appendf(&meta, "\n}\n");

  char * trace_metadata_path =
    yac_file_path_join(pak->output_dir, "trace_metadata.json", NULL);
  FILE * trace_metadata_file = yac_pak_file_open(trace_metadata_path, "w");

  yac_pak_file_write(
    trace_metadata_file, trace_metadata_path, meta.buf, meta.len);
  yac_pak_file_close(trace_metadata_file, trace_metadata_path);
  free(meta.buf);
  free(trace_metadata_path);
}

