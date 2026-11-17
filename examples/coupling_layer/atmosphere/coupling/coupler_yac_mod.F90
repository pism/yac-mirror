! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The YAC implementation of the atmosphere's coupler module
!!
!! __The only file of the atmosphere that names a symbol of YAC.__ It supplies
!! every routine of the coupler module's terminology that needs a coupling
!! library, under the generic names the rest of the component uses;
!! `atm_coupler_mod` selects it at build time and re-exports it.
!!
!! __Every routine is guarded by `HAVE_YAC`__ and ends the run without it, so
!! this file compiles without YAC and can sit in the source list
!! unconditionally. `USE_COUPLER_YAC` selects this file; `HAVE_YAC` says the
!! library can be linked.
!!
!! A second coupling library is a second file beside this one, supplying the
!! same public names -- all of them, including the coupling state and the two
!! reporting routines. Nothing is shared between implementations: what state
!! a coupling needs differs from library to library, and so does how best to
!! end a run. A new implementation need only cover what this component
!! actually uses.
MODULE atm_coupler_yac_mod

  USE, INTRINSIC :: iso_c_binding, ONLY: c_null_char
  USE mpi
#ifdef HAVE_YAC
  USE yac
#endif
  USE icon_reader_mod, ONLY: icon_grid_t

  IMPLICIT NONE

  PRIVATE

  !> Longest group name the process-layout handshake accepts
  !!
  !! This library's own limit, passed on to the model rather than translated
  !! into one of the wrapper's choosing. A second implementation publishes its
  !! own, and the model, which declares its group names with this parameter,
  !! needs no change either way.
#ifdef HAVE_YAC
  INTEGER, PARAMETER, PUBLIC :: CPL_MAX_GROUP_NAME_LEN = YAC_MAX_CHARLEN
#else
  INTEGER, PARAMETER, PUBLIC :: CPL_MAX_GROUP_NAME_LEN = 64
#endif

  !> State of the coupling for one component
  !!
  !! Every field of it is a handle this library gave out or a fact this
  !! library was told, so it belongs to this file and not to a shared one. A
  !! second implementation keeps whatever its own library needs remembered,
  !! which is unlikely to be these five things.
  TYPE :: coupler_t
    CHARACTER(LEN=:), ALLOCATABLE :: comp_name
    CHARACTER(LEN=:), ALLOCATABLE :: grid_name
    INTEGER :: comp_id = -1
    INTEGER :: grid_id = -1
    INTEGER :: cell_point_id = -1
  END TYPE coupler_t

  !> The definition state of this component's coupling
  !!
  !! Held here rather than handed to the model, because there is one of it.
  !! Every call below goes to the coupling library's default instance, so a
  !! second `coupler_t` would be a second handle onto the same library state
  !! rather than a second coupling. The partner-specific modules already make
  !! that assumption, in the field ids they keep in module variables.
  TYPE(coupler_t), SAVE :: state

  !> Whether this process is the one the layer reports from
  LOGICAL, SAVE :: is_root = .FALSE.

  !> Offer one field to whoever the configuration couples it to
  !!
  !! Two specific procedures, for the two shapes a model holds its values in:
  !! a two-dimensional field is a rank one array over the horizontal, and a
  !! three-dimensional one is `(points, levels)`. Which one is called is what
  !! tells the layer the shape, so nothing about it has to be passed alongside
  !! the array or remembered here.
  INTERFACE coupler_put
    MODULE PROCEDURE coupler_put_2d
    MODULE PROCEDURE coupler_put_3d
  END INTERFACE coupler_put

  !> Accept one field from whoever the configuration couples it to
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

  !> The name under which the coupling library takes part in the MPI handshake
  !!
  !! Returned rather than hard-coded, so that the run does not have to know
  !! what the coupling library calls itself.
  FUNCTION coupler_group_name() RESULT(group_name)

    CHARACTER(LEN=:), ALLOCATABLE :: group_name

#ifdef HAVE_YAC
    group_name = yac_fget_mpi_handshake_group_name()
