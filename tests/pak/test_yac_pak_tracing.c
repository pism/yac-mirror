// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <mpi.h>
#include "io_utils.h"

#include "tests.h"
#include "yac_assert.h"
#include "yac_pak.h"
#include "yac_pak_file.h"
#include "test_yac_pak_common.h"

/** \file test_yac_pak_tracing.c
 *  \test
 * Multi-rank MPI tests for YAC PAK tracing infrastructure.
 * Must be run with 4 MPI ranks.
 *
 * Tests:
 * 1. Check trace of ranks: per-rank CSV files, correct event counts, rank
 *    column values, default flush_duration_s header, trace_metadata.json.
 * 2. Auto-generated output directory (no YAC_PAK_TRACE_DIR set).
 * 3. Stride-based selective writing (YAC_PAK_TRACE_STRIDE=2).
 * 4. Stride capping (YAC_PAK_TRACE_STRIDE=100 capped to mpi_size=4).
 * 5. Setup-phase event tracing (YAC_PAK_TRACE_SETUP=0|1).
 * 6. YAC_PAK_TRACE_FLUSH_TIME=0 omits flush_duration_s from CSV header.
 * 7. Buffer growth.
 * 8. Level-2 tracing: a REGION event nested inside a level-1 PUT event.
 * 9. Level gating (level 1 and level 2 events)
 * 10. Level 0 (coupling off): setup events still recorded, coupling discarded.
 * 11. YAC_PAK_TRACE_WRITE_MODE=unbuffered_per_rank
 * 12. Write mode unbuffered_per_rank via yac_pak_trace_record.
 * 13. YAC_PAK_TRACE_VERBOSE=1 prints progress messages to stderr.
 * 14. YAC_PAK_TRACE_WRITE_MODE=unbuffered_per_rank with
 *     YAC_PAK_TRACE_STRIDE.
 * 15. The mode names of YAC PAK 0.2.0 still select the same modes.
 * 16. A buffered mode gates recording on the stride only once the component
 *     is known (YAC_PAK_TRACE_STRIDE with yac_pak_set_component).
 * 17. buffered_per_rank: trace_metadata.json is written by rank 0 whether or
 *     not the stride selects it, and a flush that recorded nothing leaves
 *     the metadata of an earlier one alone.
 * 18. An event open across yac_pak_set_component on a rank the stride drops,
 *     which is where a buffered writer has just released its buffer.
 */

static int utest_check_csv_rank_column(char const *path, int expected_rank) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  int header_seen = 0;
  int ok = 1;
  char line[1024];
  while (ok && fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
    if (!header_seen) { header_seen = 1; continue; }
    char rankbuf[32];
    int pos = 0;
    while (line[pos] && line[pos] != '\t' && pos < 31) {
      rankbuf[pos] = line[pos];
      pos++;
    }
    rankbuf[pos] = '\0';
    if (atoi(rankbuf) != expected_rank) ok = 0;
  }
  yac_pak_file_close(f, path);
  return ok ? 0 : -1;
}

static int utest_file_has_line_prefix(char const *path, char const *prefix) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  size_t const plen = strlen(prefix);
  char line[1024];
  int found = 0;
  while (fgets(line, sizeof(line), f)) {
    if (strncmp(line, prefix, plen) == 0) { found = 1; break; }
  }
  yac_pak_file_close(f, path);
  return found;
}

static int utest_csv_has_type(char const *path, char const *type) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  int header_seen = 0;
  char line[2048];
  int found = 0;
  size_t const rlen = strlen(type);
  while (!found && fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
    if (!header_seen) { header_seen = 1; continue; }
    char const *p = line;
    int tabs = 0;
    while (*p && tabs < 4) {
      if (*p == '\t') tabs++;
      p++;
    }
    if (tabs < 4) continue;
    if (strncmp(p, type, rlen) == 0 && p[rlen] == '\t')
      found = 1;
  }
  yac_pak_file_close(f, path);
  return found;
}

