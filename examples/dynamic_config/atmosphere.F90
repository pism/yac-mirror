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
!! Defining this couple involves another component: it names a component, a
!! grid and a field that live in a different executable, written in a
!! different language. Only one component has to define it, and a couple is a
!! property of the coupled system, not of the component that happens to
!! define it.
!!
!! The atmosphere never reads a configuration file and never looks at what
!! the other components have defined.

PROGRAM atmosphere

  USE mpi
  USE yac

  IMPLICIT NONE

  ! A global regular longitude-latitude grid at 5 degree resolution, with
  ! the field data located at its corners. It is cyclic in longitude, so the
  ! duplicate of the first meridian is not part of it.
  INTEGER, PARAMETER :: NUM_LON = 72
  INTEGER, PARAMETER :: NUM_LAT = 37
  INTEGER, PARAMETER :: NUM_POINTS = NUM_LON * NUM_LAT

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
  ! A lag of one time step (see define_couples) starts the coupling clock
  ! one step after the start date, so the period covers NUM_TIMESTEPS
  ! exchanges when it is one step longer than the loop. The last step falls
  ! exactly on the end date, so YAC reports it as YAC_ACTION_PUT_FOR_RESTART
  ! / YAC_ACTION_GET_FOR_RESTART - the last exchange of the run.
  CHARACTER(LEN=*), PARAMETER :: START_DATETIME = "2022-11-11T13:18:00"
  CHARACTER(LEN=*), PARAMETER :: END_DATETIME = "2022-11-11T13:18:05"
  INTEGER, PARAMETER :: NUM_TIMESTEPS = 5

  ! Constants of the toy physics below. The fields start from a zonal
  ! profile that is warm at the equator and cold at the poles, and are
  ! pushed by a wave travelling eastwards.
  DOUBLE PRECISION, PARAMETER :: T_FREEZING = 273.15d0          ! K
  DOUBLE PRECISION, PARAMETER :: SST_RANGE = 27.0d0             ! K
  DOUBLE PRECISION, PARAMETER :: AIR_RANGE = 25.0d0             ! K
  DOUBLE PRECISION, PARAMETER :: FORCING_AMPLITUDE = 2.0d0      ! K per step
  DOUBLE PRECISION, PARAMETER :: FORCING_SPEED = 0.1570796327d0 ! rad per step

  ! Components normally compute first and exchange at the end of the time
  ! step, so the data a put provides belongs to the beginning of the next
  ! one. A lag of one time step on both sides of a couple tells YAC about
  ! that, by advancing the coupling clock of both accordingly.
  INTEGER, PARAMETER :: COUPLING_LAG = 1

  ! All components write to the same terminal, so every message is prefixed
  ! with the name of the component that emits it.
  CHARACTER(LEN=16), PARAMETER :: LOG_PREFIX = COMP_NAME

  INTEGER :: ierror
  INTEGER :: comp_id, comp_comm, comp_size
  INTEGER :: grid_id, point_id
  INTEGER :: temperature_id, precipitation_id, sst_id
  INTEGER :: step

  ! Coordinates of every point of the grid, in the order in which YAC
  ! expects the field data: longitude varies fastest.
  DOUBLE PRECISION :: point_lon(NUM_POINTS)
  DOUBLE PRECISION :: point_lat(NUM_POINTS)

  ! State of this component. temperature and precipitation are computed
  ! here and sent to the ocean, sea_surface_temperature is received from it.
  DOUBLE PRECISION :: temperature(NUM_POINTS)
  DOUBLE PRECISION :: precipitation(NUM_POINTS)
  DOUBLE PRECISION :: sea_surface_temperature(NUM_POINTS)

  CALL mpi_init(ierror)

  ! Initialisation of the definition phase.
  !   No configuration file is read, so the coupled system starts out with an
  !   empty coupling configuration.
  CALL yac_finit()
  CALL yac_fdef_calendar(YAC_PROLEPTIC_GREGORIAN)

  ! The simulated period only has to be defined once for the whole coupled
  ! system, so the atmosphere defines it on behalf of everybody.
  CALL yac_fdef_datetime(START_DATETIME, END_DATETIME)

  ! Definition of the component.
  CALL yac_fdef_comp(COMP_NAME, comp_id)

  ! No domain decomposition is applied: every process would define the whole
  ! grid, so this component only runs on a single process. A parallel version
  ! would instead split the grid across the processes of comp_comm and define
  ! only its local part below.
  CALL yac_fget_comp_comm(comp_id, comp_comm)
  CALL mpi_comm_size(comp_comm, comp_size, ierror)
  CALL mpi_comm_free(comp_comm, ierror)
  IF (comp_size /= 1) THEN
    WRITE (*, '(A,1X,A)') &
      LOG_PREFIX, "error: this component must run on a single process"
    CALL mpi_abort(mpi_comm_world, 1, ierror)
  END IF

  ! Definition of the grid and the point set the field data is located at.
  CALL define_points(grid_id, point_id, point_lon, point_lat)

  ! Definition of the fields provided and required by this component.
  CALL def_field("temperature", temperature_id)
  CALL def_field("precipitation", precipitation_id)
  CALL def_field("sea_surface_temperature", sst_id)

  ! Definition of the couple this component is the target of.
  !   A couple involves two components, but only one of them has to define
  !   it; the definition is distributed to the whole coupled system by the
  !   next synchronisation. Here the target defines it, and the source (the
  !   ocean) never mentions it.
  CALL define_couples()

  ! End of the definition phase.
  !   The atmosphere does not call yac_fsync_def. It knows its coupling
  !   partners and has nothing to look up in the definitions of the other
  !   components, so it lets yac_fenddef do the synchronisation.
  CALL yac_fenddef()

  ! Initial state.
  !   sea_surface_temperature is provided by the ocean, but the first
  !   exchange only happens at the end of the first time step, so there is
  !   nothing to receive before the loop. It is initialised here so that the
  !   first computation has something to work with. A real component would
  !   read this field from its restart file instead, or add an exchange
  !   before the time loop.
  sea_surface_temperature(:) = &
    T_FREEZING + SST_RANGE * COS(point_lat(:))**2
  temperature(:) = &
    T_FREEZING + AIR_RANGE * COS(point_lat(:))**2   ! own prognostic state
  precipitation(:) = 0.0d0                          ! m/s

  ! Exchange phase.
  !   A model component knows its own schedule, so it simply runs its time
  !   loop. The generic output components of this example do not know it and
  !   iterate until YAC reports the last valid get instead.
  DO step = 1, NUM_TIMESTEPS

    ! Computation of the time step, using the data received at the end of
    ! the previous one.
    CALL compute(step)

    ! Coupling at the end of the time step. What is sent here belongs to the
    ! beginning of the next time step, which is what COUPLING_LAG expresses.
    CALL put_field("temperature", temperature_id, temperature)
    CALL put_field("precipitation", precipitation_id, precipitation)
    CALL get_field("sea_surface_temperature", sst_id, &
      sea_surface_temperature)

  END DO

  CALL yac_ffinalize()

  CALL mpi_finalize(ierror)

