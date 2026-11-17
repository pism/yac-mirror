! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> Abstract base type of the ocean's coupler module
!!
!! Deferred bindings for everything that needs a coupling library; ordinary
!! bindings for logging, reporting and the two role checks. Adding a second
!! library requires a second extending type and nothing else.
MODULE ocn_coupler_base_mod

  USE mpi
  USE icon_reader_mod, ONLY: icon_grid_t

  IMPLICIT NONE

  PRIVATE

  !> Where a field this component accepts comes from
  !!
  !! The three names that address one field of one component. Reported after
  !! the definition phase, because which component provides a field is the
  !! coupled system's decision.
  TYPE, PUBLIC :: field_source_t
    CHARACTER(LEN=:), ALLOCATABLE :: comp_name
    CHARACTER(LEN=:), ALLOCATABLE :: grid_name
    CHARACTER(LEN=:), ALLOCATABLE :: field_name
  END TYPE field_source_t

  !> The contract every coupler implementation must satisfy
  TYPE, ABSTRACT, PUBLIC :: coupler_base_t
  CONTAINS
    PROCEDURE(init_i), DEFERRED :: init
    PROCEDURE(get_comp_comm_i), DEFERRED :: get_comp_comm
    PROCEDURE(def_time_i), DEFERRED :: def_time
    PROCEDURE(def_domain_i), DEFERRED :: def_domain
    PROCEDURE(def_field_i), DEFERRED :: def_field
    PROCEDURE(enddef_i), DEFERRED :: enddef
    PROCEDURE(field_name_i), DEFERRED :: field_name
    PROCEDURE(field_role_i), DEFERRED :: field_is_source
    PROCEDURE(field_role_i), DEFERRED :: field_is_target
    PROCEDURE(field_source_i), DEFERRED :: field_source
    PROCEDURE(field_metadata_i), DEFERRED :: field_metadata
    ! Deferred: handing arrays to a coupling library is library-specific.
    PROCEDURE(put_2d_i), DEFERRED :: put_2d
    PROCEDURE(put_3d_i), DEFERRED :: put_3d
    GENERIC :: put => put_2d, put_3d
    PROCEDURE(get_2d_i), DEFERRED :: get_2d
    PROCEDURE(get_3d_i), DEFERRED :: get_3d
    GENERIC :: get => get_2d, get_3d
    PROCEDURE(finalise_i), DEFERRED :: finalise
    PROCEDURE(log_i), DEFERRED :: log
    PROCEDURE(error_i), DEFERRED :: error
    ! Inherited; not library-specific.
    PROCEDURE :: warn_if_not_source => coupler_base_warn_if_not_source
    PROCEDURE :: error_if_not_target => coupler_base_error_if_not_target
    PROCEDURE :: get_field_metadata_value => coupler_base_field_metadata_value
  END TYPE coupler_base_t

  ABSTRACT INTERFACE

    !> Bring the coupling library up and register the component
    SUBROUTINE init_i(this, comp_name, config_filename)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(INOUT) :: this
      CHARACTER(LEN=*), INTENT(IN) :: comp_name
      CHARACTER(LEN=*), INTENT(IN) :: config_filename
    END SUBROUTINE init_i

    !> A communicator over the processes of this component
    !!
    !! Every call produces a new communicator. The caller must free it.
    FUNCTION get_comp_comm_i(this) RESULT(comp_comm)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      INTEGER :: comp_comm
    END FUNCTION get_comp_comm_i

    !> State the calendar and the period this component runs
    SUBROUTINE def_time_i(this, start_datetime, end_datetime)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(INOUT) :: this
      CHARACTER(LEN=*), INTENT(IN) :: start_datetime
      CHARACTER(LEN=*), INTENT(IN) :: end_datetime
    END SUBROUTINE def_time_i

    !> Describe the whole domain of the component in one call
    SUBROUTINE def_domain_i(this, grid_name, grid)
      IMPORT :: coupler_base_t, icon_grid_t
      CLASS(coupler_base_t), INTENT(INOUT) :: this
      CHARACTER(LEN=*), INTENT(IN) :: grid_name
      TYPE(icon_grid_t), INTENT(IN) :: grid
    END SUBROUTINE def_domain_i

    !> Declare one field of this component, with the conventions it follows
    SUBROUTINE def_field_i( &
      this, field_id, field_name, collection_size, timestep, metadata)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(INOUT) :: this
      INTEGER, INTENT(OUT) :: field_id
      CHARACTER(LEN=*), INTENT(IN) :: field_name
      INTEGER, INTENT(IN) :: collection_size
      CHARACTER(LEN=*), INTENT(IN) :: timestep
      CHARACTER(LEN=*), INTENT(IN) :: metadata
    END SUBROUTINE def_field_i

    !> End the definition phase and compute the interpolation weights
    SUBROUTINE enddef_i(this)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(INOUT) :: this
    END SUBROUTINE enddef_i

    !> Name of a field, for messages
    FUNCTION field_name_i(this, field_id) RESULT(field_name)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      INTEGER, INTENT(IN) :: field_id
      CHARACTER(LEN=:), ALLOCATABLE :: field_name
    END FUNCTION field_name_i

    !> Whether the configuration gave this field the role asked about
    !!
    !! Shared interface for both role queries. Answers after the definition
    !! phase.
    FUNCTION field_role_i(this, field_id) RESULT(has_role)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      INTEGER, INTENT(IN) :: field_id
      LOGICAL :: has_role
    END FUNCTION field_role_i

    !> Which component, grid and field provide one this component accepts
    !!
    !! Answers after enddef, only for fields that have a source. Check the
    !! role first.
    FUNCTION field_source_i(this, field_id) RESULT(source)
      IMPORT :: coupler_base_t, field_source_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      INTEGER, INTENT(IN) :: field_id
      TYPE(field_source_t) :: source
    END FUNCTION field_source_i

    !> The full metadata string of another component's field
    !!
    !! Returns the raw string; key lookup is done above this interface.
    FUNCTION field_metadata_i(this, comp_name, grid_name, field_name) &
      RESULT(metadata)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      CHARACTER(LEN=*), INTENT(IN) :: comp_name
      CHARACTER(LEN=*), INTENT(IN) :: grid_name
      CHARACTER(LEN=*), INTENT(IN) :: field_name
      CHARACTER(LEN=:), ALLOCATABLE :: metadata
    END FUNCTION field_metadata_i

    !> A two-dimensional field: one value per point
    !!
    !! The library checks the array shape against the field's definition.
    SUBROUTINE put_2d_i(this, field_id, values, sent)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      INTEGER, INTENT(IN) :: field_id
      DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:)
      LOGICAL, OPTIONAL, INTENT(OUT) :: sent
    END SUBROUTINE put_2d_i

    !> A three-dimensional field, laid out as `(points, levels)`
    SUBROUTINE put_3d_i(this, field_id, values, sent)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      INTEGER, INTENT(IN) :: field_id
      DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:,:)
      LOGICAL, OPTIONAL, INTENT(OUT) :: sent
    END SUBROUTINE put_3d_i

    !> A two-dimensional field: one value per point
    SUBROUTINE get_2d_i(this, field_id, values, received)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      INTEGER, INTENT(IN) :: field_id
      DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:)
      LOGICAL, OPTIONAL, INTENT(OUT) :: received
    END SUBROUTINE get_2d_i

    !> A three-dimensional field, laid out as `(points, levels)`
    SUBROUTINE get_3d_i(this, field_id, values, received)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      INTEGER, INTENT(IN) :: field_id
      DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:,:)
      LOGICAL, OPTIONAL, INTENT(OUT) :: received
    END SUBROUTINE get_3d_i

    !> Shut the coupling library down
    SUBROUTINE finalise_i(this)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(INOUT) :: this
    END SUBROUTINE finalise_i

    !> Report something from the component's first process
    !!
    !! Deferred because a coupling library may own the log output.
    SUBROUTINE log_i(this, message)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      CHARACTER(LEN=*), INTENT(IN) :: message
    END SUBROUTINE log_i

    !> Stop the whole coupled system because the configuration does not meet
    !! an assumption of this component
    !!
    !! Ends the whole run, not just this process.
    SUBROUTINE error_i(this, message)
      IMPORT :: coupler_base_t
      CLASS(coupler_base_t), INTENT(IN) :: this
      CHARACTER(LEN=*), INTENT(IN) :: message
    END SUBROUTINE error_i

  END INTERFACE

  PUBLIC :: coupler_abort

