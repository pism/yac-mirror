! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!!> Grid data structure and ICON reader helper for the Fortran producer component
!!
!! This module defines a grid data structure and provides a helper subroutine
!! to read the grid information from an ICON file in parallel. It is used by the
!! Fortran producer component in the toy_ml_coupling example to read the grid
!! information and store it in a Fortran-friendly data structure.
!!
!! Actual components usually have their own grid reading and decomposition
!! infrastructure, so this module is primarily intended to be used in example
!! codes.
MODULE icon_grid_mod

  USE, INTRINSIC :: iso_c_binding
  USE mpi
  USE yac_utils

  IMPLICIT NONE

  INTEGER, PARAMETER, PUBLIC :: nbr_vertices_per_cell = 3

  !> Grid data structure for the Fortran producer component
  TYPE, PUBLIC :: icon_grid_t
    CHARACTER(LEN=:), ALLOCATABLE :: name
    INTEGER :: num_cells = 0
    INTEGER :: num_vertices = 0
    REAL(c_double), ALLOCATABLE :: x_vertices(:)
    REAL(c_double), ALLOCATABLE :: y_vertices(:)
    REAL(c_double), ALLOCATABLE :: x_cells(:)
    REAL(c_double), ALLOCATABLE :: y_cells(:)
    INTEGER(c_int), ALLOCATABLE :: cell_to_vertex(:)
    INTEGER(c_int), ALLOCATABLE :: global_cell_id(:)
    INTEGER(c_int), ALLOCATABLE :: global_vertex_id(:)
    LOGICAL, ALLOCATABLE :: is_valid(:)
  END TYPE icon_grid_t

  PUBLIC :: read_icon_grid_parallel
  PUBLIC :: icon_grid_cleanup

CONTAINS

  !> Read ICON grid information in parallel
  !!
  !! This subroutine reads the grid information from an ICON file in parallel
  !! using the YAC utilities. It allocates and fills the grid data structure.
  !! The grid is decomposed among the MPI ranks in the component communicator.
  SUBROUTINE read_icon_grid_parallel(grid, grid_name, grid_filename, comp_comm)

    TYPE(icon_grid_t), INTENT(INOUT) :: grid
    CHARACTER(LEN=*), INTENT(IN) :: grid_name
    CHARACTER(LEN=*), INTENT(IN) :: grid_filename
    INTEGER, INTENT(IN) :: comp_comm

    TYPE(c_ptr) :: c_num_vtx_per_cell, c_cell_to_vertex
    TYPE(c_ptr) :: c_global_cell_id, c_cell_owner
    TYPE(c_ptr) :: c_global_vertex_ids, c_vertex_owner
    TYPE(c_ptr) :: c_x_vertices, c_y_vertices
    TYPE(c_ptr) :: c_x_cells, c_y_cells
    TYPE(c_ptr) :: c_cell_mask

    INTEGER(c_int), POINTER :: f_cell_to_vertex(:)
    INTEGER(c_int), POINTER :: f_global_cell_id(:)
    INTEGER(c_int), POINTER :: f_cell_owner(:)
    INTEGER(c_int), POINTER :: f_global_vertex_ids(:)
    INTEGER(c_int), POINTER :: f_vertex_owner(:)
    REAL(c_double), POINTER :: f_x_vertices(:)
    REAL(c_double), POINTER :: f_y_vertices(:)
    REAL(c_double), POINTER :: f_x_cells(:)
    REAL(c_double), POINTER :: f_y_cells(:)

    ! This is an interface to a C function that reads the ICON grid
    ! information in parallel. It is provided by the YAC utilities library and
    ! primarily intended to be used in example codes. Components usually have
    ! their own grid reading and decomposition infrastructure.
    CALL yac_read_icon_grid_information_parallel_c( &
      TRIM(grid_filename) // c_null_char, comp_comm, &
      grid%num_vertices, grid%num_cells, &
      c_num_vtx_per_cell, c_cell_to_vertex, &
      c_global_cell_id, c_cell_owner, &
      c_global_vertex_ids, c_vertex_owner, &
      c_x_vertices, c_y_vertices, &
      c_x_cells, c_y_cells, c_cell_mask)

    CALL c_f_pointer(c_cell_to_vertex, f_cell_to_vertex, &
                     (/nbr_vertices_per_cell * grid%num_cells/))
    CALL c_f_pointer(c_global_cell_id, f_global_cell_id, &
                     (/grid%num_cells/))
    CALL c_f_pointer(c_cell_owner, f_cell_owner, (/grid%num_cells/))
    CALL c_f_pointer(c_global_vertex_ids, f_global_vertex_ids, &
                     (/grid%num_vertices/))
    CALL c_f_pointer(c_vertex_owner, f_vertex_owner, &
                     (/grid%num_vertices/))
    CALL c_f_pointer(c_x_vertices, f_x_vertices, (/grid%num_vertices/))
    CALL c_f_pointer(c_y_vertices, f_y_vertices, (/grid%num_vertices/))
    CALL c_f_pointer(c_x_cells, f_x_cells, (/grid%num_cells/))
    CALL c_f_pointer(c_y_cells, f_y_cells, (/grid%num_cells/))

    ! Convert the C arrays to Fortran arrays and store them in the
    ! grid data structure

    ALLOCATE(grid%cell_to_vertex(nbr_vertices_per_cell * grid%num_cells))
    ALLOCATE(grid%global_cell_id(grid%num_cells))
    ALLOCATE(grid%global_vertex_id(grid%num_vertices))
    ALLOCATE(grid%x_vertices(grid%num_vertices))
    ALLOCATE(grid%y_vertices(grid%num_vertices))
    ALLOCATE(grid%x_cells(grid%num_cells))
    ALLOCATE(grid%y_cells(grid%num_cells))
    ALLOCATE(grid%is_valid(grid%num_cells))

    ! f_cell_to_vertex is 0-based, so we add 1 to convert to
    ! Fortran 1-based indexing
    grid%name = grid_name
    grid%cell_to_vertex = f_cell_to_vertex + 1
    grid%global_cell_id = f_global_cell_id
    grid%global_vertex_id = f_global_vertex_ids
    grid%x_vertices = f_x_vertices
    grid%y_vertices = f_y_vertices
    grid%x_cells = f_x_cells
    grid%y_cells = f_y_cells
    grid%is_valid = (f_cell_owner == -1)

    ! Free the C pointers allocated by the YAC utility function
    CALL yac_free_c(c_num_vtx_per_cell)
    CALL yac_free_c(c_cell_to_vertex)
    CALL yac_free_c(c_global_cell_id)
    CALL yac_free_c(c_cell_owner)
    CALL yac_free_c(c_global_vertex_ids)
    CALL yac_free_c(c_vertex_owner)
    CALL yac_free_c(c_x_vertices)
    CALL yac_free_c(c_y_vertices)
    CALL yac_free_c(c_x_cells)
    CALL yac_free_c(c_y_cells)
    CALL yac_free_c(c_cell_mask)

  END SUBROUTINE read_icon_grid_parallel

  !> Clean up the grid data structure
  !!
  !! This subroutine deallocates the arrays in the grid data structure.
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
    IF (ALLOCATED(grid%is_valid)) DEALLOCATE(grid%is_valid)

    grid%num_cells = 0
    grid%num_vertices = 0

  END SUBROUTINE icon_grid_cleanup

END MODULE icon_grid_mod
