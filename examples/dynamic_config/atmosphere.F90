! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> \example atmosphere.F90
!! Fortran model component of the dynamic_config example, which shows how a
!! coupling configuration can be defined through the interface at run time
!! instead of being read from a configuration file. The other components of
!! that example are \ref ocean.c and \ref output_component.py.
!!
!! Like every model component of this example, the atmosphere declares the
!! couples of which it is the *target*: it knows which inputs it requires and
!! where they come from, so it names them itself. The component that provides
!! the data does not have to know about the couple at all - the ocean never
!! mentions the field it sends here.
!!
!! A single process of the component is enough to do this. And note that the
!! couple names a component, a grid and a field that live in a different
!! executable, written in a different language. A couple is a property of the
!! coupled system, not of the process that happens to define it.
!!
!! The atmosphere never reads a configuration file and never looks at what
!! the other components have defined.

PROGRAM atmosphere

  USE mpi
  USE yac

  IMPLICIT NONE

  ! A trivial square regular longitude-latitude grid with the field data
  ! located at its corners. A real component would register its own grid.
  INTEGER, PARAMETER :: NUM_VERTICES = 3 ! per direction
  INTEGER, PARAMETER :: NUM_POINTS = NUM_VERTICES * NUM_VERTICES

  DOUBLE PRECISION, PARAMETER :: YAC_RAD = 0.017453292519943295769d0

  CHARACTER(LEN=*), PARAMETER :: COMP_NAME = "atmosphere"
  CHARACTER(LEN=*), PARAMETER :: GRID_NAME = "atmosphere_grid"

  ! The coupling partner. These names are all this component needs to know
  ! about the ocean; how and in which language the ocean is implemented is
  ! irrelevant here.
  CHARACTER(LEN=*), PARAMETER :: OCN_COMP_NAME = "ocean"
  CHARACTER(LEN=*), PARAMETER :: OCN_GRID_NAME = "ocean_grid"

  ! All model couples exchange once per second.
  CHARACTER(LEN=*), PARAMETER :: COUPLING_TIMESTEP = "1"

  ! The simulated period, and the number of time steps this component runs.
  ! The last step falls exactly on the end date, so YAC reports it as
  ! YAC_ACTION_PUT_FOR_RESTART / YAC_ACTION_GET_FOR_RESTART - the last
  ! exchange of the run.
  CHARACTER(LEN=*), PARAMETER :: START_DATETIME = "2022-11-11T13:18:00"
  CHARACTER(LEN=*), PARAMETER :: END_DATETIME = "2022-11-11T13:18:04"
  INTEGER, PARAMETER :: NUM_TIMESTEPS = 5

  ! All components write to the same terminal, so every message is prefixed
  ! with the name of the component that emits it.
  CHARACTER(LEN=16), PARAMETER :: LOG_PREFIX = COMP_NAME

  INTEGER :: ierror
  INTEGER :: comp_id, comp_comm, comp_rank, comp_size
  INTEGER :: grid_id, point_id
  INTEGER :: temperature_id, precipitation_id, sst_id
  INTEGER :: nbr_vertices(2), cyclic(2), i, step
  DOUBLE PRECISION :: vertices(NUM_VERTICES)

  CALL mpi_init(ierror)

  ! Initialisation of the definition phase.
  !   No configuration file is read, so the instance starts out with an empty
  !   coupling configuration.
  CALL yac_finit()
  CALL yac_fdef_calendar(YAC_PROLEPTIC_GREGORIAN)

  ! The simulated period only has to be defined by a single process of the
  ! instance, so the atmosphere defines it on behalf of everybody.
  CALL yac_fdef_datetime(START_DATETIME, END_DATETIME)

  ! Definition of the component.
  CALL yac_fdef_comp(COMP_NAME, comp_id)
  CALL yac_fget_comp_comm(comp_id, comp_comm)
  CALL mpi_comm_rank(comp_comm, comp_rank, ierror)
  CALL mpi_comm_size(comp_comm, comp_size, ierror)
  CALL mpi_comm_free(comp_comm, ierror)

  WRITE (*, '(A,1X,A,I0,A)') &
    LOG_PREFIX, "component runs on ", comp_size, " process(es)"

  ! Definition of the grid and the point set the field data is located at.
  DO i = 1, NUM_VERTICES
    vertices(i) = DBLE(i - 1) * YAC_RAD
  END DO
  nbr_vertices = (/NUM_VERTICES, NUM_VERTICES/)
  cyclic = (/0, 0/)
  CALL yac_fdef_grid( &
    GRID_NAME, nbr_vertices, cyclic, vertices, vertices, grid_id)
  CALL yac_fdef_points( &
    grid_id, nbr_vertices, YAC_LOCATION_CORNER, vertices, vertices, point_id)

  ! Definition of the fields provided and required by this component.
  CALL def_field("temperature", temperature_id)
  CALL def_field("precipitation", precipitation_id)
  CALL def_field("sea_surface_temperature", sst_id)

  ! Definition of the couples this component is the target of.
  !   It is sufficient that a single process defines a couple; the definition
  !   is distributed to all other processes of the instance by the next
  !   synchronisation.
  IF (comp_rank == 0) CALL define_couples()

  ! End of the definition phase.
  !   The atmosphere does not call yac_fsync_def. It knows its coupling
  !   partners and has nothing to look up in the definitions of the other
  !   components, so it lets yac_fenddef do the synchronisation.
  CALL yac_fenddef()

  ! Exchange phase.
  !   A model component knows its own schedule, so it simply runs its time
  !   loop. The generic output components of this example do not know it and
  !   iterate until YAC reports the last valid get instead.
  DO step = 1, NUM_TIMESTEPS
    CALL put_field("temperature", temperature_id, 42.0d0 + DBLE(step))
    CALL put_field("precipitation", precipitation_id, -42.0d0 - DBLE(step))
    CALL get_field("sea_surface_temperature", sst_id)
  END DO

  CALL yac_ffinalize()

  CALL mpi_finalize(ierror)

