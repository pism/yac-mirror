// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <mpi.h>
#include "io_utils.h"

#include "tests.h"
#include "yac.h"
#include "test_yac_pak_common.h"

/** \file test_yac_pak_mci.c
 *  \test
 * Integration tests for YAC PAK through the MCI layer (yac.c).
 * Must be run with 2 MPI ranks.
 * Rank 0 acts as source ("atm"), rank 1 as target ("ocn").
 *
 * Tests:
 * 1. Test setup and coupling event content (via explicit instance API):
 *    INIT, DEF_COMP, ENDDEF, PUT/GET, FINALIZE through
 *    yac_cinit_comm_instance(), yac_cdef_comp_instance(),
 *    yac_cenddef_instance(), yac_cput()/yac_cget(),
 *    yac_cfinalize_instance().
 * 2. Without YAC_PAK_TRACE_SETUP: only coupling events (PUT/GET) appear.
 * 3. Level-2 tracing: record a nested REGION event inside the coupling.
 * 4. Test setup-phase region gating.
 * 5. Test YAC_PAK_TRACE_AUTOFLUSH=0: flush suppressed by yac_cfinalize().
 * 6. Test YAC_PAK_TRACE_CONFIG=1: coupling_config.yaml is written.
 * 7. Test YAC_PAK_TRACE_CONFIG=0: coupling_config.yaml is not written.
 * 8. Test YAC_PAK_TRACE_STRIDE=2: both components write their first rank.
 */

#define YAC_RAD (0.01745329251994329576923690768489)
#define SETUP_REGION_NAME "distributed grid pair generation"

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
  fclose(f);
  return found;
}

static int utest_csv_has_field(char const *path, char const *field) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  int header_seen = 0;
  char line[2048];
  int found = 0;
  size_t const flen = strlen(field);
  while (!found && fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
    if (!header_seen) { header_seen = 1; continue; }
    /* advance past the 1st column (rank) to the start of the field column */
    char const *p = line;
    while (*p && *p != '\t') p++;
    if (*p != '\t') continue;
    p++;
    if (strncmp(p, field, flen) == 0 && p[flen] == '\t')
      found = 1;
  }
  fclose(f);
  return found;
}

static void utest_check_types_present(char const *path,
                                      char const * const *types, int n) {
  if (!yac_file_exists(path)) { PUT_ERR("  FAIL: trace file not found"); return; }
  for (int i = 0; i < n; i++)
    if (utest_csv_has_type(path, types[i]) != 1)
      PUT_ERR("  FAIL: expected type missing in trace file");
}

static void utest_check_types_absent(char const *path,
                                     char const * const *types, int n) {
  for (int i = 0; i < n; i++)
    if (utest_csv_has_type(path, types[i]) == 1)
      PUT_ERR("  FAIL: unexpected type found in trace file (SETUP off)");
}

static void utest_run_coupling_round(int rank, int use_instance_api) {
  int const is_src = (rank == 0);
  char const *comp_name = is_src ? "atm" : "ocn";
  char const *grid_name = is_src ? "atm_grid" : "ocn_grid";

  int yac_id = -1;
  if (use_instance_api) {
    yac_cinit_comm_instance(MPI_COMM_WORLD, &yac_id);
    yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
    yac_cdef_datetime_instance(
      yac_id, "2000-01-01T00:00:00", "2000-01-01T01:00:00");
  } else {
    yac_cinit();
    yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
    yac_cdef_datetime("2000-01-01T00:00:00", "2000-01-01T01:00:00");
  }

  int comp_id;
  if (use_instance_api)
    yac_cdef_comp_instance(yac_id, comp_name, &comp_id);
  else
    yac_cdef_comp(comp_name, &comp_id);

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

  int interp;
  yac_cget_interp_stack_config(&interp);
  yac_cadd_interp_stack_config_nnn(interp, YAC_NNN_AVG, 1, 0.0, 0.0);

  if (use_instance_api)
    yac_cdef_couple_instance(
      yac_id,
      "atm", "atm_grid", "heat_flux",
      "ocn", "ocn_grid", "heat_flux",
      "1", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_NONE,
      interp, 0, 0);
  else
    yac_cdef_couple(
      "atm", "atm_grid", "heat_flux",
      "ocn", "ocn_grid", "heat_flux",
      "1", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_NONE,
      interp, 0, 0);

  yac_cfree_interp_stack_config(interp);

  if (use_instance_api) {
    yac_csync_def_instance(yac_id);
    yac_cenddef_instance(yac_id);
  } else {
    yac_csync_def();
    yac_cenddef();
  }

  double pts[9] = {0};
  int info, ierr;
  if (is_src) {
    double *ps[1] = {pts};
    double **pss[1] = {ps};
    yac_cput(field_id, 1, pss, &info, &ierr);
    if (info != YAC_ACTION_COUPLING) INC_ERR;
    if (ierr) INC_ERR;
  } else {
    double *prr[1] = {pts};
    yac_cget(field_id, 1, prr, &info, &ierr);
    if (info != YAC_ACTION_COUPLING) INC_ERR;
    if (ierr) INC_ERR;
  }

  if (use_instance_api)
    yac_cfinalize_instance(yac_id);
  else
    yac_cfinalize();
}