#else
    group_name = ""
    CALL built_without_yac("coupler_group_name")
#endif

  END FUNCTION coupler_group_name

  !> Split `MPI_COMM_WORLD` into one communicator per named group
  !!
  !! Every component uses this, directly or indirectly via the coupler
  !! initialisation, which makes the split compatible across all components
  !! in the same run.
  SUBROUTINE coupler_mpi_handshake(comm, group_names, group_comms)

    INTEGER, INTENT(IN) :: comm
    CHARACTER(LEN=CPL_MAX_GROUP_NAME_LEN), INTENT(IN) :: group_names(:)
    INTEGER, INTENT(OUT) :: group_comms(SIZE(group_names))

#ifdef HAVE_YAC
    CALL yac_fmpi_handshake(comm, group_names, group_comms)
#else
    CALL built_without_yac("coupler_mpi_handshake")
#endif

  END SUBROUTINE coupler_mpi_handshake

  !> Bring the coupling library up
  !!
  !! With `comm`, the library uses the communicator the caller already
  !! obtained from the MPI handshake. Without it, the library splits
  !! `MPI_COMM_WORLD` itself.
  !!
  !! Stops short of defining the component: `coupler_predef_comp` and
  !! `coupler_def_comp` handle that in a later step.
  SUBROUTINE coupler_init_library(config_filename, comm)

    CHARACTER(LEN=*), INTENT(IN) :: config_filename
    INTEGER, INTENT(IN), OPTIONAL :: comm

#ifdef HAVE_YAC
    IF (PRESENT(comm)) THEN
      CALL yac_finit_comm(comm)
    ELSE
      CALL yac_finit()
    END IF

    CALL yac_fread_config_yaml(config_filename)
#else
    CALL built_without_yac("coupler_init_library")
#endif

  END SUBROUTINE coupler_init_library

  !> Register a further component of this process, without closing the
  !! component definition phase
  !!
  !! Must be called __before__ `coupler_def_comp`, for a partner-specific
  !! module that offers its fields through a component of its own.
  SUBROUTINE coupler_predef_comp(comp_name)

    CHARACTER(LEN=*), INTENT(IN) :: comp_name

    INTEGER :: comp_id

#ifdef HAVE_YAC
    CALL yac_fpredef_comp(comp_name, comp_id)
#else
    CALL built_without_yac("coupler_predef_comp")
#endif

  END SUBROUTINE coupler_predef_comp

  !> Define the model's component, closing the component definition phase
  !!
  !! Collective over every process of the run. This call also defines every
  !! component that was predefined before it, in this process and in every
  !! other process. A partner module therefore needs no agreement with this
  !! module, except that it predefines its component first.
  SUBROUTINE coupler_def_comp(comp_name)

    CHARACTER(LEN=*), INTENT(IN) :: comp_name

    INTEGER :: comp_comm, comp_rank, ierror

#ifdef HAVE_YAC
    state%comp_name = comp_name
    CALL yac_fdef_comp(state%comp_name, state%comp_id)

    ! Which process reports, settled here because this is the earliest the
    ! question can be answered. The communicator needed for the answer is
    ! freed straight away, because nothing else uses it.
    comp_comm = coupler_get_comp_comm()
    CALL MPI_Comm_rank(comp_comm, comp_rank, ierror)
    is_root = comp_rank == 0
    CALL MPI_Comm_free(comp_comm, ierror)
#else
    CALL built_without_yac("coupler_def_comp")
#endif

  END SUBROUTINE coupler_def_comp

  !> A communicator over the processes of this component
  !!
  !! The coupling library makes one on request and the caller owns it, so
  !! every call produces a communicator that has to be freed.
  FUNCTION coupler_get_comp_comm() RESULT(comp_comm)

    INTEGER :: comp_comm

#ifdef HAVE_YAC
    CALL yac_fget_comp_comm(state%comp_id, comp_comm)
#else
    comp_comm = 0
    CALL built_without_yac("coupler_get_comp_comm")
