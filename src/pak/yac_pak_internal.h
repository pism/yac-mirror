// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_INTERNAL_H
#define YAC_PAK_INTERNAL_H

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <float.h>

#include "yac_pak.h"
#include "yac_pak_config.h"

/** Puts the rows of a trace on disk; see yac_pak_writer.h */
struct yac_pak_writer;

typedef struct {
  char * name;
  double total;
  int count;
  double start;
  int running;
} yac_pak_timer_t;

/* The strings are stored inline rather than as pointers, so that an event is
 * a self-contained value: the event buffer needs no per-event allocation and
 * can be passed to MPI as it is.
 * TODO: the name fields take up 399 of the 464 bytes of an event, because
 * they are sized for the longest name YAC accepts while real names are much
 * shorter. Interning them in a per-rank table and storing an index instead
 * would shrink an event to about 40 bytes, should the volume of a trace ever
 * require it. */
typedef struct {
  char field[YAC_PAK_MAX_NAME_LEN + 1];
  char component[YAC_PAK_MAX_NAME_LEN + 1];
  char grid[YAC_PAK_MAX_NAME_LEN + 1];
  char datetime[YAC_PAK_MAX_DATETIME_LEN + 1];
  /** rank that recorded the event; a trace file may hold several */
  int rank;
  /** yac_pak_event_type_t, as int for a stable MPI datatype */
  int type;
  int put_idx;
  int action; //!< yac_pak_action_t, as int for a stable MPI datatype
} yac_pak_event_info_t;

/* Slot of an event that has started but not yet ended */
typedef struct {
  yac_pak_event_info_t info;
  yac_pak_trace_level_t level;
  double tstart;
  int in_use;
} yac_pak_pending_event_t;

/* Initial (unused) state of a pending-event slot; unspecified fields are
 * zero-filled. */
#define YAC_PAK_PENDING_EVENT_INIT \
  ((yac_pak_pending_event_t) \
    { .info  = { .type    = (int)YAC_PAK_EVENT_TYPE_INIT, \
                .put_idx = -1, \
                .action  = (int)YAC_PAK_ACTION_UNKNOWN }, \
      .level = YAC_PAK_TRACE_LEVEL_OFF, \
      .tstart = DBL_MAX, \
      .in_use = 0 })

/* Completed (finished) event record.
 * The timestamps come first so that the struct has no interior padding. */
typedef struct {
  double tstart;
  double tend;
  yac_pak_event_info_t info;
} yac_pak_trace_entry_t;

/** Internal state: allocated by yac_pak_new, freed by yac_pak_delete. */
struct yac_pak {

  /* --- general --- */
  MPI_Comm comm;
  int rank;
  int size;

  /* --- timers --- */
  yac_pak_timer_t * timers;
  size_t num_timers;
  size_t cap_timers;

  /* --- tracing --- */
  /** trace directory; set in yac_pak_new and never NULL afterwards */
  char * output_dir;
  char * config_output_path;
  int trace_stride;
  int trace_flush_time;
  int trace_rank_sampled;
  /** Print progress messages to stderr (YAC_PAK_TRACE_VERBOSE) */
  int trace_verbose;
  /** Flush remaining events in the destructor (YAC_PAK_TRACE_AUTOFLUSH) */
  int trace_autoflush;

  /** what puts the rows on disk; one implementation per write mode, and
      the only thing that knows which mode is in force */
  struct yac_pak_writer * writer;

  yac_pak_pending_event_t * pending_events;
  size_t pending_capacity;

  int trace_level;
  int setup_trace_enabled;

  char * component_name;
  /* -1 until yac_pak_set_component */
  int comp_rank;
  int comp_size;

  double trace_init_wtime;
  double trace_init_epoch;
};

/**
 * Release the timers of \p pak (see yac_pak_timer.c).
 *
 * \param[in,out] pak YAC PAK object
 */
void yac_pak_timers_free(struct yac_pak * pak);

/**
 * Component the trace files of this rank are named after.
 *
 * \param[in] pak YAC PAK object
 * \return The component name, or a placeholder until one is known
 */
char const * yac_pak_get_component_name(struct yac_pak const * pak);

#endif // YAC_PAK_INTERNAL_H