CONTAINS

  !> Report a field this component offers that no couple takes
  !!
  !! Not an error: an uncoupled offer leaves no trace, so it is worth
  !! logging.
  SUBROUTINE coupler_base_warn_if_not_source(this, field_id)

    CLASS(coupler_base_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id

    IF (.NOT. this%field_is_source(field_id)) &
      CALL this%log( &
        this%field_name(field_id) // " is the source of no couple, " // &
        "nobody receives it")

  END SUBROUTINE coupler_base_warn_if_not_source

  !> Stop the whole coupled system unless somebody provides this field
  !!
  !! `expected_source` names the expected provider, for the error message.
  SUBROUTINE coupler_base_error_if_not_target(this, field_id, expected_source)

    CLASS(coupler_base_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    CHARACTER(LEN=*), INTENT(IN) :: expected_source

    IF (.NOT. this%field_is_target(field_id)) &
      CALL this%error( &
        "no couple provides '" // this%field_name(field_id) // &
        "'; this component requires it from " // expected_source)

  END SUBROUTINE coupler_base_error_if_not_target

  !> One entry of another component's metadata for one of its fields
  !!
  !! Fetches the metadata from the library, then looks up the key.
  FUNCTION coupler_base_field_metadata_value( &
    this, comp_name, grid_name, field_name, key) RESULT(value)

    CLASS(coupler_base_t), INTENT(IN) :: this
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    CHARACTER(LEN=*), INTENT(IN) :: key
    CHARACTER(LEN=:), ALLOCATABLE :: value

    value = &
      metadata_value( &
        this%field_metadata(comp_name, grid_name, field_name), key)

  END FUNCTION coupler_base_field_metadata_value

  !> Look up `key` in a `key: value`-per-line metadata string
  !!
  !! Returns an empty string where the key is absent.
  FUNCTION metadata_value(metadata, key) RESULT(value)

    CHARACTER(LEN=*), INTENT(IN) :: metadata
    CHARACTER(LEN=*), INTENT(IN) :: key
    CHARACTER(LEN=:), ALLOCATABLE :: value

    INTEGER :: line_start, line_end, separator

    value = ""

    line_start = 1
    DO WHILE (line_start <= LEN(metadata))

      ! The line running from line_start, up to the next separator or the end
      ! of the string.
      line_end = INDEX(metadata(line_start:), NEW_LINE('a'))
      IF (line_end == 0) THEN
        line_end = LEN(metadata)
      ELSE
        line_end = line_start + line_end - 2
      END IF

      separator = INDEX(metadata(line_start:line_end), ":")
      IF (separator > 0) THEN
        separator = line_start + separator - 1
        IF (TRIM(ADJUSTL(metadata(line_start:separator-1))) == key) THEN
          value = TRIM(ADJUSTL(metadata(separator+1:line_end)))
          RETURN
        END IF
      END IF

      line_start = line_end + 2

    END DO

  END FUNCTION metadata_value

  !> Stop the whole coupled system, with no coupler needed to do it
  !!
  !! `MPI_Abort`: ends the whole run. Used when no coupler exists to report
  !! through.
  SUBROUTINE coupler_abort(message)

    CHARACTER(LEN=*), INTENT(IN) :: message

    INTEGER :: ierror

    WRITE(0, '(A)') message
    FLUSH(0)
    CALL MPI_Abort(MPI_COMM_WORLD, 1, ierror)

  END SUBROUTINE coupler_abort

END MODULE ocn_coupler_base_mod