CONTAINS

  !> Registers one field of this component on the point set defined above.
  SUBROUTINE def_field(field_name, field_id)

    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(OUT) :: field_id

    CALL yac_fdef_field( &
      field_name, comp_id, (/point_id/), 1, 1, COUPLING_TIMESTEP, &
      YAC_TIME_UNIT_SECOND, field_id)

  END SUBROUTINE def_field

  !> Defines the couples this component is the target of. The atmosphere
  !! requires one input field, which the ocean provides.
  SUBROUTINE define_couples()

    CHARACTER(LEN=*), PARAMETER :: INPUT_FIELD = "sea_surface_temperature"

    INTEGER :: interp_stack_config_id

    ! Nearest neighbour is sufficient here, because all components in this
    ! example use identical grids.
    CALL yac_fget_interp_stack_config(interp_stack_config_id)
    CALL yac_fadd_interp_stack_config_nnn( &
      interp_stack_config_id, YAC_NNN_AVG, 1, 0.0d0, 1.0d0)

    WRITE (*, '(A,1X,8A)') &
      LOG_PREFIX, "defining couple ", &
      OCN_COMP_NAME, "::", INPUT_FIELD, " -> ", COMP_NAME, "::", INPUT_FIELD

    CALL yac_fdef_couple( &
      OCN_COMP_NAME, OCN_GRID_NAME, INPUT_FIELD, & ! source
      COMP_NAME, GRID_NAME, INPUT_FIELD, &         ! target
      COUPLING_TIMESTEP, YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_AVERAGE, &
      interp_stack_config_id)

    CALL yac_ffree_interp_stack_config(interp_stack_config_id)

  END SUBROUTINE define_couples

  !> Sends a field whose values are derived from offset.
  SUBROUTINE put_field(field_name, field_id, offset)

    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, INTENT(IN) :: offset

    DOUBLE PRECISION :: buffer(NUM_POINTS, 1)
    INTEGER :: j, info, ierr

    DO j = 1, NUM_POINTS
      buffer(j, 1) = offset + DBLE(j - 1)
    END DO

    CALL yac_fput(field_id, NUM_POINTS, 1, buffer, info, ierr)

    CALL report("put", field_name, info, ierr, buffer(1, 1))

  END SUBROUTINE put_field

  !> Receives a field. An action of NONE means that no exchange is due, in
  !! which case the buffer is left untouched.
  SUBROUTINE get_field(field_name, field_id)

    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: field_id

    DOUBLE PRECISION :: buffer(NUM_POINTS, 1)
    INTEGER :: info, ierr

    buffer = -1.0d0

    CALL yac_fget(field_id, NUM_POINTS, 1, buffer, info, ierr)

    CALL report("got", field_name, info, ierr, buffer(1, 1))

  END SUBROUTINE get_field

  !> Name of the action that yac_fput and yac_fget report in their info
  !! argument.
  FUNCTION action_name(action)

    INTEGER, INTENT(IN) :: action
    CHARACTER(LEN=15) :: action_name

    SELECT CASE (action)
      CASE (YAC_ACTION_NONE)
        action_name = "NONE"
      CASE (YAC_ACTION_REDUCTION)
        action_name = "REDUCTION"
      CASE (YAC_ACTION_COUPLING)
        action_name = "COUPLING"
      CASE (YAC_ACTION_GET_FOR_RESTART)
        action_name = "GET_FOR_RESTART"
      CASE (YAC_ACTION_PUT_FOR_RESTART)
        action_name = "PUT_FOR_RESTART"
      CASE (YAC_ACTION_OUT_OF_BOUND)
        action_name = "OUT_OF_BOUND"
      CASE DEFAULT
        action_name = "UNKNOWN"
    END SELECT

  END FUNCTION action_name

  !> Prefixes every message with the component name, because all components
  !! write to the same terminal.
  SUBROUTINE report(action, field_name, info, ierr, value)

    CHARACTER(LEN=*), INTENT(IN) :: action, field_name
    INTEGER, INTENT(IN) :: info, ierr
    DOUBLE PRECISION, INTENT(IN) :: value

    ! assignment to a fixed-length string pads it on the right
    CHARACTER(LEN=26) :: padded_field_name

    padded_field_name = field_name

    WRITE (*, '(A,1X,A,I0,1X,A,1X,A,1X,A,A,1X,A,I0,1X,A,F0.6)') &
      LOG_PREFIX, "step ", step, action, padded_field_name, &
      "action=", action_name(info), "ierr=", ierr, "data(1)=", value

  END SUBROUTINE report

END PROGRAM atmosphere
