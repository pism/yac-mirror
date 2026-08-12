// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <mpi.h>
#include "io_utils.h"

#include "tests.h"
#include "yac_assert.h"
#include "yac_pak.h"
#include "yac_pak_config.h"
#include "test_yac_pak_common.h"

/** \file test_yac_pak_basic.c
 *  \test
 * Basic unit tests for YAC PAK API (serial/single-rank).
 * Tests core functionality: new/delete, tracing on/off constructor behaviour,
 * buffer growth, edge cases, error handling,
 * pre-existing trace directories, timer buffer growth and
 * multiple instance handling.
 */

/* Test 1: Basic new/delete cycle */
static void utest_new_delete(void) {

  { // Test 1a: Tracing disabled
    utest_clear_trace_env();
    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 8);
    if (pak) PUT_ERR("yac_pak_new should return NULL when tracing is disabled");
    yac_pak_delete(pak);
  }

  { // Test 1b: Tracing enabled
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_new_delete_traces", 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 8);
    if (!pak) PUT_ERR("yac_pak_new failed");
    yac_pak_delete(pak);

    utest_clear_trace_env();
    yac_remove_directory("test_new_delete_traces");
  }
}

/* Test 2: Trace-enabled constructor */
static void utest_enable_tracing(void) {

  { // Test 2a: Tracing disabled
    utest_clear_trace_env();
    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 8);
    if (yac_pak_trace_is_enabled(pak))
      PUT_ERR("yac_pak_new should return NULL when YAC_PAK_TRACE is unset");
    yac_pak_delete(pak);
  }

  { // Test 2b: Tracing enabled
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_basic_traces", 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 8);

    if (!yac_pak_trace_is_enabled(pak))
      PUT_ERR("Tracing not enabled after yac_pak_new");

    yac_pak_flush_trace(pak);
    yac_pak_delete(pak);

    utest_clear_trace_env();
    yac_remove_directory("test_basic_traces");
  }
}

/* Test 3: Buffer growth */
static void utest_buffer_growth(void) {

  { // Test 3a: Open-event buffer growth
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_SETUP", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_growth_traces", 1);

    int initial_capacity = 4;
    struct yac_pak *pak =
      yac_pak_new(MPI_COMM_SELF, initial_capacity);
    yac_pak_set_component(pak, "test_comp", 0, 1);

    int num_events = 10;
    for (int i = 0; i < num_events; i++) {
      char field_name[32];
      snprintf(field_name, sizeof(field_name), "field_%d", i);
      double tstart = 1.0 + i * 0.1;
      double tend = tstart + 0.05;
      if (yac_pak_trace_record(pak, field_name, "test_comp", "test_grid",
                              YAC_PAK_EVENT_TYPE_PUT, tstart, tend) != 0)
        PUT_ERR("  FAIL: yac_pak_trace_record failed");
    }

    yac_pak_flush_trace(pak);

    char const *expected_file = "test_growth_traces/test_comp_r0.csv";
    if (!yac_file_exists(expected_file)) {
      PUT_ERR("  FAIL: Output file not created");
    } else {
      if (utest_count_data_lines(expected_file) != num_events)
        PUT_ERR("  FAIL: wrong event count (buffer growth)");
    }

    yac_pak_delete(pak);
    utest_clear_trace_env();
    yac_remove_directory("test_growth_traces");
  }
}

/* Test 4: Edge cases */
static void utest_edge_cases(void) {
  { /* Test 4a: Capacity = 1 (minimal buffer) */
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_SETUP", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_edge_traces_4a", 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 1);
    yac_pak_set_component(pak, "comp", 0, 1);

    for (int i = 0; i < 3; i++) {
      char field[16];
      snprintf(field, sizeof(field), "f%d", i);
      double t = 1.0 + i;
      yac_pak_trace_record(
        pak, field, "comp", "grid", YAC_PAK_EVENT_TYPE_PUT, t, t + 0.1);
    }

    yac_pak_flush_trace(pak);
    int count = utest_count_data_lines("test_edge_traces_4a/comp_r0.csv");
    if (count != 3)
      PUT_ERR("capacity=1 test: wrong event count");

    yac_pak_delete(pak);
    utest_clear_trace_env();
    yac_remove_directory("test_edge_traces_4a");
  }

  { /* Test 4b: Capacity=0, reading from YAC_PAK_TRACE_CAPACITY */
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_edge_traces_4b", 1);
    setenv("YAC_PAK_TRACE_CAPACITY", "16", 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 0);

    if (!yac_pak_trace_is_enabled(pak)) {
      PUT_ERR("capacity=0 did not enable tracing");
    }

    yac_pak_delete(pak);
    utest_clear_trace_env();
    yac_remove_directory("test_edge_traces_4b");
  }

  { /* Test 4c: Invalid handles */
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_edge_traces_4c", 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 16);

    if (yac_pak_trace_stop(pak, -1) == 0)
      PUT_ERR("yac_pak_trace_stop(-1) should fail");
    if (yac_pak_trace_stop(pak, 999) == 0)
      PUT_ERR("yac_pak_trace_stop(999) should fail");

    yac_pak_delete(pak);
    utest_clear_trace_env();
    yac_remove_directory("test_edge_traces_4c");
  }
}

