// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <mpi.h>
#include "io_utils.h"

#include "tests.h"
#include "yac_pak_file.h"
#include "yac.h"
#include "test_yac_pak_common.h"

/** \file test_yac_pak_mci_component.c
 *  \test
 * How the component of a process determines its trace output: the file name
 * comes from the component name, and YAC_PAK_TRACE_STRIDE selects the writing
 * ranks within the component. Both are only known at yac_cdef_comp.
 * Must be run with 4 MPI ranks.
 *
 * Tests 1-3 put "atm" on rank 0 and "ocn" on ranks 1-3. The sizes differ on
 * purpose: with equal sizes the selection within the communicator and within
 * the component coincide.
 *
 * Tests:
 * 1. YAC_PAK_TRACE_STRIDE=2: only the ranks selected within their component
 *    write and both write modes agree.
 * 2. YAC_PAK_TRACE_STRIDE=1: nothing is filtered out.
 * 3. Setup-only traces (YAC_PAK_TRACE_LEVEL=0) are named after the component,
 *    although no coupling event carries a component name.
 * 4. A process defining two components of equal size picks the same one on
 *    all ranks, independent of the order it defined them in.
 * 5. A process defining a subcomponent is attributed to the larger one.
 */

#define YAC_RAD (0.01745329251994329576923690768489)

static int utest_has_line(char const *path, char const *prefix) {
  FILE *f = fopen(path, "r");
  if (!f) return 0;
  size_t const plen = strlen(prefix);
  char line[1024];
  int found = 0;
  while (fgets(line, sizeof(line), f)) {
    if (strncmp(line, prefix, plen) == 0) { found = 1; break; }
  }
  yac_pak_file_close(f, path);
  return found;
}

/* Does any line of the file contain `needle`? */
static int utest_line_contains(char const *path, char const *needle) {
  FILE *f = fopen(path, "r");
  if (!f) return 0;
  char line[1024];
  int found = 0;
  while (fgets(line, sizeof(line), f)) {
    if (strstr(line, needle)) { found = 1; break; }
  }
  yac_pak_file_close(f, path);
  return found;
}

static void utest_run_round(int rank) {
  int const is_atm = (rank == 0);
  char const *comp_name = is_atm ? "atm" : "ocn";
  char const *grid_name = is_atm ? "atm_grid" : "ocn_grid";

  int yac_id = -1;
  yac_cinit_comm_instance(MPI_COMM_WORLD, &yac_id);
  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
  yac_cdef_datetime_instance(
    yac_id, "2000-01-01T00:00:00", "2000-01-01T01:00:00");

  int comp_id;
  yac_cdef_comp_instance(yac_id, comp_name, &comp_id);

  int grid_id;
  yac_cdef_grid_reg2d(
    grid_name, (int[2]){3, 3}, (int[2]){0, 0},
    (double[]){0 * YAC_RAD, 1 * YAC_RAD, 2 * YAC_RAD},
    (double[]){0 * YAC_RAD, 1 * YAC_RAD, 2 * YAC_RAD},
    &grid_id);

  int point_id;
  yac_cdef_points_reg2d(
    grid_id, (int[2]){3, 3}, YAC_LOCATION_CORNER,
    (double[]){0 * YAC_RAD, 1 * YAC_RAD, 2 * YAC_RAD},
    (double[]){0 * YAC_RAD, 1 * YAC_RAD, 2 * YAC_RAD},
    &point_id);

  int field_id;
  yac_cdef_field(
    "heat_flux", comp_id, &point_id, 1, 1,
    "1", YAC_TIME_UNIT_SECOND, &field_id);

  yac_csync_def_instance(yac_id);
  yac_cenddef_instance(yac_id);
  yac_cfinalize_instance(yac_id);
}

/* Similar to utest_run_round, but this process defines several components.
 * The field is defined on the first one, which is not the one the trace
 * be attributed to. */