#endif

  END FUNCTION coupler_get_comp_comm

  !> Set the start and end date of the run
  SUBROUTINE coupler_def_time(start_datetime, end_datetime)

    CHARACTER(LEN=*), INTENT(IN) :: start_datetime
    CHARACTER(LEN=*), INTENT(IN) :: end_datetime

#ifdef HAVE_YAC
    ! The calendar is YAC-specific.
    CALL yac_fdef_calendar(YAC_PROLEPTIC_GREGORIAN)
    CALL yac_fdef_datetime(start_datetime, end_datetime)
#else
    CALL built_without_yac("coupler_def_time")
#endif

  END SUBROUTINE coupler_def_time

  !> Describe the whole domain of the component in one call
  !!
  !! YAC takes the grid data directly. Another library might only need a grid
  !! file and decomposition information; the arguments to the generic
  !! `coupler_def_domain` have to work for every implementation, which may
  !! require passing grid information via global model variables instead.
  SUBROUTINE coupler_def_domain(grid_name, grid)

    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    TYPE(icon_grid_t), INTENT(IN) :: grid

    ! The unstructured grid itself: cells with a fixed number of vertices.
#ifdef HAVE_YAC
    state%grid_name = grid_name
    CALL yac_fdef_grid( &
      state%grid_name, SIZE(grid%x_vertices), &
      SIZE(grid%cell_to_vertex) / grid%nbr_vertices_per_cell, &
      grid%nbr_vertices_per_cell, &
      grid%x_vertices, grid%y_vertices, &
      RESHAPE(grid%cell_to_vertex, &
              (/grid%nbr_vertices_per_cell, &
                SIZE(grid%cell_to_vertex) / grid%nbr_vertices_per_cell/)), &
      state%grid_id)

    ! Consistent global indices are what let YAC recognise a point held by
    ! several processes as one point.
    CALL yac_fset_global_index( &
      grid%global_cell_id, YAC_LOCATION_CELL, state%grid_id)
    CALL yac_fset_global_index( &
      grid%global_vertex_id, YAC_LOCATION_CORNER, state%grid_id)

    ! The core mask excludes the halo cells this process holds copies of.
    CALL yac_fset_core_mask( &
      grid%cell_is_owned, YAC_LOCATION_CELL, state%grid_id)

    ! Register cell centres of the grid
    CALL yac_fdef_points( &
      state%grid_id, SIZE(grid%x_cells), YAC_LOCATION_CELL, &
      grid%x_cells, grid%y_cells, state%cell_point_id)
#else
    CALL built_without_yac("coupler_def_domain")
#endif

  END SUBROUTINE coupler_def_domain

  !> Define a cell mask under a name, so that it can be shared
  !!
  !! A mask belongs to the grid, not to a partner. Not every coupling library
  !! may support named masks explicitly; an implementation without them would
  !! have to handle masking differently.
  SUBROUTINE coupler_def_named_mask(mask_name, is_valid)

    CHARACTER(LEN=*), INTENT(IN) :: mask_name
    LOGICAL, INTENT(IN) :: is_valid(:)

    INTEGER :: mask_id

#ifdef HAVE_YAC
    CALL yac_fdef_mask_named( &
      state%grid_id, SIZE(is_valid), YAC_LOCATION_CELL, is_valid, &
      mask_name, mask_id)
#else
    CALL built_without_yac("coupler_def_named_mask")
