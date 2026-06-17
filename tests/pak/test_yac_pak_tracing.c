// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <mpi.h>

#include "tests.h"
#include "yac_pak.h"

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
 */

static void remove_dir(char const *path) {
  char cmd[512];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", path);
  system(cmd);
}

static int file_exists(char const *path) {
  return access(path, F_OK) == 0;
}

static int count_data_lines(char const *path) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  int count = 0;
  char line[1024];
  while (fgets(line, sizeof(line), f)) {
    if (line[0] != '#' && line[0] != '\n' && line[0] != '\r')
      count++;
  }
  fclose(f);
  return (count > 0) ? count - 1 : 0;
}

static int check_csv_rank_column(char const *path, int expected_rank) {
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
  fclose(f);
  return ok ? 0 : -1;
}

static int file_has_line_prefix(char const *path, char const *prefix) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  size_t const plen = strlen(prefix);
  char line[1024];
  int found = 0;
  while (fgets(line, sizeof(line), f)) {
    if (strncmp(line, prefix, plen) == 0) { found = 1; break; }
  }
  fclose(f);
  return found;
}

static int file_contains_string(char const *path, char const *needle) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  char line[1024];
  int found = 0;
  while (fgets(line, sizeof(line), f)) {
    if (strstr(line, needle)) { found = 1; break; }
  }
  fclose(f);
  return found;
}

static char *find_dir_with_affixes(char const *prefix, char const *suffix) {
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
  closedir(d);
  return result;
}

/* Test 1: Verify per-rank CSV and trace_metadata.json */
static void test_multirank_basic(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_basic_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD);
  yac_pak_enable_trace(pak, 64);

  int const n_events = 2 * rank + 2;
  for (int i = 0; i < n_events; i++) {
    int h = yac_pak_trace_start_ex(pak,
      "field_a", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL, 0, 1);
    if (h < 0) { INC_ERR; continue; }
    if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }
  }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    for (int r = 0; r < 4; r++) {
      char path[128];
      snprintf(path, sizeof(path), "tracing_basic_traces/tcomp_r%d.csv", r);
      if (!file_exists(path)) { PUT_ERR("  FAIL: per-rank CSV not found"); continue; }
      if (count_data_lines(path) != 2 * r + 2)
        PUT_ERR("  FAIL: wrong event count in per-rank CSV");
      if (check_csv_rank_column(path, r) != 0)
        PUT_ERR("  FAIL: wrong rank value in rank column");
    }
    if (file_has_line_prefix(
          "tracing_basic_traces/tcomp_r0.csv", "# flush_duration_s=") != 1)
      PUT_ERR("  FAIL: flush_duration_s= header missing (default=1)");
    char const *meta = "tracing_basic_traces/trace_metadata.json";
    if (!file_exists(meta)) {
      PUT_ERR("  FAIL: trace_metadata.json not found");
    } else {
      if (file_contains_string(meta, "\"mpi_size\": 4") != 1)
        PUT_ERR("  FAIL: trace_metadata.json missing \"mpi_size\": 4");
      if (file_contains_string(
            meta,
            "\"yac_pak_version\": \"v" YAC_PAK_VERSION_STRING "\"") != 1)
        PUT_ERR("  FAIL: trace_metadata.json missing yac_pak_version");
    }
  }

  yac_pak_delete(pak);
  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  unsetenv("YAC_PAK_TRACE_DIR");
  if (rank == 0) remove_dir("tracing_basic_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 2: Auto-generated output directory name */
static void test_autodir(int rank) {
  if (rank == 0) {
    char *old;
    while ((old = find_dir_with_affixes(
              "traces_", "_N4_v" YAC_PAK_VERSION_STRING)) != NULL) {
      remove_dir(old);
      free(old);
    }
  }
  MPI_Barrier(MPI_COMM_WORLD);

  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  unsetenv("YAC_PAK_TRACE_DIR");

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD);
  yac_pak_enable_trace(pak, 16);

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL, 0, 1);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char *dir = find_dir_with_affixes(
      "traces_", "_N4_v" YAC_PAK_VERSION_STRING);
    if (!dir) {
      PUT_ERR("  FAIL: auto-generated trace dir not found");
    } else {
      for (int r = 0; r < 4; r++) {
        char path[512];
        snprintf(path, sizeof(path), "%s/tcomp_r%d.csv", dir, r);
        if (!file_exists(path))
          PUT_ERR("  FAIL: per-rank CSV not found in auto-generated dir");
      }
      char meta[512];
      snprintf(meta, sizeof(meta), "%s/trace_metadata.json", dir);
      if (!file_exists(meta))
        PUT_ERR("  FAIL: autodir: trace_metadata.json not found");
      remove_dir(dir);
      free(dir);
    }
  }

  yac_pak_delete(pak);
  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 3: Stride-based selective writing, stride=2 */
