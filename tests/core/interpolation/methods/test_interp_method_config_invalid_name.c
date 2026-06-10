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

int main(void) {
  MPI_Init(NULL, NULL);

  // This must abort because "invalid_name" is not a known method name.
  struct yac_interp_method_config *config =
    yac_interp_method_config_default_from_name_new("invalid_name");

  // Should never reach here.
  yac_interp_method_config_delete(config);
  MPI_Finalize();
  return 0;
}
