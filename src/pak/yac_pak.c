// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/*
 * YAC PAK - YAC Performance Analysis Kit
 * Lightweight per-rank event tracing tool
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <time.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_config.h"
#include "yac_pak.h"
#include "yac_assert.h"
#include "yac_mpi_common.h"
#include "yac_mpi_internal.h"
#include "ensure_array_size.h"
#include "utils_core.h"
#include "utils_common.h"
#include "io_utils.h"

/* Environment variables:
 *   YAC_PAK_TRACE=0|1            enable tracing (default: 0)
 *   YAC_PAK_TRACE_LEVEL=0|1|2    coupling trace level (default: 1);
 *                                 level 0: no coupling events (setup events
 *                                          still recorded if TRACE_SETUP=1)
 *                                 level 1: PUT/GET/AGET exchange events
 *                                 level 2: additionally the nested
 *                                          interpolation/compute regions
 *   YAC_PAK_TRACE_SETUP=0|1      also record setup-phase events (default: 0)
 *   YAC_PAK_TRACE_CAPACITY=<n>   event buffer size per rank (default: 4096)
 *                                 buffer grows automatically; aborts on OOM
 *   YAC_PAK_TRACE_DIR=<path>     output directory (default: auto-generated)
 *   YAC_PAK_TRACE_STRIDE=<n>     write only every n-th rank of each component
 *                                 (default: 1) the first rank of a component
 *                                 always writes
 *   YAC_PAK_TRACE_FLUSH_TIME=0|1 include flush_duration_s in header
 *                                 (default: 1)
 *   YAC_PAK_TRACE_CONFIG=0|1     store coupling configuration in trace
 *                                 directory at enddef (default: 0)
 *                                 (only for YAC_PAK_TRACE=1)
 *   YAC_PAK_TRACE_WRITE_MODE=buffered_per_rank|unbuffered_per_rank|
 *                            buffered_per_io_rank
 *                                when and by whom event rows are written
 *                                 (default: buffered_per_rank).
 *                                 "unbuffered_per_rank" writes each row as it
 *                                 occurs and keeps a {..}.open file with the
 *                                 events currently in progress.
 *                                 "buffered_per_io_rank" buffers like
 *                                 buffered_per_rank, but redistributes the
 *                                 events onto the io ranks at the end, so
 *                                 that only those write.
 *                                 The names "at_finalize", "instant" and
 *                                 "collective" of YAC PAK 0.2.0 remain valid
 *                                 aliases of the three modes.
 *
 * Output: each rank writes {dir}/{component}_r{rank}.csv, in write mode
 *         "buffered_per_io_rank" each io rank writes {dir}/trace_io{i}.csv
 */

#define YAC_PAK_TRACE_ENV            "YAC_PAK_TRACE"
#define YAC_PAK_TRACE_LEVEL_ENV      "YAC_PAK_TRACE_LEVEL"
#define YAC_PAK_TRACE_SETUP_ENV      "YAC_PAK_TRACE_SETUP"
#define YAC_PAK_TRACE_CAPACITY_ENV   "YAC_PAK_TRACE_CAPACITY"
#define YAC_PAK_TRACE_DIR_ENV        "YAC_PAK_TRACE_DIR"
#define YAC_PAK_TRACE_STRIDE_ENV     "YAC_PAK_TRACE_STRIDE"
#define YAC_PAK_TRACE_FLUSH_TIME_ENV "YAC_PAK_TRACE_FLUSH_TIME"
#define YAC_PAK_TRACE_CONFIG_ENV     "YAC_PAK_TRACE_CONFIG"
#define YAC_PAK_TRACE_WRITE_MODE_ENV "YAC_PAK_TRACE_WRITE_MODE"
#define YAC_PAK_TRACE_VERBOSE_ENV    "YAC_PAK_TRACE_VERBOSE"

enum {
  YAC_PAK_TRACE_CAPACITY_DEFAULT = 4096,
  YAC_PAK_TRACE_CAPACITY_MIN     = 1,
};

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

/* In-progress (pending) event slot */
typedef struct {
  yac_pak_event_info_t info;
  yac_pak_trace_level_t level;
  double tstart;
  int in_use;
} yac_pak_open_event_t;

/**
 * Growing heap string, so that no caller has to create a buffer up front.
 * Zero-initialise it, release it with free(buf).
 */
typedef struct {
  char * buf;      //!< NULL until the first append
  size_t len;      //!< length excluding the terminating null byte
  size_t capacity;
} yac_pak_str_t;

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

  yac_pak_open_event_t * pending_events;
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

/* ------------------------------------------------------------------ */
/* Static helpers                                                     */
/* ------------------------------------------------------------------ */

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

static char const * yac_pak_event_type_to_str(yac_pak_event_type_t type) {
  char const * name =
    yac_name_type_pair_get_name(
      yac_pak_event_type_pairs,
      (size_t)yac_pak_event_type_pairs_size,
      (int)type);
  return name ? name : "UNKNOWN";
}

/* Setup-phase lifecycle events (gated by YAC_PAK_TRACE_SETUP, independently
 * of the coupling trace level). */
static int yac_pak_event_type_is_setup(yac_pak_event_type_t type) {
  return (type == YAC_PAK_EVENT_TYPE_INIT) ||
         (type == YAC_PAK_EVENT_TYPE_DEF_COMP) ||
         (type == YAC_PAK_EVENT_TYPE_SYNC_DEF) ||
         (type == YAC_PAK_EVENT_TYPE_ENDDEF) ||
         (type == YAC_PAK_EVENT_TYPE_FINALIZE);
}

/* The names "at_finalize", "instant" and "collective" of the modes are the
 * ones YAC PAK 0.2.0 introduced them under; they stay valid. They sit behind
 * the current names, because get_trace_write_mode_name returns the first name
 * of a mode and every trace is to be labelled with the current one. */
DEF_NAME_TYPE_PAIRS(
  yac_pak_trace_write_mode_pairs,
  DEF_NAME_TYPE_PAIR(
    buffered_per_rank,    YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK),
  DEF_NAME_TYPE_PAIR(
    unbuffered_per_rank,  YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK),
  DEF_NAME_TYPE_PAIR(
    buffered_per_io_rank, YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK),
  DEF_NAME_TYPE_PAIR(
    at_finalize,          YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK),
  DEF_NAME_TYPE_PAIR(
    instant,              YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK),
  DEF_NAME_TYPE_PAIR(
    collective,           YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK))

/**
 * Name of a write mode, as YAC_PAK_TRACE_WRITE_MODE spells it.
 *
 * \param[in] mode Write mode
 * \return Current name of `mode`, never one of its deprecated aliases;
 *         "unknown" if `mode` has no name at all
 */
static char const * get_trace_write_mode_name(
  yac_pak_trace_write_mode_t mode) {

  char const * name =
    yac_name_type_pair_get_name(
      yac_pak_trace_write_mode_pairs,
      (size_t)yac_pak_trace_write_mode_pairs_size, (int)mode);
  return name ? name : "unknown";
}

