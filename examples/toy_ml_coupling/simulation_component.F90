! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> \example simulation_component.F90
!! A simulation component that generates synthetic temperature data and
!! exchanges it with a Python-based ML predictor via YAC
!! (see \ref ml_train.py and \ref ml_predict.py).
!!
!! This example demonstrates how to couple a classical Fortran simulation
!! with a Python ML component. The simulation side:
!!   1. Reads an ICON grid in parallel
!!   2. Generates a synthetic temperature field at each timestep
!!   3. Sends the temperature to the Python ML component
!!   4. If heat_flux is coupled back (two-way coupling, see coupler_mod.F90),
!!      receives it and compares it with a ref_heat_flux value. During a
!!      one-way (training) run, heat_flux is not coupled and this step is
!!      skipped.
!!
!! (the whole example can be found
!!  [here](https://gitlab.dkrz.de/dkrz-sw/yac/-/tree/master/examples/toy_ml_coupling))

PROGRAM simulation_component

  USE mpi
  USE icon_grid_mod
  USE coupler_mod

  IMPLICIT NONE

  INTEGER, PARAMETER :: pd = 12
  INTEGER, PARAMETER :: rd = 307
  INTEGER, PARAMETER :: dp = SELECTED_REAL_KIND(pd, rd)
  INTEGER, PARAMETER :: wp = dp
  INTEGER, PARAMETER :: MPI_REAL_WP = MPI_REAL8
  REAL(wp), PARAMETER :: missing_heat_flux = -999_wp

  CHARACTER(LEN=*), PARAMETER :: comp_name = "simulation_component"
  CHARACTER(LEN=*), PARAMETER :: grid_name = "simulation_grid"

  INTEGER, PARAMETER :: arg_char_length = 512
  CHARACTER(LEN=arg_char_length) :: yaml_filename
  CHARACTER(LEN=arg_char_length) :: grid_filename

  INTEGER :: i, step, ierror
  INTEGER :: comp_comm, comp_rank
  LOGICAL :: is_root
  LOGICAL :: heat_flux_received

  TYPE(icon_grid_t) :: simulation_grid
  TYPE(coupler_t) :: coupler

  REAL(wp), ALLOCATABLE :: temperature(:,:)
  REAL(wp), ALLOCATABLE :: heat_flux(:,:)
  REAL(wp), ALLOCATABLE :: ref_heat_flux(:)
  LOGICAL, ALLOCATABLE :: ml_predictor_coverage(:)
  INTEGER :: num_predicted_cells
  REAL(wp) :: t_val, x_cell, y_cell
  REAL(wp) :: heat_flux_min_local, heat_flux_max_local, &
              heat_flux_sum_diff_local, &
              heat_flux_min_global, heat_flux_max_global, &
              heat_flux_sum_diff_global, heat_flux_mean_diff_global

  ! ---- Parse command-line arguments ---------------------------------------
  yaml_filename = "toy_ml_coupling.yaml"
  grid_filename = ""
  CALL parse_arguments(yaml_filename, grid_filename)

  ! ---- Coupler initialisation --------------------------------------------
  CALL coupler_init(coupler, comp_name, yaml_filename)

  comp_comm = coupler%comp_comm
  CALL MPI_Comm_rank(comp_comm, comp_rank, ierror)
  is_root = comp_rank == 0

  ! ---- Component setup ---------------------------------------------------

  ! Read the grid information from the ICON file in parallel
  CALL read_icon_grid_parallel( &
    simulation_grid, grid_name, TRIM(grid_filename), coupler%comp_comm)

  ! Set up coupling configuration
  CALL coupler_setup(coupler, simulation_grid)

  ! ---- Time loop ---------------------------------------------------------

  ALLOCATE(temperature(simulation_grid%num_cells, 1))
  ALLOCATE(heat_flux(simulation_grid%num_cells, 1))
  ALLOCATE(ref_heat_flux(simulation_grid%num_cells))

  IF (is_root) THEN
    WRITE(6, '(A)') " "
    WRITE(6, '(A)') " ["//TRIM(comp_name)//"]: Starting time loop"
    WRITE(6, '(A)') &
      " ======================================"
  END IF

  step = 0

  ! Loop until the ML predictor indicates that there is no more data to process
  ! (i.e., the simulation has reached its end time, which is defined in
  !  the YAML configuration file)
  DO WHILE (ml_predictor_has_data(coupler))

    step = step + 1

    ! Generate synthetic temperature field from cell-center coordinates
    ! T(x,y,t) = 15 + 6*sin(x)*cos(y) + 4*cos(2*y) + 0.5*t
    DO i = 1, simulation_grid%num_cells
      x_cell = REAL(simulation_grid%x_cells(i), wp)
      y_cell = REAL(simulation_grid%y_cells(i), wp)
      t_val = 15.0_wp &
            + 6.0_wp * SIN(x_cell) * COS(y_cell) &
            + 4.0_wp * COS(2.0_wp * y_cell) &
            + 0.5_wp * step
      temperature(i, 1) = t_val
    END DO

    ! Exchange data with the ML predictor component via coupler.
    ! heat_flux is only actually received if it is coupled back (two-way
    ! coupling); for a one-way (training) configuration, heat_flux_received
    ! is .FALSE. and heat_flux is left unmodified (see coupler_mod.F90).
    CALL exchange_ml_predictor( &
      coupler, temperature, heat_flux, heat_flux_received)

    IF (heat_flux_received) THEN

      ! Lazy initialization of the coverage mask for the ML predictor domain
      ! (only done once, after the first exchange)
      IF (.NOT. ALLOCATED(ml_predictor_coverage)) THEN
        ! Get the coverage mask from the ML predictor
        ! (taking local core mask into account)
        ml_predictor_coverage = &
          (heat_flux(:, 1) /= missing_heat_flux) .AND. &
          simulation_grid%is_valid(:)
        num_predicted_cells = COUNT(ml_predictor_coverage)
        ! Determine global number of predicted cells across all ranks
        CALL MPI_Allreduce( &
          MPI_IN_PLACE, num_predicted_cells, 1, MPI_INTEGER, MPI_SUM, &
          comp_comm, ierror)
        IF (is_root) THEN
          WRITE(6, '(A,I0,A)') &
            " ["//TRIM(comp_name)//"]: Number of cells covered by ML predictor: ", &
            num_predicted_cells, " (global across all ranks)"
        END IF
        IF (num_predicted_cells == 0) THEN
          IF (is_root) THEN
            WRITE(6, '(A)') &
              " ["//TRIM(comp_name)//"]: No cells covered by ML predictor. Exiting."
          END IF
          EXIT
        END IF
      END IF

      ! Compute ref_heat_flux heat flux: H = 0.5*T + 0.01*T^2
      DO i = 1, simulation_grid%num_cells
        t_val = temperature(i, 1)
        ref_heat_flux(i) = 0.5_wp * t_val + 0.01_wp * t_val * t_val
      END DO

      ! Compute min and max of the heat flux prediction for diagnostic output
      WHERE (.NOT. ml_predictor_coverage) heat_flux(:, 1) = 999._wp
      heat_flux_min_local = MINVAL(heat_flux(:, 1))
      CALL MPI_Reduce( &
        heat_flux_min_local, heat_flux_min_global, 1, MPI_REAL_WP, &
        MPI_MIN, 0, comp_comm, ierror)
      WHERE (.NOT. ml_predictor_coverage) heat_flux(:, 1) = -999._wp
      heat_flux_max_local = MAXVAL(heat_flux(:, 1))
      CALL MPI_Reduce( &
        heat_flux_max_local, heat_flux_max_global, 1, MPI_REAL_WP, &
        MPI_MAX, 0, comp_comm, ierror)

      ! Compute global deviation between predicted and reference heat flux for diagnostic output
      WHERE (.NOT. ml_predictor_coverage) heat_flux(:, 1) = ref_heat_flux(:)
      heat_flux_sum_diff_local = SUM(ABS(heat_flux(:, 1) - ref_heat_flux(:)))
      CALL MPI_Reduce( &
        heat_flux_sum_diff_local, heat_flux_sum_diff_global, 1, MPI_REAL_WP, MPI_SUM, 0, &
        comp_comm, ierror)
      heat_flux_mean_diff_global = &
      heat_flux_sum_diff_global / REAL(num_predicted_cells, wp)

      IF (is_root) THEN
        WRITE(6, '(A,I3,A,F0.3,A,F0.3,A,F0.3,A)') &
          " ["//TRIM(comp_name)//"]: Step ", step, &
          ": Heat flux prediction: min=", heat_flux_min_global, &
          "  max=", heat_flux_max_global, &
          "  mean dev=", heat_flux_mean_diff_global
      END IF

    ELSE IF (is_root) THEN
      WRITE(6, '(A,I3,A)') &
        " ["//TRIM(comp_name)//"]: Step ", step, &
        ": heat_flux not coupled back (one-way coupling)"
    END IF

  END DO

  DEALLOCATE(temperature, heat_flux, ref_heat_flux)

  IF (is_root) THEN
    WRITE(6, '(A)') &
      " ======================================"
    WRITE(6, '(A)') " ["//TRIM(comp_name)//"]: Finished"
  END IF

  ! ---- Finalise ----------------------------------------------------------
  CALL icon_grid_cleanup(simulation_grid)
  CALL coupler_finalise(coupler)

CONTAINS

  !> Parse command-line arguments for the simulation component
  !!
  !! This subroutine parses the command-line arguments for the simulation
  !! component. It expects the following options:
  !!   -c configFilename : YAML configuration file for the coupler
  !!   -g gridFilename   : ICON grid file for the simulation component
  SUBROUTINE parse_arguments(configFilename, gridFilename)

    CHARACTER(LEN=arg_char_length) :: configFilename
    CHARACTER(LEN=arg_char_length) :: gridFilename

    CHARACTER(LEN=arg_char_length) :: arg
    INTEGER :: i
    LOGICAL :: skip_arg = .false.

    DO i = 1, command_argument_count()
      IF (.NOT. skip_arg) THEN
        CALL get_command_argument(i, arg)
        SELECT CASE (arg)
          CASE ('-c')
            IF (i == command_argument_count()) THEN
              PRINT '(2A, /)', &
                'missing parameter for option: ', arg
              PRINT '(A)', '  -c configFilename'
              PRINT '(A)', '  -g gridFilename'
              STOP
            ELSE
              CALL get_command_argument(i + 1, &
                                       configFilename)
              skip_arg = .true.
            END IF
          CASE ('-g')
            IF (i == command_argument_count()) THEN
              PRINT '(2A, /)', &
                'missing parameter for option: ', arg
              PRINT '(A)', '  -c configFilename'
              PRINT '(A)', '  -g gridFilename'
              STOP
            ELSE
              CALL get_command_argument(i + 1, &
                                       gridFilename)
              skip_arg = .true.
            END IF
          CASE DEFAULT
            PRINT '(2A, /)', 'unrecognised option: ', arg
            PRINT '(A)', '  -c configFilename'
            PRINT '(A)', '  -g gridFilename'
            STOP
        END SELECT
      ELSE
        skip_arg = .false.
      END IF
    END DO

  END SUBROUTINE parse_arguments

END PROGRAM simulation_component
