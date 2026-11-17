! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> Everything the ocean exchanges with the atmosphere
!!
!! One of the ocean's partner-specific coupling modules.
MODULE ocn_coupling_atm_mod

  USE ocn_coupler_mod, ONLY: coupler_def_field, coupler_field_is_target, &
                             coupler_warn_if_not_source, &
                             coupler_error_if_not_target, &
                             coupler_field_source, field_source_t, &
                             coupler_get_field_metadata_value, &
                             coupler_put, coupler_get, coupler_log, &
                             coupler_error

  IMPLICIT NONE

  PRIVATE

  !> The only handle this component has on its counterpart
  CHARACTER(LEN=*), PARAMETER :: atm_comp_name = "atmosphere"
  CHARACTER(LEN=*), PARAMETER :: atm_grid_name = "atmosphere_grid"

  CHARACTER(LEN=*), PARAMETER :: field_heat_flux = "heat_flux"
  CHARACTER(LEN=*), PARAMETER :: field_precipitation = "precipitation"
  CHARACTER(LEN=*), PARAMETER :: field_sst = "sea_surface_temperature"

  !> The unit this component reads the heat flux in
  !!
  !! One parameter for two uses: it states the convention in the field
  !! metadata, and it is what the source is checked against after `enddef`.
  CHARACTER(LEN=*), PARAMETER :: heat_flux_units = "W m-2"

  TYPE :: atm_fields_t
    INTEGER :: heat_flux = -1
    INTEGER :: precipitation = -1
    INTEGER :: sst = -1
    LOGICAL :: precipitation_coupled = .FALSE.
  END TYPE atm_fields_t

  TYPE(atm_fields_t), SAVE :: fields

  PUBLIC :: ocn_atm_setup
  PUBLIC :: ocn_atm_setup_post_enddef
  PUBLIC :: exchange_with_atmosphere

CONTAINS

  !> Declare what this component can exchange with an atmosphere
  !!
  !! Metadata states units; the heat flux unit is verified after `enddef`.
  SUBROUTINE ocn_atm_setup(model_timestep)

    CHARACTER(LEN=*), INTENT(IN) :: model_timestep

    CALL coupler_def_field( &
      fields%heat_flux, field_heat_flux, 1, model_timestep, &
      "units: " // heat_flux_units // NEW_LINE('a') // &
      "standard_name: surface_downward_heat_flux_in_sea_water")

    CALL coupler_def_field( &
      fields%precipitation, field_precipitation, 1, model_timestep, &
      "units: kg m-2 s-1" // NEW_LINE('a') // &
      "standard_name: precipitation_flux")

    CALL coupler_def_field( &
      fields%sst, field_sst, 1, model_timestep, &
      "units: K" // NEW_LINE('a') // &
      "standard_name: sea_surface_temperature")

  END SUBROUTINE ocn_atm_setup

  !> Check that the configuration provides what this component cannot do
  !! without
  !!
  !! After `enddef`. Heat flux is required; precipitation is optional.
  SUBROUTINE ocn_atm_setup_post_enddef()

    TYPE(field_source_t) :: heat_flux_source
    CHARACTER(LEN=:), ALLOCATABLE :: units

    CALL coupler_error_if_not_target( &
      fields%heat_flux, &
      atm_comp_name // "/" // atm_grid_name // "/" // field_heat_flux)

    ! Ask the couple who provides the heat flux, then verify the unit.
    heat_flux_source = coupler_field_source(fields%heat_flux)

    units = &
      coupler_get_field_metadata_value( &
        heat_flux_source%comp_name, heat_flux_source%grid_name, &
        heat_flux_source%field_name, "units")

    CALL coupler_log( &
      field_heat_flux // " comes from " // heat_flux_source%comp_name // &
      "/" // heat_flux_source%grid_name // "/" // &
      heat_flux_source%field_name // ", offered in " // units)

    ! Unstated units also fail; the check sees the raw metadata, not any
    ! scale_factor the couple applies.
    IF (units /= heat_flux_units) &
      CALL coupler_error( &
        heat_flux_source%comp_name // "/" // &
        heat_flux_source%grid_name // "/" // &
        heat_flux_source%field_name // " states '" // units // &
        "' where this component reads " // field_heat_flux // " as '" // &
        heat_flux_units // "'")

    ! The one field this module offers rather than asks for.
    CALL coupler_warn_if_not_source(fields%sst)

    fields%precipitation_coupled = &
      coupler_field_is_target(fields%precipitation)

    IF (fields%precipitation_coupled) THEN
      CALL coupler_log(field_precipitation // " is coupled")
    ELSE
      CALL coupler_log( &
        field_precipitation // " is not coupled, assuming none")
    END IF

  END SUBROUTINE ocn_atm_setup_post_enddef

  !> Exchange one time step's worth of data with the atmosphere
  SUBROUTINE exchange_with_atmosphere( &
    sst, heat_flux, precipitation, heat_flux_received)

    DOUBLE PRECISION, INTENT(IN) :: sst(:)
    DOUBLE PRECISION, INTENT(INOUT) :: heat_flux(:)
    DOUBLE PRECISION, INTENT(INOUT) :: precipitation(:)
    LOGICAL, INTENT(OUT) :: heat_flux_received

    ! Puts before gets, to avoid deadlocks.
    CALL coupler_put(fields%sst, sst)

    CALL coupler_get(fields%heat_flux, heat_flux, heat_flux_received)

    IF (fields%precipitation_coupled) &
      CALL coupler_get(fields%precipitation, precipitation)

  END SUBROUTINE exchange_with_atmosphere

END MODULE ocn_coupling_atm_mod
