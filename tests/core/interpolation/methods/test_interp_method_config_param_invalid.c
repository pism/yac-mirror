// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * \file
 * \brief Negative test: yac_interp_method_config_set_param_int with an invalid
 *        path must abort via YAC_ASSERT.
 *
 * This test is expected to fail (exit non-zero / abort).
 */

#include "interpolation/methods/interp_method_config.h"
#include "tests.h"
#include "test_common.h"

static struct yac_interp_method_config *config;

static void utest_custom_abort_handler(
  MPI_Comm comm, char const * msg, char const * source, int line) {

  UNUSED(comm);
  UNUSED(msg);
  UNUSED(source);
  UNUSED(line);

  yac_interp_method_config_delete(config);
  MPI_Finalize();

  exit(TEST_EXIT_CODE);
}

int main(void) {
  MPI_Init(NULL, NULL);

  config = yac_interp_method_config_default_from_name_new("nnn");

  yac_set_abort_handler((yac_abort_func)utest_custom_abort_handler);

// for coverage tests internal asserts are deactivated, therefore the following
// code cannot safely be executed
#ifndef YAC_CODE_COVERAGE_TEST

  // This must abort because "nonexistent_parameter" is not a valid param name
  // for the "nnn" method.
  yac_interp_method_config_set_param_int(config, "nonexistent_parameter", 42);

  // Should never reach here.
  PUT_ERR("should be unreachable");

#endif // YAC_CODE_COVERAGE_TEST

  yac_interp_method_config_delete(config);
  MPI_Finalize();
  return TEST_EXIT_CODE;
}