static yac_pak_trace_write_mode_t get_trace_write_mode(MPI_Comm comm) {

  char * str_value =
    yac_getenv_str(YAC_PAK_TRACE_WRITE_MODE_ENV, "buffered_per_rank", comm);

  int const mode =
    yac_name_type_pair_get_type(
      yac_pak_trace_write_mode_pairs,
      (size_t)yac_pak_trace_write_mode_pairs_size, str_value);

  YAC_ASSERT_F(
    mode != INT_MAX,
    "\"%s\" is not a valid value for environment variable %s "
    "(expected \"buffered_per_rank\", \"unbuffered_per_rank\" or "
    "\"buffered_per_io_rank\")",
    str_value, YAC_PAK_TRACE_WRITE_MODE_ENV);

  free(str_value);

  return (yac_pak_trace_write_mode_t)mode;
}

/**
 * Build the MPI datatype of a completed event.
 *
 * \param[in] comm Communicator
 * \return Committed datatype; the caller has to free it
 */
static MPI_Datatype get_trace_entry_mpi_datatype(MPI_Comm comm) {

  yac_pak_trace_entry_t dummy = {0};
  MPI_Datatype entry_dt;
  enum {NUM_MEMBERS = 6};
  int const array_of_blocklengths[NUM_MEMBERS] =
    {2, (int)sizeof(dummy.info.field), (int)sizeof(dummy.info.component),
     (int)sizeof(dummy.info.grid), (int)sizeof(dummy.info.datetime), 4};
  MPI_Aint array_of_displacements[NUM_MEMBERS];
  {
    MPI_Aint base_addr;
    void const * const members[NUM_MEMBERS] =
      {&(dummy.tstart), &(dummy.info.field), &(dummy.info.component),
       &(dummy.info.grid), &(dummy.info.datetime), &(dummy.info.rank)};
    yac_mpi_call(MPI_Get_address(&dummy, &base_addr), comm);
    for (int i = 0; i < NUM_MEMBERS; ++i) {
      yac_mpi_call(
        MPI_Get_address(members[i], &array_of_displacements[i]), comm);
      array_of_displacements[i] -= base_addr;
    }
  }
  const MPI_Datatype array_of_types[NUM_MEMBERS] =
    {MPI_DOUBLE, MPI_CHAR, MPI_CHAR, MPI_CHAR, MPI_CHAR, MPI_INT};
  yac_mpi_call(
    MPI_Type_create_struct(
      NUM_MEMBERS, array_of_blocklengths, array_of_displacements,
      array_of_types, &entry_dt), comm);
  return yac_create_resized(entry_dt, sizeof(dummy), comm);
}

