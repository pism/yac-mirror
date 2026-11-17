! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The atmosphere's basic coupling module
!!
!! The basic coupling module the coupling interface design guide describes.
!! It defines what all partners share -- the component, the grid, its
!! decomposition and the masks -- and coordinates the definition phase.
!! It contains __no field name and no partner name__: those belong to the
!! partner-specific modules.
!!
!! It is also where the two structural rules of the guide's _The Narrow
!! Interface the Model Sees_ section become code: initialisation and setup are
!! separate entry points, and `coupler_enddef` is called __once for the
!! layer__, after every partner-specific setup has defined its fields.
!!
!! Because this module controls the order of the steps, it also owns one step
!! that is not part of the setup: it closes the component definition phase.
!! Before that, in `atm_coupling_init`, it gives a partner module that needs
!! a component of its own its turn. An argument of that routine tells this
!! module whether to do so. The module needs no other information for this.
!!
!! This module does __not__ contain the MPI handshake or the group name under
!! which the coupling library registers. Neither is a step of the coupling of
!! this component:
!! - The split serves every library of the run and happens before any
!!   coupling starts.
!! - The group name is a fact the coupling library states about itself.
!!
!! The model asks `atm_coupler_mod` for both directly. A pass-through routine
!! in this module would wrongly suggest that they are part of the setup.
MODULE atm_coupling_mod

  USE atm_coupler_mod, ONLY: coupler_init_library, coupler_def_comp, &
                             coupler_def_time, coupler_def_domain, &
                             coupler_def_named_mask, coupler_enddef, &
                             coupler_finalise, coupler_log
  USE atm_grid_names_mod, ONLY: atm_grid_name, atm_mask_land, atm_mask_sea
  USE atm_var_list_mod, ONLY: atm_var_list_t
  USE icon_reader_mod, ONLY: icon_grid_t, &
                             cell_is_land, cell_is_sea
  USE atm_coupling_ocean_mod, ONLY: atm_ocean_setup, &
                                    atm_ocean_setup_post_enddef
  USE atm_coupling_river_mod, ONLY: atm_river_setup, &
                                    atm_river_setup_post_enddef
  USE atm_coupling_radiation_mod, ONLY: atm_radiation_setup, &
                                        atm_radiation_setup_post_enddef
  USE atm_coupling_output_mod, ONLY: atm_output_init, &
                                     atm_output_setup, &
                                     atm_output_setup_post_enddef, &
                                     atm_output_finalise

  IMPLICIT NONE

  PRIVATE

  !> Which of the atmosphere's potential partners this run couples to
  !!
  !! One logical per partner-specific module. If true, the setup routine of
  !! that module is called. The model fills this in, not the coupling
  !! configuration file, because it controls which fields this executable
  !! defines. The configuration file can only describe couples between fields
  !! that exist.
  TYPE, PUBLIC :: atm_coupling_config_t
    LOGICAL :: with_ocean = .FALSE.
    LOGICAL :: with_river = .FALSE.
    LOGICAL :: with_radiation = .FALSE.
    LOGICAL :: with_output = .FALSE.
  END TYPE atm_coupling_config_t

  !> The model's configuration, kept for the phases that come after
  !! initialisation
  !!
  !! Handed over once, at the first entry point, and read by the others. The
  !! model says which partners this run has in one place and at one moment.
  !! It cannot change its mind between the definition phase and the end of
  !! the run without the layer noticing. If every entry point took the
  !! configuration afresh, the model could.
  TYPE(atm_coupling_config_t), SAVE :: config

  PUBLIC :: atm_coupling_is_coupled_run
  PUBLIC :: atm_coupling_init
  PUBLIC :: atm_coupling_setup
  PUBLIC :: atm_coupling_finalise

