// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>
#include "tests.h"
#include "yac.h"

#define YAC_RAD (0.01745329251994329576923690768489) // M_PI / 180

static void test_value_predicates(void) {

  struct {
    int action;
    char const * name;
    int update_only;
    int for_restart;
    int out_of_bound;
  } tests[] = {
    {YAC_ACTION_NONE,            "NONE",            1, 0, 0},
    {YAC_ACTION_REDUCTION,       "REDUCTION",       0, 0, 0},
    {YAC_ACTION_COUPLING,        "COUPLING",        0, 0, 0},
    {YAC_ACTION_GET_FOR_RESTART, "GET_FOR_RESTART", 0, 1, 0},
    {YAC_ACTION_PUT_FOR_RESTART, "PUT_FOR_RESTART", 0, 1, 0},
    {YAC_ACTION_OUT_OF_BOUND,    "OUT_OF_BOUND",    1, 0, 1},
  };
  enum {NUM_TESTS = sizeof(tests) / sizeof(tests[0])};

  for (size_t i = 0; i < NUM_TESTS; ++i) {

    int action = tests[i].action;

    if (yac_cis_action_update_only(action) != tests[i].update_only)
      PUT_ERR_F("yac_cis_action_update_only wrong for %s", tests[i].name)

    if (yac_cis_action_for_restart(action) != tests[i].for_restart)
      PUT_ERR_F("yac_cis_action_for_restart wrong for %s", tests[i].name)

    if (yac_cis_action_out_of_bound(action) != tests[i].out_of_bound)
      PUT_ERR_F("yac_cis_action_out_of_bound wrong for %s", tests[i].name)
  }

  // the three predicates must be mutually consistent: an action that is
  // update_only cannot be for_restart, and out_of_bound is a subset of
  // update_only
  for (size_t i = 0; i < NUM_TESTS; ++i) {
    int action = tests[i].action;
    if (yac_cis_action_update_only(action) &&
        yac_cis_action_for_restart(action))
      PUT_ERR_F("update_only and for_restart both true for %s",
                tests[i].name)
    if (yac_cis_action_out_of_bound(action) &&
        !yac_cis_action_update_only(action))
      PUT_ERR_F("out_of_bound without update_only for %s", tests[i].name)
  }
}

static void test_field_predicates(void) {

  int instance_id;
  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
  yac_cinit_instance(&instance_id);

  int comp_id;
  char const * comp_name = "comp";
  yac_cdef_comps_instance(instance_id, &comp_name, 1, &comp_id);

  int grid_id;
  double x_vertices[] = {0.0*YAC_RAD, 1.0*YAC_RAD};
  double y_vertices[] = {0.0*YAC_RAD, 1.0*YAC_RAD};
  yac_cdef_grid_reg2d(
    "grid", (int[]){2, 2}, (int[]){0, 0},
    x_vertices, y_vertices, &grid_id);

  int point_id;
  double x_points[] = {0.5*YAC_RAD};
  double y_points[] = {0.5*YAC_RAD};
  yac_cdef_points_reg2d(
    grid_id, (int[]){1, 1}, YAC_LOCATION_CELL,
    x_points, y_points, &point_id);

  int field_id;
  yac_cdef_field(
    "field", comp_id, &point_id, 1, 1, "1", YAC_TIME_UNIT_SECOND,
    &field_id);

  yac_cenddef_instance(instance_id);

  // field has exchange type NOTHING (no coupling partner),
  // so yac_cget_action returns YAC_ACTION_NONE
  if (!yac_cis_field_action_update_only(field_id))
    PUT_ERR("yac_cis_field_action_update_only should be true for "
            "uncoupled field")

  if (yac_cis_field_action_for_restart(field_id))
    PUT_ERR("yac_cis_field_action_for_restart should be false for "
            "uncoupled field")

  if (yac_cis_field_action_out_of_bound(field_id))
    PUT_ERR("yac_cis_field_action_out_of_bound should be false for "
            "uncoupled field")

  yac_cfinalize_instance(instance_id);
}

int main(void) {

  MPI_Init(NULL, NULL);

  test_value_predicates();
  test_field_predicates();

  MPI_Finalize();

  return TEST_EXIT_CODE;
}