#endif

  END SUBROUTINE coupler_def_named_mask

  !> Declare one field of this component
  !!
  !! `mask_name` selects a mask defined earlier with `coupler_def_named_mask`;
  !! without it the field covers every point of the grid. `metadata` travels
  !! with the definition to every other component, which is what lets a
  !! consumer that was written without knowledge of this component still know
  !! the units of what it receives.
  !!
  !! `collection_size` is the number of levels a value has at each point: one
  !! for the surface fields of this component, and the vertical extent for a
  !! three-dimensional one. It is __not__ the number of point sets. The number
  !! of point sets is the other `1` in the calls below. It is a property of
  !! this layer rather than of a field, because everything here lives on the
  !! cell centres, and that is one point set.
  !!
  !! `comp` names a component other than the model's, one registered with
  !! `coupler_predef_comp`. Without it the field belongs to the model's
  !! component, which is the usual case. Either way the field lives on the
  !! grid and the points of this layer: a field is addressed by component,
  !! grid and field name, so the same grid carries the fields of both
  !! components without either of them noticing.
  SUBROUTINE coupler_def_field( &
    field_id, field_name, collection_size, timestep, metadata, mask_name, comp)

    INTEGER, INTENT(OUT) :: field_id
    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: collection_size
    CHARACTER(LEN=*), INTENT(IN) :: timestep
    CHARACTER(LEN=*), INTENT(IN) :: metadata
    CHARACTER(LEN=*), INTENT(IN), OPTIONAL :: mask_name
    CHARACTER(LEN=*), INTENT(IN), OPTIONAL :: comp

    INTEGER :: mask_id, comp_id
    CHARACTER(LEN=:), ALLOCATABLE :: comp_name

    ! The id of a component registered with coupler_predef_comp is not kept
    ! anywhere in this layer: the coupling library has it and answers to the
    ! name, which the caller had to have anyway.
#ifdef HAVE_YAC
    IF (PRESENT(comp)) THEN
      comp_name = comp
      comp_id = yac_fget_comp_id(comp)
    ELSE
      comp_name = state%comp_name
      comp_id = state%comp_id
    END IF

    IF (PRESENT(mask_name)) THEN
      mask_id = yac_fget_mask_id(state%grid_id, YAC_LOCATION_CELL, mask_name)
      CALL yac_fdef_field_mask( &
        field_name, comp_id, (/state%cell_point_id/), (/mask_id/), &
        1, collection_size, TRIM(timestep), YAC_TIME_UNIT_ISO_FORMAT, &
        field_id)
    ELSE
      CALL yac_fdef_field( &
        field_name, comp_id, (/state%cell_point_id/), &
        1, collection_size, TRIM(timestep), YAC_TIME_UNIT_ISO_FORMAT, &
        field_id)
    END IF

    CALL yac_fdef_field_metadata( &
      comp_name, state%grid_name, field_name, metadata)
#else
    CALL built_without_yac("coupler_def_field")
#endif

  END SUBROUTINE coupler_def_field

  !> End the definition phase and compute the interpolation weights
  !!
  !! Called __once for the coupling layer__, after every partner-specific
  !! setup has defined its fields, and never once per partner.
  SUBROUTINE coupler_enddef()

#ifdef HAVE_YAC
    CALL yac_fenddef()
#else
    CALL built_without_yac("coupler_enddef")
#endif

  END SUBROUTINE coupler_enddef

  !> Is anybody receiving this field?
  !!
  !! For a module that offers fields and puts only the ones somebody asked
  !! for. Answers only once the definition phase has ended, because that is
  !! when a field id learns its role.
  FUNCTION coupler_field_is_source(field_id) RESULT(is_source)

    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: is_source

#ifdef HAVE_YAC
    is_source = yac_fget_field_role(field_id) == YAC_EXCHANGE_TYPE_SOURCE
#else
    is_source = .FALSE.
    CALL built_without_yac("coupler_field_is_source")
#endif

  END FUNCTION coupler_field_is_source

  !> Is anybody providing this field?
  FUNCTION coupler_field_is_target(field_id) RESULT(is_target)

    INTEGER, INTENT(IN) :: field_id
    LOGICAL :: is_target

#ifdef HAVE_YAC
    is_target = yac_fget_field_role(field_id) == YAC_EXCHANGE_TYPE_TARGET
#else
    is_target = .FALSE.
    CALL built_without_yac("coupler_field_is_target")
