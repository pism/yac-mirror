! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> Everything the ocean exchanges with the river routing component
!!
!! One of the ocean's partner-specific coupling modules. Names a component,
!! a grid and a field; nothing partner-internal is visible here.
MODULE ocn_coupling_river_mod

  USE ocn_coupler_mod, ONLY: coupler_def_field, coupler_error_if_not_target, &
                             coupler_get

  IMPLICIT NONE

  PRIVATE

  !> The only handle this component has on its counterpart
  CHARACTER(LEN=*), PARAMETER :: river_comp_name = "river"
  CHARACTER(LEN=*), PARAMETER :: river_grid_name = "river_grid"

  CHARACTER(LEN=*), PARAMETER :: field_discharge = "river_discharge"

  TYPE :: river_fields_t
    INTEGER :: discharge = -1
  END TYPE river_fields_t

  TYPE(river_fields_t), SAVE :: fields

  PUBLIC :: ocn_river_setup
  PUBLIC :: ocn_river_setup_post_enddef
  PUBLIC :: exchange_with_river

CONTAINS

  !> Declare the freshwater input this component can accept
  SUBROUTINE ocn_river_setup(model_timestep)

    CHARACTER(LEN=*), INTENT(IN) :: model_timestep

    CALL coupler_def_field( &
      fields%discharge, field_discharge, 1, model_timestep, &
      "units: kg m-2 s-1" // NEW_LINE('a') // &
      "standard_name: water_flux_into_sea_water_from_rivers")

  END SUBROUTINE ocn_river_setup

  !> Check that the configuration provides what this component cannot do
  !! without
  SUBROUTINE ocn_river_setup_post_enddef()

    CALL coupler_error_if_not_target( &
      fields%discharge, &
      river_comp_name // "/" // river_grid_name // "/" // field_discharge)

  END SUBROUTINE ocn_river_setup_post_enddef

  !> Collect this time step's river discharge
  !!
  !! Get only; no put. The buffer is left untouched when nothing arrives.
  SUBROUTINE exchange_with_river(discharge, discharge_received)

    DOUBLE PRECISION, INTENT(INOUT) :: discharge(:)
    LOGICAL, INTENT(OUT) :: discharge_received

    CALL coupler_get(fields%discharge, discharge, discharge_received)

  END SUBROUTINE exchange_with_river

END MODULE ocn_coupling_river_mod
