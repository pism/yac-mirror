! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The atmosphere's coupler module for a build with no coupling library
!!
!! A component that is run standalone does not need a coupling library, and a
!! build of it should not have to link one. This implementation is what
!! `atm_coupler_mod` falls back to when the build names no backend: it
!! supplies every name the interface has and every one of them ends the run.
!!
!! A run with no partner enabled never enters the coupling layer:
!! `atm_coupling_is_coupled_run` answers false and the model skips all
!! coupling calls. Reaching one of these routines means the model asked for
!! a partner this executable was not built to couple to.
!!
!! The reporting routines refuse too: in a build with no coupling library,
!! a silent `coupler_log` would make a misconfigured run look correct.
!!
!! It also serves as a template when adding support for a different coupling
!! library: copy the file, implement the routines that the new library
!! supports, and leave the aborts in the rest -- they guard against use the
!! library does not cover.
MODULE atm_coupler_none_mod

  USE mpi
  USE icon_reader_mod, ONLY: icon_grid_t

  IMPLICIT NONE

  PRIVATE

  !> Longest group name the process-layout handshake accepts
  !!
  !! No library to take a limit from; 64 is enough for any group name.
  INTEGER, PARAMETER, PUBLIC :: CPL_MAX_GROUP_NAME_LEN = 64

  !> The same pair of shapes the other implementations offer
  INTERFACE coupler_put
    MODULE PROCEDURE coupler_put_2d
    MODULE PROCEDURE coupler_put_3d
  END INTERFACE coupler_put

  INTERFACE coupler_get
    MODULE PROCEDURE coupler_get_2d
    MODULE PROCEDURE coupler_get_3d
  END INTERFACE coupler_get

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
  PUBLIC :: coupler_field_is_target
  PUBLIC :: coupler_field_name
  PUBLIC :: coupler_put
  PUBLIC :: coupler_get
  PUBLIC :: coupler_finalise
  PUBLIC :: coupler_log
  PUBLIC :: coupler_error