#endif

  END FUNCTION coupler_field_is_target

  !> Name of a field, for messages
  !!
  !! Asked of the coupling library rather than remembered: the library was
  !! told the name at the definition and is the one place where the name has
  !! to be right.
  FUNCTION coupler_field_name(field_id) RESULT(field_name)

    INTEGER, INTENT(IN) :: field_id
    CHARACTER(LEN=:), ALLOCATABLE :: field_name

#ifdef HAVE_YAC
    field_name = yac_fget_field_name_from_field_id(field_id)
#else
    field_name = ""
    CALL built_without_yac("coupler_field_name")
#endif

  END FUNCTION coupler_field_name

  !> Shut the coupling library down
  SUBROUTINE coupler_finalise()

#ifdef HAVE_YAC
    CALL yac_ffinalize()

    IF (ALLOCATED(state%comp_name)) DEALLOCATE(state%comp_name)
    IF (ALLOCATED(state%grid_name)) DEALLOCATE(state%grid_name)
#else
    CALL built_without_yac("coupler_finalise")
#endif

  END SUBROUTINE coupler_finalise

  !> Report something from the component's first process
  SUBROUTINE coupler_log(message)

    CHARACTER(LEN=*), INTENT(IN) :: message

#ifdef HAVE_YAC
    IF (is_root) &
      WRITE(6, '(A)') " [" // state%comp_name // "] " // message
#else
    CALL built_without_yac("coupler_log")
#endif

  END SUBROUTINE coupler_log

  !> Stop the whole coupled system because the configuration does not meet an
  !! assumption of this component
  !!
  !! Through the coupling library rather than straight to `MPI_Abort`, which
  !! is the reason reporting is not shared between implementations either.
  !! YAC lets a model install an abort handler of its own with
  !! `yac_set_abort_handler`, and `yac_abort_message` goes through whichever
  !! one is installed; calling `MPI_Abort` here would walk past it. A library
  !! that offers nothing of the kind writes the two lines by hand instead.
  !!
  !! Ending the whole run and not just this process either way: exiting alone
  !! would leave the partners waiting for an exchange that will never come,
  !! which hangs the run instead of ending it.
  SUBROUTINE coupler_error(message)

    CHARACTER(LEN=*), INTENT(IN) :: message