CONTAINS

  !> Does this run couple to anything?
  !!
  !! The model uses this to guard the entry points of the coupling layer.
  !! A run that couples to nothing skips them entirely: no coupling library,
  !! no configuration file, no definitions.
  PURE FUNCTION atm_coupling_is_coupled_run(coupling_config) RESULT(is_coupled)

    TYPE(atm_coupling_config_t), INTENT(IN) :: coupling_config
    LOGICAL :: is_coupled

    is_coupled = coupling_config%with_ocean .OR. &
                 coupling_config%with_river .OR. &
                 coupling_config%with_radiation .OR. &
                 coupling_config%with_output

  END FUNCTION atm_coupling_is_coupled_run

  !> Bring the coupling up, before the model has a grid
  !!
  !! `comm` is passed straight through, so this component can be run either as
  !! the only library with a claim on the process layout or alongside others
  !! that split `MPI_COMM_WORLD` once for everybody.
  !!
  !! Defining the model's component is the last thing that happens here, not
  !! the first, because it closes the phase in which a component can be
  !! registered at all. A partner-specific module that offers its fields
  !! through a component of its own gets its turn before that.
  !! `atm_coupling_output_mod` is such a module. This routine is the only
  !! place in the layer that reads the corresponding flag of the model's
  !! configuration. Nothing else in the layer
  !! and nothing in the model tests that flag again.
  SUBROUTINE atm_coupling_init( &
    coupling_config, comp_name, config_filename, comm)

    TYPE(atm_coupling_config_t), INTENT(IN) :: coupling_config
    CHARACTER(LEN=*), INTENT(IN) :: comp_name
    CHARACTER(LEN=*), INTENT(IN) :: config_filename
    INTEGER, INTENT(IN), OPTIONAL :: comm

    ! Kept, because the setup and the finalisation need it too and neither
    ! should have to be handed it again.
    config = coupling_config

    CALL coupler_init_library(config_filename, comm)

    ! Partner-specific pre-definition. It has to happen before the component
    ! definition phase is closed, which is why coupler_init_library does not
    ! close it. The output is the only partner whose flag this routine reads
    ! this early, because it is the only partner that needs a component of
    ! its own. The setup handles the other partners.
    IF (config%with_output) CALL atm_output_init()

    CALL coupler_def_comp(comp_name)
    CALL coupler_log("coupling initialised")

  END SUBROUTINE atm_coupling_init

  !> Describe the grid, then let each partner declare what it needs
  !!
  !! `coupler_enddef` is the only synchronisation point this routine has, and
  !! it is the only reason a partner-specific setup is ever split into more
  !! than one call:
  !!
  !! - __before it__ everything this component declares has to be defined,
  !!   because that call is what distributes the definitions;
  !! - __after it__ a component can read anything attached to a field id,
  !!   above all its role. It can also ask any other component what that
  !!   component defined. The consistency checks belong here.
  !!
  !! `coupler_sync_def` distributes the definitions without ending the phase.
  !! A component needs it when it derives a definition from what a partner
  !! defined. This requires a synchronisation while the components can still
  !! define. In this example, the river takes its time step from the runoff of
  !! the atmosphere, and the radiation takes its number of levels from the air
  !! temperature. Neither this component nor the ocean needs it.
  !!
  !! `grid`, `num_levels` and `var_list` are the model's own descriptions of
  !! itself, handed over rather than reconstructed here. This routine looks at
  !! none of them: it passes the grid to the routines that describe a grid, the
  !! number of levels to the partner module that exchanges fields with levels,
  !! and the variable list to the one that has a use for it.
  SUBROUTINE atm_coupling_setup( &
      start_datetime, end_datetime, model_timestep, grid, num_levels, &
      var_list)

    CHARACTER(LEN=*), INTENT(IN) :: start_datetime
    CHARACTER(LEN=*), INTENT(IN) :: end_datetime
    CHARACTER(LEN=*), INTENT(IN) :: model_timestep
    TYPE(icon_grid_t), INTENT(IN) :: grid
    INTEGER, INTENT(IN) :: num_levels
    TYPE(atm_var_list_t), INTENT(IN) :: var_list

    ! Define the model's start and end times
    CALL coupler_def_time(start_datetime, end_datetime)

    ! Define the domain for the atmosphere component
    ! (the grid, decomposition information, etc.)
    CALL coupler_def_domain(atm_grid_name, grid)

    ! Defined once, here, because more than one partner-specific module
    ! needs them: a mask belongs to the grid, not to a partner.
    CALL coupler_def_named_mask(atm_mask_land, cell_is_land(grid))
    CALL coupler_def_named_mask(atm_mask_sea, cell_is_sea(grid))

    ! Everything this component declares, before the phase ends.
    ! A partner-specific routine is called when this run has that partner and
    ! is not called otherwise, here and at every other point of the phase. The
    ! partner modules hold no record of it. What a run couples to is stated in
    ! one place, the configuration this layer was handed. Every decision taken
    ! from it is visible at the call site rather than in a flag somewhere
    ! below.
    IF (config%with_ocean) CALL atm_ocean_setup(model_timestep)
    IF (config%with_river) CALL atm_river_setup(model_timestep)
    IF (config%with_radiation) &
      CALL atm_radiation_setup(model_timestep, num_levels)
    IF (config%with_output) CALL atm_output_setup(model_timestep, var_list)

    ! If needed, an additional synchronisation point can go here. It
    ! synchronises the definitions across all components before the setup
    ! proceeds. A component needs this, for example, to query the number of
    ! levels of a source field.
    !
    ! CALL coupler_sync_def()
    !
    ! IF (config%with_xxx) CALL atm_xxx_setup_post_sync_def()

    ! Collective operation that ends the definition phase and computes the
    ! interpolation weights and communication patterns.
    CALL coupler_enddef()
    CALL coupler_log("interpolation weights computed")

    ! Checks that need a field id or another component's definitions, both of
    ! which only answer now.
    IF (config%with_ocean) CALL atm_ocean_setup_post_enddef()
    IF (config%with_river) CALL atm_river_setup_post_enddef()
    IF (config%with_radiation) CALL atm_radiation_setup_post_enddef()
    IF (config%with_output) CALL atm_output_setup_post_enddef()

  END SUBROUTINE atm_coupling_setup

  !> Shut the coupling down
  !!
  !! The mirror image of the setup, and it owns the order here too: every
  !! partner module that holds state of its own gives it back before the
  !! coupling library goes down. The model calls one routine, as it did to
  !! bring the layer up.
  SUBROUTINE atm_coupling_finalise()

    CALL coupler_log("finalising coupling")

    IF (config%with_output) CALL atm_output_finalise()

    CALL coupler_finalise()

  END SUBROUTINE atm_coupling_finalise

END MODULE atm_coupling_mod
