// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "tests.h"
#include "yac.h"

int main(void) {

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

  return TEST_EXIT_CODE;
}
