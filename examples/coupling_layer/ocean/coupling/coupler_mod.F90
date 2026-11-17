! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The coupler module of the ocean: its wrapper around the coupling library
!!
!! The other coupling-related modules use this interface, which is agnostic
!! of any specific coupler.
!!
!! The coupler module is split across several files:
!!
!! - `ocn_coupler_base_mod` -- the abstract base type
!! - `ocn_coupler_yac_mod` -- the YAC implementation
!! - `ocn_coupler_none_mod` -- the implementation for runs without a
!!   coupling library
!! - this file -- picks one at run time and re-exports it under the generic
!!   names
!!
!! __The choice is made at run time__, by a name the model passes in. The
!! atmosphere of this example chooses at build time instead; see
!! `atm_coupler_mod`.
MODULE ocn_coupler_mod

  USE icon_reader_mod, ONLY: icon_grid_t
  USE ocn_coupler_base_mod, ONLY: coupler_base_t, coupler_abort, &
                                  field_source_t
#ifdef USE_COUPLER_YAC
  USE ocn_coupler_yac_mod, ONLY: coupler_yac_t, coupler_yac_name
#endif
  USE ocn_coupler_none_mod, ONLY: coupler_none_t, coupler_none_name

  IMPLICIT NONE

  PRIVATE

  !> Default coupling library for this component
#ifdef USE_COUPLER_YAC
  CHARACTER(LEN=*), PARAMETER, PUBLIC :: coupler_default_name = coupler_yac_name
#else
  CHARACTER(LEN=*), PARAMETER, PUBLIC :: &
    coupler_default_name = coupler_none_name
#endif

  !> The definition state of the coupling of this component
  !!
  !! The concrete type is decided in `coupler_init` and not visible
  !! elsewhere.
  CLASS(coupler_base_t), ALLOCATABLE, SAVE :: state

  PUBLIC :: coupler_init
  PUBLIC :: coupler_def_time
  PUBLIC :: coupler_def_domain
  PUBLIC :: coupler_def_field
  PUBLIC :: coupler_field_name
  PUBLIC :: coupler_enddef
  PUBLIC :: coupler_field_is_target
  PUBLIC :: field_source_t
  PUBLIC :: coupler_field_source
  PUBLIC :: coupler_get_field_metadata_value
  PUBLIC :: coupler_warn_if_not_source
  PUBLIC :: coupler_error_if_not_target
  !> Offer one field; generic for 2D and 3D
  INTERFACE coupler_put
    MODULE PROCEDURE coupler_put_2d
    MODULE PROCEDURE coupler_put_3d
  END INTERFACE coupler_put

  !> Accept one field from whoever the configuration couples it to
  INTERFACE coupler_get
    MODULE PROCEDURE coupler_get_2d
    MODULE PROCEDURE coupler_get_3d
  END INTERFACE coupler_get

  PUBLIC :: coupler_put
  PUBLIC :: coupler_get
  PUBLIC :: coupler_finalise
  PUBLIC :: coupler_get_comp_comm
  PUBLIC :: coupler_log
  PUBLIC :: coupler_error

CONTAINS

  !> Allocate the chosen implementation and initialise it
  SUBROUTINE coupler_init(coupler_name, comp_name, config_filename)

    CHARACTER(LEN=*), INTENT(IN) :: coupler_name
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: config_filename

    SELECT CASE (coupler_name)
#ifdef USE_COUPLER_YAC
      CASE (coupler_yac_name)
        ALLOCATE(coupler_yac_t :: state)