/* Test 1: Setup and coupling events via the explicit instance API. */
static void utest_trace_content(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "mci_content_traces", 1);

  if (yac_file_exists("mci_content_traces") && (rank == 0))
    yac_remove_directory("mci_content_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const * const p0_types[] =
      {"INIT", "DEF_COMP", "SYNC_DEF", "ENDDEF", "PUT", "FINALIZE"};
    char const * const p1_types[] =
      {"INIT", "DEF_COMP", "SYNC_DEF", "ENDDEF", "GET", "FINALIZE"};
    utest_check_types_present("mci_content_traces/atm_r0.csv", p0_types, 6);
    utest_check_types_present("mci_content_traces/ocn_r1.csv", p1_types, 6);
    yac_remove_directory("mci_content_traces");
  }

  utest_clear_trace_env();
}

/* Test 2: YAC_PAK_TRACE_SETUP not set, only coupling events (PUT/GET) appear. */
static void utest_coupling_only(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "mci_coupling_only_traces", 1);

  if (yac_file_exists("mci_coupling_only_traces") && (rank == 0))
    yac_remove_directory("mci_coupling_only_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 0);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const * const setup_types[] =
      {"INIT", "DEF_COMP", "ENDDEF", "SYNC_DEF", "FINALIZE"};
    char const * const req_atm[] = {"PUT"};
    char const * const req_ocn[] = {"GET"};
    utest_check_types_present("mci_coupling_only_traces/atm_r0.csv", req_atm, 1);
    utest_check_types_absent("mci_coupling_only_traces/atm_r0.csv", setup_types, 5);
    utest_check_types_present("mci_coupling_only_traces/ocn_r1.csv", req_ocn, 1);
    utest_check_types_absent("mci_coupling_only_traces/ocn_r1.csv", setup_types, 5);
    yac_remove_directory("mci_coupling_only_traces");
  }

  utest_clear_trace_env();
}

/* Test 3: YAC_PAK_TRACE_LEVEL=2, tests a nested REGION inside the
 * coupling. */
static void utest_interp_trace_level2(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "2", 1);
  setenv("YAC_PAK_TRACE_DIR", "mci_interp_trace_traces", 1);

  if (yac_file_exists("mci_interp_trace_traces") && (rank == 0))
    yac_remove_directory("mci_interp_trace_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *atm_path = "mci_interp_trace_traces/atm_r0.csv";
    char const *ocn_path = "mci_interp_trace_traces/ocn_r1.csv";

    char const * const atm_types[] = {"PUT"};
    char const * const ocn_types[] = {"GET"};
    utest_check_types_present(atm_path, atm_types, 1);
    utest_check_types_present(ocn_path, ocn_types, 1);

    if (utest_csv_has_type(atm_path, "REGION") != 1 &&
        utest_csv_has_type(ocn_path, "REGION") != 1)
      PUT_ERR("  FAIL: level-2: no REGION event recorded on either side");

    if (utest_csv_has_field(atm_path, SETUP_REGION_NAME) == 1 ||
        utest_csv_has_field(ocn_path, SETUP_REGION_NAME) == 1)
      PUT_ERR("  FAIL: level-2: setup region recorded without YAC_PAK_TRACE_SETUP");

    yac_remove_directory("mci_interp_trace_traces");
  }

  utest_clear_trace_env();
}

/* Test 4: Test setup-phase region gating. */
static void utest_setup_regions_gating(int rank) {
  /* Case A: SETUP=1, LEVEL=1 -> lifecycle events only, no REGION events */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "mci_setup_lvl1_traces", 1);

  if (yac_file_exists("mci_setup_lvl1_traces") && (rank == 0))
    yac_remove_directory("mci_setup_lvl1_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *path = "mci_setup_lvl1_traces/atm_r0.csv";
    char const * const lifecycle[] = {"ENDDEF"};
    utest_check_types_present(path, lifecycle, 1);
    if (utest_csv_has_type(path, "REGION") == 1)
      PUT_ERR("  FAIL: setup regions recorded with LEVEL=1 (should need LEVEL=2)");
    yac_remove_directory("mci_setup_lvl1_traces");
  }

  utest_clear_trace_env();

  /* Case B: SETUP=1, LEVEL=2 -> setup-phase REGION events additionally recorded */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "2", 1);
  setenv("YAC_PAK_TRACE_SETUP", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "mci_setup_lvl2_traces", 1);

  if (yac_file_exists("mci_setup_lvl2_traces") && (rank == 0))
    yac_remove_directory("mci_setup_lvl2_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *path = "mci_setup_lvl2_traces/atm_r0.csv";
    char const * const types[] = {"ENDDEF", "REGION"};
    utest_check_types_present(path, types, 2);
    if (utest_csv_has_field(path, SETUP_REGION_NAME) != 1)
      PUT_ERR("  FAIL: setup_lvl2: setup region '" SETUP_REGION_NAME "' missing");
    yac_remove_directory("mci_setup_lvl2_traces");
  }

  utest_clear_trace_env();
}

