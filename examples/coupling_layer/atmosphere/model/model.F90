! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> \example coupling_layer/atmosphere/model/model.F90
!! The atmosphere model of the `coupling_layer` example: it computes a surface
!! state from analytic functions of latitude, longitude and time, and offers
!! the heat flux, precipitation and runoff its partners consume. Where a run
!! has them, it takes the sea surface temperature from the ocean and the
!! radiative heating from the radiation.
!!
!! It is one of the example's five components, and the one to read first: it
!! has the most partners and the most of the design in it.
!!
!! The model contains none of the following:
!! - a `yac_` symbol,
!! - a component, grid, point or field id,
!! - an action code,
!! - a constant of the coupling library,
!! - a coupling variable of any kind. The coupling layer holds its own state,
!!   so the model declares nothing to pass back into it.
!!
!! The time loop is the model's own, bounded by the model's own run length.
!! What the model knows about being coupled is one logical per received
!! quantity, `sst_received` and `radiation_received`, expressed in its own
!! terms.
!!
!! The model hands its grid and its variable list to the coupling layer.
!! Neither mentions coupling, yet together they are enough for the layer to
!! offer every variable for output. This is why `exchange_output` takes no
!! arguments at all.
!!
!! Everything else lives in `atm_coupling_mod` (the basic coupling module),
!! `atm_coupling_ocean_mod`, `atm_coupling_river_mod`,
!! `atm_coupling_radiation_mod` and `atm_coupling_output_mod` (one per
!! partner), and `atm_coupler_mod` (the wrapper around the coupling library,
!! and the only file that names it).
!!
!! (the whole example can be found
!!  [here](https://gitlab.dkrz.de/dkrz-sw/yac/-/tree/master/examples/coupling_layer))
PROGRAM atmosphere

  USE mpi
  USE icon_reader_mod, ONLY: icon_grid_t, read_icon_grid, icon_grid_cleanup, &
                             cell_is_sea
  USE atm_coupler_mod, ONLY: CPL_MAX_GROUP_NAME_LEN, &
                             coupler_group_name, coupler_mpi_handshake
  USE atm_coupling_mod, ONLY: atm_coupling_config_t, &
                              atm_coupling_is_coupled_run, &
                              atm_coupling_init, atm_coupling_setup, &
                              atm_coupling_finalise
  USE atm_grid_names_mod, ONLY: atm_grid_name
  USE atm_var_list_mod, ONLY: wp, atm_var_list_t, atm_var_list_add, &
                              atm_var_list_cleanup
  USE atm_coupling_ocean_mod, ONLY: exchange_with_ocean
  USE atm_coupling_river_mod, ONLY: exchange_with_river
  USE atm_coupling_radiation_mod, ONLY: exchange_with_radiation
  USE atm_coupling_output_mod, ONLY: exchange_output

  IMPLICIT NONE

  CHARACTER(LEN=*), PARAMETER :: comp_name = "atmosphere"

  !> The model's own time configuration
  !! (here as parameters, but usually read from a namelist or similar)
  CHARACTER(LEN=*), PARAMETER :: start_datetime = "2026-01-01T00:00:00"
  CHARACTER(LEN=*), PARAMETER :: end_datetime = "2026-01-01T06:00:00"
  CHARACTER(LEN=*), PARAMETER :: model_timestep = "PT30M" ! half an hour
  REAL(wp), PARAMETER :: dt = 1800.0_wp ! the same half hour, in seconds
  INTEGER, PARAMETER :: num_timesteps = 12

  !> Vertical levels of the model's one three-dimensional variable
  INTEGER, PARAMETER :: num_levels = 4

  !> The sea surface temperature this model computes for itself
  !!
  !! Used when the run has no ocean to take it from. Which of the two happens
  !! is decided once, in `coupling_config`, and not discovered.
  !! An atmosphere configured with an ocean requires the couple that provides
  !! this field. If the configuration file does not contain that couple, the
  !! atmosphere reports it.
  REAL(wp), PARAMETER :: sst_climatology = 15.0_wp

  !> Surface net radiation the model prescribes for itself, at the equator
  !!
  !! Used when the run has no radiation component, and until the first
  !! radiation call in a run that has one. Its radiative heating is then zero.
  REAL(wp), PARAMETER :: net_radiation_equator = 40.0_wp

  CHARACTER(LEN=512) :: config_filename, grid_filename
  INTEGER :: comp_comm, cpl_comm

  TYPE(icon_grid_t) :: grid
  TYPE(atm_var_list_t) :: var_list

  !> Which partners this run couples to, one logical each
  TYPE(atm_coupling_config_t) :: coupling_config

  INTEGER :: step, cell, level, ierror, rank
  LOGICAL :: is_root, sst_received, radiation_received, is_coupled_run
  CHARACTER(LEN=13) :: sst_origin, radiation_origin
  LOGICAL, ALLOCATABLE :: is_sea(:), is_any(:)

  REAL(wp), ALLOCATABLE, TARGET :: heat_flux(:), precipitation(:)
  REAL(wp), ALLOCATABLE, TARGET :: surface_runoff(:), t2m(:)
  REAL(wp), ALLOCATABLE, TARGET :: surface_pressure(:), sst(:)
  !> (cells, levels), the layout a coupled field of several levels has
  REAL(wp), ALLOCATABLE, TARGET :: air_temperature(:,:)
  REAL(wp), ALLOCATABLE, TARGET :: surface_temperature(:)
  REAL(wp), ALLOCATABLE, TARGET :: surface_net_radiation(:)
  REAL(wp), ALLOCATABLE, TARGET :: radiative_heating_rate(:,:)
  !> Temperature change the radiative heating has caused since the start
  REAL(wp), ALLOCATABLE :: radiative_warming(:,:)
  REAL(wp) :: sst_mean_sea, net_radiation_mean, lon, lat

  ! ---- Initialise MPI ------------------------------------------------------
  CALL MPI_Init(ierror)

  ! ---- Get basic run configuration -----------------------------------------
  CALL parse_arguments(config_filename, grid_filename, coupling_config)
  is_coupled_run = atm_coupling_is_coupled_run(coupling_config)

  ! ---- Split the MPI_COMM_WORLD --------------------------------------------
  !
  ! The model splits the world itself, rather than letting the coupling
  ! library do it.
  CALL split_mpi_comm_world(comp_name, comp_comm, cpl_comm)
  CALL MPI_Comm_rank(comp_comm, rank, ierror)
  is_root = rank == 0

  ! ---- Initialisation coupling layer, before the model has a grid ---------
  ! The coupling library keeps its own copy of cpl_comm.
  IF (is_coupled_run) THEN
    CALL atm_coupling_init( &
      coupling_config, comp_name, TRIM(config_filename), cpl_comm)
    CALL MPI_Comm_free(cpl_comm, ierror)
  END IF

  ! ---- The model builds its grid ------------------------------------------
  CALL read_icon_grid( &
    grid, atm_grid_name, TRIM(grid_filename), comp_comm)

  ! Allocate the model variables based on the number of cells in the grid.
  ALLOCATE(heat_flux(grid%num_cells), precipitation(grid%num_cells))
  ALLOCATE(surface_runoff(grid%num_cells), t2m(grid%num_cells))
  ALLOCATE(surface_pressure(grid%num_cells), sst(grid%num_cells))
  ALLOCATE(air_temperature(grid%num_cells, num_levels))
  ALLOCATE(surface_temperature(grid%num_cells))
  ALLOCATE(surface_net_radiation(grid%num_cells))
  ALLOCATE(radiative_heating_rate(grid%num_cells, num_levels))
  ALLOCATE(radiative_warming(grid%num_cells, num_levels))
  is_sea = cell_is_sea(grid)
  ALLOCATE(is_any(grid%num_cells))
  is_any = .TRUE.

  ! ---- The model records what it has ---------------------------------------
  !
  ! One entry per variable: what the model calls it, what it is, and where its
  ! values live. A real model does this in the routine that allocates the
  ! variable, and for hundreds of them.
  !
  ! The entries contain no component, grid, partner, time step or any other
  ! coupling information. Here the model only describes itself.
  CALL atm_var_list_add(var_list, "surface_air_temperature", &
    "units: K" // NEW_LINE('a') // "standard_name: air_temperature", t2m)
  CALL atm_var_list_add(var_list, "surface_pressure", &
    "units: Pa" // NEW_LINE('a') // "standard_name: surface_air_pressure", &
    surface_pressure)
  CALL atm_var_list_add(var_list, "heat_flux", &
    "units: W m-2" // NEW_LINE('a') // &
    "standard_name: surface_downward_heat_flux_in_sea_water", heat_flux)
  CALL atm_var_list_add(var_list, "precipitation", &
    "units: kg m-2 s-1" // NEW_LINE('a') // &
    "standard_name: precipitation_flux", precipitation)
  CALL atm_var_list_add(var_list, "surface_runoff", &
    "units: kg m-2 s-1" // NEW_LINE('a') // &
    "standard_name: surface_runoff_flux", surface_runoff)
  CALL atm_var_list_add(var_list, "sea_surface_temperature", &
    "units: degC" // NEW_LINE('a') // &
    "standard_name: sea_surface_temperature", sst)

  ! This is the only variable with a vertical extent. The model registers it
  ! with the same call as the others. The list takes the array the model
  ! holds and derives the number of levels from its shape.
  CALL atm_var_list_add(var_list, "air_temperature", &
    "units: K" // NEW_LINE('a') // "standard_name: air_temperature", &
    air_temperature)
  CALL atm_var_list_add(var_list, "surface_temperature", &
    "units: K" // NEW_LINE('a') // "standard_name: surface_temperature", &
    surface_temperature)
  CALL atm_var_list_add(var_list, "surface_net_downward_radiative_flux", &
    "units: W m-2" // NEW_LINE('a') // &
    "standard_name: surface_net_downward_radiative_flux", &
    surface_net_radiation)
  CALL atm_var_list_add(var_list, "radiative_heating_rate", &
    "units: K s-1" // NEW_LINE('a') // &
    "standard_name: tendency_of_air_temperature_due_to_radiative_heating", &
    radiative_heating_rate)

  ! ---- Setup coupling, once the grid and the variables exist ---------------
  IF (is_coupled_run) &
    CALL atm_coupling_setup( &
      start_datetime, end_datetime, model_timestep, grid, num_levels, &
      var_list)

  ! Nothing ever writes the points a mask excludes, so every buffer the
  ! model reads is filled before the loop. A real component would take
  ! these values from its restart file. The surface_runoff exchange below
  ! shows the other option: receiving the initial state from another
  ! component before the loop.
  !
  ! For the sea surface temperature this is also the whole computation in the
  ! run that has no ocean: the model prescribes it here and nothing writes it
  ! again.
  sst = sst_climatology
  surface_runoff = 0.0_wp
  DO cell = 1, grid%num_cells
    lat = REAL(grid%y_cells(cell), wp)
    surface_net_radiation(cell) = net_radiation_equator * COS(lat)
  END DO
  radiative_heating_rate = 0.0_wp
  radiative_warming = 0.0_wp

  ! Initialise the flags for whether new data was received.
  sst_received = .FALSE.
  radiation_received = .FALSE.

  ! The river has no initial runoff of its own and takes this component's as
  ! its initial state, so one exchange happens before the first time step.
  ! Both sides do it and both sides know it. For this reason the couple
  ! carries no lag: this put is the state at the start date, not the result
  ! of a time step.
  IF (coupling_config%with_river) CALL exchange_with_river(surface_runoff)

  IF (is_root) THEN
    WRITE(6, '(A)') " [" // comp_name // "] starting time loop"
  END IF

  ! ---- The model's own time loop ------------------------------------------
  !
  ! Bounded by the model's own run length, never by anything the coupling
  ! reports.
  DO step = 1, num_timesteps

    ! The model's time step computation: update every field from the current
    ! state.
    DO cell = 1, grid%num_cells
      lon = REAL(grid%x_cells(cell), wp)
      lat = REAL(grid%y_cells(cell), wp)
      t2m(cell) = 288.0_wp + 25.0_wp * COS(lat) - 10.0_wp * SIN(lat)**2 &
                  + 2.0_wp * SIN(lon + 0.3_wp * REAL(step, wp))
      surface_pressure(cell) = 101325.0_wp + 800.0_wp * SIN(2.0_wp * lat) &
                               * COS(lon + 0.2_wp * REAL(step, wp))
      heat_flux(cell) = surface_net_radiation(cell) &
                        - 5.0_wp * (sst(cell) - sst_climatology)
      precipitation(cell) = &
        MAX(0.0_wp, 3.0e-5_wp * COS(lat) * (1.0_wp + SIN(lon)))
      surface_runoff(cell) = 0.4_wp * precipitation(cell)
      IF (is_sea(cell)) THEN
        surface_temperature(cell) = sst(cell) + 273.15_wp
      ELSE
        surface_temperature(cell) = t2m(cell)
      END IF
      ! Level 1 is the lowest. The radiative heating is the one part of the
      ! air temperature the model integrates in time.
      DO level = 1, num_levels
        radiative_warming(cell, level) = radiative_warming(cell, level) &
          + dt * radiative_heating_rate(cell, level)
        air_temperature(cell, level) = &
          t2m(cell) - 6.5_wp * REAL(level - 1, wp) &
          + radiative_warming(cell, level)
      END DO
    END DO

    ! Send the runoff of the next step. The river receives it before it
    ! computes that step. This continues the exchange made before the loop.
    IF (coupling_config%with_river) CALL exchange_with_river(surface_runoff)

    ! Exchange with the ocean component, providing heat flux and precipitation,
    ! and receiving the updated sea surface temperature.
    IF (coupling_config%with_ocean) &
      CALL exchange_with_ocean(heat_flux, precipitation, sst, sst_received)

    ! Exchange with the radiation component, providing the state and
    ! receiving the radiative heating computed from it, applied from the next
    ! step on.
    IF (coupling_config%with_radiation) &
      CALL exchange_with_radiation( &
        air_temperature, surface_temperature, radiative_heating_rate, &
        surface_net_radiation, radiation_received)

    ! Last, and with no arguments: the output coupling reads the model's
    ! variables through the list it was given. Last so that what it offers is
    ! the finished state of the step, the sea surface temperature just
    ! received included.
    IF (coupling_config%with_output) CALL exchange_output()

    ! `sst_received` says whether this step brought new data from the ocean,
    ! and `radiation_received` the same for the radiation. Steps between
    ! coupling periods receive nothing and use the previous value; a run
    ! without the partner uses what the model prescribes for itself.
    CALL mean_over(sst, is_sea, sst_mean_sea)
    CALL mean_over(surface_net_radiation, is_any, net_radiation_mean)
    IF (is_root) THEN
      sst_origin = &
        origin(sst_received, coupling_config%with_ocean)
      radiation_origin = &
        origin(radiation_received, coupling_config%with_radiation)
      WRITE(6, '(A,I0,A,F8.3)') &
        " [" // comp_name // "] step ", step, &
        ": sea surface temperature " // TRIM(sst_origin) // &
        ", mean ", sst_mean_sea
      WRITE(6, '(A,I0,A,F8.3)') &
        " [" // comp_name // "] step ", step, &
        ": radiation " // TRIM(radiation_origin) // &
        ", mean surface net flux ", net_radiation_mean
    END IF

  END DO

  ! ---- Finalisation --------------------------------------------------------
  ! The variable list goes first: it points at the arrays below it.
  CALL atm_var_list_cleanup(var_list)
  DEALLOCATE(heat_flux, precipitation, surface_runoff)
  DEALLOCATE(t2m, surface_pressure, sst)
  DEALLOCATE(air_temperature, surface_temperature)
  DEALLOCATE(surface_net_radiation, radiative_heating_rate, radiative_warming)
  DEALLOCATE(is_sea, is_any)
  CALL icon_grid_cleanup(grid)
  CALL MPI_Comm_free(comp_comm, ierror)
  IF (is_coupled_run) CALL atm_coupling_finalise()

  CALL MPI_Finalize(ierror)

CONTAINS

  !> Split `MPI_COMM_WORLD` into a communicator for this component and one
  !! for the coupling library
  !!
  !! The ocean and river components of this example let the coupling library
  !! split the world itself; the atmosphere does it explicitly, using the
  !! MPI handshake provided by the coupling layer. The handshake ensures
  !! compatibility with all other components in the same run. Here the run
  !! asks for two groups: one for the component and one for the coupling
  !! library. A run with an IO server would add a third name to the same
  !! call. All libraries then split the communicator in one collective
  !! operation and in one agreed order, so no two libraries race to split it.
  !!
  !! A run that couples to nothing skips all of it: there is nobody to share
  !! the world with and no handshake to take part in. Its component
  !! communicator is a duplicate of `MPI_COMM_WORLD`, so that the model owns
  !! and frees it in either case.
  SUBROUTINE split_mpi_comm_world(comp_name, comp_comm, cpl_comm)

    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    INTEGER, INTENT(OUT) :: comp_comm, cpl_comm

    CHARACTER(LEN=CPL_MAX_GROUP_NAME_LEN) :: group_names(2)
    INTEGER :: group_comms(2)
    INTEGER :: ierror

    IF (.NOT. is_coupled_run) THEN
      CALL MPI_Comm_dup(MPI_COMM_WORLD, comp_comm, ierror)
      cpl_comm = MPI_COMM_NULL
      RETURN
    END IF

    group_names(1) = comp_name
    group_names(2) = coupler_group_name()
    CALL coupler_mpi_handshake(MPI_COMM_WORLD, group_names, group_comms)

    comp_comm = group_comms(1)
    cpl_comm = group_comms(2)

  END SUBROUTINE split_mpi_comm_world

  !> Where a received quantity came from in this step
  FUNCTION origin(received, with_partner)

    LOGICAL, INTENT(IN) :: received, with_partner
    CHARACTER(LEN=13) :: origin

    IF (received) THEN
      origin = "new this step"
    ELSE IF (with_partner) THEN
      origin = "unchanged"
    ELSE
      origin = "prescribed"
    END IF

  END FUNCTION origin

  !> Average of a field over the cells this process owns and `selection`
  !! selects
  SUBROUTINE mean_over(field, selection, mean)

    REAL(wp), INTENT(IN) :: field(:)
    LOGICAL, INTENT(IN) :: selection(:)
    REAL(wp), INTENT(OUT) :: mean

    REAL(wp) :: local(2), global(2)
    INTEGER :: i, ierr

    local(1) = 0.0_wp
    local(2) = 0.0_wp
    DO i = 1, grid%num_cells
      IF (grid%cell_is_owned(i) .AND. selection(i)) THEN
        local(1) = local(1) + field(i)
        local(2) = local(2) + 1.0_wp
      END IF
    END DO

    CALL MPI_Reduce(local, global, 2, MPI_DOUBLE_PRECISION, MPI_SUM, &
                    0, comp_comm, ierr)

    mean = 0.0_wp
    IF ((rank == 0) .AND. (global(2) > 0.0_wp)) &
      mean = global(1) / global(2)

  END SUBROUTINE mean_over

  !> `-c <coupling configuration file> -g <ICON grid file>`
  SUBROUTINE parse_arguments(config_filename, grid_filename, coupling_config)

    CHARACTER(LEN=*), INTENT(OUT) :: config_filename
    CHARACTER(LEN=*), INTENT(OUT) :: grid_filename
    TYPE(atm_coupling_config_t), INTENT(OUT) :: coupling_config

    CHARACTER(LEN=512) :: argument
    INTEGER :: i

    config_filename = "coupling_layer.yaml"
    grid_filename = "icon_grid_R02B01.nc"

    ! The model, not the coupled system, sets which partners this executable
    ! is prepared to couple to. This setting decides which fields this
    ! component offers and accepts. The model needs it before it tells the
    ! coupling library which components and fields exist. Therefore the
    ! setting cannot come from the coupling configuration file. The coupling
    ! library has read that file by then, but the file describes couples
    ! between fields that the components have yet to define.
    !
    ! A real model reads this from its namelist, alongside which physics it
    ! runs. The defaults here are an uncoupled atmosphere with no diagnostic
    ! output, and each flag turns one partner on.
    coupling_config%with_ocean = .FALSE.
    coupling_config%with_river = .FALSE.
    coupling_config%with_radiation = .FALSE.
    coupling_config%with_output = .FALSE.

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
        CASE ("--output-coupling")
          coupling_config%with_output = .TRUE.
          i = i + 1
        ! If a partner is switched on, this component defines the fields of
        ! that partner, and the configuration file must couple them. A couple
        ! that names a field nobody defined is an error. The coupling library
        ! reports it by name when the definition phase ends. The model's
        ! setting and the configuration file have to agree. To see the
        ! coupling library catch a disagreement, leave one of these flags off
        ! and run against input/coupling_layer.yaml.
        CASE ("--ocean-coupling")
          coupling_config%with_ocean = .TRUE.
          i = i + 1
        CASE ("--river-coupling")
          coupling_config%with_river = .TRUE.
          i = i + 1
        CASE ("--radiation-coupling")
          coupling_config%with_radiation = .TRUE.
          i = i + 1
        CASE DEFAULT
          WRITE(0, '(A)') " ERROR: unknown argument " // TRIM(argument)
          STOP 1
      END SELECT
    END DO

  END SUBROUTINE parse_arguments

END PROGRAM atmosphere
