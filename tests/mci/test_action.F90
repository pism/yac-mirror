! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

#include "test_macros.inc"

program test_action

  use utest
  use yac

  implicit none

  double precision :: x_vertices(2), y_vertices(2)
  double precision :: x_points(1), y_points(1)
  integer :: instance_id, comp_id, grid_id, point_ids(1), field_id

  ! -- value predicates --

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

  ! -- field predicates --

  x_vertices = (/0.0d0, 0.01745329251994329d0/)
  y_vertices = (/0.0d0, 0.01745329251994329d0/)
  x_points = (/0.008726646259971648d0/)
  y_points = (/0.008726646259971648d0/)

  call yac_fdef_calendar(YAC_PROLEPTIC_GREGORIAN)
  call yac_finit_instance(instance_id)
  call yac_fdef_comp_instance(instance_id, "comp", comp_id)
  call yac_fdef_grid_reg2d_dble( &
    "grid", (/2, 2/), (/0, 0/), x_vertices, y_vertices, grid_id)
  call yac_fdef_points_reg2d_dble( &
    grid_id, (/1, 1/), YAC_LOCATION_CELL, x_points, y_points, &
    point_ids(1))
  call yac_fdef_field( &
    "field", comp_id, point_ids, 1, 1, &
    "1", YAC_TIME_UNIT_SECOND, field_id)
  call yac_fenddef_instance(instance_id)

  ! field has exchange type NOTHING (no coupling partner),
  ! so yac_fget_action returns YAC_ACTION_NONE
  call test(      yac_fis_field_action_update_only(field_id))
  call test(.NOT. yac_fis_field_action_for_restart(field_id))
  call test(.NOT. yac_fis_field_action_out_of_bound(field_id))

  call yac_ffinalize_instance(instance_id)

  call utest_exit_tests()

end program test_action
