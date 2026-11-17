! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The YAC implementation of the ocean's coupler module
!!
!! __The only file of the ocean that names a symbol of the Model Coupling
!! Interface.__ It extends `coupler_base_t` with the handles YAC gives out and
!! fills in every deferred binding. `ocn_coupler_mod` constructs one of these
!! when the run asks for this library by name.
!!
!! __Every routine is guarded by `HAVE_YAC`__. `USE_COUPLER_YAC` selects this
!! file; `HAVE_YAC` says the library can be linked.
!!
!! Differences from `atm_coupler_yac_mod`: no field masks (the core mask
!! covers all ocean cells), no MPI handshake (the library splits the world
!! itself), and metadata reading for unit verification.
MODULE ocn_coupler_yac_mod

  USE, INTRINSIC :: iso_c_binding, ONLY: c_null_char
  USE mpi
#ifdef HAVE_YAC
  USE yac
#endif
  USE icon_reader_mod, ONLY: icon_grid_t, cell_is_sea
  USE ocn_coupler_base_mod, ONLY: coupler_base_t, field_source_t

  IMPLICIT NONE

  PRIVATE

  !> The name this implementation answers to on the command line
  CHARACTER(LEN=*), PARAMETER, PUBLIC :: coupler_yac_name = "yac"

  !> A coupling of this component run through YAC
  !!
  !! YAC-specific handles and names.
  TYPE, EXTENDS(coupler_base_t), PUBLIC :: coupler_yac_t
    CHARACTER(LEN=:), ALLOCATABLE :: comp_name
    CHARACTER(LEN=:), ALLOCATABLE :: grid_name
    INTEGER :: comp_id = -1
    INTEGER :: grid_id = -1
    INTEGER :: cell_point_id = -1
  CONTAINS
    PROCEDURE :: init => yac_init
    PROCEDURE :: get_comp_comm => yac_get_comp_comm
    PROCEDURE :: def_time => yac_def_time
    PROCEDURE :: def_domain => yac_def_domain
    PROCEDURE :: def_field => yac_def_field
    PROCEDURE :: enddef => yac_enddef
    PROCEDURE :: field_name => yac_field_name
    PROCEDURE :: field_is_source => yac_field_is_source
    PROCEDURE :: field_is_target => yac_field_is_target
    PROCEDURE :: field_source => yac_field_source
    PROCEDURE :: field_metadata => yac_field_metadata
    PROCEDURE :: put_2d => yac_put_2d
    PROCEDURE :: put_3d => yac_put_3d
    PROCEDURE :: get_2d => yac_get_2d
    PROCEDURE :: get_3d => yac_get_3d
    PROCEDURE :: finalise => yac_finalise
    PROCEDURE :: log => yac_log
    PROCEDURE :: error => yac_error
  END TYPE coupler_yac_t

  !> Whether this process is the one the layer reports from
  LOGICAL, SAVE :: is_root = .FALSE.

CONTAINS

  !> Bring the coupling library up and register the component
  !!
  !! No communicator: the library splits `MPI_COMM_WORLD` itself.
  SUBROUTINE yac_init(this, comp_name, config_filename)

    CLASS(coupler_yac_t), INTENT(INOUT) :: this
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: config_filename

    INTEGER :: comp_comm, comp_rank, ierror

#ifdef HAVE_YAC
    CALL yac_finit()
    CALL yac_fread_config_yaml(config_filename)

    this%comp_name = comp_name
    CALL yac_fdef_comp(this%comp_name, this%comp_id)

    ! Determine whether this process is the root for logging purposes
    CALL yac_fget_comp_comm(this%comp_id, comp_comm)
    CALL MPI_COMM_RANK(comp_comm, comp_rank, ierror)
    is_root = (comp_rank == 0)
    CALL MPI_Comm_free(comp_comm, ierror)

#else
    CALL built_without_yac("yac_init")
#endif

  END SUBROUTINE yac_init

  !> A communicator over the processes of this component
  !!
  !! Every call produces a new communicator. The caller must free it.
  FUNCTION yac_get_comp_comm(this) RESULT(comp_comm)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER :: comp_comm

#ifdef HAVE_YAC
    CALL yac_fget_comp_comm(this%comp_id, comp_comm)