static char *utest_find_dir_with_affixes(char const *prefix, char const *suffix) {
  DIR *d = opendir(".");
  if (!d) return NULL;
  size_t const plen = strlen(prefix);
  size_t const slen = strlen(suffix);
  struct dirent *ent;
  char *result = NULL;
  while ((ent = readdir(d)) != NULL) {
    char const *name = ent->d_name;
    size_t const nlen = strlen(name);
    if (nlen < plen + slen) continue;
    if (strncmp(name, prefix, plen) != 0) continue;
    if (strcmp(name + nlen - slen, suffix) != 0) continue;
    struct stat st;
    if (stat(name, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
    result = strdup(name);
    break;
  }
  int const error_code = closedir(d) ? errno : 0;
  YAC_ASSERT_F(
    !error_code, "could not close the current directory: %s",
    strerror(error_code));
  return result;
}

/* Test 1: Verify per-rank CSV and trace_metadata.json */
static void utest_multirank_basic(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_basic_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 64);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int const n_events = 2 * rank + 2;
  for (int i = 0; i < n_events; i++) {
    int h = yac_pak_trace_start_ex(pak,
      "field_a", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
      YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
    if (h < 0) { INC_ERR; continue; }
    if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }
  }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    for (int r = 0; r < 4; r++) {
      char path[128];
      snprintf(path, sizeof(path), "tracing_basic_traces/tcomp_r%d.csv", r);
      if (!yac_file_exists(path)) { PUT_ERR("  FAIL: per-rank CSV not found"); continue; }
      if (utest_count_data_lines(path) != 2 * r + 2)
        PUT_ERR("  FAIL: wrong event count in per-rank CSV");
      if (utest_check_csv_rank_column(path, r) != 0)
        PUT_ERR("  FAIL: wrong rank value in rank column");
    }
    if (utest_file_has_line_prefix(
          "tracing_basic_traces/tcomp_r0.csv", "# flush_duration_s=") != 1)
      PUT_ERR("  FAIL: flush_duration_s= header missing (default=1)");
    char const *meta = "tracing_basic_traces/trace_metadata.json";
    if (!yac_file_exists(meta)) {
      PUT_ERR("  FAIL: trace_metadata.json not found");
    } else {
      if (yac_file_contains(meta, "\"mpi_size\": 4") != 1)
        PUT_ERR("  FAIL: trace_metadata.json missing \"mpi_size\": 4");
      if (yac_file_contains(
            meta,
            "\"yac_pak_version\": \"v" YAC_PAK_VERSION_STRING "\"") != 1)
        PUT_ERR("  FAIL: trace_metadata.json missing yac_pak_version");
    }
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_basic_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 2: Auto-generated output directory name */
static void utest_autodir(int rank) {
  if (rank == 0) {
    char *old;
    while ((old = utest_find_dir_with_affixes(
              "traces_", "_N4_v" YAC_PAK_VERSION_STRING)) != NULL) {
      yac_remove_directory(old);
      free(old);
    }
  }
  MPI_Barrier(MPI_COMM_WORLD);

  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  unsetenv("YAC_PAK_TRACE_DIR");

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char *dir = utest_find_dir_with_affixes(
      "traces_", "_N4_v" YAC_PAK_VERSION_STRING);
    if (!dir) {
      PUT_ERR("  FAIL: auto-generated trace dir not found");
    } else {
      for (int r = 0; r < 4; r++) {
        char path[512];
        snprintf(path, sizeof(path), "%s/tcomp_r%d.csv", dir, r);
        if (!yac_file_exists(path))
          PUT_ERR("  FAIL: per-rank CSV not found in auto-generated dir");
      }
      char meta[512];
      snprintf(meta, sizeof(meta), "%s/trace_metadata.json", dir);
      if (!yac_file_exists(meta))
        PUT_ERR("  FAIL: autodir: trace_metadata.json not found");
      yac_remove_directory(dir);
      free(dir);
    }
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 3: Stride-based selective writing, stride=2 */
static void utest_stride(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "2", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_stride_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  /* the component is known, so the stride is final: a rank it drops takes
     no event, which is what the stride is for */
  int const selected = ((rank % 2) == 0);
  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if ((h >= 0) != selected)
    PUT_ERR_F("  FAIL: stride=2: rank %d took an event=%d, expected %d",
              rank, (h >= 0), selected);
  if (h >= 0 && yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char path[128];
    for (int r = 0; r < 4; r += 2) {
      snprintf(path, sizeof(path), "tracing_stride_traces/tcomp_r%d.csv", r);
      if (!yac_file_exists(path))
        PUT_ERR("  FAIL: stride=2: even-rank CSV missing");
    }
    for (int r = 1; r < 4; r += 2) {
      snprintf(path, sizeof(path), "tracing_stride_traces/tcomp_r%d.csv", r);
      if (yac_file_exists(path))
        PUT_ERR("  FAIL: stride=2: odd-rank CSV exists (should not)");
    }
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_stride_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 4: Stride=100 (cap to mpi_size=4) */
static void utest_stride_cap(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "100", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_stridecap_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  /* a stride beyond the size of the component leaves its first rank, so
     only that one takes an event */
  int const selected = (rank == 0);
  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if ((h >= 0) != selected)
    PUT_ERR_F("  FAIL: stride=100: rank %d took an event=%d, expected %d",
              rank, (h >= 0), selected);
  if (h >= 0 && yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (!yac_file_exists("tracing_stridecap_traces/tcomp_r0.csv"))
      PUT_ERR("  FAIL: stride_cap: tcomp_r0.csv missing");
    for (int r = 1; r < 4; r++) {
      char path[128];
      snprintf(path, sizeof(path),
        "tracing_stridecap_traces/tcomp_r%d.csv", r);
      if (yac_file_exists(path))
        PUT_ERR("  FAIL: stride_cap: non-rank-0 CSV exists (should not)");
    }
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_stridecap_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 5: Setup-phase event tracing */
static void utest_setup_events(int rank) {
  /* 5a: YAC_PAK_TRACE_SETUP=1 */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_setup_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 64);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  double const t0 = MPI_Wtime();
  double const t1 = MPI_Wtime();
  if (yac_pak_trace_record(pak, "init", "tcomp", NULL, YAC_PAK_EVENT_TYPE_INIT, t0, t1) != 0)
    INC_ERR;

  int h = yac_pak_trace_start_ex(pak,
    "def_comp", "tcomp", NULL, YAC_PAK_EVENT_TYPE_DEF_COMP, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_OFF);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_count_data_lines("tracing_setup_traces/tcomp_r0.csv") != 3)
      PUT_ERR("  FAIL: setup_events: wrong event count (expected 3)");
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_setup_traces");
  MPI_Barrier(MPI_COMM_WORLD);
  /* 5b: YAC_PAK_TRACE_SETUP=0 */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_setup_off_traces", 1);

  pak = yac_pak_new(MPI_COMM_WORLD, 64);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  double const t2 = MPI_Wtime();
  double const t3 = MPI_Wtime();
  if (yac_pak_trace_record(pak, "init", "tcomp", NULL, YAC_PAK_EVENT_TYPE_INIT, t2, t3) == 0)
    PUT_ERR("  FAIL: trace_record should return -1 without YAC_PAK_TRACE_SETUP");

  int h2 = yac_pak_trace_start_ex(pak,
    "def_comp", "tcomp", NULL, YAC_PAK_EVENT_TYPE_DEF_COMP, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_OFF);
  if (h2 >= 0)
    PUT_ERR("  FAIL: level=0 start_ex should return -1 without YAC_PAK_TRACE_SETUP");

  h2 = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h2 < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h2) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_count_data_lines("tracing_setup_off_traces/tcomp_r0.csv") != 1)
      PUT_ERR("  FAIL: setup_off: wrong event count (expected 1 coupling event)");
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_setup_off_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 6: Test flush timer */
static void utest_flush_time_off(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_FLUSH_TIME", "0", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_flushtime_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *path = "tracing_flushtime_traces/tcomp_r0.csv";
    if (utest_file_has_line_prefix(path, "# flush_duration_s=") == 1)
      PUT_ERR("  FAIL: flush_time=0 but flush_duration_s= found in header");
    if (utest_file_has_line_prefix(path, "# yac_pak_version=") != 1)
      PUT_ERR("  FAIL: yac_pak_version= header missing");
    if (utest_file_has_line_prefix(
          path, "# write_mode=buffered_per_rank") != 1)
      PUT_ERR("  FAIL: write_mode= header missing");
    /* the clock reference of a rank is its rank_meta line, whatever write
       mode wrote the file it stands in */
    if (utest_file_has_line_prefix(
          path, "# rank_meta rank=0 wtime_ref=") != 1)
      PUT_ERR("  FAIL: rank_meta header line missing");
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_flushtime_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 7: Open-event buffer growth */
static void utest_open_event_growth(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_opengrowth_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 256);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int handles[33];
  for (int i = 0; i < 33; i++) {
    handles[i] = yac_pak_trace_start_ex(pak,
      "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
      YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
    if (handles[i] < 0) { INC_ERR; }
  }
  for (int i = 0; i < 33; i++) {
    if (handles[i] >= 0 && yac_pak_trace_stop(pak, handles[i]) != 0) { INC_ERR; }
  }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_count_data_lines("tracing_opengrowth_traces/tcomp_r0.csv") != 33)
      PUT_ERR("  FAIL: open_event growth: wrong event count");
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_opengrowth_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 8: level=2 REGION event nested inside a level=1 PUT event. */
static void utest_level2_nested(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "2", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_level2_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 32);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int h_put = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h_put < 0) { INC_ERR; }

  /* nested region event (region name goes in the field column) */
  int h_region = yac_pak_trace_start_ex(pak,
    "target field computation (SpMV)", "tcomp", "tgrid",
    YAC_PAK_EVENT_TYPE_REGION, -1, NULL,
    YAC_PAK_ACTION_UNKNOWN, YAC_PAK_TRACE_LEVEL_REGIONS);
  if (h_region < 0) { INC_ERR; }

  if (h_region >= 0 && yac_pak_trace_stop(pak, h_region) != 0) { INC_ERR; }
  if (h_put >= 0 && yac_pak_trace_stop(pak, h_put) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *path = "tracing_level2_traces/tcomp_r0.csv";
    if (!yac_file_exists(path))
      PUT_ERR("  FAIL: level2_nested: CSV not found");
    if (utest_count_data_lines(path) != 2)
      PUT_ERR("  FAIL: level2_nested: expected 2 events (PUT + REGION)");
    if (utest_csv_has_type(path, "PUT") != 1)
      PUT_ERR("  FAIL: level2_nested: PUT event missing");
    if (utest_csv_has_type(path, "REGION") != 1)
      PUT_ERR("  FAIL: level2_nested: REGION event missing");
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_level2_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 9: level gating. YAC_PAK_TRACE_LEVEL=1 discards level-2 REGION events.
 * YAC_PAK_TRACE_LEVEL=2 accepts both level-1 and level-2 events. */
static void utest_level_filtering(int rank) {
  /* Case A: YAC_PAK_TRACE_LEVEL=1 rejects a level-2 event */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_filter_a_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int h1 = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h1 < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h1) != 0) { INC_ERR; }

  int h2 = yac_pak_trace_start_ex(pak,
    "region", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_REGION, -1, NULL,
    YAC_PAK_ACTION_UNKNOWN, YAC_PAK_TRACE_LEVEL_REGIONS);
  if (h2 != -1)
    PUT_ERR("  FAIL: filter_a: level=2 should return -1 with "
            "YAC_PAK_TRACE_LEVEL=1");

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_count_data_lines("tracing_filter_a_traces/tcomp_r0.csv") != 1)
      PUT_ERR("  FAIL: filter_a: expected exactly 1 event (level=1 PUT only)");
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_filter_a_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  /* Case B: YAC_PAK_TRACE_LEVEL=2 accepts both level-1 and level-2 events */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "2", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_filter_b_traces", 1);

  pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int ha = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (ha < 0) { INC_ERR; }

  int hb = yac_pak_trace_start_ex(pak,
    "region", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_REGION, -1, NULL,
    YAC_PAK_ACTION_UNKNOWN, YAC_PAK_TRACE_LEVEL_REGIONS);
  if (hb < 0)
    PUT_ERR("  FAIL: filter_b: level=2 should succeed with "
            "YAC_PAK_TRACE_LEVEL=2");

  if (hb >= 0 && yac_pak_trace_stop(pak, hb) != 0) { INC_ERR; }
  if (ha >= 0 && yac_pak_trace_stop(pak, ha) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_count_data_lines("tracing_filter_b_traces/tcomp_r0.csv") != 2)
      PUT_ERR("  FAIL: filter_b: expected 2 events (PUT + REGION) with "
              "YAC_PAK_TRACE_LEVEL=2");
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_filter_b_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 10: YAC_PAK_TRACE_LEVEL=0 ("coupling off"): yac_pak_new does
 * not abort, level-1 coupling events are discarded, but level-0 setup events
 * are still recorded when YAC_PAK_TRACE_SETUP=1 (setup-only tracing). */
static void utest_level0_coupling_off(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "0", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_level0_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);
  if (!pak) { INC_ERR; }

  /* a level-1 coupling event must be discarded at LEVEL=0 */
  int h_put = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h_put != -1)
    PUT_ERR("  FAIL: level0: level-1 PUT should not be recorded at LEVEL=0");

  /* a level-0 setup event is still recorded (YAC_PAK_TRACE_SETUP=1) */
  int h_setup =
    yac_pak_trace_start_setup(pak, "yac_enddef", YAC_PAK_EVENT_TYPE_ENDDEF);
  if (h_setup < 0) {
    PUT_ERR("  FAIL: level0: setup event should be recorded with SETUP=1");
  } else if (yac_pak_trace_stop(pak, h_setup) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_level0_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 11: YAC_PAK_TRACE_WRITE_MODE=unbuffered_per_rank, keep a
 *          .open file with the events in progress */
static void utest_write_mode_unbuffered(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "unbuffered_per_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_unbuffered_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);

  MPI_Barrier(MPI_COMM_WORLD);
  if (rank == 0) {
    for (int r = 0; r < 4; r++) {
      char path[128];
      snprintf(path, sizeof(path),
        "tracing_unbuffered_traces/yac_pak_unknown_r%d.csv", r);
      if (!yac_file_exists(path))
        PUT_ERR("  FAIL: unbuffered: trace file not created by yac_pak_new");
      snprintf(path, sizeof(path),
        "tracing_unbuffered_traces/yac_pak_unknown_r%d.open", r);
      if (!yac_file_exists(path))
        PUT_ERR("  FAIL: unbuffered: .open file not created by yac_pak_new");
    }
  }
  MPI_Barrier(MPI_COMM_WORLD);

  /* the component renames the files off the placeholder they were opened
     under, which only this write mode has to do */
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_GET, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h < 0) { INC_ERR; }

  /* while the event runs it is listed in .open, absent from the CSV */
  MPI_Barrier(MPI_COMM_WORLD);
  if (rank == 0) {
    for (int r = 0; r < 4; r++) {
      char csv[128], open[128];
      snprintf(csv, sizeof(csv), "tracing_unbuffered_traces/tcomp_r%d.csv", r);
      snprintf(
        open, sizeof(open), "tracing_unbuffered_traces/tcomp_r%d.open", r);
      if (!yac_file_exists(csv) || !yac_file_exists(open)) {
        PUT_ERR("  FAIL: unbuffered: files not renamed to the component name");
        continue;
      }
      if (utest_count_data_lines(csv) != 0)
        PUT_ERR("  FAIL: unbuffered: unfinished event already in the CSV");
      if (utest_count_data_lines(open) != 1)
        PUT_ERR("  FAIL: unbuffered: event in progress not listed in .open");
      if (utest_csv_has_type(open, "GET") != 1)
        PUT_ERR("  FAIL: unbuffered: .open does not name the stuck operation");
    }
  }
  MPI_Barrier(MPI_COMM_WORLD);

  if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  /* once it ends it is in the CSV, without any flush and gone from .open */
  MPI_Barrier(MPI_COMM_WORLD);
  if (rank == 0) {
    if (utest_count_data_lines("tracing_unbuffered_traces/tcomp_r0.csv") != 1)
      PUT_ERR("  FAIL: unbuffered: finished event not written immediately");
    if (utest_count_data_lines("tracing_unbuffered_traces/tcomp_r0.open") != 0)
      PUT_ERR("  FAIL: unbuffered: finished event still listed in .open");
  }
  MPI_Barrier(MPI_COMM_WORLD);

  if (yac_pak_flush_trace(pak) != 0)
    PUT_ERR("  FAIL: unbuffered: flush_trace reported an error");

  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *csv = "tracing_unbuffered_traces/tcomp_r0.csv";
    if (utest_count_data_lines(csv) != 1)
      PUT_ERR("  FAIL: unbuffered: event rows changed by flush/delete");
    if (yac_file_exists("tracing_unbuffered_traces/tcomp_r0.open"))
      PUT_ERR("  FAIL: unbuffered: .open file not removed on clean shutdown");
    if (!yac_file_exists("tracing_unbuffered_traces/trace_metadata.json"))
      PUT_ERR("  FAIL: unbuffered: trace_metadata.json missing");
  }

  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_unbuffered_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 12: the unbuffered write mode also covers yac_pak_trace_record, which
 *          records an already-finished event (used for yac_init) */
static void utest_write_mode_unbuffered_record(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "unbuffered_per_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_unbuffered_record_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  if (yac_pak_trace_record(
        pak, "yac_init", "tcomp", NULL,
        YAC_PAK_EVENT_TYPE_INIT, 1.0, 2.0) != 0)
    PUT_ERR("  FAIL: unbuffered record: trace_record reported an error");

  /* the row is on disk without any flush and the files carry the
   * component name that trace_record supplied */
  MPI_Barrier(MPI_COMM_WORLD);
  if (rank == 0) {
    char const *csv = "tracing_unbuffered_record_traces/tcomp_r0.csv";
    if (!yac_file_exists(csv)) {
      PUT_ERR("  FAIL: unbuffered record: files not renamed by trace_record");
    } else {
      if (utest_count_data_lines(csv) != 1)
        PUT_ERR("  FAIL: unbuffered record: event not written immediately");
      if (utest_csv_has_type(csv, "INIT") != 1)
        PUT_ERR("  FAIL: unbuffered record: INIT event missing");
    }
  }
  MPI_Barrier(MPI_COMM_WORLD);

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_unbuffered_record_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 13: YAC_PAK_TRACE_VERBOSE=1 prints the progress messages to stderr
 *          and leaves the trace itself unchanged */
static void utest_verbose(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_VERBOSE", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_verbose_traces", 1);

  /* capture stderr on rank 0 (only rank that reports it) */
  int saved_stderr = -1;
  if (rank == 0) {
    yac_pak_file_flush(stderr, "stderr");
    saved_stderr = dup(fileno(stderr));
    int const dup_error = (saved_stderr < 0) ? errno : 0;
    YAC_ASSERT_F(
      saved_stderr >= 0, "could not duplicate stderr: %s",
      strerror(dup_error));
    if (!freopen("tracing_verbose_stderr.txt", "w", stderr))
      PUT_ERR("  FAIL: verbose: could not redirect stderr");
  }

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  yac_pak_delete(pak);

  if (rank == 0) {
    yac_pak_file_flush(stderr, "stderr");
    int const dup2_error =
      (dup2(saved_stderr, fileno(stderr)) < 0) ? errno : 0;
    YAC_ASSERT_F(
      !dup2_error, "could not restore stderr: %s", strerror(dup2_error));
    int const close_error = close(saved_stderr) ? errno : 0;
    YAC_ASSERT_F(
      !close_error, "could not close the stderr duplicate: %s",
      strerror(close_error));
  }
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_file_contains(
          "tracing_verbose_stderr.txt", "YAC PAK trace: writing to") != 1)
      PUT_ERR("  FAIL: verbose: trace directory message missing");
    if (utest_file_contains(
          "tracing_verbose_stderr.txt", "Writing per-rank traces") != 1)
      PUT_ERR("  FAIL: verbose: flush message missing");
    /* the trace itself is unaffected by the flag */
    if (utest_count_data_lines("tracing_verbose_traces/tcomp_r0.csv") != 1)
      PUT_ERR("  FAIL: verbose: event row missing");
    yac_pak_file_remove("tracing_verbose_stderr.txt", 0);
  }

  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_verbose_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  /* The closing message only exists in the unbuffered write mode, where the
   * trace file is closed at the end instead of being written at flush */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_VERBOSE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "unbuffered_per_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_verbose_unbuffered_traces", 1);

  if (rank == 0) {
    yac_pak_file_flush(stderr, "stderr");
    saved_stderr = dup(fileno(stderr));
    int const dup_error = (saved_stderr < 0) ? errno : 0;
    YAC_ASSERT_F(
      saved_stderr >= 0, "could not duplicate stderr: %s",
      strerror(dup_error));
    if (!freopen("tracing_verbose_unbuffered_stderr.txt", "w", stderr))
      PUT_ERR("  FAIL: verbose: could not redirect stderr");
  }

  pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);
  h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }
  yac_pak_delete(pak);

  if (rank == 0) {
    yac_pak_file_flush(stderr, "stderr");
    int const dup2_error =
      (dup2(saved_stderr, fileno(stderr)) < 0) ? errno : 0;
    YAC_ASSERT_F(
      !dup2_error, "could not restore stderr: %s", strerror(dup2_error));
    int const close_error = close(saved_stderr) ? errno : 0;
    YAC_ASSERT_F(
      !close_error, "could not close the stderr duplicate: %s",
      strerror(close_error));
  }
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_file_contains(
          "tracing_verbose_unbuffered_stderr.txt",
          "per-rank traces written") != 1)
      PUT_ERR("  FAIL: verbose: closing message missing in unbuffered mode");
    yac_pak_file_remove("tracing_verbose_unbuffered_stderr.txt", 0);
  }

  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_verbose_unbuffered_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 14: YAC_PAK_TRACE_WRITE_MODE=unbuffered_per_rank with
            YAC_PAK_TRACE_STRIDE,
            a rank that does not write records nothing at all */