CONTAINS

  FUNCTION coupler_group_name() RESULT(group_name)

    CHARACTER(LEN=:), ALLOCATABLE :: group_name

    group_name = ""
    CALL refuse("coupler_group_name")

  END FUNCTION coupler_group_name

  SUBROUTINE coupler_mpi_handshake(comm, group_names, group_comms)

    INTEGER, INTENT(IN) :: comm
    CHARACTER(LEN=CPL_MAX_GROUP_NAME_LEN), INTENT(IN) :: group_names(:)
    INTEGER, INTENT(OUT) :: group_comms(SIZE(group_names))

    IF (.FALSE.) PRINT *, comm
    group_comms = MPI_COMM_NULL
    CALL refuse("coupler_mpi_handshake")

  END SUBROUTINE coupler_mpi_handshake

  SUBROUTINE coupler_init_library(config_filename, comm)

    CHARACTER(LEN=*), INTENT(IN) :: config_filename
    INTEGER, INTENT(IN), OPTIONAL :: comm

    IF (.FALSE.) PRINT *, config_filename, PRESENT(comm)
    CALL refuse("coupler_init_library")

  END SUBROUTINE coupler_init_library

  SUBROUTINE coupler_predef_comp(comp_name)

    CHARACTER(LEN=*), INTENT(IN) :: comp_name

    IF (.FALSE.) PRINT *, comp_name
    CALL refuse("coupler_predef_comp")

  END SUBROUTINE coupler_predef_comp

  SUBROUTINE coupler_def_comp(comp_name)

    CHARACTER(LEN=*), INTENT(IN) :: comp_name

    IF (.FALSE.) PRINT *, comp_name
    CALL refuse("coupler_def_comp")

  END SUBROUTINE coupler_def_comp

  SUBROUTINE coupler_def_time(start_datetime, end_datetime)

    CHARACTER(LEN=*), INTENT(IN) :: start_datetime
    CHARACTER(LEN=*), INTENT(IN) :: end_datetime

    IF (.FALSE.) PRINT *, start_datetime, end_datetime
    CALL refuse("coupler_def_time")

  END SUBROUTINE coupler_def_time

  SUBROUTINE coupler_def_domain(grid_name, grid)

    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    TYPE(icon_grid_t), INTENT(IN) :: grid

    IF (.FALSE.) PRINT *, grid_name, STORAGE_SIZE(grid)
    CALL refuse("coupler_def_domain")

  END SUBROUTINE coupler_def_domain

  SUBROUTINE coupler_def_named_mask(mask_name, is_valid)

    CHARACTER(LEN=*), INTENT(IN) :: mask_name
    LOGICAL, INTENT(IN) :: is_valid(:)

    IF (.FALSE.) PRINT *, mask_name, is_valid
    CALL refuse("coupler_def_named_mask")

  END SUBROUTINE coupler_def_named_mask

  SUBROUTINE coupler_def_field( &
    field_id, field_name, collection_size, timestep, metadata, mask_name, comp)

    INTEGER, INTENT(OUT) :: field_id
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: collection_size
    CHARACTER(LEN=*), INTENT(IN) :: timestep
    CHARACTER(LEN=*), INTENT(IN) :: metadata
    CHARACTER(LEN=*), INTENT(IN), OPTIONAL :: mask_name
    CHARACTER(LEN=*), INTENT(IN), OPTIONAL :: comp

    IF (.FALSE.) PRINT *, field_name, collection_size, &
      timestep, metadata, PRESENT(mask_name), PRESENT(comp)
    field_id = -1
    CALL refuse("coupler_def_field")

  END SUBROUTINE coupler_def_field

  SUBROUTINE coupler_enddef()

    CALL refuse("coupler_enddef")

  END SUBROUTINE coupler_enddef

  FUNCTION coupler_field_is_source(field_id) RESULT(is_source)

    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: is_source

    IF (.FALSE.) PRINT *, field_id
    is_source = .FALSE.
    CALL refuse("coupler_field_is_source")

  END FUNCTION coupler_field_is_source

  FUNCTION coupler_field_is_target(field_id) RESULT(is_target)

    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: is_target

    IF (.FALSE.) PRINT *, field_id
    is_target = .FALSE.
    CALL refuse("coupler_field_is_target")

  END FUNCTION coupler_field_is_target

  FUNCTION coupler_field_name(field_id) RESULT(field_name)

    INTEGER, INTENT(IN) :: field_id
    CHARACTER(LEN=:), ALLOCATABLE :: field_name

    IF (.FALSE.) PRINT *, field_id
    field_name = ""
    CALL refuse("coupler_field_name")

  END FUNCTION coupler_field_name

  !> One specific per shape, as in every implementation, so that the generic
  !! resolves the same way whichever one the build selected.
  SUBROUTINE coupler_put_2d(field_id, values, sent)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, INTENT(IN) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

    IF (.FALSE.) PRINT *, field_id, values
    IF (PRESENT(sent)) sent = .FALSE.
    CALL refuse("coupler_put")

  END SUBROUTINE coupler_put_2d

  SUBROUTINE coupler_put_3d(field_id, values, sent)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, INTENT(IN) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

    IF (.FALSE.) PRINT *, field_id, values
    IF (PRESENT(sent)) sent = .FALSE.
    CALL refuse("coupler_put")

  END SUBROUTINE coupler_put_3d

  SUBROUTINE coupler_get_2d(field_id, values, received)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, INTENT(INOUT) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

    IF (.FALSE.) PRINT *, field_id, values
    IF (PRESENT(received)) received = .FALSE.
    CALL refuse("coupler_get")

  END SUBROUTINE coupler_get_2d

  SUBROUTINE coupler_get_3d(field_id, values, received)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, INTENT(INOUT) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

    IF (.FALSE.) PRINT *, field_id, values
    IF (PRESENT(received)) received = .FALSE.
    CALL refuse("coupler_get")

  END SUBROUTINE coupler_get_3d

  SUBROUTINE coupler_finalise()

    CALL refuse("coupler_finalise")

  END SUBROUTINE coupler_finalise

  SUBROUTINE coupler_log(message)

    CHARACTER(LEN=*), INTENT(IN) :: message

    IF (.FALSE.) PRINT *, message
    CALL refuse("coupler_log")

  END SUBROUTINE coupler_log

  SUBROUTINE coupler_error(message)

    CHARACTER(LEN=*), INTENT(IN) :: message

    IF (.FALSE.) PRINT *, message
    CALL refuse("coupler_error")

  END SUBROUTINE coupler_error

  !> End the run, saying which routine was reached and why it cannot work
  !!
  !! By hand, because there is no library here to hand it to. Every process
  !! that gets here is about to be as stuck as the one reporting, so the whole
  !! run ends rather than this process alone.
  SUBROUTINE refuse(routine)

    CHARACTER(LEN=*), INTENT(IN) :: routine

    INTEGER :: ierror

    WRITE(0, '(A)') &
      " ERROR [atmosphere] " // routine // " was called, but this " // &
      "executable was built without a coupling library; it can only be " // &
      "run with no coupling partner"
    FLUSH(0)
    CALL MPI_Abort(MPI_COMM_WORLD, 1, ierror)

  END SUBROUTINE refuse

END MODULE atm_coupler_none_mod
