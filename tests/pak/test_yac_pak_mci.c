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
#include "yac_pak_file.h"
#include "yac.h"
#include "yac_pak.h"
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
 * 8. UPDATE/AGET/WAIT appear at level 1. WAIT carries the datetime
 *    of the exchange it completes.
 * 9. Test with mapping on target, a level-2 REGION is nested in the WAIT.
 * 10. Test that trace_metadata.json describes the event and action values.
 * 11. Test that the MCI translates its action values to PAK's terminology.
 */

#define YAC_RAD (0.01745329251994329576923690768489)
#define SETUP_REGION_NAME "distributed grid pair generation"

#define UTEST_COL_FIELD    1
#define UTEST_COL_TYPE     4
#define UTEST_COL_DATETIME 6
#define UTEST_COL_ACTION   7
#define UTEST_COL_TSTART   8
#define UTEST_COL_TEND     9

static char const * utest_csv_column(char const *line, int idx) {
  char const *p = line;
  for (int i = 0; i < idx; i++) {
    while (*p && *p != '\t') p++;
    if (*p != '\t') return NULL;
    p++;
  }
  return p;
}

static int utest_csv_lookup(
  char const *path, int key_idx, char const *key,
  int out_idx, char *buf, size_t buf_size) {

  FILE *f = fopen(path, "r");
  if (!f) return -1;

  size_t const klen = strlen(key);
  int header_seen = 0;
  int found = 0;
  char line[2048];

  while (!found && fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
    if (!header_seen) { header_seen = 1; continue; }

    char const *k = utest_csv_column(line, key_idx);
    if (!k || strncmp(k, key, klen) || (k[klen] != '\t')) continue;
    found = 1;

    if (buf == NULL) continue;
    char const *out = utest_csv_column(line, out_idx);
    size_t n = 0;
    while (out && out[n] && (out[n] != '\t') && (n + 1 < buf_size)) n++;
    if (out) memcpy(buf, out, n);
    buf[n] = '\0';
  }
  yac_pak_file_close(f, path);
  return found;
}

static int utest_csv_has_type(char const *path, char const *type) {
  return utest_csv_lookup(path, UTEST_COL_TYPE, type, 0, NULL, 0);
}

static int utest_csv_has_field(char const *path, char const *field) {
  return utest_csv_lookup(path, UTEST_COL_FIELD, field, 0, NULL, 0);
}

/* Checks that a REGION event lies within the interval of the WAIT event. */
static int utest_csv_region_within_wait(char const *path) {

  char wait_start[64], wait_end[64], region_start[64], region_end[64];
  if ((utest_csv_lookup(path, UTEST_COL_TYPE, "WAIT", UTEST_COL_TSTART,
                        wait_start, sizeof(wait_start)) != 1) ||
      (utest_csv_lookup(path, UTEST_COL_TYPE, "WAIT", UTEST_COL_TEND,
                        wait_end, sizeof(wait_end)) != 1) ||
      (utest_csv_lookup(path, UTEST_COL_TYPE, "REGION", UTEST_COL_TSTART,
                        region_start, sizeof(region_start)) != 1) ||
      (utest_csv_lookup(path, UTEST_COL_TYPE, "REGION", UTEST_COL_TEND,
                        region_end, sizeof(region_end)) != 1)) return 0;

  return (atof(region_start) >= atof(wait_start)) &&
         (atof(region_end) <= atof(wait_end));
}

/* Checks that the WAIT carries the datetime of the exchange it completes,
 * rather than the step the field's clock has since moved on to. */
