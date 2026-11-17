! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> Everything the atmosphere exchanges with the ocean
!!
!! One of the atmosphere's partner-specific coupling modules, and the
!! only place in the component where the ocean is named.
MODULE atm_coupling_ocean_mod

  USE atm_coupler_mod, ONLY: coupler_def_field, &
                             coupler_warn_if_not_source, &
                             coupler_error_if_not_target, &
                             coupler_put, coupler_get, coupler_log
  USE atm_grid_names_mod, ONLY: atm_mask_sea

  IMPLICIT NONE

  PRIVATE

  !> How the ocean is addressed
  !!
  !! A component name, a grid name and a field name are the __only__ handle
  !! this component has on its counterpart. Its grid type, resolution,
  !! programming language, process count and decomposition are not visible
  !! to the atmosphere, and no code path here depends on any of them.
  CHARACTER(LEN=*), PARAMETER :: ocean_comp_name = "ocean"
  CHARACTER(LEN=*), PARAMETER :: ocean_grid_name = "ocean_grid"

  !> Named as a constant because it is used more than once
  CHARACTER(LEN=*), PARAMETER :: field_sst = "sea_surface_temperature"

  !> The private ids of the fields defined by this module
  TYPE :: ocean_fields_t
    INTEGER :: heat_flux = -1
    INTEGER :: precipitation = -1
    INTEGER :: sst = -1
  END TYPE ocean_fields_t

  TYPE(ocean_fields_t), SAVE :: fields

  PUBLIC :: atm_ocean_setup
  PUBLIC :: atm_ocean_setup_post_enddef
  PUBLIC :: exchange_with_ocean

CONTAINS

  !> Declare what this component can exchange with an ocean
  !!
  !! __Before the synchronisation of definitions__, because a partner that
  !! wants to query these fields synchronises at a moment this component
  !! cannot know.
  SUBROUTINE atm_ocean_setup(model_timestep)

    CHARACTER(LEN=*), INTENT(IN) :: model_timestep

    CALL coupler_def_field( &
      fields%heat_flux, "heat_flux", 1, model_timestep, &
      "units: W m-2" // NEW_LINE('a') // &
      "standard_name: surface_downward_heat_flux_in_sea_water")

    CALL coupler_def_field( &
      fields%precipitation, "precipitation", 1, model_timestep, &
      "units: kg m-2 s-1" // NEW_LINE('a') // &
      "standard_name: precipitation_flux")

    ! Masked to the sea cells of this grid. The mask was defined once, by the
    ! basic module, because the river module needs its complement. This module
    ! only names it. A masked target point is not interpolated at all, so the
    ! atmosphere's land cells keep the value the model put there.
    CALL coupler_def_field( &
      fields%sst, field_sst, 1, model_timestep, &
      "units: degC" // NEW_LINE('a') // &
      "standard_name: sea_surface_temperature", &
      mask_name = atm_mask_sea)

  END SUBROUTINE atm_ocean_setup

  !> Find out what the configuration actually couples
  !!
  !! __After the definition phase has ended__, because that is when a field id
  !! learns its role.
  !!
  !! The sea surface temperature is __required__: if this module is called,
  !! the model has an ocean partner, so a missing couple is a configuration
  !! error.
  SUBROUTINE atm_ocean_setup_post_enddef()

    ! Warn if an offered field has no receiver
    CALL coupler_warn_if_not_source(fields%heat_flux)
    CALL coupler_warn_if_not_source(fields%precipitation)

    ! Required: a missing couple here is a configuration error
    CALL coupler_error_if_not_target( &
      fields%sst, &
      ocean_comp_name // "/" // ocean_grid_name // "/" // field_sst)

    ! Units are not checked here: this component declares what it expects
    ! (degC), and the couple is configured to deliver that. See
    ! `ocn_coupling_atm_mod` for a case where units are checked.
    CALL coupler_log(field_sst // " is coupled")

  END SUBROUTINE atm_ocean_setup_post_enddef

  !> Exchange one time step's worth of data with the ocean
  !!
  !! `sst_received` tells the model whether `sst` now holds new data.
  SUBROUTINE exchange_with_ocean( &
    heat_flux, precipitation, sst, sst_received)

    DOUBLE PRECISION, INTENT(IN) :: heat_flux(:)
    DOUBLE PRECISION, INTENT(IN) :: precipitation(:)
    DOUBLE PRECISION, INTENT(INOUT) :: sst(:)
    LOGICAL, INTENT(OUT) :: sst_received

    ! Puts before gets, to avoid deadlocks.
    CALL coupler_put(fields%heat_flux, heat_flux)
    CALL coupler_put(fields%precipitation, precipitation)

    CALL coupler_get(fields%sst, sst, sst_received)

  END SUBROUTINE exchange_with_ocean

END MODULE atm_coupling_ocean_mod
