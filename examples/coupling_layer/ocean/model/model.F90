! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> \example coupling_layer/ocean/model/model.F90
!! The ocean model of the `coupling_layer` example: it is a slab whose
!! surface temperature relaxes towards a target and is nudged by the heat flux
!! it receives from the atmosphere.
!!
!! Like `atmosphere/model/model.F90` it contains no `yac_` symbol, no id, no
!! action code and no coupling library constant, and its time loop is bounded
!! by its own run length. Its coupling layer is in `ocn_coupler_mod` (the
!! wrapper), `ocn_coupling_mod` (the basic module) and `ocn_coupling_atm_mod`
!! / `ocn_coupling_river_mod` (one per partner).
!!
!! (the whole example can be found
!!  [here](https://gitlab.dkrz.de/dkrz-sw/yac/-/tree/master/examples/coupling_layer))
PROGRAM ocean

  USE mpi
  USE icon_reader_mod, ONLY: icon_grid_t, read_icon_grid, icon_grid_cleanup
  USE ocn_coupler_mod, ONLY: coupler_default_name, coupler_get_comp_comm
  USE ocn_coupling_mod, ONLY: ocn_grid_name, ocn_coupling_config_t, &
                              ocn_coupling_is_coupled_run, &
                              ocn_coupling_init, ocn_coupling_setup, &
                              ocn_coupling_finalise
  USE ocn_coupling_atm_mod, ONLY: exchange_with_atmosphere
  USE ocn_coupling_river_mod, ONLY: exchange_with_river

  IMPLICIT NONE

  INTEGER, PARAMETER :: wp = SELECTED_REAL_KIND(12, 307)

  CHARACTER(LEN=*), PARAMETER :: comp_name = "ocean"

  !> The model's own time configuration
  !! (here as parameters, but usually read from a namelist or similar)
  !!
  !! Stated independently of the atmosphere; disagreement is caught by the
  !! coupling library at exchange time.
  CHARACTER(LEN=*), PARAMETER :: start_datetime = "2026-01-01T00:00:00"
  CHARACTER(LEN=*), PARAMETER :: end_datetime = "2026-01-01T06:00:00"
  CHARACTER(LEN=*), PARAMETER :: model_timestep = "PT1H" ! one hour
  INTEGER, PARAMETER :: num_timesteps = 6

  !> The same time step as a number, for the model's own arithmetic
  REAL(wp), PARAMETER :: dt = 3600.0_wp

  !> Heat capacity of the slab
  REAL(wp), PARAMETER :: heat_capacity = 4.0e6_wp

  CHARACTER(LEN=512) :: config_filename, grid_filename

  !> Which coupling library to run this component's coupling through
  !!
  !! Run-time choice; the default comes from the coupling layer.
  CHARACTER(LEN=512) :: coupler_name

  TYPE(icon_grid_t) :: grid

  !> Which partners this run couples to, one logical each
  TYPE(ocn_coupling_config_t) :: coupling_config

  !> This component's own communicator
  !!
  !! From the coupling layer, or a duplicate of `MPI_COMM_WORLD` in uncoupled
  !! runs; freed at the end.
  INTEGER :: comp_comm

  INTEGER :: step, cell, ierror, rank, num_cells
  LOGICAL :: is_root, is_coupled_run
  LOGICAL :: heat_flux_received, discharge_received

  REAL(wp), ALLOCATABLE :: sst(:), heat_flux(:), precipitation(:)
  REAL(wp), ALLOCATABLE :: river_discharge(:)
  REAL(wp) :: freshwater, lat

  CALL MPI_Init(ierror)

  ! ---- get basic run configuration -----------------------------------------
  CALL parse_arguments( &
    config_filename, grid_filename, coupler_name, coupling_config)
  is_coupled_run = ocn_coupling_is_coupled_run(coupling_config)

  ! ---- initialisation, before the model has a grid -------------------------
  !
  ! No communicator: the library splits MPI_COMM_WORLD itself.
  IF (is_coupled_run) THEN
    CALL ocn_coupling_init( &
      coupling_config, TRIM(coupler_name), comp_name, TRIM(config_filename))
    comp_comm = coupler_get_comp_comm()
  ELSE
    CALL MPI_Comm_dup(MPI_COMM_WORLD, comp_comm, ierror)
  END IF

  ! ---- the model builds its grid ------------------------------------------
  CALL read_icon_grid( &
    grid, ocn_grid_name, TRIM(grid_filename), comp_comm)

  ! ---- setup, once the grid exists ----------------------------------------
  IF (is_coupled_run) &
    CALL ocn_coupling_setup( &
      grid, start_datetime, end_datetime, model_timestep)

  num_cells = grid%num_cells
  CALL MPI_Comm_rank(comp_comm, rank, ierror)
  is_root = rank == 0

  ALLOCATE(sst(num_cells), heat_flux(num_cells))
  ALLOCATE(precipitation(num_cells), river_discharge(num_cells))

  ! Every buffer the model reads is filled before the first exchange.
  DO cell = 1, num_cells
    lat = REAL(grid%y_cells(cell), wp)
    sst(cell) = 273.15_wp + 27.0_wp * COS(lat)**2
  END DO
  heat_flux = 0.0_wp
  precipitation = 0.0_wp
  river_discharge = 0.0_wp

  heat_flux_received = .FALSE.
  discharge_received = .FALSE.

  IF (is_root) WRITE(6, '(A)') " [" // comp_name // "] starting time loop"

  ! ---- the model's own time loop ------------------------------------------
  DO step = 1, num_timesteps

    ! Compute the new sea surface temperature based on the heat flux
    DO cell = 1, num_cells
      sst(cell) = sst(cell) + dt * heat_flux(cell) / heat_capacity
    END DO

    ! Exchange with the atmosphere and river components if coupled
    IF (coupling_config%with_atmosphere) &
      CALL exchange_with_atmosphere( &
        sst, heat_flux, precipitation, heat_flux_received)
    IF (coupling_config%with_river) &
      CALL exchange_with_river(river_discharge, discharge_received)

    ! Compute the total freshwater input based on precipitation and river
    ! discharge
    CALL total_freshwater(precipitation, river_discharge, freshwater)
    IF (is_root) &
      WRITE(6, '(A,I0,A,L1,A,L1,A,ES11.4)') &
        " [" // comp_name // "] step ", step, &
        ": heat flux received ", heat_flux_received, &
        ", river discharge received ", discharge_received, &
        ", freshwater input ", freshwater

  END DO

  ! ---- finalisation --------------------------------------------------------
  DEALLOCATE(sst, heat_flux, precipitation, river_discharge)
  CALL icon_grid_cleanup(grid)
  CALL MPI_Comm_free(comp_comm, ierror)
  IF (is_coupled_run) CALL ocn_coupling_finalise()

  CALL MPI_Finalize(ierror)

CONTAINS

  !> Sum of the freshwater fluxes over the cells this process owns
  SUBROUTINE total_freshwater(precipitation, river_discharge, total)

    REAL(wp), INTENT(IN) :: precipitation(:)
    REAL(wp), INTENT(IN) :: river_discharge(:)
    REAL(wp), INTENT(OUT) :: total

    REAL(wp) :: local_sum
    INTEGER :: i, ierr

    local_sum = 0.0_wp
    DO i = 1, num_cells
      IF (grid%cell_is_owned(i)) &
        local_sum = local_sum + precipitation(i) + river_discharge(i)
    END DO

    CALL MPI_Reduce(local_sum, total, 1, MPI_DOUBLE_PRECISION, MPI_SUM, 0, &
                    comp_comm, ierr)

  END SUBROUTINE total_freshwater

  !> `-c <coupling configuration file> -g <ICON grid file>
  !!  --coupler <coupling library>
  !!  --atmosphere-coupling --river-coupling`
  SUBROUTINE parse_arguments( &
    config_filename, grid_filename, coupler_name, coupling_config)

    CHARACTER(LEN=*), INTENT(OUT) :: config_filename
    CHARACTER(LEN=*), INTENT(OUT) :: grid_filename
    CHARACTER(LEN=*), INTENT(OUT) :: coupler_name
    TYPE(ocn_coupling_config_t), INTENT(OUT) :: coupling_config

    CHARACTER(LEN=512) :: argument
    INTEGER :: i

    config_filename = "coupling_layer.yaml"
    grid_filename = "icon_grid_R03B01.nc"
    coupler_name = coupler_default_name

    ! A real model reads this from its namelist, alongside which physics it
    ! runs. The defaults here are a standalone ocean, and each flag turns one
    ! partner on. Switching a partner on means this component defines that
    ! partner's fields, so the configuration file must couple them.
    coupling_config%with_atmosphere = .FALSE.
    coupling_config%with_river = .FALSE.

    i = 1
    DO WHILE (i <= COMMAND_ARGUMENT_COUNT())
      CALL GET_COMMAND_ARGUMENT(i, argument)
      SELECT CASE (TRIM(argument))
        CASE ("-c")
          CALL GET_COMMAND_ARGUMENT(i + 1, config_filename)
          i = i + 2
        CASE ("-g")
          CALL GET_COMMAND_ARGUMENT(i + 1, grid_filename)
          i = i + 2
        CASE ("--coupler")
          CALL GET_COMMAND_ARGUMENT(i + 1, coupler_name)
          i = i + 2
        CASE ("--atmosphere-coupling")
          coupling_config%with_atmosphere = .TRUE.
          i = i + 1
        CASE ("--river-coupling")
          coupling_config%with_river = .TRUE.
          i = i + 1
        CASE DEFAULT
          WRITE(0, '(A)') " ERROR: unknown argument " // TRIM(argument)
          STOP 1
      END SELECT
    END DO

  END SUBROUTINE parse_arguments

END PROGRAM ocean