static int utest_csv_wait_datetime_matches(
  char const *path, char const *exchange_type) {

  char exchange_dt[64], wait_dt[64];
  if (utest_csv_lookup(
        path, UTEST_COL_TYPE, exchange_type, UTEST_COL_DATETIME,
        exchange_dt, sizeof(exchange_dt)) != 1) return 0;
  if (utest_csv_lookup(
        path, UTEST_COL_TYPE, "WAIT", UTEST_COL_DATETIME,
        wait_dt, sizeof(wait_dt)) != 1) return 0;
  return (exchange_dt[0] != '\0') && !strcmp(exchange_dt, wait_dt);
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
    char const *config = "mci_config_traces/coupling_config.yaml";
    if (!yac_file_exists(config)) {
      PUT_ERR("  FAIL: coupling_config.yaml not written");
    } else {
      /* reading a file that is not there aborts, so this only runs once its
         existence is established */
      if (!yac_file_contains(config, "heat_flux"))
        PUT_ERR("  FAIL: coupling_config.yaml missing field name 'heat_flux'");
      if (!yac_file_contains(config, "atm"))
        PUT_ERR("  FAIL: coupling_config.yaml missing component 'atm'");
    }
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

/* Coupling round for the asynchronous case: the source field steps with the
 * coupling, the target field twice as often, so that the target's second step
 * has action NONE and can be advanced with yac_cupdate. The target receives
 * with yac_cget_async, both sides complete with yac_cwait. */
static void utest_run_async_round(int rank, int map_on_tgt) {
  int const is_src = (rank == 0);
  char const *comp_name = is_src ? "atm" : "ocn";
  char const *grid_name = is_src ? "atm_grid" : "ocn_grid";

  yac_cinit();
  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
  yac_cdef_datetime("2000-01-01T00:00:00", "2000-01-01T00:00:10");

  int comp_id;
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
    is_src ? "2" : "1", YAC_TIME_UNIT_SECOND, &field_id);

  int interp;
  yac_cget_interp_stack_config(&interp);

  yac_cadd_interp_stack_config_nnn(
    interp, YAC_NNN_AVG, map_on_tgt ? 2 : 1, 0.0, 0.0);

  if (map_on_tgt) {
    int ext_couple_config;
    yac_cget_ext_couple_config(&ext_couple_config);
    yac_cset_ext_couple_config_mapping_side(ext_couple_config, 0);
    yac_cdef_couple_custom(
      "atm", "atm_grid", "heat_flux",
      "ocn", "ocn_grid", "heat_flux",
      "2", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_NONE,
      interp, 0, 0, ext_couple_config);
    yac_cfree_ext_couple_config(ext_couple_config);
  } else {
    yac_cdef_couple(
      "atm", "atm_grid", "heat_flux",
      "ocn", "ocn_grid", "heat_flux",
      "2", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_NONE,
      interp, 0, 0);
  }

  yac_cfree_interp_stack_config(interp);

  yac_csync_def();
  yac_cenddef();

  double pts[9] = {0};
  int info, ierr;
  if (is_src) {
    double *ps[1] = {pts};
    double **pss[1] = {ps};
    yac_cput(field_id, 1, pss, &info, &ierr);
    if (info != YAC_ACTION_COUPLING) INC_ERR;
    if (ierr) INC_ERR;
    yac_cwait(field_id);
  } else {
    double *prr[1] = {pts};
    yac_cget_async(field_id, 1, prr, &info, &ierr);
    if (info != YAC_ACTION_COUPLING) INC_ERR;
    if (ierr) INC_ERR;
    yac_cwait(field_id);
    yac_cget_action(field_id, &info);
    if (info != YAC_ACTION_NONE) INC_ERR;
    yac_cupdate(field_id);
  }

  yac_cfinalize();
}

/* Test 8: UPDATE, AGET and WAIT are recorded at level 1, alongside PUT/GET. */
static void utest_update_wait(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", "mci_update_wait_traces", 1);

  if (yac_file_exists("mci_update_wait_traces") && (rank == 0))
    yac_remove_directory("mci_update_wait_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_async_round(rank, 0);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const * const req_atm[] = {"PUT", "WAIT"};
    char const * const req_ocn[] = {"AGET", "WAIT", "UPDATE"};
    char const * const abs_atm[] = {"UPDATE"};
    char const * const abs_ocn[] = {"GET"};
    utest_check_types_present(
      "mci_update_wait_traces/atm_r0.csv", req_atm, 2);
    utest_check_types_present(
      "mci_update_wait_traces/ocn_r1.csv", req_ocn, 3);
    utest_check_types_absent(
      "mci_update_wait_traces/atm_r0.csv", abs_atm, 1);
    utest_check_types_absent(
      "mci_update_wait_traces/ocn_r1.csv", abs_ocn, 1);
    if (utest_csv_wait_datetime_matches(
          "mci_update_wait_traces/ocn_r1.csv", "AGET") != 1)
      PUT_ERR("  FAIL: WAIT datetime does not match the AGET it completes");
    yac_remove_directory("mci_update_wait_traces");
  }

  utest_clear_trace_env();
}

/* Test 9: Mapping on target. */
static void utest_wait_region(int rank) {
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "2", 1);
  setenv("YAC_PAK_TRACE_DIR", "mci_wait_region_traces", 1);

  if (yac_file_exists("mci_wait_region_traces") && (rank == 0))
    yac_remove_directory("mci_wait_region_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_async_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *ocn_path = "mci_wait_region_traces/ocn_r1.csv";
    char const * const req_ocn[] = {"AGET", "WAIT", "REGION"};
    utest_check_types_present(ocn_path, req_ocn, 3);
    if (utest_csv_region_within_wait(ocn_path) != 1)
      PUT_ERR("  FAIL: no REGION recorded inside the WAIT");
    yac_remove_directory("mci_wait_region_traces");
  }

  utest_clear_trace_env();
}

typedef struct {
  char const * type;
  int action;
} utest_type_action_t;