#else
    comp_comm = 0
    CALL built_without_yac("yac_get_comp_comm")
#endif

  END FUNCTION yac_get_comp_comm

  !> State the calendar and the period this component runs
  SUBROUTINE yac_def_time(this, start_datetime, end_datetime)

    CLASS(coupler_yac_t), INTENT(INOUT) :: this
    CHARACTER(LEN=*), INTENT(IN) :: start_datetime
    CHARACTER(LEN=*), INTENT(IN) :: end_datetime

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
#ifdef HAVE_YAC
    CALL yac_fdef_calendar(YAC_PROLEPTIC_GREGORIAN)
    CALL yac_fdef_datetime(start_datetime, end_datetime)
#else
    CALL built_without_yac("yac_def_time")
#endif

  END SUBROUTINE yac_def_time

  !> Describe the whole domain of the component in one call
  !!
  !! Grid, global indices, core mask (sea cells only) and cell centres.
  SUBROUTINE yac_def_domain(this, grid_name, grid)

    CLASS(coupler_yac_t), INTENT(INOUT) :: this
    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    TYPE(icon_grid_t), INTENT(IN) :: grid

    INTEGER :: num_cells

#ifdef HAVE_YAC
    num_cells = SIZE(grid%cell_to_vertex) / grid%nbr_vertices_per_cell

    this%grid_name = grid_name
    CALL yac_fdef_grid( &
      this%grid_name, SIZE(grid%x_vertices), num_cells, &
      grid%nbr_vertices_per_cell, grid%x_vertices, grid%y_vertices, &
      RESHAPE(grid%cell_to_vertex, &
              (/grid%nbr_vertices_per_cell, num_cells/)), &
      this%grid_id)

    CALL yac_fset_global_index( &
      grid%global_cell_id, YAC_LOCATION_CELL, this%grid_id)
    CALL yac_fset_global_index( &
      grid%global_vertex_id, YAC_LOCATION_CORNER, this%grid_id)

    CALL yac_fset_core_mask( &
      grid%cell_is_owned .AND. cell_is_sea(grid), &
      YAC_LOCATION_CELL, this%grid_id)

    CALL yac_fdef_points( &
      this%grid_id, SIZE(grid%x_cells), YAC_LOCATION_CELL, &
      grid%x_cells, grid%y_cells, this%cell_point_id)
#else
    CALL built_without_yac("yac_def_domain")
#endif

  END SUBROUTINE yac_def_domain

  !> Declare one field of this component, with the conventions it follows
  !!
  !! `collection_size` is the number of levels (1 for 2D fields).
  SUBROUTINE yac_def_field( &
    this, field_id, field_name, collection_size, timestep, metadata)

    CLASS(coupler_yac_t), INTENT(INOUT) :: this
    INTEGER, INTENT(OUT) :: field_id
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: collection_size
    CHARACTER(LEN=*), INTENT(IN) :: timestep
    CHARACTER(LEN=*), INTENT(IN) :: metadata

#ifdef HAVE_YAC
    CALL yac_fdef_field( &
      field_name, this%comp_id, (/this%cell_point_id/), &
      1, collection_size, timestep, YAC_TIME_UNIT_ISO_FORMAT, field_id)

    CALL yac_fdef_field_metadata( &
      this%comp_name, this%grid_name, field_name, metadata)
#else
    CALL built_without_yac("yac_def_field")
#endif

  END SUBROUTINE yac_def_field

  !> End the definition phase and compute the interpolation weights
  SUBROUTINE yac_enddef(this)

    CLASS(coupler_yac_t), INTENT(INOUT) :: this

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
#ifdef HAVE_YAC
    CALL yac_fenddef()
#else
    CALL built_without_yac("yac_enddef")
#endif

  END SUBROUTINE yac_enddef

  !> Name of a field, for messages
  FUNCTION yac_field_name(this, field_id) RESULT(field_name)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    CHARACTER(LEN=:), ALLOCATABLE :: field_name

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
#ifdef HAVE_YAC
    field_name = yac_fget_field_name_from_field_id(field_id)
#else
    field_name = ""
    CALL built_without_yac("yac_field_name")