#endif
      CASE (coupler_none_name)
        ALLOCATE(coupler_none_t :: state)
      CASE DEFAULT
        CALL coupler_abort( &
          " ERROR [" // comp_name // "] no coupling library called '" // &
          coupler_name // "' is built into this executable")
    END SELECT

    CALL state%init(comp_name, config_filename)

  END SUBROUTINE coupler_init

  !> State the calendar and the period this component runs
  SUBROUTINE coupler_def_time(start_datetime, end_datetime)

    CHARACTER(LEN=*), INTENT(IN) :: start_datetime
    CHARACTER(LEN=*), INTENT(IN) :: end_datetime

    CALL state%def_time(start_datetime, end_datetime)

  END SUBROUTINE coupler_def_time

  !> Describe the whole domain of the component in one call
  SUBROUTINE coupler_def_domain(grid_name, grid)

    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    TYPE(icon_grid_t), INTENT(IN) :: grid

    CALL state%def_domain(grid_name, grid)

  END SUBROUTINE coupler_def_domain

  !> Declare one field of this component, with the conventions it follows
  SUBROUTINE coupler_def_field( &
    field_id, field_name, collection_size, timestep, metadata)

    INTEGER, INTENT(OUT) :: field_id
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: collection_size
    CHARACTER(LEN=*), INTENT(IN) :: timestep
    CHARACTER(LEN=*), INTENT(IN) :: metadata

    CALL state%def_field( &
      field_id, field_name, collection_size, timestep, metadata)

  END SUBROUTINE coupler_def_field

  !> Name of a field, for messages
  FUNCTION coupler_field_name(field_id) RESULT(field_name)

    INTEGER, INTENT(IN) :: field_id
    CHARACTER(LEN=:), ALLOCATABLE :: field_name

    field_name = state%field_name(field_id)

  END FUNCTION coupler_field_name

  !> End the definition phase and compute the interpolation weights
  SUBROUTINE coupler_enddef()

    CALL state%enddef()

  END SUBROUTINE coupler_enddef

  !> Is anybody providing this field?
  FUNCTION coupler_field_is_target(field_id) RESULT(is_target)

    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: is_target

    is_target = state%field_is_target(field_id)

  END FUNCTION coupler_field_is_target

  !> Which component, grid and field provide one this component accepts
  FUNCTION coupler_field_source(field_id) RESULT(source)

    INTEGER, INTENT(IN) :: field_id
    TYPE(field_source_t) :: source

    source = state%field_source(field_id)

  END FUNCTION coupler_field_source

  !> One entry of the metadata of another component for one of its fields
  FUNCTION coupler_get_field_metadata_value( &
    comp_name, grid_name, field_name, key) RESULT(value)

    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    CHARACTER(LEN=*), INTENT(IN) :: key
    CHARACTER(LEN=:), ALLOCATABLE :: value

    value = &
      state%get_field_metadata_value(comp_name, grid_name, field_name, key)

  END FUNCTION coupler_get_field_metadata_value

  !> Report a field this component offers that no couple takes
  SUBROUTINE coupler_warn_if_not_source(field_id)

    INTEGER, INTENT(IN) :: field_id

    CALL state%warn_if_not_source(field_id)

  END SUBROUTINE coupler_warn_if_not_source

  !> Stop the whole coupled system unless somebody provides this field
  SUBROUTINE coupler_error_if_not_target(field_id, expected_source)

    INTEGER, INTENT(IN) :: field_id
    CHARACTER(LEN=*), INTENT(IN) :: expected_source

    CALL state%error_if_not_target(field_id, expected_source)

  END SUBROUTINE coupler_error_if_not_target

  !> A two-dimensional field: one value per point
  SUBROUTINE coupler_put_2d(field_id, values, sent)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

    CALL state%put(field_id, values, sent)

  END SUBROUTINE coupler_put_2d

  !> A three-dimensional field, laid out as `(points, levels)`
  SUBROUTINE coupler_put_3d(field_id, values, sent)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

    CALL state%put(field_id, values, sent)

  END SUBROUTINE coupler_put_3d

  !> A two-dimensional field: one value per point
  SUBROUTINE coupler_get_2d(field_id, values, received)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

    CALL state%get(field_id, values, received)

  END SUBROUTINE coupler_get_2d

  !> A three-dimensional field, laid out as `(points, levels)`
  SUBROUTINE coupler_get_3d(field_id, values, received)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

    CALL state%get(field_id, values, received)

  END SUBROUTINE coupler_get_3d

  !> Shut the coupling library down
  SUBROUTINE coupler_finalise()

    CALL state%finalise()

  END SUBROUTINE coupler_finalise

  !> A communicator over the processes of this component
  !!
  !! __The caller owns what comes back and has to free it.__ Every call
  !! produces a new communicator.
  FUNCTION coupler_get_comp_comm() RESULT(comp_comm)

    INTEGER :: comp_comm

    comp_comm = state%get_comp_comm()

  END FUNCTION coupler_get_comp_comm

  !> Report something from the first process of the component
  !!
  !! Guarded: safe to call before or after the coupler exists.
  SUBROUTINE coupler_log(message)

    CHARACTER(LEN=*), INTENT(IN) :: message

    IF (ALLOCATED(state)) CALL state%log(message)

  END SUBROUTINE coupler_log

  !> Stop the whole coupled system because the configuration does not meet an
  !! assumption of this component
  SUBROUTINE coupler_error(message)

    CHARACTER(LEN=*), INTENT(IN) :: message

    IF (ALLOCATED(state)) THEN
      CALL state%error(message)
    ELSE
      CALL coupler_abort(" ERROR configuration: " // message)
    END IF

  END SUBROUTINE coupler_error

END MODULE ocn_coupler_mod
