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

int main(void) {
  MPI_Init(NULL, NULL);

  struct yac_interp_method_config *config =
    yac_interp_method_config_default_from_name_new("nnn");

  // This must abort because "nonexistent_parameter" is not a valid param name
  // for the "nnn" method.
  yac_interp_method_config_set_param_int(config, "nonexistent_parameter", 42);

  // Should never reach here.
  yac_interp_method_config_delete(config);
  MPI_Finalize();
  return 0;
}