/* Test 5: YAC_PAK_TRACE_AUTOFLUSH=0, flush suppressed */
static void utest_autoflush_off(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "mci_noflush_traces", 1);
  setenv("YAC_PAK_TRACE_AUTOFLUSH", "0", 1);

  if (yac_file_exists("mci_noflush_traces") && (rank == 0))
    yac_remove_directory("mci_noflush_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 0);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (yac_file_exists("mci_noflush_traces/atm_r0.csv"))
      PUT_ERR("  FAIL: autoflush=0: atm_r0.csv exists (should not)");
    if (yac_file_exists("mci_noflush_traces/ocn_r1.csv"))
      PUT_ERR("  FAIL: autoflush=0: ocn_r1.csv exists (should not)");
    yac_remove_directory("mci_noflush_traces");
  }

  utest_clear_trace_env();
}

/* Test 6: YAC_PAK_TRACE_CONFIG=1: coupling_config.yaml is written. */
static void utest_config_output(int rank) {
  setenv("YAC_PAK_TRACE",       "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR",   "mci_config_traces", 1);
  setenv("YAC_PAK_TRACE_CONFIG","1", 1);

  if (yac_file_exists("mci_config_traces") && (rank == 0))
    yac_remove_directory("mci_config_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (!yac_file_exists("mci_config_traces/coupling_config.yaml"))
      PUT_ERR("  FAIL: coupling_config.yaml not written");
    if (!yac_file_contains("mci_config_traces/coupling_config.yaml", "heat_flux"))
      PUT_ERR("  FAIL: coupling_config.yaml missing field name 'heat_flux'");
    if (!yac_file_contains("mci_config_traces/coupling_config.yaml", "atm"))
      PUT_ERR("  FAIL: coupling_config.yaml missing component 'atm'");
    yac_remove_directory("mci_config_traces");
  }

  utest_clear_trace_env();
}

/* Test 7: No YAC_PAK_TRACE_CONFIG: coupling_config.yaml is not written. */
static void utest_config_output_disabled(int rank) {
  setenv("YAC_PAK_TRACE",       "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR",   "mci_noconfig_traces", 1);
  unsetenv("YAC_PAK_TRACE_CONFIG");

  if (yac_file_exists("mci_noconfig_traces") && (rank == 0))
    yac_remove_directory("mci_noconfig_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (yac_file_exists("mci_noconfig_traces/coupling_config.yaml"))
      PUT_ERR("  FAIL: coupling_config.yaml written without YAC_PAK_TRACE_CONFIG");
    yac_remove_directory("mci_noconfig_traces");
  }

  utest_clear_trace_env();
}

/* Test 8: YAC_PAK_TRACE_STRIDE counts within the component, so every
 * component writes its own first rank.  */
static void utest_stride_per_component(int rank) {
  setenv("YAC_PAK_TRACE",        "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL",  "1", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "2", 1);
  setenv("YAC_PAK_TRACE_DIR",    "mci_stride_traces", 1);

  if (yac_file_exists("mci_stride_traces") && (rank == 0))
    yac_remove_directory("mci_stride_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (!yac_file_exists("mci_stride_traces/atm_r0.csv"))
      PUT_ERR("  FAIL: stride: atm_r0.csv missing");
    if (!yac_file_exists("mci_stride_traces/ocn_r1.csv"))
      PUT_ERR("  FAIL: stride: ocn_r1.csv missing (component dropped)");
    yac_remove_directory("mci_stride_traces");
  }

  utest_clear_trace_env();
}

int main(void) {
  MPI_Init(NULL, NULL);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (size != 2) {
    fputs("wrong number of processes (must be 2)\n", stderr);
    MPI_Finalize();
    return EXIT_FAILURE;
  }

  utest_trace_content(rank);
  utest_coupling_only(rank);
  utest_interp_trace_level2(rank);
  utest_setup_regions_gating(rank);
  utest_autoflush_off(rank);
  utest_config_output(rank);
  utest_config_output_disabled(rank);
  utest_stride_per_component(rank);

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
