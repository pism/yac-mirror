! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The ocean's coupler module for a run with no coupling library
!!
!! Every binding ends the run. Selected when no coupling library is linked
!! or when the run asks for `--coupler none`.
MODULE ocn_coupler_none_mod

  USE mpi
  USE icon_reader_mod, ONLY: icon_grid_t
  USE ocn_coupler_base_mod, ONLY: coupler_base_t, field_source_t

  IMPLICIT NONE

  PRIVATE

  !> The name this implementation answers to on the command line
  CHARACTER(LEN=*), PARAMETER, PUBLIC :: coupler_none_name = "none"

  TYPE, EXTENDS(coupler_base_t), PUBLIC :: coupler_none_t
  CONTAINS
    PROCEDURE :: init => none_init
    PROCEDURE :: get_comp_comm => none_get_comp_comm
    PROCEDURE :: def_time => none_def_time
    PROCEDURE :: def_domain => none_def_domain
    PROCEDURE :: def_field => none_def_field
    PROCEDURE :: enddef => none_enddef
    PROCEDURE :: field_name => none_field_name
    PROCEDURE :: field_is_source => none_field_is_source
    PROCEDURE :: field_is_target => none_field_is_target
    PROCEDURE :: field_source => none_field_source
    PROCEDURE :: field_metadata => none_field_metadata
    PROCEDURE :: put_2d => none_put_2d
    PROCEDURE :: put_3d => none_put_3d
    PROCEDURE :: get_2d => none_get_2d
    PROCEDURE :: get_3d => none_get_3d
    PROCEDURE :: finalise => none_finalise
    PROCEDURE :: log => none_log
    PROCEDURE :: error => none_error
  END TYPE coupler_none_t