/** Check that the rows of \p path whose type matches any entry in
 *  \p expected carry exactly the expected (type, action) pairs in order.
 *  Rows whose type does not appear in \p expected are skipped.
 *  Returns 1 on exact match, 0 on mismatch. */
static int utest_csv_check_type_actions(
  char const *path,
  utest_type_action_t const *expected, int n) {

  FILE *f = fopen(path, "r");
  if (!f) return 0;

  int header_seen = 0;
  int idx = 0;
  int ok = 1;
  char line[2048];

  while (fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
    if (!header_seen) { header_seen = 1; continue; }

    char const *t = utest_csv_column(line, UTEST_COL_TYPE);
    if (!t) continue;

    int is_relevant = 0;
    for (int i = 0; i < n; ++i) {
      size_t const len = strlen(expected[i].type);
      if (!strncmp(t, expected[i].type, len) && (t[len] == '\t')) {
        is_relevant = 1;
        break;
      }
    }
    if (!is_relevant) continue;

    if (idx >= n) { ok = 0; break; }

    size_t const elen = strlen(expected[idx].type);
    if (strncmp(t, expected[idx].type, elen) || (t[elen] != '\t'))
      { ok = 0; break; }

    char const *a = utest_csv_column(line, UTEST_COL_ACTION);
    if (!a || atoi(a) != expected[idx].action)
      { ok = 0; break; }

    ++idx;
  }
  yac_pak_file_close(f, path);
  return ok && (idx == n);
}

/* Test 10: trace_metadata.json describes YAC PAK's own event types and
 * action terminology. */
static void utest_metadata_legend(int rank) {
  setenv("YAC_PAK_TRACE",       "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR",   "mci_legend_traces", 1);

  if (yac_file_exists("mci_legend_traces") && (rank == 0))
    yac_remove_directory("mci_legend_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_coupling_round(rank, 1);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const * const expected[] = {
      "\"event_types\"", "\"8\": \"REGION\"",
      "\"action_types\"", "\"2\": \"COUPLING\"",
      "\"3\": \"OUT_OF_BOUND\""};
    FILE * f = fopen("mci_legend_traces/trace_metadata.json", "r");
    if (!f) {
      PUT_ERR("  FAIL: legend: trace_metadata.json missing");
    } else {
      char json[4096];
      size_t const len = fread(json, 1, sizeof(json) - 1, f);
      json[len] = '\0';
      fclose(f);
      for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i)
        if (!strstr(json, expected[i]))
          PUT_ERR("  FAIL: legend: entry missing from trace_metadata.json");
    }
    yac_remove_directory("mci_legend_traces");
  }

  utest_clear_trace_env();
}

/* Coupling round that produces all four PAK action values on the source:
 *
 * - Source timestep 1s, target timestep 2s, coupling period 2s,
 *   reduction = ACCUMULATE.
 * - Start 00:00:00, stop 00:00:04.
 *
 * Source puts (6 calls):
 *   t=0 COUPLING, t=1 REDUCTION, t=2 COUPLING,
 *   t=3 REDUCTION, t=4 RESTART, t=5 OUT_OF_BOUND
 *
 * Target gets (4 calls):
 *   t=0 COUPLING, t=2 COUPLING, t=4 RESTART, t=6 OUT_OF_BOUND
 */
static void utest_run_action_round(int rank) {
  int const is_src = (rank == 0);
  char const *comp_name = is_src ? "atm" : "ocn";
  char const *grid_name = is_src ? "atm_grid" : "ocn_grid";

  yac_cinit();
  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
  yac_cdef_datetime("2000-01-01T00:00:00", "2000-01-01T00:00:04");

  int comp_id;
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
    is_src ? "1" : "2", YAC_TIME_UNIT_SECOND, &field_id);

  int interp;
  yac_cget_interp_stack_config(&interp);
  yac_cadd_interp_stack_config_nnn(interp, YAC_NNN_AVG, 1, 0.0, 0.0);

  yac_cdef_couple(
    "atm", "atm_grid", "heat_flux",
    "ocn", "ocn_grid", "heat_flux",
    "2", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_ACCUMULATE,
    interp, 0, 0);
  yac_cfree_interp_stack_config(interp);

  yac_csync_def();
  yac_cenddef();

  double pts[9] = {0};
  int info, ierr;
  if (is_src) {
    double *ps[1] = {pts};
    double **pss[1] = {ps};
    int const expected[] = {
      YAC_ACTION_COUPLING,       // t=0
      YAC_ACTION_REDUCTION,      // t=1
      YAC_ACTION_COUPLING,       // t=2
      YAC_ACTION_REDUCTION,      // t=3
      YAC_ACTION_PUT_FOR_RESTART,// t=4
      YAC_ACTION_OUT_OF_BOUND,   // t=5
    };
    for (int t = 0; t < 6; ++t) {
      yac_cput(field_id, 1, pss, &info, &ierr);
      if (info != expected[t])
        PUT_ERR("  FAIL: action_round: unexpected source action");
    }
  } else {
    double *prr[1] = {pts};
    int const expected[] = {
      YAC_ACTION_COUPLING,          // t=0
      YAC_ACTION_COUPLING,          // t=2
      YAC_ACTION_GET_FOR_RESTART,   // t=4
      YAC_ACTION_OUT_OF_BOUND,      // t=6
    };
    for (int t = 0; t < 4; ++t) {
      yac_cget(field_id, 1, prr, &info, &ierr);
      if (info != expected[t])
        PUT_ERR("  FAIL: action_round: unexpected target action");
    }
  }

  yac_cfinalize();
}

