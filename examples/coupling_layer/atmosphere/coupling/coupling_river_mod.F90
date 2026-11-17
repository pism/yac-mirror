! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> Everything the atmosphere exchanges with the river routing component
!!
!! One of the atmosphere's partner-specific coupling modules.
!!
!! It has two setup routines: one before `coupler_enddef` for definitions,
!! one after it for field role queries.
MODULE atm_coupling_river_mod

  USE atm_coupler_mod, ONLY: coupler_def_field, coupler_put, &
                             coupler_warn_if_not_source
  USE atm_grid_names_mod, ONLY: atm_mask_land

  IMPLICIT NONE

  PRIVATE

  CHARACTER(LEN=*), PARAMETER :: field_runoff = "surface_runoff"

  TYPE :: river_fields_t
    INTEGER :: runoff = -1
  END TYPE river_fields_t

  TYPE(river_fields_t), SAVE :: fields

  PUBLIC :: atm_river_setup
  PUBLIC :: atm_river_setup_post_enddef
  PUBLIC :: exchange_with_river

CONTAINS

  !> Declare the runoff this component can offer a hydrology partner
  !!
  !! Masked to land cells: runoff does not exist over the sea, and a masked
  !! source point is excluded from interpolation.
  SUBROUTINE atm_river_setup(model_timestep)

    CHARACTER(LEN=*), INTENT(IN) :: model_timestep

    CALL coupler_def_field( &
      fields%runoff, field_runoff, 1, model_timestep, &
      "units: kg m-2 s-1" // NEW_LINE('a') // &
      "standard_name: surface_runoff_flux", &
      mask_name = atm_mask_land)

  END SUBROUTINE atm_river_setup

  !> Say whether anybody takes the runoff
  !!
  !! After `coupler_enddef`: warn if the runoff has no receiver.
  SUBROUTINE atm_river_setup_post_enddef()

    CALL coupler_warn_if_not_source(fields%runoff)

  END SUBROUTINE atm_river_setup_post_enddef

  !> Hand this time step's runoff to the hydrology partner
  !!
  !! Nothing to receive from this partner; only a put.
  SUBROUTINE exchange_with_river(surface_runoff)

    DOUBLE PRECISION, INTENT(IN) :: surface_runoff(:)

    CALL coupler_put(fields%runoff, surface_runoff)

  END SUBROUTINE exchange_with_river

END MODULE atm_coupling_river_mod