#ifdef HAVE_YAC
    CALL yac_abort_message( &
      "[" // state%comp_name // "] configuration: " // message // c_null_char, &
      TRIM(__FILE__) // c_null_char, __LINE__)
#else
    CALL built_without_yac("coupler_error")
#endif

  END SUBROUTINE coupler_error

  !> A two-dimensional field: one value per point
  SUBROUTINE coupler_put_2d(field_id, values, sent)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

#ifdef HAVE_YAC
    TYPE(yac_dble_ptr) :: levels(1, 1)

    levels(1, 1)%p => values
    CALL coupler_put_ptr(field_id, levels, sent)
#else
    IF (PRESENT(sent)) sent = .FALSE.
    CALL built_without_yac("coupler_put")
#endif

  END SUBROUTINE coupler_put_2d

  !> A three-dimensional field, laid out as `(points, levels)`
  SUBROUTINE coupler_put_3d(field_id, values, sent)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(IN) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

#ifdef HAVE_YAC
    TYPE(yac_dble_ptr) :: levels(1, SIZE(values, 2))
    INTEGER :: level

    DO level = 1, SIZE(values, 2)
      levels(1, level)%p => values(:, level)
    END DO
    CALL coupler_put_ptr(field_id, levels, sent)
#else
    IF (PRESENT(sent)) sent = .FALSE.
    CALL built_without_yac("coupler_put")
#endif

  END SUBROUTINE coupler_put_3d

  !> A two-dimensional field: one value per point
  SUBROUTINE coupler_get_2d(field_id, values, received)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

#ifdef HAVE_YAC
    TYPE(yac_dble_ptr) :: levels(1)

    levels(1)%p => values
    CALL coupler_get_ptr(field_id, levels, received)
#else
    IF (PRESENT(received)) received = .FALSE.
    CALL built_without_yac("coupler_get")
#endif

  END SUBROUTINE coupler_get_2d

  !> A three-dimensional field, laid out as `(points, levels)`
  SUBROUTINE coupler_get_3d(field_id, values, received)

    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, TARGET, INTENT(INOUT) :: values(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

#ifdef HAVE_YAC
    TYPE(yac_dble_ptr) :: levels(SIZE(values, 2))
    INTEGER :: level

    DO level = 1, SIZE(values, 2)
      levels(level)%p => values(:, level)
    END DO
    CALL coupler_get_ptr(field_id, levels, received)
#else
    IF (PRESENT(received)) received = .FALSE.
    CALL built_without_yac("coupler_get")
#endif

  END SUBROUTINE coupler_get_3d

#ifdef HAVE_YAC
  !> Send one field to whoever the configuration couples it to
  !!
  !! Handles 2D and 3D fields: the library receives an array of pointers,
  !! one per level. `sent` says whether data actually left.
  SUBROUTINE coupler_put_ptr(field_id, levels, sent)

    INTEGER, INTENT(IN) :: field_id
    TYPE(yac_dble_ptr), INTENT(IN) :: levels(:,:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: sent

    INTEGER :: info, ierror

    CALL yac_fput_dble_ptr( &
      field_id, SIZE(levels, 1), SIZE(levels, 2), levels, info, ierror)
    CALL check_action(field_id, info)

    IF (PRESENT(sent)) THEN
      sent = (info == YAC_ACTION_COUPLING) .OR. &
             (info == YAC_ACTION_PUT_FOR_RESTART)
    END IF

  END SUBROUTINE coupler_put_ptr

  !> Receive one field from whoever the configuration couples it to
  !!
  !! Buffers are left untouched where nothing was received. `received` says
  !! whether new data arrived.
  SUBROUTINE coupler_get_ptr(field_id, levels, received)

    INTEGER, INTENT(IN) :: field_id
    TYPE(yac_dble_ptr), INTENT(IN) :: levels(:)
    LOGICAL, OPTIONAL, INTENT(OUT) :: received

    INTEGER :: info, ierror

    CALL yac_fget_dble_ptr(field_id, SIZE(levels), levels, info, ierror)
    CALL check_action(field_id, info)

    IF (PRESENT(received)) THEN
      received = .NOT. yac_fis_action_update_only(info)
    END IF

  END SUBROUTINE coupler_get_ptr
#endif

  !> Turn the one action YAC only warns about into an error
  !!
  !! A put or get whose field clock has passed the end date of the run
  !! exchanges nothing, prints a warning and returns. In the output of a
  !! coupled run that warning is easily missed, and it is the only thing
  !! distinguishing such a run from a correct one.
#ifdef HAVE_YAC
  SUBROUTINE check_action(field_id, info)

    INTEGER, INTENT(IN) :: field_id
    INTEGER, INTENT(IN) :: info

    IF (yac_fis_action_out_of_bound(info)) &
      CALL coupler_error( &
        "field '" // coupler_field_name(field_id) // &
        "' was exchanged past the end of the run; the component's time " // &
        "loop and the configured end date disagree")

  END SUBROUTINE check_action
#endif

#ifndef HAVE_YAC
  !> End the run, saying what was called and why it cannot work
  !!
  !! Reached only when this file was selected as the coupler module by a build
  !! that cannot link the library it wraps. That is a mistake in the build
  !! rather than in the run, so the message names the routine and the library,
  !! and says nothing about partners or configuration.
  !!
  !! By hand, because the library that would otherwise be asked to do it is
  !! the one that is missing.
  SUBROUTINE built_without_yac(routine)

    CHARACTER(LEN=*), INTENT(IN) :: routine

    INTEGER :: ierror

    WRITE(0, '(A)') &
      " ERROR [atmosphere] " // routine // " was called, but this " // &
      "executable was built without YAC support"
    FLUSH(0)
    CALL MPI_Abort(MPI_COMM_WORLD, 1, ierror)

  END SUBROUTINE built_without_yac
#endif

END MODULE atm_coupler_yac_mod
