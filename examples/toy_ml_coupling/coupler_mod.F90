! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!!> Coupler module for the simulation component
!!
!! Provides a Fortran wrapper for the YAC coupler library. This simplifies the
!! interaction with the YAC library for the simulation component by
!! abstracting away the details of the YAC API. It provides a Fortran-friendly
!! interface specially for the simulation component, which is used to
!! couple with a Python ML predictor component in the toy_ml_coupling example.
MODULE coupler_mod

  USE, INTRINSIC :: iso_c_binding, ONLY: c_double
  USE mpi
  USE yac
  USE icon_grid_mod, ONLY: icon_grid_t, nbr_vertices_per_cell

  IMPLICIT NONE

  INTEGER, PARAMETER :: max_char_length = 512

  TYPE, PUBLIC :: coupler_t
    CHARACTER(LEN=:), ALLOCATABLE :: comp_name
    INTEGER :: comp_id = -1
    INTEGER :: grid_id = -1
    INTEGER :: point_id = -1
    INTEGER :: temp_field_id = -1
    INTEGER :: heat_flux_field_id = -1
    INTEGER :: comp_comm = MPI_COMM_NULL
    LOGICAL :: is_root = .FALSE.
    !> Whether heat_flux is actually coupled back from the ML predictor.
    !! Determined from the coupling configuration (see coupler_setup):
    !! training runs may use a one-way configuration that only couples
    !! temperature, in which case heat_flux is never received.
    LOGICAL :: heat_flux_coupled = .FALSE.
  END TYPE coupler_t

  PUBLIC :: coupler_init
  PUBLIC :: coupler_setup
  PUBLIC :: exchange_ml_predictor
  PUBLIC :: ml_predictor_has_data
  PUBLIC :: coupler_finalise

