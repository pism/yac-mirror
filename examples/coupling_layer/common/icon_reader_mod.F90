! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> Grid data structure and ICON reader for the coupling_layer example
!!
!! __Scaffolding, not part of a model or a coupling layer.__ A real model
!! already has its grid, decomposition and land-sea distribution; the
!! coupling layer is simply handed them. This module stands in because the
!! example components have no grid infrastructure of their own.
!!
!! The `yac_` symbols used here are from `yac_utils` (a grid reading
!! utility), not from the Model Coupling Interface.
MODULE icon_reader_mod

  USE, INTRINSIC :: iso_c_binding
  USE yac_utils

  IMPLICIT NONE

  PRIVATE

  !> Number of vertices of an ICON cell
  INTEGER, PARAMETER, PUBLIC :: nbr_vertices_per_cell = 3

  !> The part of an ICON grid held by one process
  !!
  !! Coordinates are in radians. `cell_to_vertex` is one-based and stored as
  !! `(nbr_vertices_per_cell, num_cells)` flattened into a rank-one array, the
  !! layout `yac_fdef_grid` expects.
  TYPE, PUBLIC :: icon_grid_t
    CHARACTER(LEN=:), ALLOCATABLE :: name
    INTEGER :: num_cells = 0
    INTEGER :: num_vertices = 0
    !> Number of vertices bounding each cell (a fixed count for ICON grids)
    INTEGER :: nbr_vertices_per_cell = 0
    REAL(c_double), ALLOCATABLE :: x_vertices(:)
    REAL(c_double), ALLOCATABLE :: y_vertices(:)
    REAL(c_double), ALLOCATABLE :: x_cells(:)
    REAL(c_double), ALLOCATABLE :: y_cells(:)
    INTEGER, ALLOCATABLE :: cell_to_vertex(:)
    INTEGER, ALLOCATABLE :: global_cell_id(:)
    INTEGER, ALLOCATABLE :: global_vertex_id(:)
    !> Cell is owned by this process rather than being a halo copy of it
    LOGICAL, ALLOCATABLE :: cell_is_owned(:)
    !> `cell_sea_land_mask` of the ICON file, per local cell
    INTEGER, ALLOCATABLE :: sea_land_mask(:)
  END TYPE icon_grid_t

  PUBLIC :: read_icon_grid
  PUBLIC :: icon_grid_cleanup
  PUBLIC :: cell_is_land
  PUBLIC :: cell_is_sea
  PUBLIC :: cell_is_coast

