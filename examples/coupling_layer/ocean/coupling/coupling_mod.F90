! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The ocean's basic coupling module
!!
!! Defines the component, grid and definition phase; contains no field name
!! and no partner name. No field masks: the core mask covers all ocean cells.
MODULE ocn_coupling_mod

  USE ocn_coupler_mod, ONLY: coupler_init, coupler_def_time, &
                             coupler_def_domain, coupler_enddef, &
                             coupler_finalise, coupler_log
  USE icon_reader_mod, ONLY: icon_grid_t
  USE ocn_coupling_atm_mod, ONLY: ocn_atm_setup, ocn_atm_setup_post_enddef
  USE ocn_coupling_river_mod, ONLY: ocn_river_setup, &
                                    ocn_river_setup_post_enddef

  IMPLICIT NONE

  PRIVATE

  CHARACTER(LEN=*), PARAMETER, PUBLIC :: ocn_grid_name = "ocean_grid"

  !> Which of the ocean's potential partners this run couples to
  !!
  !! One logical per partner. Set by the model, not the configuration file.
  TYPE, PUBLIC :: ocn_coupling_config_t
    LOGICAL :: with_atmosphere = .FALSE.
    LOGICAL :: with_river = .FALSE.
  END TYPE ocn_coupling_config_t

  !> The model's configuration, kept for the phases that come after
  !! initialisation
  !!
  !! Handed over once and read by the later phases.
  TYPE(ocn_coupling_config_t), SAVE :: config

  PUBLIC :: ocn_coupling_is_coupled_run
  PUBLIC :: ocn_coupling_init
  PUBLIC :: ocn_coupling_setup
  PUBLIC :: ocn_coupling_finalise

CONTAINS

  !> Does this run couple to anything?
  !!
  !! The model uses this to guard the entry points of the coupling layer.
  !! A run that couples to nothing skips them entirely: no coupling library,
  !! no configuration file, no definitions.
  PURE FUNCTION ocn_coupling_is_coupled_run(coupling_config) RESULT(is_coupled)

    TYPE(ocn_coupling_config_t), INTENT(IN) :: coupling_config
    LOGICAL :: is_coupled

    is_coupled = coupling_config%with_atmosphere .OR. &
                 coupling_config%with_river

  END FUNCTION ocn_coupling_is_coupled_run

  !> Bring the coupling up, before the model has a grid
  !!
  !! `coupler_name` is passed through from the model.
  SUBROUTINE ocn_coupling_init( &
    coupling_config, coupler_name, comp_name, config_filename)

    TYPE(ocn_coupling_config_t), INTENT(IN) :: coupling_config
    CHARACTER(LEN=*), INTENT(IN) :: coupler_name
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: config_filename

    ! Kept, because the setup needs it too and should not have to be handed it
    ! again.
    config = coupling_config

    CALL coupler_init(coupler_name, comp_name, config_filename)
    CALL coupler_log("coupling initialised")

  END SUBROUTINE ocn_coupling_init

  !> Describe the grid, then let each partner declare what it needs
  !!
  !! Nothing this component defines depends on what another declared, so there
  !! is no `coupler_sync_def` here and only `coupler_enddef`. After it, each
  !! partner-specific module gets a second turn, to check that the couples it
  !! ended up in are the ones it expected.
  SUBROUTINE ocn_coupling_setup( &
    grid, start_datetime, end_datetime, model_timestep)

    TYPE(icon_grid_t), INTENT(IN) :: grid
    CHARACTER(LEN=*), INTENT(IN) :: start_datetime
    CHARACTER(LEN=*), INTENT(IN) :: end_datetime
    CHARACTER(LEN=*), INTENT(IN) :: model_timestep

    ! The period this component runs
    CALL coupler_def_time(start_datetime, end_datetime)

    ! Defines the domain of the ocean component
    CALL coupler_def_domain(ocn_grid_name, grid)

    ! Dispatch to each enabled partner
    IF (config%with_atmosphere) CALL ocn_atm_setup(model_timestep)
    IF (config%with_river) CALL ocn_river_setup(model_timestep)

    ! End definition phase collectively for all components.
    CALL coupler_enddef()
    CALL coupler_log("interpolation weights computed")

    ! Checks that need a field id, which only answers now.
    IF (config%with_atmosphere) CALL ocn_atm_setup_post_enddef()
    IF (config%with_river) CALL ocn_river_setup_post_enddef()

  END SUBROUTINE ocn_coupling_setup

  !> Shut the coupling down
  SUBROUTINE ocn_coupling_finalise()

    CALL coupler_log("finalising coupling")
    CALL coupler_finalise()

  END SUBROUTINE ocn_coupling_finalise

END MODULE ocn_coupling_mod