CONTAINS

  !> Registers the global grid of this component together with the point set
  !! the field data is located at, and reports the coordinates of every
  !! point in the order in which YAC expects the field data.
  SUBROUTINE define_points(grid_id, point_id, point_lon, point_lat)

    INTEGER, INTENT(OUT) :: grid_id, point_id
    DOUBLE PRECISION, INTENT(OUT) :: point_lon(NUM_POINTS)
    DOUBLE PRECISION, INTENT(OUT) :: point_lat(NUM_POINTS)

    DOUBLE PRECISION :: lon(NUM_LON), lat(NUM_LAT)
    INTEGER :: nbr_vertices(2), cyclic(2)
    INTEGER :: i, j, k

    ! cyclic in longitude, so the last meridian is not repeated
    DO i = 1, NUM_LON
      lon(i) = (-180.0d0 + 360.0d0 * DBLE(i - 1) / DBLE(NUM_LON)) * YAC_RAD
    END DO
    DO j = 1, NUM_LAT
      lat(j) = (-90.0d0 + 180.0d0 * DBLE(j - 1) / DBLE(NUM_LAT - 1)) * YAC_RAD
    END DO

    nbr_vertices = (/NUM_LON, NUM_LAT/)
    cyclic = (/1, 0/)
    CALL yac_fdef_grid(GRID_NAME, nbr_vertices, cyclic, lon, lat, grid_id)
    CALL yac_fdef_points( &
      grid_id, nbr_vertices, YAC_LOCATION_CORNER, lon, lat, point_id)

    k = 0
    DO j = 1, NUM_LAT
      DO i = 1, NUM_LON
        k = k + 1
        point_lon(k) = lon(i)
        point_lat(k) = lat(j)
      END DO
    END DO

  END SUBROUTINE define_points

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
      interp_stack_config_id, COUPLING_LAG, COUPLING_LAG)

    CALL yac_ffree_interp_stack_config(interp_stack_config_id)

  END SUBROUTINE define_couples

  !> Stand-in for what a real atmosphere would do in a time step.
  !!
  !! The air temperature relaxes towards the sea surface temperature the
  !! ocean provided and is pushed by a wave travelling eastwards, and the
  !! evaporation grows with the sea surface temperature. This has no physical
  !! ambition whatsoever; it exists so that the received field is actually
  !! used, and so that the fields carry a pattern that is worth looking at.
  SUBROUTINE compute(step)

    INTEGER, INTENT(IN) :: step

    DOUBLE PRECISION, PARAMETER :: RELAXATION = 0.5d0
    DOUBLE PRECISION, PARAMETER :: EVAPORATION = 1.0d-4

    temperature(:) = &
      temperature(:) + &
      RELAXATION * (sea_surface_temperature(:) - temperature(:)) + &
      FORCING_AMPLITUDE * COS(point_lat(:)) * &
        COS(point_lon(:) - FORCING_SPEED * DBLE(step))
    precipitation(:) = &
      EVAPORATION * MAX(sea_surface_temperature(:) - T_FREEZING, 0.0d0)

  END SUBROUTINE compute

  !> Sends one field of this component.
  SUBROUTINE put_field(field_name, field_id, values)

    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, INTENT(IN) :: values(NUM_POINTS)

    DOUBLE PRECISION :: buffer(NUM_POINTS, 1)
    INTEGER :: info, ierr

    buffer(:, 1) = values(:)

    CALL yac_fput(field_id, NUM_POINTS, 1, buffer, info, ierr)

    CALL report("put", field_name, info, ierr, buffer(1, 1))

  END SUBROUTINE put_field

  !> Receives one field of this component. An action of NONE means that no
  !! exchange is due, in which case values keeps what it held before.
  SUBROUTINE get_field(field_name, field_id, values)

    CHARACTER(LEN=*), INTENT(IN) :: field_name
    INTEGER, INTENT(IN) :: field_id
    DOUBLE PRECISION, INTENT(INOUT) :: values(NUM_POINTS)

    DOUBLE PRECISION :: buffer(NUM_POINTS, 1)
    INTEGER :: info, ierr

    buffer(:, 1) = values(:)

    CALL yac_fget(field_id, NUM_POINTS, 1, buffer, info, ierr)

    values(:) = buffer(:, 1)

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

    WRITE (*, '(A,1X,A,I0,1X,A,1X,A,1X,A,A,1X,A,I0,1X,A,F12.6)') &
      LOG_PREFIX, "step ", step, action, padded_field_name, &
      "action=", action_name(info), "ierr=", ierr, "data(1)=", value

  END SUBROUTINE report

END PROGRAM atmosphere
