! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The atmosphere's output coupling: everything it offers to be written out
!!
!! One of the atmosphere's partner-specific coupling modules.
!!
!! __It names no partner.__ It offers the model's variables; which component
!! receives them, on which grid and at which resolution, is determined by
!! the coupling configuration.
!!
!! __And it names no field.__ All variables in the model's variable list
!! (`atm_var_list_mod`) are automatically made available for output, under
!! the name and with the metadata the model recorded there.
!!
!! ## A component of its own
!!
!! A second component, `atmosphere_output`, offers the fields instead of the
!! `atmosphere` component. This module registers it with
!! `coupler_predef_comp` before the basic coupling module defines the model's
!! component.
!! Two reasons, and the first one leaves no choice:
!!
!! - __The names would otherwise collide.__ The partner modules that exchange
!!   them already define four of the offered variables on this grid:
!!   `heat_flux`, `precipitation`, `surface_runoff` and
!!   `sea_surface_temperature`. The coupling library addresses a field by
!!   component, grid and field name only. A component of its
!!   own is what lets this module offer the whole list without first
!!   comparing it against the couples the component already has.
!! - __It fixes the source lag, which a consumer cannot query.__ An output
!!   component always exchanges at the end of the model's time step. Its
!!   source lag is therefore one step by construction. The consumer that
!!   defines the couple knows this without asking.
!!
!! ## Offered and requested
!!
!! Every variable of the list is offered; only the ones somebody actually
!! receives are put. Which those are is not known until the definition phase
!! has ended. The list of puts is built then, from the role of each field,
!! and the time loop walks that shorter list. A model whose output is
!! configured down to three variables does not pay for the other twenty.
MODULE atm_coupling_output_mod

  USE atm_coupler_mod, ONLY: coupler_predef_comp, coupler_def_field, &
                             coupler_field_is_source, coupler_field_name, &
                             coupler_put, coupler_log
  USE atm_var_list_mod, ONLY: atm_var_list_t, atm_var_t, &
                              atm_var_list_size, atm_var_list_get

  IMPLICIT NONE

  PRIVATE

  !> The component through which the atmosphere offers its variables
  CHARACTER(LEN=*), PARAMETER :: output_comp_name = "atmosphere_output"

  !> One offered variable: the field standing for it, and where its data is
  TYPE :: output_var_t
    INTEGER :: field_id = -1
    DOUBLE PRECISION, POINTER :: values(:,:) => NULL()
  END TYPE output_var_t

  !> Everything offered, one entry per variable of the model's list
  TYPE(output_var_t), ALLOCATABLE, SAVE :: offered(:)

  !> The subset somebody receives; the only thing the time loop touches
  TYPE(output_var_t), ALLOCATABLE, SAVE :: requested(:)

  PUBLIC :: atm_output_init
  PUBLIC :: atm_output_setup
  PUBLIC :: atm_output_setup_post_enddef
  PUBLIC :: atm_output_finalise
  PUBLIC :: exchange_output

CONTAINS

  !> Register the output component
  !!
  !! Part of __initialisation__, and it has to run before the basic coupling
  !! module defines the model's component, because defining a component closes
  !! the phase in which components can be registered at all.
  SUBROUTINE atm_output_init()

    CALL coupler_predef_comp(output_comp_name)

  END SUBROUTINE atm_output_init

  !> Offer every variable of the model's list
  !!
  !! The fields are unmasked; a consumer that wants a subset names a mask in
  !! the couple definition.
  SUBROUTINE atm_output_setup(model_timestep, var_list)

    CHARACTER(LEN=*), INTENT(IN) :: model_timestep
    TYPE(atm_var_list_t), INTENT(IN) :: var_list

    TYPE(atm_var_t) :: var
    INTEGER :: i, num_vars
    CHARACTER(LEN=32) :: num_vars_string

    num_vars = atm_var_list_size(var_list)
    ALLOCATE(offered(num_vars))

    DO i = 1, num_vars
      var = atm_var_list_get(var_list, i)
      CALL coupler_def_field( &
        offered(i)%field_id, var%name, SIZE(var%values, 2), model_timestep, &
        var%metadata, comp = output_comp_name)
      offered(i)%values => var%values
    END DO

    WRITE(num_vars_string, '(I0)') num_vars
    CALL coupler_log( &
      "output: offering " // TRIM(num_vars_string) // " variables as " // &
      output_comp_name)

  END SUBROUTINE atm_output_setup

  !> Keep only the offered fields that somebody actually receives
  !!
  !! Called after the definition phase, when field roles are known.
  SUBROUTINE atm_output_setup_post_enddef()

    INTEGER :: i, num_requested
    CHARACTER(LEN=32) :: num_requested_string, num_offered_string

    num_requested = 0
    DO i = 1, SIZE(offered)
      IF (coupler_field_is_source(offered(i)%field_id)) &
        num_requested = num_requested + 1
    END DO

    ALLOCATE(requested(num_requested))

    num_requested = 0
    DO i = 1, SIZE(offered)
      IF (.NOT. coupler_field_is_source(offered(i)%field_id)) CYCLE
      num_requested = num_requested + 1
      requested(num_requested) = offered(i)
      CALL coupler_log( &
        "output:   " // coupler_field_name(offered(i)%field_id) // &
        " requested")
    END DO

    WRITE(num_requested_string, '(I0)') num_requested
    WRITE(num_offered_string, '(I0)') SIZE(offered)
    CALL coupler_log( &
      "output: " // TRIM(num_requested_string) // " of " // &
      TRIM(num_offered_string) // " offered variables requested")

  END SUBROUTINE atm_output_setup_post_enddef

  !> Hand out this time step's values
  !!
  !! No field arguments: the variable list already points at the model's
  !! arrays.
  SUBROUTINE exchange_output()

    INTEGER :: i

    DO i = 1, SIZE(requested)
      CALL coupler_put(requested(i)%field_id, requested(i)%values)
    END DO

  END SUBROUTINE exchange_output

  !> Release what this module allocated
  SUBROUTINE atm_output_finalise()

    IF (ALLOCATED(requested)) DEALLOCATE(requested)
    IF (ALLOCATED(offered)) DEALLOCATE(offered)

  END SUBROUTINE atm_output_finalise

END MODULE atm_coupling_output_mod