#endif

  END FUNCTION yac_field_name

  !> Is anybody receiving this field?
  FUNCTION yac_field_is_source(this, field_id) RESULT(has_role)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: has_role

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
#ifdef HAVE_YAC
    has_role = yac_fget_field_role(field_id) == YAC_EXCHANGE_TYPE_SOURCE
#else
    has_role = .FALSE.
    CALL built_without_yac("yac_field_is_source")
#endif

  END FUNCTION yac_field_is_source

  !> Is anybody providing this field?
  FUNCTION yac_field_is_target(this, field_id) RESULT(has_role)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: has_role

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
#ifdef HAVE_YAC
    has_role = yac_fget_field_role(field_id) == YAC_EXCHANGE_TYPE_TARGET
#else
    has_role = .FALSE.
    CALL built_without_yac("yac_field_is_target")
#endif

  END FUNCTION yac_field_is_target

  !> Which component, grid and field provide one this component accepts
  !!
  !! The library aborts if the field has no source; check the role first.
  FUNCTION yac_field_source(this, field_id) RESULT(source)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    TYPE(field_source_t) :: source

#ifdef HAVE_YAC
    CALL yac_fget_field_source( &
      this%comp_name, this%grid_name, &
      yac_fget_field_name_from_field_id(field_id), &
      source%comp_name, source%grid_name, source%field_name)
#else
    source%comp_name = ""
    source%grid_name = ""
    source%field_name = ""
    CALL built_without_yac("yac_field_source")
#endif

  END FUNCTION yac_field_source

  !> Everything another component recorded about one of its fields
  FUNCTION yac_field_metadata(this, comp_name, grid_name, field_name) &
    RESULT(metadata)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    CHARACTER(LEN=:), ALLOCATABLE :: metadata

    IF (.FALSE.) PRINT *, STORAGE_SIZE(this)
#ifdef HAVE_YAC
    metadata = yac_fget_field_metadata(comp_name, grid_name, field_name)
#else
    metadata = ""
    CALL built_without_yac("yac_field_metadata")
#endif

  END FUNCTION yac_field_metadata

  !> Shut the coupling library down
  SUBROUTINE yac_finalise(this)

    CLASS(coupler_yac_t), INTENT(INOUT) :: this

#ifdef HAVE_YAC
    CALL yac_ffinalize()

    IF (ALLOCATED(this%comp_name)) DEALLOCATE(this%comp_name)
    IF (ALLOCATED(this%grid_name)) DEALLOCATE(this%grid_name)
#else
    CALL built_without_yac("yac_finalise")
#endif

  END SUBROUTINE yac_finalise

  !> Report something from the component's first process
  !!
  !! YAC has no log facility; written to stdout by hand.
  SUBROUTINE yac_log(this, message)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    CHARACTER(LEN=*), INTENT(IN) :: message

#ifdef HAVE_YAC
    IF (is_root) &
      WRITE(6, '(A)') " [" // this%comp_name // "] " // message
#else
    CALL built_without_yac("yac_log")
#endif

  END SUBROUTINE yac_log

  !> Stop the whole coupled system because the configuration does not meet an
  !! assumption of this component
  !!
  !! Via `yac_abort_message`, which honours a custom abort handler.
  SUBROUTINE yac_error(this, message)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    CHARACTER(LEN=*), INTENT(IN) :: message