CONTAINS

  SUBROUTINE none_init(this, comp_name, config_filename)

    CLASS(coupler_none_t), INTENT(INOUT) :: this
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: config_filename

    IF (.FALSE.) &
      PRINT *, STORAGE_SIZE(this), comp_name, config_filename
    CALL refuse("coupler_init")

  END SUBROUTINE none_init

  FUNCTION none_get_comp_comm(this) RESULT(comp_comm)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER :: comp_comm

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
    comp_comm = MPI_COMM_NULL
    CALL refuse("coupler_get_comp_comm")

  END FUNCTION none_get_comp_comm

  SUBROUTINE none_def_time(this, start_datetime, end_datetime)

    CLASS(coupler_none_t), INTENT(INOUT) :: this
    CHARACTER(LEN=*), INTENT(IN) :: start_datetime
    CHARACTER(LEN=*), INTENT(IN) :: end_datetime

    IF (.FALSE.) &
      PRINT *, STORAGE_SIZE(this), start_datetime, end_datetime
    CALL refuse("coupler_def_time")

  END SUBROUTINE none_def_time

  SUBROUTINE none_def_domain(this, grid_name, grid)

    CLASS(coupler_none_t), INTENT(INOUT) :: this
    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    TYPE(icon_grid_t), INTENT(IN) :: grid

    IF (.FALSE.) &
      PRINT *, STORAGE_SIZE(this), grid_name, STORAGE_SIZE(grid)
    CALL refuse("coupler_def_domain")

  END SUBROUTINE none_def_domain

  SUBROUTINE none_def_field( &
    this, field_id, field_name, collection_size, timestep, metadata)

    CLASS(coupler_none_t), INTENT(INOUT) :: this
    INTEGER, INTENT(OUT) :: field_id
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: collection_size
    CHARACTER(LEN=*), INTENT(IN) :: timestep
    CHARACTER(LEN=*), INTENT(IN) :: metadata

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_name, &
      collection_size, timestep, metadata
    field_id = -1
    CALL refuse("coupler_def_field")

  END SUBROUTINE none_def_field

  SUBROUTINE none_enddef(this)

    CLASS(coupler_none_t), INTENT(INOUT) :: this

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
    CALL refuse("coupler_enddef")

  END SUBROUTINE none_enddef

  FUNCTION none_field_name(this, field_id) RESULT(field_name)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    CHARACTER(LEN=:), ALLOCATABLE :: field_name

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_id
    field_name = ""
    CALL refuse("coupler_field_name")

  END FUNCTION none_field_name

  FUNCTION none_field_is_source(this, field_id) RESULT(has_role)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: has_role

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_id
    has_role = .FALSE.
    CALL refuse("coupler_field_is_source")

  END FUNCTION none_field_is_source

  FUNCTION none_field_is_target(this, field_id) RESULT(has_role)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: has_role

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_id
    has_role = .FALSE.
    CALL refuse("coupler_field_is_target")

  END FUNCTION none_field_is_target

  FUNCTION none_field_source(this, field_id) RESULT(source)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    TYPE(field_source_t) :: source

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_id
    source%comp_name = ""
    source%grid_name = ""
    source%field_name = ""
    CALL refuse("coupler_field_source")

  END FUNCTION none_field_source

  FUNCTION none_field_metadata(this, comp_name, grid_name, field_name) &
    RESULT(metadata)

    CLASS(coupler_none_t), INTENT(IN) :: this
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    CHARACTER(LEN=:), ALLOCATABLE :: metadata

    IF (.FALSE.) &
      PRINT *, STORAGE_SIZE(this), comp_name, grid_name, field_name
    metadata = ""
    CALL refuse("coupler_field_metadata")

  END FUNCTION none_field_metadata

  SUBROUTINE none_finalise(this)

    CLASS(coupler_none_t), INTENT(INOUT) :: this

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
    CALL refuse("coupler_finalise")

  END SUBROUTINE none_finalise

  !> Report something from the component's first process
  SUBROUTINE none_log(this, message)

    CLASS(coupler_none_t), INTENT(IN) :: this
    CHARACTER(LEN=*), INTENT(IN) :: message

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), message
    CALL refuse("coupler_log")

  END SUBROUTINE none_log

  !> Stop the whole coupled system
  !!
  !! By hand; no library to delegate to.
  SUBROUTINE none_error(this, message)

    CLASS(coupler_none_t), INTENT(IN) :: this
    CHARACTER(LEN=*), INTENT(IN) :: message

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), message
    CALL refuse("coupler_error")

  END SUBROUTINE none_error

  SUBROUTINE none_put_2d(this, field_id, values, sent)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_id, values
    IF (PRESENT(sent)) sent = .FALSE.
    CALL refuse("coupler_put")

  END SUBROUTINE none_put_2d

  SUBROUTINE none_put_3d(this, field_id, values, sent)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_id, values
    IF (PRESENT(sent)) sent = .FALSE.
    CALL refuse("coupler_put")

  END SUBROUTINE none_put_3d

  SUBROUTINE none_get_2d(this, field_id, values, received)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_id, values
    IF (PRESENT(received)) received = .FALSE.
    CALL refuse("coupler_get")

  END SUBROUTINE none_get_2d

  SUBROUTINE none_get_3d(this, field_id, values, received)

    CLASS(coupler_none_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this), field_id, values
    IF (PRESENT(received)) received = .FALSE.
    CALL refuse("coupler_get")

  END SUBROUTINE none_get_3d

  !> End the run, naming the operation this implementation does not have
  !!
  !! Aborts via `MPI_Abort`; no library to delegate to.
  SUBROUTINE refuse(operation)

    CHARACTER(LEN=*), INTENT(IN) :: operation

    INTEGER :: ierror

    WRITE(0, '(A)') &
      " ERROR [ocean] " // operation // " was called, but this run has " // &
      "no coupling library; it can only run with no coupling partner"
    FLUSH(0)
    CALL MPI_Abort(MPI_COMM_WORLD, 1, ierror)

  END SUBROUTINE refuse

END MODULE ocn_coupler_none_mod
