! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The names the atmosphere's grid and its masks are known by
!!
!! A separate module because the basic coupling module defines these masks
!! and the partner-specific modules select them, so both need the names.
MODULE atm_grid_names_mod

  IMPLICIT NONE

  PUBLIC

  !> The name under which the rest of the coupled system knows this grid
  CHARACTER(LEN=*), PARAMETER :: atm_grid_name = "atmosphere_grid"

  !> Cells the model treats as land, and cells it treats as sea
  CHARACTER(LEN=*), PARAMETER :: atm_mask_land = "land"
  CHARACTER(LEN=*), PARAMETER :: atm_mask_sea = "sea"

END MODULE atm_grid_names_mod