/* Test 11: the MCI translates its action values to PAK's terminology.
 * Exercises every case of the translation switch:
 *   NONE -> YAC_PAK_ACTION_NONE  (via UPDATE in the async round)
 *   REDUCTION -> YAC_PAK_ACTION_REDUCTION
 *   COUPLING -> YAC_PAK_ACTION_COUPLING
 *   RESTART -> YAC_PAK_ACTION_COUPLING
 *   OUT_OF_BOUND -> YAC_PAK_ACTION_OUT_OF_BOUND
 */
static void utest_action_values(int rank) {

  /* Part A: the action round produces REDUCTION, COUPLING, RESTART, and
   * OUT_OF_BOUND on the source; COUPLING, RESTART, and OUT_OF_BOUND on
   * the target. */
  setenv("YAC_PAK_TRACE",       "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR",   "mci_action_traces", 1);

  if (yac_file_exists("mci_action_traces") && (rank == 0))
    yac_remove_directory("mci_action_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_action_round(rank);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *atm = "mci_action_traces/atm_r0.csv";
    char const *ocn = "mci_action_traces/ocn_r1.csv";

    utest_type_action_t const src_expected[] = {
      {"PUT", YAC_PAK_ACTION_COUPLING},      // t=0
      {"PUT", YAC_PAK_ACTION_REDUCTION},      // t=1
      {"PUT", YAC_PAK_ACTION_COUPLING},       // t=2
      {"PUT", YAC_PAK_ACTION_REDUCTION},      // t=3
      {"PUT", YAC_PAK_ACTION_COUPLING},       // t=4 (RESTART -> COUPLING)
      {"PUT", YAC_PAK_ACTION_OUT_OF_BOUND},   // t=5
    };
    if (!utest_csv_check_type_actions(
          atm, src_expected,
          (int)(sizeof(src_expected) / sizeof(src_expected[0]))))
      PUT_ERR("  FAIL: action: source PUT sequence mismatch");

    utest_type_action_t const tgt_expected[] = {
      {"GET", YAC_PAK_ACTION_COUPLING},       // t=0
      {"GET", YAC_PAK_ACTION_COUPLING},       // t=2
      {"GET", YAC_PAK_ACTION_COUPLING},       // t=4 (RESTART -> COUPLING)
      {"GET", YAC_PAK_ACTION_OUT_OF_BOUND},   // t=6
    };
    if (!utest_csv_check_type_actions(
          ocn, tgt_expected,
          (int)(sizeof(tgt_expected) / sizeof(tgt_expected[0]))))
      PUT_ERR("  FAIL: action: target GET sequence mismatch");

    yac_remove_directory("mci_action_traces");
  }

  utest_clear_trace_env();

  /* Part B: the async round produces UPDATE with action NONE (the MCI
   * action is NONE because the target's second timestep has nothing to
   * exchange). */
  setenv("YAC_PAK_TRACE",       "1", 1);
  setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
  setenv("YAC_PAK_TRACE_DIR",   "mci_action_async_traces", 1);

  if (yac_file_exists("mci_action_async_traces") && (rank == 0))
    yac_remove_directory("mci_action_async_traces");
  MPI_Barrier(MPI_COMM_WORLD);

  utest_run_async_round(rank, 0);

  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const *ocn = "mci_action_async_traces/ocn_r1.csv";

    utest_type_action_t const async_expected[] = {
      {"AGET",   YAC_PAK_ACTION_COUPLING},
      {"UPDATE", YAC_PAK_ACTION_NONE},
    };
    if (!utest_csv_check_type_actions(
          ocn, async_expected,
          (int)(sizeof(async_expected) / sizeof(async_expected[0]))))
      PUT_ERR("  FAIL: action: async target sequence mismatch");

    yac_remove_directory("mci_action_async_traces");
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
  utest_update_wait(rank);
  utest_wait_region(rank);
  utest_metadata_legend(rank);
  utest_action_values(rank);

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