CONTAINS

  !> Initialise the YAC coupler for the simulation component
  !!
  !! This subroutine initialises the YAC coupler for the simulation
  !! component. It reads the configuration from a YAML file and sets up the
  !! component communicator.
  SUBROUTINE coupler_init(coupler, comp_name, yaml_filename)

    TYPE(coupler_t), INTENT(INOUT) :: coupler
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: yaml_filename

    INTEGER ::  comp_rank, comp_size, ierror

    ! Call YAC initialisation routines
    CALL yac_finit()

    ! Read the coupling configuration from the YAML file
    CALL yac_fread_config_yaml(yaml_filename)

    ! Define the component and get its communicator
    coupler%comp_name = comp_name
    CALL yac_fdef_comp(coupler%comp_name, coupler%comp_id)
    CALL yac_fget_comp_comm(coupler%comp_id, coupler%comp_comm)

    ! Determine if this rank is the root rank of the component
    CALL MPI_Comm_rank(coupler%comp_comm, comp_rank, ierror)
    CALL MPI_Comm_size(coupler%comp_comm, comp_size, ierror)
    coupler%is_root = (comp_rank == 0)

    IF (coupler%is_root) THEN
      WRITE(6, '(A)')      " ["//TRIM(coupler%comp_name)//"] Coupler initialisation complete"
      WRITE(6, '(A)')      " ["//TRIM(coupler%comp_name)//"] Simulation time: "
      WRITE(6, '(A, A)')   " ["//TRIM(coupler%comp_name)//"]   Start: ", yac_fget_start_datetime()
      WRITE(6, '(A, A)')   " ["//TRIM(coupler%comp_name)//"]   End:   ", yac_fget_end_datetime()
      WRITE(6, '(A,I0,A)') " ["//TRIM(coupler%comp_name)//"] Running on:  ", &
        comp_size, " processes"
    END IF

  END SUBROUTINE coupler_init

  !> Set up the YAC coupler with the grid information
  !!
  !! This subroutine sets up the YAC coupler with the grid information from
  !! the simulation component. It defines the grid, sets the global
  !! indices, and defines the fields for temperature and heat flux prediction.
  SUBROUTINE coupler_setup(coupler, grid)

    TYPE(coupler_t), INTENT(INOUT) :: coupler
    TYPE(icon_grid_t), INTENT(IN) :: grid

    ! Define the grid in YAC
    CALL yac_fdef_grid(grid%name, grid%num_vertices, &
                       grid%num_cells, nbr_vertices_per_cell, &
                       DBLE(grid%x_vertices), DBLE(grid%y_vertices), &
                       RESHAPE( &
                         grid%cell_to_vertex, &
                           (/nbr_vertices_per_cell, grid%num_cells/)), &
                       coupler%grid_id)

    ! Set the global indices for cells and vertices
    CALL yac_fset_global_index(grid%global_cell_id, YAC_LOCATION_CELL, &
                               coupler%grid_id)
    CALL yac_fset_global_index(grid%global_vertex_id, YAC_LOCATION_CORNER, &
                               coupler%grid_id)

    ! Set the core mask for valid cells (masks out halo cells)
    CALL yac_fset_core_mask(grid%is_valid, YAC_LOCATION_CELL, &
                            coupler%grid_id)

    ! Define cell centers as points for field definitions
    CALL yac_fdef_points(coupler%grid_id, grid%num_cells, &
                         YAC_LOCATION_CELL, DBLE(grid%x_cells), &
                         DBLE(grid%y_cells), coupler%point_id)

    ! Define the fields required for the coupling with the ML predictor
    ! component:
    !   1. Temperature field (from simulation component to ML predictor)
    !   2. Heat flux field (from ML predictor to simulation component)
    CALL yac_fdef_field("temperature", coupler%comp_id, &
                        (/coupler%point_id/), 1, 1, "1", &
                        YAC_TIME_UNIT_SECOND, coupler%temp_field_id)
    CALL yac_fdef_field("heat_flux", coupler%comp_id, &
                        (/coupler%point_id/), 1, 1, "1", &
                        YAC_TIME_UNIT_SECOND, coupler%heat_flux_field_id)

    ! Finalize the YAC definitions
    ! This is a collective call for all ranks (incl. ML predictor ranks). It
    ! computes the interpolation weights and sets up communication patterns
    ! required for the coupling.
    CALL yac_fenddef()

    IF (coupler%is_root) THEN
      WRITE(6, '(A)') " ["//TRIM(coupler%comp_name)//"] Coupler setup weight computation complete"
    END IF

    ! Determine whether heat_flux is actually coupled back to this
    ! component. A one-way (training) configuration only couples
    ! temperature, in which case the role of heat_flux is
    ! YAC_EXCHANGE_TYPE_NONE instead of YAC_EXCHANGE_TYPE_TARGET.
    ! (field role is updated during yac_fenddef, so it must be checked after
    !  that call)
    coupler%heat_flux_coupled = &
      yac_fget_field_role(coupler%heat_flux_field_id) == YAC_EXCHANGE_TYPE_TARGET

    IF (coupler%is_root) THEN
      WRITE(6, '(A)') " ["//TRIM(coupler%comp_name)//"] Coupler setup definitions complete"
      IF (coupler%heat_flux_coupled) THEN
        WRITE(6, '(A)') " ["//TRIM(coupler%comp_name)//"] heat_flux is coupled (two-way coupling)"
      ELSE
        WRITE(6, '(A)') &
          " ["//TRIM(coupler%comp_name)//"] heat_flux is not coupled (one-way coupling)"
      END IF
    END IF

  END SUBROUTINE coupler_setup

  !> Exchange data with the ML predictor component.
  !!
  !! Always sends the temperature field. The heat flux prediction is only
  !! received if it is actually coupled back (see coupler_setup); this is
  !! not the case for a one-way (training) configuration, in which case
  !! `heat_flux` is left unmodified and `heat_flux_received` is set to
  !! .FALSE.
  SUBROUTINE exchange_ml_predictor( &
      coupler, temperature, heat_flux, heat_flux_received)

    TYPE(coupler_t), INTENT(INOUT) :: coupler
    REAL(c_double), INTENT(IN) :: temperature(:,:)
    REAL(c_double), INTENT(OUT) :: heat_flux(:,:)
    LOGICAL, INTENT(OUT) :: heat_flux_received

    INTEGER :: info, ierror

    IF (coupler%is_root) THEN
      WRITE(6, '(A,A)') &
        " ["//TRIM(coupler%comp_name)//"]: Sending temperature field at ", &
        yac_fget_field_datetime(coupler%temp_field_id)
    END IF

    ! Send the temperature field to the ML predictor component
    CALL yac_fput( &
      coupler%temp_field_id, SIZE(temperature, 1), SIZE(temperature, 2), &
      temperature, info, ierror)

    heat_flux_received = coupler%heat_flux_coupled
    IF (.NOT. heat_flux_received) RETURN

    IF (coupler%is_root) THEN
      WRITE(6, '(A,A)') &
        " ["//TRIM(coupler%comp_name)//"]: Receiving heat flux prediction at ", &
        yac_fget_field_datetime(coupler%heat_flux_field_id)
    END IF

    ! Receive the heat flux prediction from the ML predictor component
    CALL yac_fget( &
      coupler%heat_flux_field_id, SIZE(heat_flux, 1), SIZE(heat_flux, 2), &
      heat_flux, info, ierror)

  END SUBROUTINE exchange_ml_predictor

  LOGICAL FUNCTION ml_predictor_has_data(coupler)

    TYPE(coupler_t), INTENT(IN) :: coupler

    INTEGER :: action

    ! Check the action for the next put operation on the temperature field
    ! (rather than on heat_flux, which may not be coupled at all in a
    ! one-way configuration). It will be YAC_ACTION_OUT_OF_BOUND, if the
    ! internal simulation timer of the field is beyond the end time defined
    ! in the YAML configuration file.
    CALL yac_fget_action(coupler%temp_field_id, action)
    ml_predictor_has_data = (action /= YAC_ACTION_OUT_OF_BOUND)

  END FUNCTION ml_predictor_has_data

  SUBROUTINE coupler_finalise(coupler)

    TYPE(coupler_t), INTENT(INOUT) :: coupler

    IF (coupler%is_root) THEN
      WRITE(6, '(A)') " ["//TRIM(coupler%comp_name)//"] Finalizing coupler"
    END IF

    CALL yac_ffinalize()
    IF (ALLOCATED(coupler%comp_name)) DEALLOCATE(coupler%comp_name)
    coupler%comp_comm = MPI_COMM_NULL

  END SUBROUTINE coupler_finalise

END MODULE coupler_mod