static void test_stride(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "2", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_stride_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD);
  yac_pak_enable_trace(pak, 16);

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL, 0, 1);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char path[128];
    for (int r = 0; r < 4; r += 2) {
      snprintf(path, sizeof(path), "tracing_stride_traces/tcomp_r%d.csv", r);
      if (!file_exists(path))
        PUT_ERR("  FAIL: stride=2: even-rank CSV missing");
    }
    for (int r = 1; r < 4; r += 2) {
      snprintf(path, sizeof(path), "tracing_stride_traces/tcomp_r%d.csv", r);
      if (file_exists(path))
        PUT_ERR("  FAIL: stride=2: odd-rank CSV exists (should not)");
    }
  }

  yac_pak_delete(pak);
  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  unsetenv("YAC_PAK_TRACE_STRIDE");
  unsetenv("YAC_PAK_TRACE_DIR");
  if (rank == 0) remove_dir("tracing_stride_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 4: Stride=100 (cap to mpi_size=4) */
static void test_stride_cap(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "100", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_stridecap_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD);
  yac_pak_enable_trace(pak, 16);

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL, 0, 1);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (!file_exists("tracing_stridecap_traces/tcomp_r0.csv"))
      PUT_ERR("  FAIL: stride_cap: tcomp_r0.csv missing");
    for (int r = 1; r < 4; r++) {
      char path[128];
      snprintf(path, sizeof(path),
        "tracing_stridecap_traces/tcomp_r%d.csv", r);
      if (file_exists(path))
        PUT_ERR("  FAIL: stride_cap: non-rank-0 CSV exists (should not)");
    }
  }

  yac_pak_delete(pak);
  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  unsetenv("YAC_PAK_TRACE_STRIDE");
  unsetenv("YAC_PAK_TRACE_DIR");
  if (rank == 0) remove_dir("tracing_stridecap_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 5: Setup-phase event tracing */
static void test_setup_events(int rank) {
  /* 5a: YAC_PAK_TRACE_SETUP=1 */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_setup_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD);
  yac_pak_enable_trace(pak, 64);

  double const t0 = MPI_Wtime();
  double const t1 = MPI_Wtime();
  if (yac_pak_trace_record(pak, "init", "tcomp", NULL, YAC_PAK_EVENT_TYPE_INIT, t0, t1) != 0)
    INC_ERR;

  int h = yac_pak_trace_start_ex(pak,
    "def_comp", "tcomp", NULL, YAC_PAK_EVENT_TYPE_DEF_COMP, -1, NULL, 0, 0);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL, 0, 1);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (count_data_lines("tracing_setup_traces/tcomp_r0.csv") != 3)
      PUT_ERR("  FAIL: setup_events: wrong event count (expected 3)");
  }

  yac_pak_delete(pak);
  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  unsetenv("YAC_PAK_TRACE_SETUP");
  unsetenv("YAC_PAK_TRACE_DIR");
  if (rank == 0) remove_dir("tracing_setup_traces");
  MPI_Barrier(MPI_COMM_WORLD);
  /* 5b: YAC_PAK_TRACE_SETUP=0 */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_setup_off_traces", 1);

  pak = yac_pak_new(MPI_COMM_WORLD);
  yac_pak_enable_trace(pak, 64);

  double const t2 = MPI_Wtime();
  double const t3 = MPI_Wtime();
  if (yac_pak_trace_record(pak, "init", "tcomp", NULL, YAC_PAK_EVENT_TYPE_INIT, t2, t3) == 0)
    PUT_ERR("  FAIL: trace_record should return -1 without YAC_PAK_TRACE_SETUP");

  int h2 = yac_pak_trace_start_ex(pak,
    "def_comp", "tcomp", NULL, YAC_PAK_EVENT_TYPE_DEF_COMP, -1, NULL, 0, 0);
  if (h2 >= 0)
    PUT_ERR("  FAIL: level=0 start_ex should return -1 without YAC_PAK_TRACE_SETUP");

  h2 = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL, 0, 1);
  if (h2 < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h2) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (count_data_lines("tracing_setup_off_traces/tcomp_r0.csv") != 1)
      PUT_ERR("  FAIL: setup_off: wrong event count (expected 1 coupling event)");
  }

  yac_pak_delete(pak);
  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  unsetenv("YAC_PAK_TRACE_DIR");
  if (rank == 0) remove_dir("tracing_setup_off_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 6: Test flush timer */
static void test_flush_time_off(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_FLUSH_TIME", "0", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_flushtime_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD);
  yac_pak_enable_trace(pak, 16);

  int h = yac_pak_trace_start_ex(pak,
    "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL, 0, 1);
  if (h < 0) { INC_ERR; }
  else if (yac_pak_trace_stop(pak, h) != 0) { INC_ERR; }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *path = "tracing_flushtime_traces/tcomp_r0.csv";
    if (file_has_line_prefix(path, "# flush_duration_s=") == 1)
      PUT_ERR("  FAIL: flush_time=0 but flush_duration_s= found in header");
    if (file_has_line_prefix(path, "# yac_pak_version=") != 1)
      PUT_ERR("  FAIL: yac_pak_version= header missing");
    if (file_has_line_prefix(path, "# wtime_ref=") != 1)
      PUT_ERR("  FAIL: wtime_ref= header missing");
    if (file_has_line_prefix(path, "# epoch_ref=") != 1)
      PUT_ERR("  FAIL: epoch_ref= header missing");
  }

  yac_pak_delete(pak);
  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  unsetenv("YAC_PAK_TRACE_FLUSH_TIME");
  unsetenv("YAC_PAK_TRACE_DIR");
  if (rank == 0) remove_dir("tracing_flushtime_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 7: Open-event buffer growth */
static void test_open_event_growth(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "tracing_opengrowth_traces", 1);

  struct yac_pak *pak = yac_pak_new(MPI_COMM_WORLD);
  yac_pak_enable_trace(pak, 256);

  int handles[33];
  for (int i = 0; i < 33; i++) {
    handles[i] = yac_pak_trace_start_ex(pak,
      "field", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL, 0, 1);
    if (handles[i] < 0) { INC_ERR; }
  }
  for (int i = 0; i < 33; i++) {
    if (handles[i] >= 0 && yac_pak_trace_stop(pak, handles[i]) != 0) { INC_ERR; }
  }

  yac_pak_flush_trace(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (count_data_lines("tracing_opengrowth_traces/tcomp_r0.csv") != 33)
      PUT_ERR("  FAIL: open_event growth: wrong event count");
  }

  yac_pak_delete(pak);
  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  unsetenv("YAC_PAK_TRACE_DIR");
  if (rank == 0) remove_dir("tracing_opengrowth_traces");
  MPI_Barrier(MPI_COMM_WORLD);
}

int main(void) {
  MPI_Init(NULL, NULL);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (size != 4) {
    fputs("Wrong number of processes (must be 4)\n", stderr);
    MPI_Finalize();
    return EXIT_FAILURE;
  }

  test_multirank_basic(rank);
  test_autodir(rank);
  test_stride(rank);
  test_stride_cap(rank);
  test_setup_events(rank);
  test_flush_time_off(rank);
  test_open_event_growth(rank);

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
