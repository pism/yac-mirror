! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The atmosphere's coupler module: its wrapper around the coupling library
!!
!! This is the coupler module the coupling interface design guide
!! describes. The other coupling-related modules use this interface, which is
!! agnostic of any specific coupler.
!!
!! The coupler module is split across several files:
!!
!! - `atm_coupler_yac_mod` -- the YAC implementation
!! - `atm_coupler_none_mod` -- the implementation for builds without a
!!   coupling library
!! - this file -- picks one and re-exports it under the generic names
!!
!! __The choice is made at build time__, by the macro tested below. The
!! ocean of this example chooses at run time instead; see `ocn_coupler_mod`.
MODULE atm_coupler_mod

  ! Which implementation this build uses.
#ifdef USE_COUPLER_YAC
  USE atm_coupler_yac_mod, ONLY: CPL_MAX_GROUP_NAME_LEN, &
                                 coupler_group_name, coupler_mpi_handshake, &
                                 coupler_init_library, coupler_predef_comp, &
                                 coupler_def_comp, coupler_def_time, &
                                 coupler_def_domain, coupler_def_named_mask, &
                                 coupler_def_field, coupler_enddef, &
                                 coupler_field_is_source, &
                                 coupler_field_is_target, coupler_field_name, &
                                 coupler_put, coupler_get, &
                                 coupler_finalise, &
                                 coupler_log, coupler_error
#else
  USE atm_coupler_none_mod, ONLY: CPL_MAX_GROUP_NAME_LEN, &
                                  coupler_group_name, coupler_mpi_handshake, &
                                  coupler_init_library, coupler_predef_comp, &
                                  coupler_def_comp, coupler_def_time, &
                                  coupler_def_domain, coupler_def_named_mask, &
                                  coupler_def_field, coupler_enddef, &
                                  coupler_field_is_source, &
                                  coupler_field_is_target, coupler_field_name, &
                                  coupler_put, coupler_get, &
                                  coupler_finalise, &
                                  coupler_log, coupler_error
#endif

  IMPLICIT NONE

  PRIVATE

  ! Re-exported from the implementation.
  PUBLIC :: CPL_MAX_GROUP_NAME_LEN
  PUBLIC :: coupler_group_name
  PUBLIC :: coupler_mpi_handshake
  PUBLIC :: coupler_init_library
  PUBLIC :: coupler_predef_comp
  PUBLIC :: coupler_def_comp
  PUBLIC :: coupler_def_time
  PUBLIC :: coupler_def_domain
  PUBLIC :: coupler_def_named_mask
  PUBLIC :: coupler_def_field
  PUBLIC :: coupler_enddef
  PUBLIC :: coupler_field_is_source
  PUBLIC :: coupler_field_name
  PUBLIC :: coupler_put
  PUBLIC :: coupler_get
  PUBLIC :: coupler_finalise
  PUBLIC :: coupler_log
  PUBLIC :: coupler_error

  ! Written against the generic names, not specific to a coupling library.
  PUBLIC :: coupler_warn_if_not_source
  PUBLIC :: coupler_error_if_not_target

CONTAINS

  !> Report a field this component offers that no couple takes
  !!
  !! Not an error: a put to nobody does nothing. But an uncoupled offer
  !! leaves no trace anywhere, so it is worth logging.
  SUBROUTINE coupler_warn_if_not_source(field_id)

    INTEGER, INTENT(IN) :: field_id

    IF (.NOT. coupler_field_is_source(field_id)) &
      CALL coupler_log( &
        coupler_field_name(field_id) // " is the source of no couple, " // &
        "nobody receives it")

  END SUBROUTINE coupler_warn_if_not_source

  !> Stop the whole coupled system unless somebody provides this field
  !!
  !! `expected_source` names the expected provider, for the error message.
  SUBROUTINE coupler_error_if_not_target(field_id, expected_source)

    INTEGER, INTENT(IN) :: field_id
    CHARACTER(LEN=*), INTENT(IN) :: expected_source

    IF (.NOT. coupler_field_is_target(field_id)) &
      CALL coupler_error( &
        "no couple provides '" // coupler_field_name(field_id) // &
        "'; this component requires it from " // expected_source)

  END SUBROUTINE coupler_error_if_not_target

END MODULE atm_coupler_mod