#ifdef HAVE_YAC
    CALL yac_abort_message( &
      "[" // this%comp_name // "] configuration: " // message // c_null_char, &
      TRIM(__FILE__) // c_null_char, __LINE__)
#else
    CALL built_without_yac("yac_error")
#endif

  END SUBROUTINE yac_error

  !> A two-dimensional field: one value per point
  SUBROUTINE yac_put_2d(this, field_id, values, sent)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

#ifdef HAVE_YAC
    TYPE(yac_dble_ptr) :: levels(1, 1)

    levels(1, 1)%p => values
    CALL yac_put_ptr(this, field_id, levels, sent)
#else
    IF (PRESENT(sent)) sent = .FALSE.
    CALL built_without_yac("put")
#endif

  END SUBROUTINE yac_put_2d

  !> A three-dimensional field, laid out as `(points, levels)`
  SUBROUTINE yac_put_3d(this, field_id, values, sent)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

#ifdef HAVE_YAC
    TYPE(yac_dble_ptr) :: levels(1, SIZE(values, 2))
    INTEGER :: level

    DO level = 1, SIZE(values, 2)
      levels(1, level)%p => values(:, level)
    END DO
    CALL yac_put_ptr(this, field_id, levels, sent)
#else
    IF (PRESENT(sent)) sent = .FALSE.
    CALL built_without_yac("put")
#endif

  END SUBROUTINE yac_put_3d

  !> A two-dimensional field: one value per point
  SUBROUTINE yac_get_2d(this, field_id, values, received)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

#ifdef HAVE_YAC
    TYPE(yac_dble_ptr) :: levels(1)

    levels(1)%p => values
    CALL yac_get_ptr(this, field_id, levels, received)
#else
    IF (PRESENT(received)) received = .FALSE.
    CALL built_without_yac("get")
#endif

  END SUBROUTINE yac_get_2d

  !> A three-dimensional field, laid out as `(points, levels)`
  SUBROUTINE yac_get_3d(this, field_id, values, received)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

#ifdef HAVE_YAC
    TYPE(yac_dble_ptr) :: levels(SIZE(values, 2))
    INTEGER :: level

    DO level = 1, SIZE(values, 2)
      levels(level)%p => values(:, level)
    END DO
    CALL yac_get_ptr(this, field_id, levels, received)
#else
    IF (PRESENT(received)) received = .FALSE.
    CALL built_without_yac("get")
#endif

  END SUBROUTINE yac_get_3d

#ifdef HAVE_YAC
  !> Hand one pointer per level to the coupling library
  !!
  !! One pointer per level; the library checks the shape against the field's
  !! definition.
  SUBROUTINE yac_put_ptr(this, field_id, levels, sent)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    TYPE(yac_dble_ptr), INTENT(IN) :: levels(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

    INTEGER :: info, ierror

    CALL yac_fput_dble_ptr( &
      field_id, SIZE(levels, 1), SIZE(levels, 2), levels, info, ierror)
    CALL check_action(this, field_id, info)

    IF (PRESENT(sent)) &
      sent = (info == YAC_ACTION_COUPLING) .OR. &
             (info == YAC_ACTION_PUT_FOR_RESTART)

  END SUBROUTINE yac_put_ptr

  !> Take one pointer per level from the coupling library
  !!
  !! Rank one (a get is always on a single point set).
  SUBROUTINE yac_get_ptr(this, field_id, levels, received)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    TYPE(yac_dble_ptr), INTENT(IN) :: levels(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

    INTEGER :: info, ierror

    CALL yac_fget_dble_ptr(field_id, SIZE(levels), levels, info, ierror)
    CALL check_action(this, field_id, info)

    IF (PRESENT(received)) &
      received = .NOT. yac_fis_action_update_only(info)

  END SUBROUTINE yac_get_ptr
#endif

  !> Turn the one action the coupling library only warns about into an error
#ifdef HAVE_YAC
  SUBROUTINE check_action(this, field_id, info)

    CLASS(coupler_yac_t), INTENT(IN) :: this
    INTEGER, INTENT(IN) :: field_id
    INTEGER, INTENT(IN) :: info

    IF (yac_fis_action_out_of_bound(info)) &
      CALL this%error( &
        "field '" // this%field_name(field_id) // &
        "' was exchanged past the end of the run; the component's time " // &
        "loop and the configured end date disagree")

  END SUBROUTINE check_action
#endif

#ifndef HAVE_YAC
  !> End the run, saying what was called and why it cannot work
  !!
  !! Build error: `USE_COUPLER_YAC` was set but `HAVE_YAC` was not.
  SUBROUTINE built_without_yac(routine)

    CHARACTER(LEN=*), INTENT(IN) :: routine

    INTEGER :: ierror

    WRITE(0, '(A)') &
      " ERROR [ocean] " // routine // " was called, but this executable " // &
      "was built without YAC support"
    FLUSH(0)
    CALL MPI_Abort(MPI_COMM_WORLD, 1, ierror)

  END SUBROUTINE built_without_yac
#endif

END MODULE ocn_coupler_yac_mod
