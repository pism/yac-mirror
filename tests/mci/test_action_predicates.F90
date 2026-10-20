! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

#include "test_macros.inc"

program test_action_predicates

  use utest
  use yac

  implicit none

  ! update_only: NONE and OUT_OF_BOUND
  call test(      yac_fis_action_update_only(YAC_ACTION_NONE))
  call test(.NOT. yac_fis_action_update_only(YAC_ACTION_REDUCTION))
  call test(.NOT. yac_fis_action_update_only(YAC_ACTION_COUPLING))
  call test(.NOT. yac_fis_action_update_only(YAC_ACTION_GET_FOR_RESTART))
  call test(.NOT. yac_fis_action_update_only(YAC_ACTION_PUT_FOR_RESTART))
  call test(      yac_fis_action_update_only(YAC_ACTION_OUT_OF_BOUND))

  ! for_restart: GET_FOR_RESTART and PUT_FOR_RESTART
  call test(.NOT. yac_fis_action_for_restart(YAC_ACTION_NONE))
  call test(.NOT. yac_fis_action_for_restart(YAC_ACTION_REDUCTION))
  call test(.NOT. yac_fis_action_for_restart(YAC_ACTION_COUPLING))
  call test(      yac_fis_action_for_restart(YAC_ACTION_GET_FOR_RESTART))
  call test(      yac_fis_action_for_restart(YAC_ACTION_PUT_FOR_RESTART))
  call test(.NOT. yac_fis_action_for_restart(YAC_ACTION_OUT_OF_BOUND))

  ! out_of_bound: OUT_OF_BOUND only
  call test(.NOT. yac_fis_action_out_of_bound(YAC_ACTION_NONE))
  call test(.NOT. yac_fis_action_out_of_bound(YAC_ACTION_REDUCTION))
  call test(.NOT. yac_fis_action_out_of_bound(YAC_ACTION_COUPLING))
  call test(.NOT. yac_fis_action_out_of_bound(YAC_ACTION_GET_FOR_RESTART))
  call test(.NOT. yac_fis_action_out_of_bound(YAC_ACTION_PUT_FOR_RESTART))
  call test(      yac_fis_action_out_of_bound(YAC_ACTION_OUT_OF_BOUND))

  call utest_exit_tests()

end program test_action_predicates
