// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <yac_core.h>

int main(){
  // Do something such that we can be sure the that symbols are found.
  struct yac_interp_stack_config *stack_config = yac_interp_stack_config_new();
  yac_interp_stack_config_add_average(stack_config, YAC_INTERP_AVG_ARITHMETIC, 0);
  yac_interp_stack_config_delete(stack_config);

  return 0;
}