static void utest_run_round_multi(
  int rank, char const * const *comp_names, int num_comps) {

  int yac_id = -1;
  yac_cinit_comm_instance(MPI_COMM_WORLD, &yac_id);
  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
  yac_cdef_datetime_instance(
    yac_id, "2000-01-01T00:00:00", "2000-01-01T01:00:00");

  int comp_ids[2] = {-1, -1};
  yac_cdef_comps_instance(
    yac_id, (char const **)comp_names, num_comps, comp_ids);

  char grid_name[32];
  snprintf(grid_name, sizeof(grid_name), "grid_r%d", rank);
  int grid_id;
  yac_cdef_grid_reg2d(
    grid_name, (int[2]){3, 3}, (int[2]){0, 0},
    (double[]){0 * YAC_RAD, 1 * YAC_RAD, 2 * YAC_RAD},
    (double[]){0 * YAC_RAD, 1 * YAC_RAD, 2 * YAC_RAD},
    &grid_id);

  int point_id;
  yac_cdef_points_reg2d(
    grid_id, (int[2]){3, 3}, YAC_LOCATION_CORNER,
    (double[]){0 * YAC_RAD, 1 * YAC_RAD, 2 * YAC_RAD},
    (double[]){0 * YAC_RAD, 1 * YAC_RAD, 2 * YAC_RAD},
    &point_id);

  int field_id;
  yac_cdef_field(
    "heat_flux", comp_ids[0], &point_id, 1, 1,
    "1", YAC_TIME_UNIT_SECOND, &field_id);

  yac_csync_def_instance(yac_id);
  yac_cenddef_instance(yac_id);
  yac_cfinalize_instance(yac_id);
}

/* A rank that has to write, and what its file has to report. */
typedef struct {
  char const *name;
  int stride;
  int comp_rank;
  int comp_size;
} utest_writer_t;

static void utest_check_writer(char const *dir, utest_writer_t const *w) {
  char path[256];
  snprintf(path, sizeof(path), "%s/%s.csv", dir, w->name);
  if (!yac_file_exists(path)) {
    PUT_ERR("  FAIL: expected trace file missing");
    return;
  }
  char line[64];
  snprintf(line, sizeof(line), "# trace_stride=%d", w->stride);
  if (!utest_has_line(path, line))
    PUT_ERR("  FAIL: wrong trace_stride");
  /* the component identity of a rank sits in its rank_meta line */
  snprintf(
    line, sizeof(line), " component_rank=%d component_size=%d",
    w->comp_rank, w->comp_size);
  if (!utest_line_contains(path, line))
    PUT_ERR("  FAIL: wrong component_rank/component_size");
  /* every writer records at least the events after yac_cdef_comp, in both
   * write modes */
  if (utest_count_data_lines(path) < 1)
    PUT_ERR("  FAIL: trace file has no events");
}

/* No file may keep the placeholder name of write mode "unbuffered_per_rank"
 * and a clean shutdown leaves no .open file behind. */
static void utest_check_no_leftovers(char const *dir) {
  char path[256];
  for (int r = 0; r < 4; ++r) {
    snprintf(path, sizeof(path), "%s/yac_pak_unknown_r%d.csv", dir, r);
    if (yac_file_exists(path))
      PUT_ERR("  FAIL: component name fell back to the placeholder");
    for (char const **c = (char const *[]){"atm", "ocn", NULL}; *c; ++c) {
      snprintf(path, sizeof(path), "%s/%s_r%d.open", dir, *c, r);
      if (yac_file_exists(path))
        PUT_ERR("  FAIL: .open file left behind");
    }
  }
}

/* STRIDE=2: "atm" caps it to 1, "ocn" writes its component ranks 0 and 2. */
static void utest_check_selection(char const *dir) {
  utest_writer_t const expected[3] =
    {{"atm_r0", 2, 0, 1}, {"ocn_r1", 2, 0, 3}, {"ocn_r3", 2, 2, 3}};
  for (int i = 0; i < 3; ++i) utest_check_writer(dir, &expected[i]);

  /* rank 2 is selected in the communicator but not within "ocn" */
  char path[256];
  snprintf(path, sizeof(path), "%s/ocn_r2.csv", dir);
  if (yac_file_exists(path))
    PUT_ERR("  FAIL: rank not selected by its component wrote");

  utest_check_no_leftovers(dir);
}

