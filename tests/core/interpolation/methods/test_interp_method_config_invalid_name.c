// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * \file
 * \brief Negative test: yac_interp_method_config_default_from_name_new with
 *        an invalid method name must abort via YAC_ASSERT.
 *
 * This test is expected to fail (exit non-zero / abort).
 */

#include "interpolation/methods/interp_method_config.h"
#include "tests.h"
#include "test_common.h"

static void utest_custom_abort_handler(
  MPI_Comm comm, char const * msg, char const * source, int line) {

  UNUSED(comm);
  UNUSED(msg);
  UNUSED(source);
  UNUSED(line);

  MPI_Finalize();

  exit(TEST_EXIT_CODE);
}

int main(void) {
  MPI_Init(NULL, NULL);

  yac_set_abort_handler((yac_abort_func)utest_custom_abort_handler);

// for coverage tests internal asserts are deactivated, therefore the following
// code cannot safely be executed
#ifndef YAC_CODE_COVERAGE_TEST

  // This must abort because "invalid_name" is not a known method name.
  struct yac_interp_method_config *config =
    yac_interp_method_config_default_from_name_new("invalid_name");

  // Should never reach here.
  PUT_ERR("should be unreachable");

  yac_interp_method_config_delete(config);

#endif // YAC_CODE_COVERAGE_TEST

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
