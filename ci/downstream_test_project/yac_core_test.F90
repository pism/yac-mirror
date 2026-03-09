! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

PROGRAM yac_core_test_f

  USE yac_core
  USE, INTRINSIC :: iso_c_binding, ONLY: c_ptr

  IMPLICIT NONE

  TYPE(c_ptr) :: interp_stack_config

  interp_stack_config = yac_interp_stack_config_new_c()
  CALL yac_interp_stack_config_delete_c(interp_stack_config)
END PROGRAM