CONTAINS

  !> Read one ICON grid file and distribute it over `comm`
  !!
  !! Each process receives a contiguous block of cells plus one layer of halo
  !! cells around it, which `cell_is_owned` distinguishes.
  SUBROUTINE read_icon_grid(grid, grid_name, grid_filename, comm)

    TYPE(icon_grid_t), INTENT(INOUT) :: grid
    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    CHARACTER(LEN=*), INTENT(IN) :: grid_filename
    INTEGER, INTENT(IN) :: comm

    TYPE(c_ptr) :: c_num_vtx_per_cell, c_cell_to_vertex
    TYPE(c_ptr) :: c_global_cell_id, c_cell_owner
    TYPE(c_ptr) :: c_global_vertex_id, c_vertex_owner
    TYPE(c_ptr) :: c_x_vertices, c_y_vertices
    TYPE(c_ptr) :: c_x_cells, c_y_cells
    TYPE(c_ptr) :: c_cell_mask

    INTEGER(c_int), POINTER :: f_cell_to_vertex(:)
    INTEGER(c_int), POINTER :: f_global_cell_id(:)
    INTEGER(c_int), POINTER :: f_cell_owner(:)
    INTEGER(c_int), POINTER :: f_global_vertex_id(:)
    INTEGER(c_int), POINTER :: f_cell_mask(:)
    REAL(c_double), POINTER :: f_x_vertices(:)
    REAL(c_double), POINTER :: f_y_vertices(:)
    REAL(c_double), POINTER :: f_x_cells(:)
    REAL(c_double), POINTER :: f_y_cells(:)

    CALL yac_read_icon_grid_information_parallel_c( &
      TRIM(grid_filename) // c_null_char, comm, &
      grid%num_vertices, grid%num_cells, &
      c_num_vtx_per_cell, c_cell_to_vertex, &
      c_global_cell_id, c_cell_owner, &
      c_global_vertex_id, c_vertex_owner, &
      c_x_vertices, c_y_vertices, &
      c_x_cells, c_y_cells, c_cell_mask)

    CALL c_f_pointer(c_cell_to_vertex, f_cell_to_vertex, &
                     (/nbr_vertices_per_cell * grid%num_cells/))
    CALL c_f_pointer(c_global_cell_id, f_global_cell_id, (/grid%num_cells/))
    CALL c_f_pointer(c_cell_owner, f_cell_owner, (/grid%num_cells/))
    CALL c_f_pointer(c_global_vertex_id, f_global_vertex_id, &
                     (/grid%num_vertices/))
    CALL c_f_pointer(c_cell_mask, f_cell_mask, (/grid%num_cells/))
    CALL c_f_pointer(c_x_vertices, f_x_vertices, (/grid%num_vertices/))
    CALL c_f_pointer(c_y_vertices, f_y_vertices, (/grid%num_vertices/))
    CALL c_f_pointer(c_x_cells, f_x_cells, (/grid%num_cells/))
    CALL c_f_pointer(c_y_cells, f_y_cells, (/grid%num_cells/))

    ALLOCATE(grid%cell_to_vertex(nbr_vertices_per_cell * grid%num_cells))
    ALLOCATE(grid%global_cell_id(grid%num_cells))
    ALLOCATE(grid%global_vertex_id(grid%num_vertices))
    ALLOCATE(grid%x_vertices(grid%num_vertices))
    ALLOCATE(grid%y_vertices(grid%num_vertices))
    ALLOCATE(grid%x_cells(grid%num_cells))
    ALLOCATE(grid%y_cells(grid%num_cells))
    ALLOCATE(grid%cell_is_owned(grid%num_cells))
    ALLOCATE(grid%sea_land_mask(grid%num_cells))

    grid%name = grid_name
    grid%nbr_vertices_per_cell = nbr_vertices_per_cell
    ! the C indices are zero-based
    grid%cell_to_vertex = f_cell_to_vertex + 1
    grid%global_cell_id = f_global_cell_id
    grid%global_vertex_id = f_global_vertex_id
    grid%x_vertices = f_x_vertices
    grid%y_vertices = f_y_vertices
    grid%x_cells = f_x_cells
    grid%y_cells = f_y_cells
    ! the reader marks locally owned cells with -1 and halo cells with the
    ! rank that owns them
    grid%cell_is_owned = (f_cell_owner == -1)
    grid%sea_land_mask = f_cell_mask

    CALL yac_free_c(c_num_vtx_per_cell)
    CALL yac_free_c(c_cell_to_vertex)
    CALL yac_free_c(c_global_cell_id)
    CALL yac_free_c(c_cell_owner)
    CALL yac_free_c(c_global_vertex_id)
    CALL yac_free_c(c_vertex_owner)
    CALL yac_free_c(c_x_vertices)
    CALL yac_free_c(c_y_vertices)
    CALL yac_free_c(c_x_cells)
    CALL yac_free_c(c_y_cells)
    CALL yac_free_c(c_cell_mask)

  END SUBROUTINE read_icon_grid

  !> Land cells of the grid
  !!
  !! ICON stores the land-sea distribution in `cell_sea_land_mask`: negative
  !! values are sea and positive values are land, with a magnitude of 1 for a
  !! cell that touches the coastline and 2 for one that does not. Every mask
  !! in this example is derived from that convention rather than invented.
  PURE FUNCTION cell_is_land(grid) RESULT(is_land)
    TYPE(icon_grid_t), INTENT(IN) :: grid
    LOGICAL :: is_land(grid%num_cells)
    is_land = grid%sea_land_mask > 0
  END FUNCTION cell_is_land

  !> Sea cells of the grid
  PURE FUNCTION cell_is_sea(grid) RESULT(is_sea)
    TYPE(icon_grid_t), INTENT(IN) :: grid
    LOGICAL :: is_sea(grid%num_cells)
    is_sea = grid%sea_land_mask < 0
  END FUNCTION cell_is_sea

  !> Land cells that touch the coastline, which is where a river may reach
  !! the sea
  PURE FUNCTION cell_is_coast(grid) RESULT(is_coast)
    TYPE(icon_grid_t), INTENT(IN) :: grid
    LOGICAL :: is_coast(grid%num_cells)
    is_coast = grid%sea_land_mask == 1
  END FUNCTION cell_is_coast

  !> Release the grid
  SUBROUTINE icon_grid_cleanup(grid)

    TYPE(icon_grid_t), INTENT(INOUT) :: grid

    IF (ALLOCATED(grid%name)) DEALLOCATE(grid%name)
    IF (ALLOCATED(grid%cell_to_vertex)) DEALLOCATE(grid%cell_to_vertex)
    IF (ALLOCATED(grid%global_cell_id)) DEALLOCATE(grid%global_cell_id)
    IF (ALLOCATED(grid%global_vertex_id)) DEALLOCATE(grid%global_vertex_id)
    IF (ALLOCATED(grid%x_vertices)) DEALLOCATE(grid%x_vertices)
    IF (ALLOCATED(grid%y_vertices)) DEALLOCATE(grid%y_vertices)
    IF (ALLOCATED(grid%x_cells)) DEALLOCATE(grid%x_cells)
    IF (ALLOCATED(grid%y_cells)) DEALLOCATE(grid%y_cells)
    IF (ALLOCATED(grid%cell_is_owned)) DEALLOCATE(grid%cell_is_owned)
    IF (ALLOCATED(grid%sea_land_mask)) DEALLOCATE(grid%sea_land_mask)

    grid%num_cells = 0
    grid%num_vertices = 0

  END SUBROUTINE icon_grid_cleanup

END MODULE icon_reader_mod