static void utest_write_mode_unbuffered_stride(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "2", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "unbuffered_per_rank", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "2", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_unbuffered_stride_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "tcomp", rank, 4);

  int const is_writer = (rank % 2 == 0);

  if ((yac_pak_region_trace_is_enabled(
         pak, YAC_PAK_TRACE_LEVEL_REGIONS) != 0) != is_writer)
    PUT_ERR("  FAIL: unbuffered+stride: wrong region tracing state for rank");

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (is_writer) {
    if (h < 0) {
      PUT_ERR("  FAIL: unbuffered+stride: writer refused an event");
    }
    else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }
  } else {
    if (h >= 0)
      PUT_ERR("  FAIL: unbuffered+stride: non-writer accepted an event");
    /* stopping a refused event must stay harmless */
    if (yac_pak_trace_stop(pak, h) != -1)
      PUT_ERR("  FAIL: unbuffered+stride: trace_stop of a refused event");
  }

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    for (int r = 0; r < 4; r++) {
      char csv[128], open[128];
      snprintf(csv, sizeof(csv),
        "tracing_unbuffered_stride_traces/tcomp_r%d.csv", r);
      snprintf(open, sizeof(open),
        "tracing_unbuffered_stride_traces/tcomp_r%d.open", r);
      if (r % 2 == 0) {
        if (!yac_file_exists(csv)) {
          PUT_ERR("  FAIL: unbuffered+stride: writer has no trace file");
        } else if (utest_count_data_lines(csv) != 1) {
          PUT_ERR("  FAIL: unbuffered+stride: writer row missing");
        }
      } else {
        if (yac_file_exists(csv) || yac_file_exists(open))
          PUT_ERR("  FAIL: unbuffered+stride: non-writer wrote a file");
      }
    }
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory("tracing_unbuffered_stride_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 15: the mode names of YAC PAK 0.2.0 are aliases of the current ones,
 *          and a trace is labelled with the current name whichever of the two
 *          selected the mode. The alias of the third mode is covered by
 *          test_yac_pak_collective_output. */
static void utest_write_mode_aliases(int rank) {
  struct {
    char const *alias;
    char const *mode;
    char const *dir;
    int has_open_file;
  } const cases[] =
    {{.alias = "at_finalize",
      .mode = "buffered_per_rank",
      .dir = "tracing_alias_at_finalize_traces",
      .has_open_file = 0},
     {.alias = "instant",
      .mode = "unbuffered_per_rank",
      .dir = "tracing_alias_instant_traces",
      .has_open_file = 1}};
  size_t const num_cases = sizeof(cases) / sizeof(cases[0]);

  for (size_t i = 0; i < num_cases; ++i) {
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_WRITE_MODE", cases[i].alias, 1);
    setenv("YAC_PAK_TRACE_DIR", cases[i].dir, 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
    yac_pak_set_component(pak, "tcomp", rank, 4);

    int h = yac_pak_trace_start_ex(pak,
      "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
      YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
    if (h < 0) { INC_ERR; }
    else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

    /* the .open file tells the two modes apart, so that a mistake in the
     * alias table cannot pass by writing the same header from the wrong
     * mode */
    char path[256];
    if (rank == 0) {
      snprintf(path, sizeof(path), "%s/tcomp_r0.open", cases[i].dir);
      if (yac_file_exists(path) != cases[i].has_open_file)
        PUT_ERR("  FAIL: alias: selected the wrong mode");
    }
    MPI_Barrier(MPI_COMM_WORLD);

    yac_pak_delete(pak);
    MPI_Barrier(MPI_COMM_WORLD);

    if (rank == 0) {
      char header[64];
      snprintf(header, sizeof(header), "# write_mode=%s", cases[i].mode);
      snprintf(path, sizeof(path), "%s/tcomp_r0.csv", cases[i].dir);
      if (utest_file_has_line_prefix(path, header) != 1)
        PUT_ERR("  FAIL: alias: trace not labelled with the current name");
    }

    utest_clear_trace_env();
    if ((rank == 0) && yac_file_exists(cases[i].dir))
      yac_remove_directory(cases[i].dir);
    MPI_Barrier(MPI_COMM_WORLD);
  }
}

/* Test 16: with a stride, a buffered mode reports "recording" until
   yac_pak_set_component and only then applies the stride.

   The stride counts within the component, so before yac_pak_set_component a
   rank cannot know whether it writes: the permutation below makes the
   communicator stride and the component stride disagree on every one of the
   four ranks. A rank the component stride selects therefore has to have kept
   what it recorded during setup, and a rank it drops has to stop recording
   at that point instead of buffering for the rest of the run.

   comp_rank = (rank + 1) % 4 with stride 2:
     rank 0 -> comp 1: selected by the communicator stride, dropped
     rank 1 -> comp 2: dropped by the communicator stride, selected
     rank 2 -> comp 3: selected by the communicator stride, dropped
     rank 3 -> comp 0: dropped by the communicator stride, selected */
static void utest_stride_gating_mode(
  int rank, char const *write_mode, char const *dir, int check_files) {

  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "2", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", write_mode, 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);

  /* before the component the answer is not settled, so every rank records,
     the two the communicator stride drops included */
  if (!yac_pak_region_trace_is_enabled(pak, YAC_PAK_TRACE_LEVEL_COUPLING))
    PUT_ERR_F("  FAIL: %s: not recording before the component", write_mode);

  /* no component name on this one, so that yac_pak_set_component below is
     still the first to name one */
  int h = yac_pak_trace_start_ex(pak,
    "pre", NULL, NULL, YAC_PAK_EVENT_TYPE_PUT, -1, NULL, YAC_PAK_ACTION_NONE,
    YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h < 0) {
    PUT_ERR_F("  FAIL: %s: pre-component event refused", write_mode);
  } else if (yac_pak_trace_stop(pak, h) != 0) {
    PUT_ERR_F("  FAIL: %s: pre-component event not stopped", write_mode);
  }

  int const comp_rank = (rank + 1) % 4;
  int const selected = ((comp_rank % 2) == 0);
  yac_pak_set_component(pak, "cstride", comp_rank, 4);

  /* the basis is final now, so the stride decides */
  int const enabled =
    (yac_pak_region_trace_is_enabled(pak, YAC_PAK_TRACE_LEVEL_COUPLING) != 0);
  if (enabled != selected)
    PUT_ERR_F(
      "  FAIL: %s: rank %d reports recording=%d after the component,"
      " expected %d", write_mode, rank, enabled, selected);

  int h2 = yac_pak_trace_start_ex(pak,
    "post", "cstride", NULL, YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if ((h2 >= 0) != selected)
    PUT_ERR_F(
      "  FAIL: %s: rank %d took a post-component event=%d, expected %d",
      write_mode, rank, (h2 >= 0), selected);
  if (h2 >= 0 && yac_pak_trace_stop(pak, h2) != 0)
    PUT_ERR_F("  FAIL: %s: post-component event not stopped", write_mode);

  /* the collective flush of buffered_per_io_rank has to be entered by the
     dropped ranks too; if it were not, this would hang instead of fail */
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (check_files && (rank == 0)) {
    char path[256];
    for (int r = 0; r < 4; ++r) {
      int const r_selected = ((((r + 1) % 4) % 2) == 0);
      snprintf(path, sizeof(path), "%s/cstride_r%d.csv", dir, r);
      if (!r_selected) {
        if (yac_file_exists(path))
          PUT_ERR_F("  FAIL: %s: rank %d writes although dropped",
                    write_mode, r);
        continue;
      }
      if (!yac_file_exists(path)) {
        PUT_ERR_F("  FAIL: %s: rank %d writes no file although selected",
                  write_mode, r);
        continue;
      }
      /* both events, so the one from before the component survived */
      int const rows = utest_count_data_lines(path);
      if (rows != 2)
        PUT_ERR_F(
          "  FAIL: %s: rank %d has %d rows, expected the pre- and the"
          " post-component event", write_mode, r, rows);
    }
  }

  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory(dir);
  MPI_Barrier(MPI_COMM_WORLD);
}

static void utest_stride_gating(int rank) {
  utest_stride_gating_mode(
    rank, "buffered_per_rank", "tracing_gate_buffered", 1);
  /* the per-io-rank files hold several ranks each and are checked in
     test_yac_pak_collective_output; what matters here is that the mode
     answers the same way and that its collective flush still completes */
  utest_stride_gating_mode(
    rank, "buffered_per_io_rank", "tracing_gate_io", 0);
}

/* Test 17: what rank 0 writes trace_metadata.json for, in
   buffered_per_rank.

   The metadata describes the run, not the rows of rank 0, so a stride that
   drops rank 0 must not take it away. A second flush that recorded nothing
   must on the other hand leave it as the first one wrote it, timings
   included, rather than replace it with one that has none. */
static void utest_metadata_independence(int rank) {
  char const *dir = "tracing_meta_indep_traces";
  char const *path = "tracing_meta_indep_traces/trace_metadata.json";

  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  /* comp rank 1 for comm rank 0, so the stride drops the very rank that
     writes the metadata */
  setenv("YAC_PAK_TRACE_STRIDE", "2", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);
  yac_pak_set_component(pak, "cmeta", (rank + 1) % 4, 4);

  int h = yac_pak_trace_start_ex(pak,
    "field", "cmeta", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
    YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
  if (h >= 0 && yac_pak_trace_stop(pak, h) != 0) INC_ERR;

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    /* rank 0 is dropped by the stride here, so it has no trace file of its
       own, and the metadata has to be there all the same */
    if (yac_file_exists("tracing_meta_indep_traces/cmeta_r0.csv"))
      PUT_ERR("  FAIL: metadata: dropped rank 0 wrote a trace file");
    if (!yac_file_exists(path)) {
      PUT_ERR("  FAIL: metadata: missing although the run wrote a trace");
    } else if (
      !utest_file_contains(path, "\"write_mode\": \"buffered_per_rank\"")) {
      PUT_ERR("  FAIL: metadata: does not describe the run");
    }
  }
  MPI_Barrier(MPI_COMM_WORLD);

  /* a second flush with nothing recorded since must not touch it */
  long size_before = -1;
  if (rank == 0) {
    FILE *f = fopen(path, "r");
    if (f) {
      int const seek_error = fseek(f, 0, SEEK_END) ? errno : 0;
      YAC_ASSERT_F(
        !seek_error, "could not seek in '%s': %s", path,
        strerror(seek_error));
      size_before = yac_pak_file_tell(f, path);
      yac_pak_file_close(f, path);
    }
  }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    FILE *f = fopen(path, "r");
    long size_after = -1;
    if (f) {
      int const seek_error = fseek(f, 0, SEEK_END) ? errno : 0;
      YAC_ASSERT_F(
        !seek_error, "could not seek in '%s': %s", path,
        strerror(seek_error));
      size_after = yac_pak_file_tell(f, path);
      yac_pak_file_close(f, path);
    }
    if (size_after != size_before)
      PUT_ERR_F(
        "  FAIL: metadata: an empty flush rewrote it (%ld -> %ld bytes)",
        size_before, size_after);
  }

  yac_pak_delete(pak);
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory(dir);
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 18: an event that is open across yac_pak_set_component on a rank the
   stride drops.

   A buffered writer releases its buffer there, having learnt that this rank
   never writes. The DEF_COMP event of yac_cdef_comp is open across that
   call, so its stop reaches a writer that has just let go of everything and
   has to drop the event rather than allocate the buffer again. The ranks
   the stride keeps must see none of this: their event is recorded at the
   stop like any other. */
static void utest_open_event_across_component(
  int rank, char const *write_mode, char const *dir, int check_files) {

  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "2", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", write_mode, 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD, 16);

  /* opened before the component is known, as yac_cdef_comp does it */
  int h = yac_pak_trace_start_setup(
    pak, "yac_def_comp", YAC_PAK_EVENT_TYPE_DEF_COMP);
  if (h < 0)
    PUT_ERR_F("  FAIL: %s: setup event refused before the component",
              write_mode);

  int const comp_rank = (rank + 1) % 4;
  yac_pak_set_component(pak, "cacross", comp_rank, 4);

  /* the stop has to succeed on every rank, whether or not the writer just
     dropped what it held */
  if (h >= 0 && yac_pak_trace_stop(pak, h) != 0)
    PUT_ERR_F("  FAIL: %s: rank %d could not stop the event it opened"
              " before the component", write_mode, rank);

  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    /* rank 0 is dropped here, so this also says that releasing the buffer
       leaves the metadata of the run alone */
    char path[256];
    snprintf(path, sizeof(path), "%s/trace_metadata.json", dir);
    if (!yac_file_exists(path))
      PUT_ERR_F("  FAIL: %s: no metadata although the run recorded events",
                write_mode);

    if (check_files) {
      for (int r = 0; r < 4; ++r) {
        int const r_selected = ((((r + 1) % 4) % 2) == 0);
        snprintf(path, sizeof(path), "%s/cacross_r%d.csv", dir, r);
        if (!r_selected) {
          if (yac_file_exists(path))
            PUT_ERR_F("  FAIL: %s: dropped rank %d wrote a file",
                      write_mode, r);
        } else if (!yac_file_exists(path)) {
          PUT_ERR_F("  FAIL: %s: selected rank %d wrote no file",
                    write_mode, r);
        } else if (utest_count_data_lines(path) != 1) {
          PUT_ERR_F(
            "  FAIL: %s: selected rank %d has %d rows, expected the event"
            " it opened before the component", write_mode, r,
            utest_count_data_lines(path));
        }
      }
    }
  }
  utest_clear_trace_env();
  if (rank == 0) yac_remove_directory(dir);
  MPI_Barrier(MPI_COMM_WORLD);
}

static void utest_open_event_across_component_modes(int rank) {
  utest_open_event_across_component(
    rank, "buffered_per_rank", "tracing_across_buffered", 1);
  utest_open_event_across_component(
    rank, "buffered_per_io_rank", "tracing_across_io", 0);
}

int main(void) {
  MPI_Init(NULL, NULL);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (size != 4) {
    fputs("Wrong number of processes (must be 4)", stderr);
    MPI_Finalize();
    return EXIT_FAILURE;
  }

  utest_multirank_basic(rank);
  utest_autodir(rank);
  utest_stride(rank);
  utest_stride_cap(rank);
  utest_setup_events(rank);
  utest_flush_time_off(rank);
  utest_open_event_growth(rank);
  utest_level2_nested(rank);
  utest_level_filtering(rank);
  utest_level0_coupling_off(rank);
  utest_write_mode_unbuffered(rank);
  utest_write_mode_unbuffered_record(rank);
  utest_verbose(rank);
  utest_write_mode_unbuffered_stride(rank);
  utest_write_mode_aliases(rank);
  utest_stride_gating(rank);
  utest_metadata_independence(rank);
  utest_open_event_across_component_modes(rank);

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
