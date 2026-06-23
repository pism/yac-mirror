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
#include <sys/stat.h>
#include <errno.h>
#include <time.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_config.h"
#include "yac_pak.h"
#include "yac_assert.h"
#include "yac_mpi_common.h"
#include "ensure_array_size.h"
#include "utils_core.h"
#include "utils_common.h"

/* Environment variables:
 *   YAC_PAK_TRACE=0|1            enable tracing (default: 0)
 *   YAC_PAK_TRACE_LEVEL=0|1      coupling trace level (default: 0; so far
 *                                 only 1 available)
 *   YAC_PAK_TRACE_SETUP=0|1      also record setup-phase events (default: 0)
 *   YAC_PAK_TRACE_CAPACITY=<n>   event buffer size per rank (default: 4096)
 *                                 buffer grows automatically; aborts on OOM
 *   YAC_PAK_TRACE_DIR=<path>     output directory (default: auto-generated)
 *   YAC_PAK_TRACE_STRIDE=<n>     only ranks where rank%%n==0 write
 *                                 (default: 1) automatically capped to
 *                                 component size
 *   YAC_PAK_TRACE_FLUSH_TIME=0|1 include flush_duration_s in header
 *                                 (default: 1)
 *
 * Output: each rank writes {dir}/{component}_r{rank}.csv
 * TODO:
 * For trace analysis, use the Python tools in tools/tracing/ :
 *   merge_per_rank_traces.py, analyze_traces.py, plot_trace_timeline.py
 */

#define YAC_PAK_TRACE_ENV            "YAC_PAK_TRACE"
#define YAC_PAK_TRACE_LEVEL_ENV      "YAC_PAK_TRACE_LEVEL"
#define YAC_PAK_TRACE_SETUP_ENV      "YAC_PAK_TRACE_SETUP"
#define YAC_PAK_TRACE_CAPACITY_ENV   "YAC_PAK_TRACE_CAPACITY"
#define YAC_PAK_TRACE_DIR_ENV        "YAC_PAK_TRACE_DIR"
#define YAC_PAK_TRACE_STRIDE_ENV     "YAC_PAK_TRACE_STRIDE"
#define YAC_PAK_TRACE_FLUSH_TIME_ENV "YAC_PAK_TRACE_FLUSH_TIME"

typedef enum {
  YAC_PAK_OUTPUT_FILE_PER_RANK = 0
} yac_pak_output_mode_t;

typedef struct {
  char * name;
  double total;
  int count;
  double start;
  int running;
} yac_pak_timer_t;

typedef struct {
  char * field;
  char * component;
  yac_pak_event_type_t type;
  char * grid;
  int put_idx;
  char * datetime;
  int action;
} yac_pak_event_info_t;

/* In-progress (pending) event slot */
typedef struct {
  yac_pak_event_info_t info;
  int level;
  double tstart;
  int in_use;
} yac_pak_open_event_t;

/* Completed (finished) event record */
typedef struct {
  yac_pak_event_info_t info;
  double tstart;
  double tend;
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
  yac_pak_output_mode_t output_mode;
  char * output_dir;
  int trace_stride;
  int trace_flush_time;

  yac_pak_open_event_t * pending_events;
  size_t pending_capacity;

  yac_pak_trace_entry_t * finished_events;
  size_t finished_count;
  size_t finished_capacity;

  int trace_enabled;
  int trace_level;
  int setup_trace_enabled;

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
  DEF_NAME_TYPE_PAIR(PUT,      YAC_PAK_EVENT_TYPE_PUT))

static char const * yac_pak_event_type_to_str(yac_pak_event_type_t type) {
  char const * name =
    yac_name_type_pair_get_name(
      yac_pak_event_type_pairs,
      (size_t)yac_pak_event_type_pairs_size,
      (int)type);
  return name ? name : "UNKNOWN";
}