/* Test 5: Start/stop event pairing */
static void utest_start_stop_pairing(void) {

  { // Test 5a: Start multiple events and stop in different order
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_pairing_traces", 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 32);
    yac_pak_set_component(pak, "comp", 0, 1);

    int h0 = yac_pak_trace_start_ex(
      pak, "field_a", "comp", "grid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
      YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
    int h1 = yac_pak_trace_start_ex(
        pak, "field_b", "comp", "grid", YAC_PAK_EVENT_TYPE_GET, -1, NULL,
        YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
    int h2 = yac_pak_trace_start_ex(
      pak, "field_c", "comp", "grid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
      YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);

    if (h0 < 0 || h1 < 0 || h2 < 0)
      PUT_ERR("Could not start concurrent events");

    /* Stop in different order */
    if (yac_pak_trace_stop(pak, h1) != 0)
      PUT_ERR("  FAIL: Could not stop event h1");
    if (yac_pak_trace_stop(pak, h0) != 0)
      PUT_ERR("Could not stop event h0");
    if (yac_pak_trace_stop(pak, h2) != 0)
      PUT_ERR("Could not stop event h2");

    yac_pak_flush_trace(pak);
    if (utest_count_data_lines("test_pairing_traces/comp_r0.csv") != 3)
      PUT_ERR("wrong paired event count (expected 3)");

    if (yac_pak_trace_stop(pak, h0) == 0) {
      PUT_ERR("Stopping already-stopped handle should fail");
    }

    yac_pak_delete(pak);
    utest_clear_trace_env();
    yac_remove_directory("test_pairing_traces");
  }
}

/* Test 6: Trace with tracing disabled (no-op) */
static void utest_tracing_disabled(void) {

  { // Test 6a: Tracing disabled, no PAK instance
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE_DIR", "test_disabled_traces", 1);

    struct yac_pak *pak = NULL;

    if (yac_pak_trace_is_enabled(pak))
      PUT_ERR("Tracing enabled when YAC_PAK_TRACE not set");

    int h = yac_pak_trace_start_ex(
      pak, "field", "comp", "grid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
      YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
    if (h != -1)
      PUT_ERR("trace_start_ex should return -1 when disabled");

    yac_pak_flush_trace(pak);
    if (yac_file_exists("test_disabled_traces/comp_r0.csv"))
      PUT_ERR("File created when tracing disabled");

    utest_clear_trace_env();
  }
}

/* Test 7: Pre-existing YAC_PAK_TRACE_DIR to trigger suffix-based rename */
static void utest_existing_trace_dir(void) {

  { // Test 7a: Pre-existing directory should trigger suffix-based rename
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_exist_dir", 1);

    // Ensure no pre-existing directories
    if (yac_file_exists("test_exist_dir"))
      yac_remove_directory("test_exist_dir");
    if (yac_file_exists("test_exist_dir_1"))
      yac_remove_directory("test_exist_dir_1");

    // Create pre-existing directory
    int const error_code = mkdir("test_exist_dir", 0755) ? errno : 0;
    YAC_ASSERT_F(
      !error_code, "could not create directory 'test_exist_dir': %s",
      strerror(error_code));

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 8);
    if (!pak) PUT_ERR("yac_pak_new failed for pre-existing dir");
    yac_pak_set_component(pak, "ec", 0, 1);

    double t = 1.0;
    yac_pak_trace_record(
      pak, "f", "ec", "g", YAC_PAK_EVENT_TYPE_PUT, t, t + 0.1);
    yac_pak_flush_trace(pak);

    if (!yac_file_exists("test_exist_dir"))
      PUT_ERR("original dir was removed");
    if (!yac_file_exists("test_exist_dir_1"))
      PUT_ERR("suffix dir was not created");

    yac_pak_delete(pak);
    utest_clear_trace_env();
    yac_remove_directory("test_exist_dir");
    yac_remove_directory("test_exist_dir_1");
  }
}

/* Test 8: yac_pak_unknown fallback when no component is provided */
static void utest_unknown_component(void) {

  { // Test 8a: No component provided, should fallback to yac_pak_unknown
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_unknown_comp_traces", 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 8);

    int h = yac_pak_trace_start_ex(
      pak, "field", NULL, "grid", YAC_PAK_EVENT_TYPE_PUT, -1, NULL,
      YAC_PAK_ACTION_NONE, YAC_PAK_TRACE_LEVEL_COUPLING);
    if (h < 0) {
      PUT_ERR("trace_start_ex failed");
    } else if (yac_pak_trace_stop(pak, h) != 0) {
      PUT_ERR("trace_stop failed");
    }

    yac_pak_flush_trace(pak);

    if (!yac_file_exists("test_unknown_comp_traces/yac_pak_unknown_r0.csv"))
      PUT_ERR("yac_pak_unknown fallback filename not used");

    yac_pak_delete(pak);
    utest_clear_trace_env();
    yac_remove_directory("test_unknown_comp_traces");
  }
}

/* Test 9: Basic timer API + growth */
static void utest_timer_api(void) {

  { // Test 9a: Basic timer API usage
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_DIR", "test_timer_api_traces", 1);

    struct yac_pak *pak = yac_pak_new(MPI_COMM_SELF, 8);

    int handles[9];
    for (int i = 0; i < 9; i++) {
      char name[16];
      snprintf(name, sizeof(name), "timer_%d", i);
      handles[i] = yac_pak_register(pak, name);
      if (handles[i] < 0)
        PUT_ERR("Could not register timer");
    }

    if (yac_pak_start(pak, handles[0]) != 0)
      PUT_ERR("Could not start timer");
    usleep(1000);
    if (yac_pak_stop(pak, handles[0]) != 0)
      PUT_ERR("Could not stop timer");

    yac_pak_report(pak, NULL);

    yac_pak_delete(pak);
    utest_clear_trace_env();
    yac_remove_directory("test_timer_api_traces");
  }
}

/* Test 10: Multiple independent YAC PAK instances */
static void utest_multi_instance(void) {

  { // Test 10a: Two independent YAC PAK instances with different trace dirs
    utest_clear_trace_env();
    setenv("YAC_PAK_TRACE", "1", 1);
    setenv("YAC_PAK_TRACE_LEVEL", "1", 1);
    setenv("YAC_PAK_TRACE_SETUP", "1", 1);

    setenv("YAC_PAK_TRACE_DIR", "test_multi_A", 1);
    struct yac_pak *pak_a = yac_pak_new(MPI_COMM_SELF, 16);

    setenv("YAC_PAK_TRACE_DIR", "test_multi_B", 1);
    struct yac_pak *pak_b = yac_pak_new(MPI_COMM_SELF, 16);
    yac_pak_set_component(pak_a, "atm", 0, 1);
    yac_pak_set_component(pak_b, "ocn", 0, 1);

    yac_pak_trace_record(
      pak_a, "temp", "atm", "atm_grid", YAC_PAK_EVENT_TYPE_PUT, 1.0, 1.1);
    yac_pak_trace_record(
      pak_a, "temp", "atm", "atm_grid", YAC_PAK_EVENT_TYPE_PUT, 2.0, 2.1);
    yac_pak_trace_record(
      pak_b, "salt", "ocn", "ocn_grid", YAC_PAK_EVENT_TYPE_GET, 3.0, 3.1);

    yac_pak_flush_trace(pak_a);
    yac_pak_flush_trace(pak_b);

    if (utest_count_data_lines("test_multi_A/atm_r0.csv") != 2)
      PUT_ERR("pak_a should have 2 events");
    if (yac_file_exists("test_multi_A/ocn_r0.csv"))
      PUT_ERR("pak_a dir should not contain ocn file");

    if (utest_count_data_lines("test_multi_B/ocn_r0.csv") != 1)
      PUT_ERR("pak_b should have 1 event");
    if (yac_file_exists("test_multi_B/atm_r0.csv"))
      PUT_ERR("pak_b dir should not contain atm file");

    yac_pak_delete(pak_a);
    yac_pak_delete(pak_b);

    utest_clear_trace_env();
    yac_remove_directory("test_multi_A");
    yac_remove_directory("test_multi_B");
  }
}

/* Test 11: Rank and io rank index are zero-padded to the width of the run */
static void utest_output_paths(void) {

  struct {
    int idx, count;
    char const *per_rank, *io_rank;
  } const cases[] =
    {{  0,    1, "d/c_r0.csv",    "d/trace_io0.csv"},
     {  7,   10, "d/c_r7.csv",    "d/trace_io7.csv"},
     {  7,   11, "d/c_r07.csv",   "d/trace_io07.csv"},
     {123,  128, "d/c_r123.csv",  "d/trace_io123.csv"},
     {  7, 1000, "d/c_r007.csv",  "d/trace_io007.csv"},
     {  7, 1001, "d/c_r0007.csv", "d/trace_io0007.csv"}};

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {

    char *path =
      yac_pak_output_path_per_rank(
        "d", "c", cases[i].idx, cases[i].count, ".csv");
    if (strcmp(path, cases[i].per_rank))
      PUT_ERR_F(
        "  FAIL: per-rank path '%s' instead of '%s'", path, cases[i].per_rank);
    free(path);

    path = yac_pak_output_path_io_rank("d", cases[i].idx, cases[i].count);
    if (strcmp(path, cases[i].io_rank))
      PUT_ERR_F(
        "  FAIL: io rank path '%s' instead of '%s'", path, cases[i].io_rank);
    free(path);
  }
}

int main(void) {
  MPI_Init(NULL, NULL);

  utest_new_delete();
  utest_enable_tracing();
  utest_buffer_growth();
  utest_edge_cases();
  utest_start_stop_pairing();
  utest_tracing_disabled();
  utest_existing_trace_dir();
  utest_unknown_component();
  utest_timer_api();
  utest_multi_instance();
  utest_output_paths();

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