/* All four ranks are attributed to "ocn", whatever else they defined. */
static void utest_check_attributed_to_ocn(char const *dir, char const *other) {
  char path[256];
  for (int r = 0; r < 4; ++r) {
    char name[32];
    snprintf(name, sizeof(name), "ocn_r%d", r);
    utest_writer_t const expected = {name, 1, r, 4};
    utest_check_writer(dir, &expected);

    snprintf(path, sizeof(path), "%s/%s_r%d.csv", dir, other, r);
    if (yac_file_exists(path))
      PUT_ERR("  FAIL: attributed to the wrong component");
  }
}

static void utest_check_tie_break(char const *dir) {
  utest_check_attributed_to_ocn(dir, "atm");
}

static void utest_check_largest(char const *dir) {
  utest_check_attributed_to_ocn(dir, "io");
}

/* The default stride must not filter anything. */
static void utest_check_all_write(char const *dir) {
  utest_writer_t const expected[4] =
    {{"atm_r0", 1, 0, 1}, {"ocn_r1", 1, 0, 3},
     {"ocn_r2", 1, 1, 3}, {"ocn_r3", 1, 2, 3}};
  for (int i = 0; i < 4; ++i) utest_check_writer(dir, &expected[i]);

  utest_check_no_leftovers(dir);
}

static void utest_run_case(
  int rank, char const *level, char const *stride, char const *write_mode,
  char const *dir, void (*check)(char const *)) {

  setenv("YAC_PAK_TRACE",            "1", 1);
  setenv("YAC_PAK_TRACE_SETUP",      "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL",      level, 1);
  setenv("YAC_PAK_TRACE_STRIDE",     stride, 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", write_mode, 1);
  setenv("YAC_PAK_TRACE_DIR",        dir, 1);

  if (yac_file_exists(dir) && (rank == 0)) yac_remove_directory(dir);
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_round(rank);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    check(dir);
    yac_remove_directory(dir);
  }

  utest_clear_trace_env();
}

static void utest_run_multi_case(
  int rank, char const * const *comp_names, int num_comps, char const *dir,
  void (*check)(char const *)) {

  setenv("YAC_PAK_TRACE",       "1", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR",   dir, 1);

  if (yac_file_exists(dir) && (rank == 0)) yac_remove_directory(dir);
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_round_multi(rank, comp_names, num_comps);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    check(dir);
    yac_remove_directory(dir);
  }

  utest_clear_trace_env();
}

int main(void) {
  MPI_Init(NULL, NULL);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (size != 4) {
    fputs("wrong number of processes (must be 4)\n", stderr);
    MPI_Finalize();
    return EXIT_FAILURE;
  }

  /* Test 1: both write modes have to select the same ranks */
  utest_run_case(
    rank, "1", "2", "buffered_per_rank", "comp_stride_buffered",
    utest_check_selection);
  utest_run_case(
    rank, "1", "2", "unbuffered_per_rank", "comp_stride_unbuffered",
    utest_check_selection);

  /* Test 2 */
  utest_run_case(
    rank, "1", "1", "buffered_per_rank", "comp_nostride_buffered",
    utest_check_all_write);
  utest_run_case(
    rank, "1", "1", "unbuffered_per_rank", "comp_nostride_unbuffered",
    utest_check_all_write);

  /* Test 3: no coupling event, so nothing but yac_cdef_comp can supply the
   * component name */
  utest_run_case(
    rank, "0", "1", "buffered_per_rank", "comp_setup_only",
    utest_check_all_write);

  /* Test 4: "atm" and "ocn" both hold all four ranks, so the sizes tie and
   * only the name decides. The definition order differs per rank, all of
   * them still have to pick the same component. */
  {
    char const * const even[2] = {"atm", "ocn"};
    char const * const odd[2]  = {"ocn", "atm"};
    utest_run_multi_case(
      rank, (rank % 2) ? odd : even, 2, "comp_tie_break",
      utest_check_tie_break);
  }

  /* Test 5: ranks 0 and 1 define a subcomponent "io" next to "ocn". They
   * belong to the larger "ocn" for tracing. */
  {
    char const * const both[2] = {"io", "ocn"};
    char const * const ocn[1]  = {"ocn"};
    if (rank < 2) utest_run_multi_case(
      rank, both, 2, "comp_largest", utest_check_largest);
    else utest_run_multi_case(
      rank, ocn, 1, "comp_largest", utest_check_largest);
  }

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