static int directory_exists(char const * path) {
  struct stat st;
  return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

static char const * get_component_name_from_traces(
    struct yac_pak const * pak) {
  char const * comp_name = NULL;
  char const * def_comp_fallback = NULL;
  for (size_t i = 0; i < pak->finished_count; ++i) {
    if (pak->finished_events[i].info.component &&
        pak->finished_events[i].info.component[0] != '\0') {
      comp_name = pak->finished_events[i].info.component;
      break;
    }
    if (def_comp_fallback == NULL &&
        pak->finished_events[i].info.type == YAC_PAK_EVENT_TYPE_DEF_COMP &&
        pak->finished_events[i].info.field &&
        pak->finished_events[i].info.field[0] != '\0')
      def_comp_fallback = pak->finished_events[i].info.field;
  }
  return comp_name ? comp_name
       : def_comp_fallback ? def_comp_fallback
       : "yac_pak_unknown";
}

static void pak_make_trace_dir(char const * path) {
  YAC_ASSERT_F(
    !mkdir(path, 0755),
    "ERROR(yac_pak_setup_trace_dir): "
    "could not create trace directory '%s': %s",
    path, strerror(errno));
  fprintf(stderr, "YAC PAK trace: writing to %s/\n", path);
}

static char * build_output_path_per_rank(
    struct yac_pak const * pak, char const * suffix, int rank) {
  char const * comp = get_component_name_from_traces(pak);
  char const * dir = pak->output_dir ? pak->output_dir : ".";
  size_t const len =
    strlen(dir) + 1 + strlen(comp) + 16 + strlen(suffix) + 1;
  char * path = xmalloc(len);
  int const n =
    snprintf(path, len, "%s/%s_r%d%s", dir, comp, rank, suffix);
  YAC_ASSERT_F(
    n >= 0 && (size_t)n < len,
    "ERROR(build_output_path_per_rank): "
    "snprintf failed or truncated (n=%d)", n);
  return path;
}

static void yac_pak_setup_trace_dir(struct yac_pak * pak) {
  char path[512];
  path[0] = '\0';

  if (pak->rank == 0) {
    char const * dir_env = getenv(YAC_PAK_TRACE_DIR_ENV);
    if (dir_env && strlen(dir_env) > 0) {
      YAC_ASSERT_F(
        strlen(dir_env) < sizeof(path),
        "ERROR(yac_pak_setup_trace_dir): "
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
          char candidate[516];
          int const n =
            snprintf(candidate, sizeof(candidate), "%s_%d", path, s);
          YAC_ASSERT_F(
            n >= 0 && (size_t)n < sizeof(candidate),
            "ERROR(yac_pak_setup_trace_dir): "
            "candidate path truncated (n=%d)", n);
          if (!directory_exists(candidate)) {
            strncpy(path, candidate, sizeof(path) - 1);
            path[sizeof(path) - 1] = '\0';
            found = 1;
            break;
          }
        }
        YAC_ASSERT_F(found,
          "ERROR(yac_pak_setup_trace_dir): could not find a unique "
          "trace directory (base: '%s')", dir_env);
        pak_make_trace_dir(path);
      } else {
        pak_make_trace_dir(path);
      }
    } else {
      /* Auto-generate: traces_YYYYMMDD_HHMMSS_N{size}_v{YAC PAK VER} */
      time_t now = time(NULL);
      struct tm const * tm_info = localtime(&now);
      YAC_ASSERT(
        tm_info != NULL,
        "ERROR(yac_pak_setup_trace_dir): localtime() failed");
      char base[256];
      size_t nbase =
        strftime(base, sizeof(base), "traces_%Y%m%d_%H%M%S", tm_info);
      YAC_ASSERT(
        nbase > 0,
        "ERROR(yac_pak_setup_trace_dir): strftime() failed");
      int npath = snprintf(path, sizeof(path), "%s_N%d_v%s",
                     base, pak->size, YAC_PAK_VERSION_STRING);
      YAC_ASSERT_F(
        npath >= 0 && (size_t)npath < sizeof(path),
        "ERROR(yac_pak_setup_trace_dir): "
        "auto-generated path exceeds maximum length of %zu",
        sizeof(path) - 1);
      pak_make_trace_dir(path);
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
    for (size_t i = old_cap; i < pak->finished_capacity; ++i) {
      pak->finished_events[i].info.field     = NULL;
      pak->finished_events[i].info.component = NULL;
      pak->finished_events[i].info.grid      = NULL;
      pak->finished_events[i].info.datetime  = NULL;
      pak->finished_events[i].tstart = pak->finished_events[i].tend = 0.0;
    }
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
    for (size_t i = old_cap; i < pak->pending_capacity; ++i) {
      pak->pending_events[i].info.field     = NULL;
      pak->pending_events[i].info.component = NULL;
      pak->pending_events[i].info.type      = YAC_PAK_EVENT_TYPE_INIT;
      pak->pending_events[i].info.grid      = NULL;
      pak->pending_events[i].info.datetime  = NULL;
      pak->pending_events[i].info.put_idx   = -1;
      pak->pending_events[i].info.action    = -1;
      pak->pending_events[i].level          = 0;
      pak->pending_events[i].tstart         = 0.0;
      pak->pending_events[i].in_use         = 0;
    }
    open_event_idx = old_cap;
  }

  return open_event_idx;
}

static void release_open_event(struct yac_pak * pak, size_t handle) {
  pak->pending_events[handle].in_use = 0;
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

struct yac_pak * yac_pak_new(MPI_Comm comm) {
  YAC_ASSERT(comm != MPI_COMM_NULL,
    "ERROR(yac_pak_new): comm must not be MPI_COMM_NULL");

  struct yac_pak * pak = xmalloc(1 * sizeof(*pak));

  pak->comm = comm;
  yac_mpi_call(MPI_Comm_rank(comm, &pak->rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &pak->size), comm);

  pak->num_timers = 0;
  pak->cap_timers = 0;
  pak->timers = NULL;

  pak->output_mode = YAC_PAK_OUTPUT_FILE_PER_RANK;
  pak->output_dir = NULL;
  pak->trace_stride = 1;
  pak->trace_flush_time = 1;

  pak->pending_events   = NULL;
  pak->pending_capacity = 0;

  pak->finished_events   = NULL;
  pak->finished_count    = 0;
  pak->finished_capacity = 0;

  pak->trace_enabled = 0;
  pak->trace_level = 0;
  pak->setup_trace_enabled = 0;

  pak->trace_init_wtime = -1.0;
  pak->trace_init_epoch = -1.0;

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
    char const * env_autoflush = getenv("YAC_PAK_TRACE_AUTOFLUSH");
    if (!env_autoflush || atoi(env_autoflush) != 0) {
      if (pak->finished_count > 0)
        yac_pak_flush_trace(pak);
    }
  }

  for (size_t i = 0; i < pak->num_timers; ++i)
    free(pak->timers[i].name);
  free(pak->timers);

  free(pak->pending_events);

  if (pak->finished_events) {
    for (size_t i = 0; i < pak->finished_count; ++i) {
      free(pak->finished_events[i].info.field);
      free(pak->finished_events[i].info.component);
      free(pak->finished_events[i].info.grid);
      free(pak->finished_events[i].info.datetime);
    }
    free(pak->finished_events);
  }

  free(pak->output_dir);
  free(pak);
}

/* ------------------------------------------------------------------ */
/* Tracing                                                             */
/* ------------------------------------------------------------------ */

int yac_pak_enable_trace(struct yac_pak * pak, int capacity) {
  if (!pak) return -1;

  char const * env = getenv(YAC_PAK_TRACE_ENV);
  pak->trace_enabled = (env && atoi(env) != 0) ? 1 : 0;
  char const * envl = getenv(YAC_PAK_TRACE_LEVEL_ENV);
  pak->trace_level = envl ? atoi(envl) : 0;

  char const * env_flush = getenv(YAC_PAK_TRACE_FLUSH_TIME_ENV);
  pak->trace_flush_time = (env_flush == NULL) ? 1 : atoi(env_flush);

  YAC_ASSERT_F(
    !pak->trace_enabled || (pak->trace_level > 0),
    "ERROR(yac_pak_enable_trace): If " YAC_PAK_TRACE_ENV "=1, "
    YAC_PAK_TRACE_LEVEL_ENV " must be > 0, "
    "but " YAC_PAK_TRACE_LEVEL_ENV "=%d was specified",
    pak->trace_level);

  YAC_ASSERT_F(
    !pak->trace_enabled || (pak->trace_level == 1),
    "ERROR(yac_pak_enable_trace): tracing only supports "
    "trace level 1 at the moment, "
    "but " YAC_PAK_TRACE_LEVEL_ENV "=%d was specified",
    pak->trace_level);

  pak->output_mode = YAC_PAK_OUTPUT_FILE_PER_RANK;
  UNUSED(pak->output_mode);

  if (!pak->trace_enabled) {
    pak->finished_capacity = 0;
    pak->finished_events   = NULL;
    pak->finished_count    = 0;
    pak->pending_capacity  = 0;
    pak->pending_events    = NULL;
    return 0;
  }

  yac_pak_setup_trace_dir(pak);

  {
    char const * env_stride = getenv(YAC_PAK_TRACE_STRIDE_ENV);
    int s = env_stride ? atoi(env_stride) : 1;
    pak->trace_stride = (s > 1) ? s : 1;
    if (pak->trace_stride > pak->size)
      pak->trace_stride = pak->size;
  }

  if (capacity <= 0) {
    char const * env_cap = getenv(YAC_PAK_TRACE_CAPACITY_ENV);
    if (env_cap) capacity = atoi(env_cap);
    if (capacity <= 0) capacity = 4096;
  }
  pak->finished_capacity = (size_t)capacity;
  pak->finished_events =
    xcalloc(pak->finished_capacity, sizeof(*pak->finished_events));
  pak->finished_count = 0;
  pak->pending_capacity = 0;
  pak->pending_events   = NULL;

  char const * env_setup = getenv(YAC_PAK_TRACE_SETUP_ENV);
  if (env_setup && atoi(env_setup) != 0) {
    pak->setup_trace_enabled = 1;
  }

  {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    pak->trace_init_wtime = MPI_Wtime();
    pak->trace_init_epoch = (double)ts.tv_sec + ts.tv_nsec * 1e-9;
  }

  return 0;
}

int yac_pak_trace_is_enabled(struct yac_pak const * pak) {
 return pak && pak->trace_enabled;
}

int yac_pak_setup_trace_is_enabled(struct yac_pak const * pak) {
  return pak && pak->trace_enabled && pak->setup_trace_enabled;
}

int yac_pak_trace_start_setup(struct yac_pak * pak,
                              char const * name, yac_pak_event_type_t type) {
  return yac_pak_trace_start_ex(
    pak, name, NULL, NULL, type, -1, NULL, -1, 0);
}

int yac_pak_trace_record(struct yac_pak * pak,
                         char const * field, char const * component,
                         char const * grid, yac_pak_event_type_t type,
                         double tstart, double tend) {
  if (!pak) return -1;
  if (!pak->trace_enabled || !pak->setup_trace_enabled) return -1;
  size_t const idx = get_finished_event_idx(pak);
  pak->finished_events[idx].info.field     = yac_string_dup(field);
  pak->finished_events[idx].info.component = yac_string_dup(component);
  pak->finished_events[idx].info.type      = type;
  pak->finished_events[idx].info.grid      = yac_string_dup(grid);
  pak->finished_events[idx].info.put_idx   = -1;
  pak->finished_events[idx].info.datetime  = NULL;
  pak->finished_events[idx].info.action    = -1;
  pak->finished_events[idx].tstart         = tstart;
  pak->finished_events[idx].tend           = tend;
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
                           int level) {
  if (!pak) return -1;
  if (level == 0) {
    if (!pak->trace_enabled || !pak->setup_trace_enabled) return -1;
  } else {
    if (!pak->trace_enabled) return -1;
    if (level != pak->trace_level) return -1;
  }
  size_t const event_idx = get_open_event_idx(pak);
  pak->pending_events[event_idx].info.field     = yac_string_dup(field);
  pak->pending_events[event_idx].info.component = yac_string_dup(component);
  pak->pending_events[event_idx].info.type      = type;
  pak->pending_events[event_idx].info.grid      = yac_string_dup(grid);
  pak->pending_events[event_idx].info.put_idx   = put_idx;
  pak->pending_events[event_idx].info.datetime  = yac_string_dup(datetime);
  pak->pending_events[event_idx].info.action    = action;
  pak->pending_events[event_idx].level          = level;
  pak->pending_events[event_idx].tstart         = MPI_Wtime();
  pak->pending_events[event_idx].in_use         = 1;
  return (int)event_idx;
}

int yac_pak_trace_stop(struct yac_pak * pak, int handle) {
  if (!pak) return -1;
  if ((size_t)handle >= pak->pending_capacity) return -1;
  if (!pak->pending_events[handle].in_use) return -1;
  double const tend = MPI_Wtime();
  size_t const idx = get_finished_event_idx(pak);
  pak->finished_events[idx].info   = pak->pending_events[handle].info;
  pak->finished_events[idx].tstart = pak->pending_events[handle].tstart;
  pak->finished_events[idx].tend   = tend;

  pak->pending_events[handle].info = (yac_pak_event_info_t){0};
  release_open_event(pak, (size_t)handle);
  return 0;
}

int yac_pak_flush_trace(struct yac_pak * pak) {
  if (!pak) return -1;
  if (!pak->finished_events && !pak->trace_enabled) return -1;
  if (pak->finished_count == 0) return 0;

  {
    int const should_write =
      (pak->rank == 0) || (pak->trace_stride <= 1) ||
      (pak->rank % pak->trace_stride == 0);
    double rank0_flush_dur = -1.0;

    if (should_write) {
      double const t_flush_start = MPI_Wtime();
      size_t buf_cap = 0;
      for (size_t i = 0; i < pak->finished_count; ++i) {
        char const * f  = pak->finished_events[i].info.field
                            ? pak->finished_events[i].info.field  : "";
        char const * c  = pak->finished_events[i].info.component
                            ? pak->finished_events[i].info.component : "";
        char const * r  =
          yac_pak_event_type_to_str(
            pak->finished_events[i].info.type);
        char const * g  = pak->finished_events[i].info.grid
                            ? pak->finished_events[i].info.grid   : "";
        char const * dt = pak->finished_events[i].info.datetime
                            ? pak->finished_events[i].info.datetime : "";
        double const dur =
          pak->finished_events[i].tend - pak->finished_events[i].tstart;
        buf_cap += (size_t)snprintf(NULL, 0,
          "%d\t%s\t%s\t%s\t%s\t%d\t%s\t%d\t%.9f\t%.9f\t%.9f\n",
          pak->rank, f, c, g, r,
          pak->finished_events[i].info.put_idx,
          dt, pak->finished_events[i].info.action,
          pak->finished_events[i].tstart, pak->finished_events[i].tend,
          dur) + 1;
      }
      char * row_buf = (buf_cap > 0) ? xmalloc(buf_cap) : NULL;
      size_t row_buf_len = 0;
      char * p = row_buf;
      for (size_t i = 0; i < pak->finished_count; ++i) {
        char const * f  = pak->finished_events[i].info.field
                            ? pak->finished_events[i].info.field  : "";
        char const * c  = pak->finished_events[i].info.component
                            ? pak->finished_events[i].info.component : "";
        char const * r  =
          yac_pak_event_type_to_str(
            pak->finished_events[i].info.type);
        char const * g  = pak->finished_events[i].info.grid
                            ? pak->finished_events[i].info.grid   : "";
        char const * dt = pak->finished_events[i].info.datetime
                            ? pak->finished_events[i].info.datetime : "";
        double const dur =
          pak->finished_events[i].tend - pak->finished_events[i].tstart;
        int const n = snprintf(p, buf_cap - row_buf_len,
          "%d\t%s\t%s\t%s\t%s\t%d\t%s\t%d\t%.9f\t%.9f\t%.9f\n",
          pak->rank, f, c, g, r,
          pak->finished_events[i].info.put_idx,
          dt, pak->finished_events[i].info.action,
          pak->finished_events[i].tstart, pak->finished_events[i].tend,
          dur);
        YAC_ASSERT_F(n >= 0,
          "ERROR(yac_pak_flush_trace): snprintf failed (n=%d)", n);
        p += n;
        row_buf_len += (size_t)n;
      }
      double const flush_dur = MPI_Wtime() - t_flush_start;
      if (pak->rank == 0) rank0_flush_dur = flush_dur;

      char * filepath =
        build_output_path_per_rank(pak, ".csv", pak->rank);
      if (filepath) {
        FILE * file_out = fopen(filepath, "w");
        if (file_out) {
          if (pak->rank == 0) {
            char const * comp = get_component_name_from_traces(pak);
            fprintf(stderr,
              "[%s] YAC PAK: Writing per-rank traces"
              " to %s/*.csv (stride=%d)\n",
              comp, pak->output_dir ? pak->output_dir : ".",
              pak->trace_stride);
          }
          fprintf(file_out,
            "# yac_pak_version=v" YAC_PAK_VERSION_STRING "\n");
          fprintf(file_out, "# wtime_ref=%.9f\n",
            pak->trace_init_wtime);
          fprintf(file_out, "# epoch_ref=%.9f\n",
            pak->trace_init_epoch);
          if (pak->trace_flush_time)
            fprintf(file_out,
              "# flush_duration_s=%.6f\n", flush_dur);
          fprintf(file_out, "# trace_stride=%d\n",
            pak->trace_stride);
          fprintf(file_out,
            "rank\tfield\tcomponent\tgrid\ttype"
            "\tput_idx\tdatetime\taction"
            "\ttstart\ttend\tduration\n");
          if (row_buf && row_buf_len > 0)
            fwrite(row_buf, 1, row_buf_len, file_out);
          fclose(file_out);
        } else {
          YAC_ASSERT_F(0,
            "ERROR(yac_pak_flush_trace): could not open '%s': %s",
            filepath, strerror(errno));
        }
        free(filepath);
      }
      free(row_buf);
    }

    /* metadata JSON by rank 0 */
    if (pak->rank == 0 && pak->output_dir) {
      char meta_path[532];
      int const n = snprintf(meta_path, sizeof(meta_path),
        "%s/trace_metadata.json", pak->output_dir);
      YAC_ASSERT_F(
        n >= 0 && (size_t)n < sizeof(meta_path),
        "ERROR(yac_pak_flush_trace): metadata path truncated (n=%d)",
        n);
      FILE * mf = fopen(meta_path, "w");
      if (mf) {
        char const * yac_ver = "v" YAC_VERSION;
        char const * yac_pak_ver = "v" YAC_PAK_VERSION_STRING;
        fprintf(mf,
          "{\n"
          "  \"yac_pak_version\": \"%s\",\n"
          "  \"yac_version\": \"%s\",\n"
          "  \"mpi_size\": %d,\n"
          "  \"trace_stride\": %d,\n"
          "  \"init_epoch_sec\": %.9f,\n"
          "  \"wtime_ref_rank0\": %.9f",
          yac_pak_ver, yac_ver,
          pak->size, pak->trace_stride,
          pak->trace_init_epoch, pak->trace_init_wtime);
        if (pak->trace_flush_time && rank0_flush_dur >= 0.0)
          fprintf(mf,
            ",\n  \"flush_duration_s_rank0\": %.6f",
            rank0_flush_dur);
        fprintf(mf, "\n}\n");
        fclose(mf);
      } else {
        YAC_ASSERT_F(0,
          "ERROR(yac_pak_flush_trace): could not open '%s': %s",
          meta_path, strerror(errno));
      }
    }
  }

  for (size_t i = 0; i < pak->finished_count; ++i) {
    free(pak->finished_events[i].info.field);
    free(pak->finished_events[i].info.component);
    free(pak->finished_events[i].info.grid);
    free(pak->finished_events[i].info.datetime);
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