static int directory_exists(char const * path) {
  struct stat st;
  return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

static char const * get_component_name(struct yac_pak const * pak) {
  return pak->component_name ? pak->component_name : "yac_pak_unknown";
}

/**
 * Store a string in one of the fixed-size fields of an event.
 *
 * \param[out] dst      Destination field
 * \param[in]  dst_size Size of the destination field, including the null byte
 * \param[in]  string   String to store (NULL is stored as an empty string)
 * \param[in]  name     Name of the field, for the error message
 */
static void set_event_string(
  char * dst, size_t dst_size, char const * string, char const * name) {

  if (string == NULL) {
    dst[0] = '\0';
    return;
  }

  size_t const len = strlen(string);
  YAC_ASSERT_F(
    len < dst_size, "%s \"%s\" is too long (maximum is %zu characters)",
    name, string, dst_size - 1);
  memcpy(dst, string, len + 1);
}

/**
 * Fill an event with the metadata of a trace call.
 *
 * \param[out] info      Event to fill
 * \param[in]  rank      Rank recording the event
 * \param[in]  field     Field name (may be NULL)
 * \param[in]  component Component name (may be NULL)
 * \param[in]  grid      Grid name (may be NULL)
 * \param[in]  type      Event type
 * \param[in]  put_idx   Per-put index
 * \param[in]  datetime  Datetime of the coupling step (may be NULL)
 * \param[in]  action    Coupling action
 */
static void set_event_info(
  yac_pak_event_info_t * info, int rank,
  char const * field, char const * component, char const * grid,
  yac_pak_event_type_t type, int put_idx, char const * datetime, int action) {

  set_event_string(info->field, sizeof(info->field), field, "field name");
  set_event_string(
    info->component, sizeof(info->component), component, "component name");
  set_event_string(info->grid, sizeof(info->grid), grid, "grid name");
  set_event_string(
    info->datetime, sizeof(info->datetime), datetime, "datetime");
  info->rank    = rank;
  info->type    = (int)type;
  info->put_idx = put_idx;
  info->action  = action;
}

/* Whether the stride selects this rank: within the component once it is
   known, in the communicator before that */
static int compute_rank_sampled(struct yac_pak const * pak) {
  int const rank = (pak->comp_rank >= 0) ? pak->comp_rank : pak->rank;
  return (rank % pak->trace_stride) == 0;
}

static void pak_make_trace_dir(char const * path, int verbose) {
  YAC_ASSERT_F(
    !mkdir(path, 0755), "could not create trace directory '%s': %s",
    path,  strerror(errno));
  if (verbose) fprintf(stderr, "YAC PAK trace: writing to %s/\n", path);
}

static char * build_output_path_per_rank(
    struct yac_pak const * pak, char const * suffix, int rank) {
  char const * comp = get_component_name(pak);
  char const * dir = pak->output_dir ? pak->output_dir : ".";
  size_t const len =
    strlen(dir) + 1 + strlen(comp) + 16 + strlen(suffix) + 1;
  char * path = xmalloc(len);
  int const n =
    snprintf(path, len, "%s/%s_r%d%s", dir, comp, rank, suffix);
  YAC_ASSERT_F(
    n >= 0 && (size_t)n < len, "snprintf failed or truncated (n=%d)", n);
  return path;
}

/* write mode "buffered_per_io_rank": one file per io rank, holding the
   events of many ranks, so it carries no component name */
static char * build_output_path_io_rank(
    struct yac_pak const * pak, int io_rank_idx) {
  char const * dir = pak->output_dir ? pak->output_dir : ".";
  size_t const len =
    strlen(dir) + 1 + strlen("trace_io") + 16 + strlen(".csv") + 1;
  char * path = xmalloc(len);
  int const n =
    snprintf(path, len, "%s/trace_io%d.csv", dir, io_rank_idx);
  YAC_ASSERT_F(
    n >= 0 && (size_t)n < len, "snprintf failed or truncated (n=%d)", n);
  return path;
}

/* ------------------------------------------------------------------ */
/* Trace file format                                                  */
/* Single definition of the header and of a row.                      */
/* ------------------------------------------------------------------ */

/**
 * Append printf-style output to a growing heap string.
 *
 * The string starts out empty (zero) and grows as needed, so no caller
 * has to think about buffer sizes. Release it with free(str->buf).
 *
 * \param[in,out] str Growing string
 * \param[in]     fmt printf-style format string
 */
static void str_appendf(yac_pak_str_t * str, char const * fmt, ...)
  __attribute__((format(printf, 2, 3)));

static void str_appendf(yac_pak_str_t * str, char const * fmt, ...) {

  va_list args, args_size;
  va_start(args, fmt);
  va_copy(args_size, args);

  int const n = vsnprintf(NULL, 0, fmt, args_size);
  va_end(args_size);
  YAC_ASSERT(n >= 0, "vsnprintf failed while building a trace string");

  ENSURE_ARRAY_SIZE(str->buf, str->capacity, str->len + (size_t)n + 1);
  vsnprintf(str->buf + str->len, (size_t)n + 1, fmt, args);
  str->len += (size_t)n;

  va_end(args);
}

/**
 * Append the column names of a trace file.
 *
 * \param[in,out] str Growing string
 */
static void append_trace_columns(yac_pak_str_t * str) {

  str_appendf(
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
static void append_trace_header(
  yac_pak_str_t * str, struct yac_pak const * pak, double flush_dur) {

  str_appendf(
    str,
    "# yac_pak_version=v" YAC_PAK_VERSION_STRING "\n"
    "# write_mode=%s\n"
    "# wtime_ref=%.9f\n"
    "# epoch_ref=%.9f\n",
    get_trace_write_mode_name(pak->trace_write_mode),
    pak->trace_init_wtime, pak->trace_init_epoch);
  if (pak->trace_flush_time && (flush_dur >= 0.0))
    str_appendf(str, "# flush_duration_s=%.6f\n", flush_dur);
  str_appendf(str, "# trace_stride=%d\n", pak->trace_stride);
  if (pak->comp_size > 0)
    str_appendf(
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
static void append_trace_header_io_rank(
  yac_pak_str_t * str, struct yac_pak const * pak, double flush_dur,
  double const * rank_refs, yac_pak_trace_entry_t const * events,
  size_t num_events) {

  str_appendf(
    str,
    "# yac_pak_version=v" YAC_PAK_VERSION_STRING "\n"
    "# write_mode=%s\n"
    "# io_rank_idx=%d\n"
    "# num_io_ranks=%d\n"
    "# trace_stride=%d\n",
    get_trace_write_mode_name(pak->trace_write_mode),
    pak->io_rank_idx, pak->num_io_ranks, pak->trace_stride);
  if (pak->trace_flush_time && (flush_dur >= 0.0))
    str_appendf(str, "# flush_duration_s=%.6f\n", flush_dur);

  // the events are ordered by rank, so a new rank starts a new block
  for (size_t i = 0; i < num_events; ++i) {
    int const rank = events[i].info.rank;
    if ((i > 0) && (rank == events[i-1].info.rank)) continue;
    str_appendf(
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
static void append_trace_row(
  yac_pak_str_t * str, yac_pak_trace_entry_t const * entry, int in_progress) {

  char const * t =
    yac_pak_event_type_to_str((yac_pak_event_type_t)entry->info.type);

  str_appendf(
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
static void write_trace_row(
  FILE * out, yac_pak_trace_entry_t const * entry, int in_progress) {

  yac_pak_str_t row = {0};
  append_trace_row(&row, entry, in_progress);
  fwrite(row.buf, 1, row.len, out);
  free(row.buf);
}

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
} yac_pak_flush_stats_t;

/**
 * Write trace_metadata.json (rank 0 only).
 *
 * \param[in] pak   YAC PAK object
 * \param[in] stats Timings of the flush, NULL if none were taken
 */
static void write_metadata_json_file(
  struct yac_pak const * pak, yac_pak_flush_stats_t const * stats) {

  char * trace_metadata_path =
    yac_file_path_join(pak->output_dir, "trace_metadata.json", NULL);
  FILE * trace_metadata_file = fopen(trace_metadata_path, "w");
  YAC_ASSERT_F(
    trace_metadata_file, "could not open '%s': %s",
    trace_metadata_path, strerror(errno));

  char const * write_mode = get_trace_write_mode_name(pak->trace_write_mode);

  yac_pak_str_t meta = {0};
  str_appendf(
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
      str_appendf(
        &meta, ",\n  \"flush_duration_s_rank0\": %.6f", stats->render);
    if (pak->trace_flush_time && (stats->write >= 0.0))
      str_appendf(
        &meta, ",\n  \"flush_write_s_rank0\": %.6f", stats->write);
  } else {
    str_appendf(
      &meta,
      ",\n  \"num_io_ranks\": %d,\n"
      "  \"num_events\": %zu,\n"
      "  \"bytes_per_event\": %zu",
      pak->num_io_ranks, stats->num_events, sizeof(yac_pak_trace_entry_t));
    if (pak->trace_flush_time)
      str_appendf(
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
  str_appendf(&meta, "\n}\n");

  fwrite(meta.buf, 1, meta.len, trace_metadata_file);
  fclose(trace_metadata_file);
  free(meta.buf);
  free(trace_metadata_path);
}

static void yac_pak_setup_trace_dir(struct yac_pak * pak) {
  /* one size for the directory path and for any candidate derived from it,
   * so that the truncation checks below guard the copy back */
  enum {TRACE_DIR_BUF_SIZE = 512};
  char path[TRACE_DIR_BUF_SIZE];
  path[0] = '\0';

  if (pak->rank == 0) {
    char const * dir_env = getenv(YAC_PAK_TRACE_DIR_ENV);
    if (dir_env && strlen(dir_env) > 0) {
      YAC_ASSERT_F(
        strlen(dir_env) < sizeof(path),
        "YAC_PAK_TRACE_DIR path \"%s\" exceeds maximum length of %zu",
        dir_env, sizeof(path) - 1);
      strncpy(path, dir_env, sizeof(path) - 1);
      path[sizeof(path) - 1] = '\0';
      if (directory_exists(path)) {
        fprintf(stderr,
          "WARNING: YAC trace: " YAC_PAK_TRACE_DIR_ENV "='%s' already"
          " exists; appending a numeric suffix to avoid overwriting"
          " previous traces.\n",
          path);
        int found = 0;
        for (int s = 1; s <= 99; ++s) {
          char candidate[TRACE_DIR_BUF_SIZE];
          int const n =
            snprintf(candidate, sizeof(candidate), "%s_%d", path, s);
          YAC_ASSERT_F(
            n >= 0 && (size_t)n < sizeof(candidate),
            "candidate path truncated (n=%d)", n);
          if (!directory_exists(candidate)) {
            strncpy(path, candidate, sizeof(path) - 1);
            path[sizeof(path) - 1] = '\0';
            found = 1;
            break;
          }
        }
        YAC_ASSERT_F(
          found, "could not find a unique trace directory (base: '%s')",
          dir_env);
        pak_make_trace_dir(path, pak->trace_verbose);
      } else {
        pak_make_trace_dir(path, pak->trace_verbose);
      }
    } else {
      /* Auto-generate: traces_YYYYMMDD_HHMMSS_N{size}_v{YAC PAK VER} */
      time_t now = time(NULL);
      struct tm const * tm_info = localtime(&now);
      YAC_ASSERT(tm_info != NULL, "localtime() failed");
      char base[256];
      size_t nbase =
        strftime(base, sizeof(base), "traces_%Y%m%d_%H%M%S", tm_info);
      YAC_ASSERT(nbase > 0, "strftime() failed");
      int npath = snprintf(path, sizeof(path), "%s_N%d_v%s",
                     base, pak->size, YAC_PAK_VERSION_STRING);
      YAC_ASSERT_F(
        npath >= 0 && (size_t)npath < sizeof(path),
        "auto-generated path exceeds maximum length of %zu",
        sizeof(path) - 1);
      pak_make_trace_dir(path, pak->trace_verbose);
    }
  }

  yac_mpi_call(
    MPI_Bcast(path, (int)sizeof(path), MPI_CHAR, 0, pak->comm),
    pak->comm);
  free(pak->output_dir);
  pak->output_dir = yac_string_dup(path);
}

static size_t get_finished_event_idx(struct yac_pak * pak) {
  if (pak->finished_count >= pak->finished_capacity) {
    size_t const old_cap = pak->finished_capacity;
    ENSURE_ARRAY_SIZE(pak->finished_events, pak->finished_capacity,
                      pak->finished_count + 1);
    memset(
      pak->finished_events + old_cap, 0,
      (pak->finished_capacity - old_cap) * sizeof(*pak->finished_events));
  }
  return pak->finished_count++;
}

static size_t get_open_event_idx(struct yac_pak * pak) {
  size_t open_event_idx = SIZE_MAX;

  for (size_t i = 0;
       (i < pak->pending_capacity) && (open_event_idx == SIZE_MAX); ++i)
    if (!pak->pending_events[i].in_use)
      open_event_idx = i;

  if (open_event_idx == SIZE_MAX) {
    size_t const old_cap = pak->pending_capacity;
    ENSURE_ARRAY_SIZE(pak->pending_events, pak->pending_capacity,
                      old_cap + 1);
    memset(
      pak->pending_events + old_cap, 0,
      (pak->pending_capacity - old_cap) * sizeof(*pak->pending_events));
    for (size_t i = old_cap; i < pak->pending_capacity; ++i) {
      pak->pending_events[i].info.type    = (int)YAC_PAK_EVENT_TYPE_INIT;
      pak->pending_events[i].info.put_idx = -1;
      pak->pending_events[i].info.action  = -1;
      pak->pending_events[i].level        = YAC_PAK_TRACE_LEVEL_OFF;
    }
    open_event_idx = old_cap;
  }

  return open_event_idx;
}

/* ------------------------------------------------------------------ */
/* Write mode "unbuffered_per_rank"                                   */
/* ------------------------------------------------------------------ */

/**
 * Rewrite the companion/debug file listing the events in progress.
 *
 * The file is rewritten from scratch on every event start and end, so it
 * always shows what this rank is doing right now. If the run hangs, its
 * contents are the operations it is stuck in, a clean shutdown removes it.
 */
static void rewrite_open_file(struct yac_pak * pak) {

  YAC_ASSERT(
    pak->open_file,
    "no .open file (only write mode \"unbuffered_per_rank\" has one)");

  yac_pak_str_t content = {0};
  append_trace_header(&content, pak, -1.0);
  for (size_t i = 0; i < pak->pending_capacity; ++i) {
    if (!pak->pending_events[i].in_use) continue;
    yac_pak_trace_entry_t const entry =
      {.tstart = pak->pending_events[i].tstart,
       .tend   = 0.0,
       .info   = pak->pending_events[i].info};
    append_trace_row(&content, &entry, 1);
  }

  rewind(pak->open_file);
  fwrite(content.buf, 1, content.len, pak->open_file);
  free(content.buf);
  fflush(pak->open_file);

  /* Stale rows here would look like a rank being stuck in an event */
  long const len = ftell(pak->open_file);
  YAC_ASSERT_F(
    len >= 0, "could not determine the size of '%s': %s",
    pak->open_file_path, strerror(errno));
  int const rc = ftruncate(fileno(pak->open_file), (off_t)len);
  YAC_ASSERT_F(
    rc == 0, "could not truncate '%s': %s",
    pak->open_file_path, strerror(errno));
}

/** Append a finished event and make it visible. */
static void write_trace_row_unbuffered(
  struct yac_pak * pak, yac_pak_trace_entry_t const * entry) {

  YAC_ASSERT(
    pak->trace_file,
    "no open trace file (only write mode \"unbuffered_per_rank\" has one)");
  write_trace_row(pak->trace_file, entry, 0);
  fflush(pak->trace_file);
}

/**
 * Rename an open file to the current component name. The descriptor keeps
 * pointing at the same file.
 *
 * \param[in]     pak    YAC PAK object
 * \param[in,out] path   Path of the file, updated to the new name
 * \param[in]     suffix File name suffix, e.g. ".csv"
 */
static void rename_open_file(
  struct yac_pak const * pak, char ** path, char const * suffix) {

  char * new_path = build_output_path_per_rank(pak, suffix, pak->rank);

  YAC_ASSERT_F(
    rename(*path, new_path) == 0, "could not rename '%s' to '%s': %s",
    *path, new_path, strerror(errno));
  free(*path);
  *path = new_path;
}

/**
 * Take the component name from the first event that carries one.
 *
 * Later events may name a different component (a rank can serve several);
 * only the first one names the files. The component of an individual event
 * is always in its own "component" column.
 *
 * In write mode "unbuffered_per_rank" the files were created before any
 * component was defined, they still carry the placeholder name and are
 * renamed here.
 */
static void set_component_name(
  struct yac_pak * pak, char const * component) {

  if (pak->component_name) return;
  /* setup events (yac_init, yac_enddef, ...) carry no component name */
  if (!component) return;
  YAC_ASSERT(component[0] != '\0', "empty component name is not supported");

  pak->component_name = xstrdup(component);

  /* only write mode "unbuffered_per_rank" has files open here and only
   * those still carry the placeholder name */
  if (!pak->trace_file) return;

  rename_open_file(pak, &pak->trace_file_path, ".csv");
  rename_open_file(pak, &pak->open_file_path, ".open");
}

static void open_unbuffered_files(struct yac_pak * pak) {

  pak->trace_file_path = build_output_path_per_rank(pak, ".csv", pak->rank);
  /* "w+": rewrite_unbuffered_header reads the rows back */
  pak->trace_file = fopen(pak->trace_file_path, "w+");
  YAC_ASSERT_F(
    pak->trace_file, "could not open '%s': %s",
    pak->trace_file_path, strerror(errno));
  yac_pak_str_t header = {0};
  append_trace_header(&header, pak, -1.0);
  fwrite(header.buf, 1, header.len, pak->trace_file);
  pak->trace_file_header_len = header.len;
  free(header.buf);
  fflush(pak->trace_file);

  pak->open_file_path = build_output_path_per_rank(pak, ".open", pak->rank);
  pak->open_file = fopen(pak->open_file_path, "w");
  YAC_ASSERT_F(
    pak->open_file, "could not open '%s': %s",
    pak->open_file_path, strerror(errno));
  rewrite_open_file(pak);
}

/* The header was written before the component was known, so it reports the
   communicator stride and no component. The rows written since are kept. */
static void rewrite_unbuffered_header(struct yac_pak * pak) {

  YAC_ASSERT(pak->trace_file, "no open trace file");

  long const end = (fflush(pak->trace_file), ftell(pak->trace_file));
  YAC_ASSERT_F(
    end >= 0, "could not determine the size of '%s': %s",
    pak->trace_file_path, strerror(errno));

  size_t const rows_len = (size_t)end - pak->trace_file_header_len;
  char * rows = NULL;
  if (rows_len > 0) {
    rows = xmalloc(rows_len);
    YAC_ASSERT_F(
      fseek(pak->trace_file, (long)pak->trace_file_header_len, SEEK_SET) == 0,
      "could not seek in '%s': %s", pak->trace_file_path, strerror(errno));
    YAC_ASSERT_F(
      fread(rows, 1, rows_len, pak->trace_file) == rows_len,
      "could not read back '%s': %s", pak->trace_file_path, strerror(errno));
  }

  yac_pak_str_t header = {0};
  append_trace_header(&header, pak, -1.0);
  rewind(pak->trace_file);
  fwrite(header.buf, 1, header.len, pak->trace_file);
  if (rows_len > 0) fwrite(rows, 1, rows_len, pak->trace_file);
  pak->trace_file_header_len = header.len;
  free(header.buf);
  free(rows);
  fflush(pak->trace_file);

  YAC_ASSERT_F(
    ftruncate(
      fileno(pak->trace_file), (off_t)(pak->trace_file_header_len + rows_len))
      == 0,
    "could not truncate '%s': %s", pak->trace_file_path, strerror(errno));
}

static void discard_unbuffered_files(struct yac_pak * pak) {

  if (pak->trace_file) { fclose(pak->trace_file); pak->trace_file = NULL; }
  if (pak->open_file) { fclose(pak->open_file); pak->open_file = NULL; }
  if (pak->trace_file_path) remove(pak->trace_file_path);
  if (pak->open_file_path) remove(pak->open_file_path);
  free(pak->trace_file_path); pak->trace_file_path = NULL;
  free(pak->open_file_path); pak->open_file_path = NULL;
}

static void release_open_event(struct yac_pak * pak, size_t handle) {
  pak->pending_events[handle].in_use = 0;
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

struct yac_pak * yac_pak_new(MPI_Comm comm, int capacity) {
  YAC_ASSERT(comm != MPI_COMM_NULL, "comm must not be MPI_COMM_NULL");

  // return NULL if tracing is not enabled
  if (!yac_getenv_bool(YAC_PAK_TRACE_ENV, 0, comm)) return NULL;

  struct yac_pak * pak = xmalloc(1 * sizeof(*pak));

  pak->comm = comm;
  yac_mpi_call(MPI_Comm_rank(comm, &pak->rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &pak->size), comm);

  pak->num_timers = 0;
  pak->cap_timers = 0;
  pak->timers = NULL;

  pak->output_dir = NULL;
  pak->trace_stride = 1;
  pak->trace_flush_time = 1;
  pak->trace_rank_sampled = 0;
  pak->trace_verbose = 0;

  pak->trace_write_mode = YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK;
  pak->io_ranks         = NULL;
  pak->num_io_ranks     = 0;
  pak->io_rank_idx      = -1;
  pak->trace_entry_dt   = MPI_DATATYPE_NULL;
  pak->trace_file       = NULL;
  pak->open_file        = NULL;
  pak->trace_file_path  = NULL;
  pak->open_file_path   = NULL;

  pak->pending_events   = NULL;
  pak->pending_capacity = 0;

  pak->finished_events   = NULL;
  pak->finished_count    = 0;
  pak->finished_capacity = 0;

  pak->trace_enabled = 1;
  // default 1: YAC_PAK_TRACE=1 records the PUT/GET/AGET events
  pak->trace_level = yac_getenv_int(YAC_PAK_TRACE_LEVEL_ENV, 1, 0, pak->comm);
  pak->setup_trace_enabled =
    yac_getenv_bool(YAC_PAK_TRACE_SETUP_ENV, 0, pak->comm);

  pak->component_name = NULL;
  pak->comp_rank = -1;
  pak->comp_size = -1;

  pak->trace_flush_time =
    yac_getenv_bool(YAC_PAK_TRACE_FLUSH_TIME_ENV, 1, pak->comm);
  pak->trace_verbose =
    yac_getenv_bool(YAC_PAK_TRACE_VERBOSE_ENV, 0, pak->comm);

  // 0 means "no coupling events" (setup-phase events are still
  // recorded if YAC_PAK_TRACE_SETUP=1); 1 = PUT/GET/AGET, 2 = + nested regions.
  YAC_ASSERT_F(
    (pak->trace_level >= 0) && (pak->trace_level <= YAC_PAK_TRACE_LEVEL_MAX),
    YAC_PAK_TRACE_LEVEL_ENV " must be between 0 and %d, but "
    YAC_PAK_TRACE_LEVEL_ENV "=%d was specified",
    YAC_PAK_TRACE_LEVEL_MAX, pak->trace_level);

  // before the trace directory, so that an invalid write mode does not
  // leave one behind
  pak->trace_write_mode = get_trace_write_mode(pak->comm);

  // write mode "buffered_per_io_rank" lets only the io ranks write; they
  // are the same for the whole run, so they are determined once here
  if (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK) {
    /* the position in the list is the index that addresses this rank during
     * the redistribution, and hence the index of the file it writes */
    yac_get_io_ranks(
      pak->comm, &pak->io_rank_idx, &pak->io_ranks, &pak->num_io_ranks);
    pak->trace_entry_dt = get_trace_entry_mpi_datatype(pak->comm);
  }

  yac_pak_setup_trace_dir(pak);

  pak->config_output_path =
    yac_getenv_bool(YAC_PAK_TRACE_CONFIG_ENV, 0, pak->comm) ?
      yac_file_path_join(pak->output_dir, "coupling_config.yaml", NULL) : NULL;

  pak->trace_stride =
    yac_getenv_int(YAC_PAK_TRACE_STRIDE_ENV, 1, 1, pak->comm);
  pak->trace_rank_sampled = compute_rank_sampled(pak);

  /* the unbuffered write mode does not need an event buffer */
  pak->finished_capacity =
    (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK)
      ? 0
      : (capacity > 0
           ? (size_t)capacity
           : (size_t)yac_getenv_int(
               YAC_PAK_TRACE_CAPACITY_ENV, YAC_PAK_TRACE_CAPACITY_DEFAULT,
               YAC_PAK_TRACE_CAPACITY_MIN, pak->comm));
  pak->finished_events =
    (pak->finished_capacity > 0)
      ? xcalloc(pak->finished_capacity, sizeof(*pak->finished_events))
      : NULL;

  {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    pak->trace_init_wtime = MPI_Wtime();
    pak->trace_init_epoch = (double)ts.tv_sec + ts.tv_nsec * 1e-9;
  }

  /* The unbuffered write mode writes while the run is going, so its files
   * have to exist from the start. The component name is only known once the
   * first event carries one, so they start out under the placeholder name
   * and are renamed later (see set_component_name). */
  if ((pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) &&
      pak->trace_rank_sampled)
    open_unbuffered_files(pak);

  if ((pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) &&
      (pak->rank == 0))
    write_metadata_json_file(pak, NULL);

  return pak;
}

void yac_pak_delete(struct yac_pak * pak) {
  if (!pak) return;

  if (pak->trace_enabled) {
    if (pak->pending_events) {
      for (size_t i = 0; i < pak->pending_capacity; ++i)
        if (pak->pending_events[i].in_use)
          yac_pak_trace_stop(pak, (int)i);
    }
    if (yac_getenv_bool("YAC_PAK_TRACE_AUTOFLUSH", 1, pak->comm)) {
      /* the collective flush has to be entered by every rank, also by those
       * that recorded nothing */
      if ((pak->trace_write_mode ==
             YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK) ||
          (pak->finished_count > 0))
        yac_pak_flush_trace(pak);
    }

    if (pak->trace_file) {
      fclose(pak->trace_file);
      pak->trace_file = NULL;
      if (pak->trace_verbose && (pak->rank == 0))
        fprintf(stderr,
          "[%s] YAC PAK: per-rank traces written to %s/*.csv\n",
          get_component_name(pak),
          pak->output_dir ? pak->output_dir : ".");
    }
    if (pak->open_file) {
      fclose(pak->open_file);
      pak->open_file = NULL;
      remove(pak->open_file_path);
    }
  }

  for (size_t i = 0; i < pak->num_timers; ++i)
    free(pak->timers[i].name);
  free(pak->timers);

  free(pak->pending_events);
  free(pak->finished_events);
  free(pak->io_ranks);

  if (pak->trace_entry_dt != MPI_DATATYPE_NULL)
    yac_mpi_call(MPI_Type_free(&pak->trace_entry_dt), pak->comm);

  free(pak->component_name);
  free(pak->output_dir);
  free(pak->config_output_path);
  free(pak->trace_file_path);
  free(pak->open_file_path);
  free(pak);
}

/* ------------------------------------------------------------------ */
/* Tracing                                                             */
/* ------------------------------------------------------------------ */

int yac_pak_trace_is_enabled(struct yac_pak const * pak) {
 return pak && pak->trace_enabled;
}

int yac_pak_setup_trace_is_enabled(struct yac_pak const * pak) {
  return pak && pak->trace_enabled && pak->setup_trace_enabled;
}

int yac_pak_region_trace_is_enabled(
  struct yac_pak const * pak, yac_pak_trace_level_t level) {
  // region events are coupling events: gated by the coupling-level
  // threshold (`level` is the event category, not the nesting depth).
  if (!pak || !pak->trace_enabled) return 0;
  // in the unbuffered write mode a rank that does not write records
  // nothing, so instrumenting it would be pointless (matches
  // yac_pak_trace_start_ex)
  if ((pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) &&
      !pak->trace_rank_sampled) return 0;
  return (int)level <= pak->trace_level;
}

char const * yac_pak_get_config_output_path(struct yac_pak const * pak) {
  return pak ? pak->config_output_path : NULL;
}

void yac_pak_set_component(
  struct yac_pak * pak, char const * comp_name,
  int comp_rank, int comp_size) {

  if (!pak) return;
  YAC_ASSERT_F(
    !pak->component_name,
    "component name was already set to '%s'", pak->component_name);
  YAC_ASSERT(
    comp_name && (comp_name[0] != '\0'),
    "invalid component name (has to be a non-empty string)");
  YAC_ASSERT_F(
    (comp_size > 0) && (comp_rank >= 0) && (comp_rank < comp_size),
    "invalid component rank %d for component size %d", comp_rank, comp_size);
  pak->component_name = yac_string_dup(comp_name);
  pak->comp_rank = comp_rank;
  pak->comp_size = comp_size;

  /* the stride basis changes here, so the sampled ranks can change */
  int const was_sampled = pak->trace_rank_sampled;
  int const is_sampled = compute_rank_sampled(pak);
  pak->trace_rank_sampled = is_sampled;

  /* only the unbuffered mode already has files, under the placeholder name */
  if (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) {
    if (was_sampled) {
      if (is_sampled) {
        // still sampled: rename the files and correct their header
        rename_open_file(pak, &pak->trace_file_path, ".csv");
        rename_open_file(pak, &pak->open_file_path, ".open");
        rewrite_unbuffered_header(pak);
        rewrite_open_file(pak);
      } else {
        // no longer sampled: discard what was written so far
        discard_unbuffered_files(pak);
      }
    } else if (is_sampled) {
      // newly sampled: start its files here
      open_unbuffered_files(pak);
    }
  }
}

int yac_pak_trace_start_setup(struct yac_pak * pak,
                              char const * name, yac_pak_event_type_t type) {
  // level is ignored for setup-type events (gated by YAC_PAK_TRACE_SETUP)
  return yac_pak_trace_start_ex(
    pak, name, NULL, NULL, type, -1, NULL, -1, YAC_PAK_TRACE_LEVEL_OFF);
}

int yac_pak_trace_record(struct yac_pak * pak,
                         char const * field, char const * component,
                         char const * grid, yac_pak_event_type_t type,
                         double tstart, double tend) {
  if (!pak) return -1;
  if (!pak->trace_enabled || !pak->setup_trace_enabled) return -1;
  set_component_name(pak, component);

  if (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) {
    if (pak->trace_rank_sampled) {
      yac_pak_trace_entry_t entry = {.tstart = tstart, .tend = tend};
      set_event_info(
        &entry.info, pak->rank, field, component, grid, type, -1, NULL, -1);
      write_trace_row_unbuffered(pak, &entry);
    }
  } else {
    size_t const idx = get_finished_event_idx(pak);
    set_event_info(
      &pak->finished_events[idx].info, pak->rank,
      field, component, grid, type, -1, NULL, -1);
    pak->finished_events[idx].tstart = tstart;
    pak->finished_events[idx].tend   = tend;
  }

  return 0;
}

int yac_pak_trace_start_ex(struct yac_pak * pak,
                           char const * field,
                           char const * component,
                           char const * grid,
                           yac_pak_event_type_t type,
                           int put_idx,
                           char const * datetime,
                           int action,
                           yac_pak_trace_level_t level) {
  if (!pak) return -1;
  if (yac_pak_event_type_is_setup(type)) {
    if (!pak->trace_enabled || !pak->setup_trace_enabled) return -1;
  } else if (!yac_pak_region_trace_is_enabled(pak, level)) {
    return -1;
  }
  set_component_name(pak, component);

  if ((pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) &&
      !pak->trace_rank_sampled) return -1;

  size_t const event_idx = get_open_event_idx(pak);
  set_event_info(
    &pak->pending_events[event_idx].info, pak->rank,
    field, component, grid, type, put_idx, datetime, action);
  pak->pending_events[event_idx].level  = level;
  pak->pending_events[event_idx].tstart = MPI_Wtime();
  pak->pending_events[event_idx].in_use = 1;

  if (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK)
    rewrite_open_file(pak);

  return (int)event_idx;
}

int yac_pak_trace_stop(struct yac_pak * pak, int handle) {
  if (!pak) return -1;
  if (handle < 0) return -1;
  if ((size_t)handle >= pak->pending_capacity) return -1;
  if (!pak->pending_events[handle].in_use) return -1;
  double const tend = MPI_Wtime();

  if (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) {
    /* DEF_COMP is open across yac_pak_set_component, which may close it */
    if (pak->trace_file) {
      yac_pak_trace_entry_t const entry =
        {.tstart = pak->pending_events[handle].tstart,
         .tend   = tend,
         .info   = pak->pending_events[handle].info};
      write_trace_row_unbuffered(pak, &entry);
    }
  } else {
    size_t const idx = get_finished_event_idx(pak);
    pak->finished_events[idx].tstart = pak->pending_events[handle].tstart;
    pak->finished_events[idx].tend   = tend;
    pak->finished_events[idx].info   = pak->pending_events[handle].info;
  }

  pak->pending_events[handle].info = (yac_pak_event_info_t){0};
  release_open_event(pak, (size_t)handle);

  if ((pak->trace_write_mode == YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK) &&
      pak->open_file)
    rewrite_open_file(pak);

  return 0;
}

/**
 * Write the trace file of one io rank.
 *
 * \param[in] pak        YAC PAK object
 * \param[in] rows       Rendered rows of the received events
 * \param[in] events     Received events, ordered by rank
 * \param[in] num_events Number of entries in \p events
 * \param[in] rank_refs  wtime_ref/epoch_ref pair of every rank
 * \param[in] render_dur Time spent rendering \p rows
 *
 * \remark As in the other write modes, a flush replaces the file of an
 *         earlier one; a flush without any event keeps it.
 */
static void write_io_rank_trace_file(
  struct yac_pak const * pak, yac_pak_str_t const * rows,
  yac_pak_trace_entry_t const * events, size_t num_events,
  double const * rank_refs, double render_dur) {

  char * filepath = build_output_path_io_rank(pak, pak->io_rank_idx);

  FILE * file_out = fopen(filepath, "w");
  YAC_ASSERT_F(
    file_out, "could not open '%s': %s", filepath, strerror(errno));

  yac_pak_str_t header = {0};
  append_trace_header_io_rank(
    &header, pak, render_dur, rank_refs, events, num_events);
  fwrite(header.buf, 1, header.len, file_out);
  if (rows->len > 0) fwrite(rows->buf, 1, rows->len, file_out);
  fclose(file_out);

  free(header.buf);
  free(filepath);
}

/**
 * Redistribute the buffered events onto the io ranks and let those write.
 *
 * \param[in,out] pak YAC PAK object
 *
 * \remark Collective on the communicator of \p pak.
 */
static void flush_trace_collective(struct yac_pak * pak) {

  /* the "flush" block of trace_metadata.json is the only consumer of the
   * timings below, so with YAC_PAK_TRACE_FLUSH_TIME=0 the barrier and the
   * reduction that produce them are pure overhead; the flush itself needs
   * no synchronisation beyond the exchange
   * (the setting is read collectively, so this is uniform) */
  int const measure = pak->trace_flush_time;

  double t_sync = 0.0;
  if (measure) {
    // the ranks reach the flush at very different times; keeping that wait
    // out of the exchange is what makes the reported exchange time
    // meaningful
    t_sync = MPI_Wtime();
    yac_mpi_call(MPI_Barrier(pak->comm), pak->comm);
  }

  double const t_exchange = MPI_Wtime();

  // a rank that the stride does not select contributes no events
  size_t const send_count = pak->trace_rank_sampled ? pak->finished_count : 0;

  yac_pak_trace_entry_t * events = NULL;
  size_t num_events = 0, global_count = 0;
  yac_block_redist(
    pak->comm, pak->io_ranks, pak->num_io_ranks, pak->io_rank_idx,
    pak->finished_events, send_count, pak->trace_entry_dt,
    (void **)&events, &num_events, &global_count);

  yac_pak_flush_stats_t stats =
    {.sync          = measure ? (t_exchange - t_sync) : 0.0,
     .exchange      = MPI_Wtime() - t_exchange,
     .render        = 0.0,
     .write         = 0.0,
     .max_io_events = num_events,
     .num_events    = global_count};

  // clock reference of every rank, so that the timestamps of a file holding
  // several ranks can be placed on a common clock
  // (the event count is the same on all ranks, so this branch is uniform)
  double * rank_refs = NULL;
  if (global_count > 0) {
    double const local_refs[2] =
      {pak->trace_init_wtime, pak->trace_init_epoch};
    rank_refs = xmalloc(2 * (size_t)pak->size * sizeof(*rank_refs));
    yac_mpi_call(
      MPI_Allgather(
        local_refs, 2, MPI_DOUBLE, rank_refs, 2, MPI_DOUBLE, pak->comm),
      pak->comm);
  }

  // nothing was recorded anywhere: leave the files of an earlier flush alone
  if ((global_count > 0) && (pak->io_rank_idx >= 0)) {

    double const t_render = MPI_Wtime();
    yac_pak_str_t rows = {0};
    for (size_t i = 0; i < num_events; ++i)
      append_trace_row(&rows, &events[i], 0);
    stats.render = MPI_Wtime() - t_render;

    double const t_write = MPI_Wtime();
    write_io_rank_trace_file(
      pak, &rows, events, num_events, rank_refs, stats.render);
    stats.write = MPI_Wtime() - t_write;

    free(rows.buf);
  }

  free(rank_refs);
  free(events);

  if (pak->trace_verbose && (pak->rank == 0)) {
    char const * dir = pak->output_dir ? pak->output_dir : ".";
    if (global_count > 0)
      fprintf(stderr,
        "YAC PAK: %zu event(s) written to %s/trace_io*.csv by %d io rank(s)\n",
        global_count, dir, pak->num_io_ranks);
    else
      fprintf(stderr,
        "YAC PAK: no events recorded, %s/ left unchanged\n", dir);
  }

  /* nothing was recorded anywhere: the metadata of an earlier flush would
   * only be replaced by one describing a flush that wrote no file, so it is
   * left alone just like the trace files themselves
   * (global_count is the same on all ranks, so skipping the reduction below
   *  is uniform) */
  if (global_count == 0) return;

  // report the maximum of every phase, so that the slowest rank is visible
  if (measure) {
    double reduce_buffer[5] =
      {stats.sync, stats.exchange, stats.render, stats.write,
       (double)stats.max_io_events};
    if (pak->rank == 0) {
      yac_mpi_call(
        MPI_Reduce(
          MPI_IN_PLACE, reduce_buffer, 5, MPI_DOUBLE, MPI_MAX, 0, pak->comm),
        pak->comm);
      stats.sync          = reduce_buffer[0];
      stats.exchange      = reduce_buffer[1];
      stats.render        = reduce_buffer[2];
      stats.write         = reduce_buffer[3];
      stats.max_io_events = (size_t)reduce_buffer[4];
    } else {
      yac_mpi_call(
        MPI_Reduce(
          reduce_buffer, NULL, 5, MPI_DOUBLE, MPI_MAX, 0, pak->comm),
        pak->comm);
    }
  }

  if ((pak->rank == 0) && pak->output_dir)
    write_metadata_json_file(pak, &stats);
}

int yac_pak_flush_trace(struct yac_pak * pak) {
  if (!pak) return -1;
  if (!pak->finished_events && !pak->trace_enabled) return -1;

  if (pak->trace_write_mode == YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK) {
    flush_trace_collective(pak);
    pak->finished_count = 0;
    return 0;
  }

  if (pak->finished_count == 0) return 0;

  {
    int const is_sampled = pak->trace_rank_sampled;
    yac_pak_flush_stats_t rank0_stats = {.render = -1.0, .write = -1.0};

    if (is_sampled) {
      double const t_flush_start = MPI_Wtime();
      yac_pak_str_t rows = {0};
      for (size_t i = 0; i < pak->finished_count; ++i)
        append_trace_row(&rows, &pak->finished_events[i], 0);
      double const flush_dur = MPI_Wtime() - t_flush_start;
      if (pak->rank == 0) rank0_stats.render = flush_dur;

      double const t_write_start = MPI_Wtime();
      char * filepath =
        build_output_path_per_rank(pak, ".csv", pak->rank);
      FILE * file_out = fopen(filepath, "w");
      YAC_ASSERT_F(
        file_out, "could not open '%s': %s", filepath,  strerror(errno));
      if (pak->trace_verbose && (pak->rank == 0))
        fprintf(stderr,
          "[%s] YAC PAK: Writing per-rank traces to %s/*.csv\n",
          get_component_name(pak),
          pak->output_dir ? pak->output_dir : ".");

      yac_pak_str_t header = {0};
      append_trace_header(&header, pak, flush_dur);
      fwrite(header.buf, 1, header.len, file_out);
      if (rows.len > 0) fwrite(rows.buf, 1, rows.len, file_out);
      fclose(file_out);
      if (pak->rank == 0) rank0_stats.write = MPI_Wtime() - t_write_start;
      free(header.buf);
      free(rows.buf);
      free(filepath);
    }

    /* metadata JSON by rank 0 */
    if (pak->rank == 0 && pak->output_dir)
      write_metadata_json_file(pak, &rank0_stats);
  }

  pak->finished_count = 0;
  return 0;
}

/* ------------------------------------------------------------------ */
/* Performance Timers                                                 */
/* Separate feature from event tracing, not used yet.                 */
/* TODO: Extend and add tests for timer functionality                 */
/* ------------------------------------------------------------------ */

int yac_pak_register(struct yac_pak * pak, char const * name) {
  if (!pak) return -1;
  ENSURE_ARRAY_SIZE(pak->timers, pak->cap_timers, pak->num_timers + 1);
  pak->timers[pak->num_timers].name = yac_string_dup(name);
  pak->timers[pak->num_timers].total = 0.0;
  pak->timers[pak->num_timers].count = 0;
  pak->timers[pak->num_timers].start = 0.0;
  pak->timers[pak->num_timers].running = 0;
  return pak->num_timers++;
}

int yac_pak_start(struct yac_pak * pak, int idx) {
  if (!pak) return -1;
  if ((size_t)idx >= pak->num_timers) return -1;
  pak->timers[idx].start = MPI_Wtime();
  pak->timers[idx].running = 1;
  return 0;
}

int yac_pak_stop(struct yac_pak * pak, int idx) {
  if (!pak) return -1;
  if ((size_t)idx >= pak->num_timers) return -1;
  if (!pak->timers[idx].running) return -1;
  double const dt = MPI_Wtime() - pak->timers[idx].start;
  pak->timers[idx].total += dt;
  pak->timers[idx].count += 1;
  pak->timers[idx].running = 0;
  return 0;
}

int yac_pak_report(struct yac_pak * pak, FILE * out) {
  if (!pak) return -1;
  if (!out) out = stdout;
  if (!pak->timers) return -1;
  int comm_size = 1;
  typedef struct { double val; int rank; } double_int_t;
  yac_mpi_call(MPI_Comm_size(pak->comm, &comm_size), pak->comm);
  for (size_t i = 0; i < pak->num_timers; ++i) {
    double const local_total = pak->timers[i].total;
    int const local_count = pak->timers[i].count;
    double global_sum_total = 0.0;
    int global_sum_count = 0;
    double_int_t const local_loc = {local_total, pak->rank};
    double_int_t global_min_loc, global_max_loc;

    yac_mpi_call(MPI_Allreduce(&local_total, &global_sum_total,
      1, MPI_DOUBLE, MPI_SUM, pak->comm), pak->comm);
    yac_mpi_call(MPI_Allreduce(&local_loc, &global_min_loc,
      1, MPI_DOUBLE_INT, MPI_MINLOC, pak->comm), pak->comm);
    yac_mpi_call(MPI_Allreduce(&local_loc, &global_max_loc,
      1, MPI_DOUBLE_INT, MPI_MAXLOC, pak->comm), pak->comm);
    yac_mpi_call(MPI_Allreduce(&local_count, &global_sum_count,
      1, MPI_INT, MPI_SUM, pak->comm), pak->comm);
    double const avg = global_sum_total / (double)comm_size;
    if (pak->rank == 0) {
      fprintf(out,
        "Timer '%s': total_sum=%.6f,"
        " min=%.6f(rank %d), max=%.6f(rank %d),"
        " avg(per-rank)=%.6f, total_counts=%d\n",
        pak->timers[i].name, global_sum_total,
        global_min_loc.val, global_min_loc.rank,
        global_max_loc.val, global_max_loc.rank,
        avg, global_sum_count);
    }
  }
  return 0;
}
