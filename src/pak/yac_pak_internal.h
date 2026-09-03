// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_INTERNAL_H
#define YAC_PAK_INTERNAL_H

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#include "yac_pak.h"

/** Puts the rows of a trace on disk; see yac_pak_writer.h */
struct yac_pak_writer;

/**
 * When the event rows are written, and by which ranks.
 *
 * Both aspects share one variable instead of getting one each, because they
 * are not independent: the fourth combination their names suggest,
 * "unbuffered_per_io_rank", cannot be built. The redistribution onto the io
 * ranks is collective, so doing it per event would hang on exactly the rank
 * that the unbuffered mode exists to find. That leaves the three below.
 */
typedef enum {
  //! buffered until finalisation, one file per rank
  YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK,
  //! as the events end, one file per rank
  YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK,
  //! buffered until finalisation, one file per io rank
  YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK,
} yac_pak_trace_write_mode_t;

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
  int action;
} yac_pak_event_info_t;

/* Slot of an event that has started but not yet ended */
typedef struct {
  yac_pak_event_info_t info;
  yac_pak_trace_level_t level;
  double tstart;
  int in_use;
} yac_pak_pending_event_t;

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
  char * output_dir;
  char * config_output_path;
  int trace_stride;
  int trace_flush_time;
  int trace_rank_sampled;
  /** Print progress messages to stderr (YAC_PAK_TRACE_VERBOSE) */
  int trace_verbose;

  yac_pak_trace_write_mode_t trace_write_mode;

  /* Only used by write mode "buffered_per_io_rank": the ranks that write,
   * determined once at construction (see yac_get_io_ranks), the position of
   * the local rank in that list (-1 if it does not write) and the MPI
   * datatype the events are redistributed with. */
  int * io_ranks;
  int num_io_ranks;
  int io_rank_idx;
  MPI_Datatype trace_entry_dt;

  /* Only used by write mode "unbuffered_per_rank": the trace file, kept open
   * for the whole run, and a companion file holding the events currently in
   * progress. Both are NULL in the two buffered modes. */
  FILE * trace_file;
  FILE * open_file;
  char * trace_file_path;
  char * open_file_path;
  /** so that rewrite_unbuffered_header can find the rows behind it */
  size_t trace_file_header_len;

  yac_pak_pending_event_t * pending_events;
  size_t pending_capacity;

  yac_pak_trace_entry_t * finished_events;
  size_t finished_count;
  size_t finished_capacity;

  int trace_enabled;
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

#endif // YAC_PAK_INTERNAL_H
