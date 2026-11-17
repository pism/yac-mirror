! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> Everything the atmosphere exchanges with the radiation component
!!
!! One of the partner-specific coupling modules of the atmosphere, and the only
!! place in the component where the radiation component is named.
!!
!! The radiation is a parameterisation run as a component of its own: the
!! atmosphere offers its state and receives the radiative heating computed
!! from that state, in the same exchange. Both directions carry a field with
!! levels, laid out as `(cells, levels)`.
MODULE atm_coupling_radiation_mod

  USE atm_coupler_mod, ONLY: coupler_def_field, &
                             coupler_warn_if_not_source, &
                             coupler_error_if_not_target, &
                             coupler_put, coupler_get, coupler_log

  IMPLICIT NONE

  PRIVATE

  !> How the radiation component is addressed
  CHARACTER(LEN=*), PARAMETER :: radiation_comp_name = "radiation"
  CHARACTER(LEN=*), PARAMETER :: radiation_grid_name = "radiation_grid"

  !> Named as constants because they are used more than once
  CHARACTER(LEN=*), PARAMETER :: field_heating = "radiative_heating_rate"
  CHARACTER(LEN=*), PARAMETER :: field_net_flux = &
    "surface_net_downward_radiative_flux"

  !> The private ids of the fields defined by this module
  TYPE :: radiation_fields_t
    INTEGER :: air_temperature = -1
    INTEGER :: surface_temperature = -1
    INTEGER :: heating = -1
    INTEGER :: net_flux = -1
  END TYPE radiation_fields_t

  TYPE(radiation_fields_t), SAVE :: fields

  PUBLIC :: atm_radiation_setup
  PUBLIC :: atm_radiation_setup_post_enddef
  PUBLIC :: exchange_with_radiation

CONTAINS

  !> Declare what this component can exchange with a radiation scheme
  !!
  !! `num_levels` is the vertical extent of the model. The radiation component
  !! takes its own from the collection size declared here.
  SUBROUTINE atm_radiation_setup(model_timestep, num_levels)

    CHARACTER(LEN=*), INTENT(IN) :: model_timestep
    INTEGER, INTENT(IN) :: num_levels

    CALL coupler_def_field( &
      fields%air_temperature, "air_temperature", num_levels, model_timestep, &
      "units: K" // NEW_LINE('a') // "standard_name: air_temperature")

    CALL coupler_def_field( &
      fields%surface_temperature, "surface_temperature", 1, model_timestep, &
      "units: K" // NEW_LINE('a') // "standard_name: surface_temperature")

    CALL coupler_def_field( &
      fields%heating, field_heating, num_levels, model_timestep, &
      "units: K s-1" // NEW_LINE('a') // &
      "standard_name: tendency_of_air_temperature_due_to_radiative_heating")

    CALL coupler_def_field( &
      fields%net_flux, field_net_flux, 1, model_timestep, &
      "units: W m-2" // NEW_LINE('a') // &
      "standard_name: surface_net_downward_radiative_flux")

  END SUBROUTINE atm_radiation_setup

  !> Find out what the configuration actually couples
  !!
  !! Both received fields are __required__: if this module is called, the
  !! model has a radiation partner. Running on without the heating it asked
  !! for would be a different model rather than a degraded one.
  SUBROUTINE atm_radiation_setup_post_enddef()

    CALL coupler_warn_if_not_source(fields%air_temperature)
    CALL coupler_warn_if_not_source(fields%surface_temperature)

    CALL coupler_error_if_not_target( &
      fields%heating, &
      radiation_comp_name // "/" // radiation_grid_name // "/" // &
      field_heating)
    CALL coupler_error_if_not_target( &
      fields%net_flux, &
      radiation_comp_name // "/" // radiation_grid_name // "/" // &
      field_net_flux)

    CALL coupler_log(field_heating // " and " // field_net_flux // &
                     " are coupled")

  END SUBROUTINE atm_radiation_setup_post_enddef

  !> Offer the state of this time step and take the radiation computed from it
  !!
  !! `received` tells the model whether `heating` and `net_flux` now hold new
  !! data. Between two radiation calls they keep the previous values.
  SUBROUTINE exchange_with_radiation( &
    air_temperature, surface_temperature, heating, net_flux, received)

    DOUBLE PRECISION, INTENT(IN) :: air_temperature(:,:)
    DOUBLE PRECISION, INTENT(IN) :: surface_temperature(:)
    DOUBLE PRECISION, INTENT(INOUT) :: heating(:,:)
    DOUBLE PRECISION, INTENT(INOUT) :: net_flux(:)
    LOGICAL, INTENT(OUT) :: received

    LOGICAL :: net_flux_received

    ! Puts before gets: the radiation component computes its answer from
    ! exactly these values.
    CALL coupler_put(fields%air_temperature, air_temperature)
    CALL coupler_put(fields%surface_temperature, surface_temperature)

    CALL coupler_get(fields%heating, heating, received)
    CALL coupler_get(fields%net_flux, net_flux, net_flux_received)
    received = received .AND. net_flux_received

  END SUBROUTINE exchange_with_radiation

END MODULE atm_coupling_radiation_mod
