! Copyright (c) 2024 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

module yac_core
  use, intrinsic :: iso_c_binding, only : c_int, c_long, &
                                        & c_long_long, c_short, c_char, &
                                        & c_size_t, c_double, c_null_char, &
                                        & c_ptr, c_null_ptr

  implicit none

  public

  !------------------------------------------------
  ! Constants for Fortran-C interoperability
  !------------------------------------------------

  integer, parameter :: YAC_MPI_FINT_KIND = YAC_MPI_FINT_FC_KIND
  real(kind=c_double), parameter :: &
    YAC_FRAC_MASK_NO_VALUE = 133713371337.0_c_double

  !---------------
  ! Location enums
  !---------------

  enum, bind(c)
   enumerator :: YAC_LOC_CELL   = 0
   enumerator :: YAC_LOC_CORNER = 1
   enumerator :: YAC_LOC_EDGE   = 2
  end enum

  !----------------------------------
  ! Handling of existing weight files
  !----------------------------------

  enum, bind(c)
   enumerator :: YAC_WEIGHT_FILE_ERROR     = 0
   enumerator :: YAC_WEIGHT_FILE_KEEP      = 1
   enumerator :: YAC_WEIGHT_FILE_OVERWRITE = 2
  end enum

  !---------------------------
  ! Interpolation method enums
  !---------------------------

  enum, bind(c)
     enumerator :: YAC_INTERP_AVG_ARITHMETIC = 0
     enumerator :: YAC_INTERP_AVG_DIST       = 1
     enumerator :: YAC_INTERP_AVG_BARY       = 2
  end enum

  enum, bind(c)
     enumerator :: YAC_INTERP_NCC_AVG  = 0
     enumerator :: YAC_INTERP_NCC_DIST = 1
  end enum

  enum, bind(c)
     enumerator :: YAC_INTERP_NNN_AVG    = 0
     enumerator :: YAC_INTERP_NNN_DIST   = 1
     enumerator :: YAC_INTERP_NNN_GAUSS  = 2
     enumerator :: YAC_INTERP_NNN_RBF    = 3
     enumerator :: YAC_INTERP_NNN_ZERO   = 4
  end enum

  enum, bind(c)
     enumerator :: YAC_INTERP_DNN_WEIGHT_AVG   = 0
     enumerator :: YAC_INTERP_DNN_WEIGHT_DIST  = 1
     enumerator :: YAC_INTERP_DNN_WEIGHT_GAUSS = 2
     enumerator :: YAC_INTERP_DNN_WEIGHT_RBF   = 3
  end enum

  enum, bind(c)
     enumerator :: YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED     = 0
     enumerator :: YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA = 1
  end enum

  enum, bind(c)
     enumerator :: YAC_INTERP_CONSERV_DESTAREA = 0
     enumerator :: YAC_INTERP_CONSERV_FRACAREA = 1
  end enum

  enum, bind(c)
     enumerator :: YAC_INTERP_SPMAP_AVG  = 0
     enumerator :: YAC_INTERP_SPMAP_DIST = 1
  end enum

  enum, bind(c)
     enumerator :: YAC_INTERP_SPMAP_NONE       = 0
     enumerator :: YAC_INTERP_SPMAP_SRCAREA    = 1
     enumerator :: YAC_INTERP_SPMAP_INVTGTAREA = 2
     enumerator :: YAC_INTERP_SPMAP_FRACAREA   = 3
  end enum

  enum, bind(c)
    enumerator :: YAC_INTERP_FILE_MISSING_ERROR = 0 !<  abort on missing file
    enumerator :: YAC_INTERP_FILE_MISSING_CONT  = 1 !< continue on missing file
  end enum

  enum, bind(c)
    enumerator :: YAC_INTERP_FILE_SUCCESS_STOP = 0 !< prevents following interpolation
                                                   !! method from computating further
                                                   !! weights
    enumerator :: YAC_INTERP_FILE_SUCCESS_CONT = 1 !< continue weight computation with
                                                   !! following interpolation methods
  end enum

  !----------------------------
  ! Instrumentation region IDs
  ! (have to match the C enum in instrument.h)
  !----------------------------

  enum, bind(c)
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_NEW
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_DECOMP
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_REDIST
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_POINT_SEARCH
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_POINT_SEARCH_GC
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_NNN_SEARCH
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_BND_CIRCLE_SEARCH
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_DNN_SEARCH
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_CELL_SEARCH
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_AUX_GRID
     enumerator :: YAC_INSTR_DIST_GRID_PAIR_RELOCATE_POINTS
     enumerator :: YAC_INSTR_DIST_GRID_GLOBAL_TO_LOCAL
     enumerator :: YAC_INSTR_GEN_PROC_SPHERE_PART
     enumerator :: YAC_INSTR_COMPUTE_TGT_FIELD
     enumerator :: YAC_INSTR_COMPUTE_TGT_FIELD_DIRECT
     enumerator :: YAC_INSTR_INTERP_SEARCH
     enumerator :: YAC_INSTR_INTERP_SEARCH_AVG
     enumerator :: YAC_INSTR_INTERP_SEARCH_NCC
     enumerator :: YAC_INSTR_INTERP_SEARCH_NNN
     enumerator :: YAC_INSTR_INTERP_SEARCH_1NN
     enumerator :: YAC_INSTR_INTERP_SEARCH_ZERO
     enumerator :: YAC_INSTR_INTERP_SEARCH_DNN
     enumerator :: YAC_INSTR_INTERP_SEARCH_CONSERV_1ST
     enumerator :: YAC_INSTR_INTERP_SEARCH_CONSERV_2ND
     enumerator :: YAC_INSTR_INTERP_SEARCH_FIXED
     enumerator :: YAC_INSTR_INTERP_SEARCH_FILE
     enumerator :: YAC_INSTR_INTERP_SEARCH_CHECK
     enumerator :: YAC_INSTR_INTERP_SEARCH_HCSBB
     enumerator :: YAC_INSTR_INTERP_SEARCH_CREEP
     enumerator :: YAC_INSTR_INTERP_SEARCH_CALLBACK
     enumerator :: YAC_INSTR_INTERP_SEARCH_SPMAP
     enumerator :: YAC_INSTR_REGION_COUNT
  end enum

  !------------------------------------
  ! Interpolation method default values
  !------------------------------------

  ! average
  integer(kind=c_int), parameter :: YAC_INTERP_AVG_WEIGHT_TYPE_DEFAULT_F = 0_c_int
  integer(kind=c_int), parameter :: YAC_INTERP_AVG_PARTIAL_COVERAGE_DEFAULT_F = 0_c_int

  ! nearest corner cells
  integer(kind=c_int), parameter :: YAC_INTERP_NCC_WEIGHT_TYPE_DEFAULT_F = 0_c_int
  integer(kind=c_int), parameter :: YAC_INTERP_NCC_PARTIAL_COVERAGE_DEFAULT_F = 0_c_int

  ! conserv
  integer(kind=c_int), parameter :: YAC_INTERP_CONSERV_ORDER_DEFAULT_F = 1_c_int
  integer(kind=c_int), parameter :: YAC_INTERP_CONSERV_ENFORCED_CONSERV_DEFAULT_F = 0_c_int
  integer(kind=c_int), parameter :: YAC_INTERP_CONSERV_PARTIAL_COVERAGE_DEFAULT_F = 0_c_int
  integer(kind=c_int), parameter :: YAC_INTERP_CONSERV_NORMALISATION_DEFAULT_F = 0_c_int

  ! creep
  integer(kind=c_int), parameter :: YAC_INTERP_CREEP_DISTANCE_DEFAULT_F = -1_c_int

  ! fixed
  real(kind=c_double), parameter :: YAC_INTERP_FIXED_VALUE_DEFAULT_F = HUGE(1.0_c_double)

  ! n-nearest-neighbour
  integer(kind=c_int), parameter    :: YAC_INTERP_NNN_WEIGHTED_DEFAULT_F = 0_c_int
  integer(kind=c_size_t), parameter :: YAC_INTERP_NNN_N_DEFAULT_F = 1_c_size_t
  real(kind=c_double), parameter    :: YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT_F = 0.0_c_double
  real(kind=c_double), parameter    :: YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT_F = 0.1_c_double

  ! distance-nearest-neighbour
  integer(kind=c_int), parameter :: YAC_INTERP_DNN_WEIGHT_TYPE_DEFAULT_F = 1_c_int
  integer(kind=c_int), parameter :: YAC_INTERP_DNN_SEARCH_DISTANCE_TYPE_DEFAULT_F = 1_c_int
  real(kind=c_double), parameter :: YAC_INTERP_DNN_SEARCH_DISTANCE_DEFAULT_F = 1.0_c_double
  real(kind=c_double), parameter :: YAC_INTERP_DNN_SCALE_DEFAULT_F = 0.0_c_double
  real(kind=c_double), parameter :: YAC_INTERP_DNN_GAUSS_SCALE_DEFAULT_F = 0.1_c_double
  real(kind=c_double), parameter :: YAC_INTERP_DNN_RBF_SCALE_DEFAULT_F = 1.487973e+01_c_double

  ! rbf
  integer(kind=c_size_t), parameter :: YAC_INTERP_RBF_N_DEFAULT_F = 9_c_size_t
  real(kind=c_double), parameter    :: YAC_INTERP_RBF_MAX_SEARCH_DISTANCE_DEFAULT_F = 0.0_c_double
  real(kind=c_double), parameter    :: YAC_INTERP_RBF_SCALE_DEFAULT_F = 1.487973e+01_c_double
  integer(kind=c_int), parameter    :: YAC_INTERP_RBF_KERNEL_DEFAULT_F = 0_c_int

  ! source-point mapping
  real(kind=c_double), parameter :: YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT_F = 0.0_c_double
  real(kind=c_double), parameter :: YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT_F = 0.0_c_double
  integer(kind=c_int), parameter :: YAC_INTERP_SPMAP_WEIGHTED_DEFAULT_F = 0_c_int
  integer(kind=c_int), parameter :: YAC_INTERP_SPMAP_SCALE_TYPE_DEFAULT_F = 0_c_int
  real(kind=c_double), parameter :: YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT_F = 1.0_c_double
  character(kind=c_char,len=*), parameter :: YAC_INTERP_SPMAP_FILENAME_DEFAULT_F = "" // c_null_char
  character(kind=c_char,len=*), parameter :: YAC_INTERP_SPMAP_VARNAME_DEFAULT_F = "" // c_null_char
  integer(kind=c_int), parameter :: YAC_INTERP_SPMAP_MIN_GLOBAL_ID_DEFAULT_F = 0_c_int
  type(c_ptr), parameter :: YAC_INTERP_SPMAP_CONFIG_DEFAULT_F = c_null_ptr
  type(c_ptr), parameter :: YAC_INTERP_SPMAP_OVERWRITE_DEFAULT_F = c_null_ptr

  ! check
  character(kind=c_char,len=*), parameter :: YAC_INTERP_CHECK_CONSTRUCTOR_KEY_DEFAULT_F = "" // c_null_char
  character(kind=c_char,len=*), parameter :: YAC_INTERP_CHECK_DO_SEARCH_KEY_DEFAULT_F = "" // c_null_char

  ! user file
  integer(kind=c_int), parameter :: YAC_INTERP_FILE_ON_MISSING_FILE_DEFAULT_F = 0_c_int
  integer(kind=c_int), parameter :: YAC_INTERP_FILE_ON_SUCCESS_DEFAULT_F = 1_c_int

  !---------------------------
  ! Interpolation weight enums
  !---------------------------

  enum, bind(c)
    enumerator :: YAC_MAPPING_ON_SRC = 0
    enumerator :: YAC_MAPPING_ON_TGT = 1
  end enum

  !------------------------------------------------
  ! Initialisation and finalization of MPI and yaxt
  !------------------------------------------------

  interface

    ! initialise MPI (if not already initialised)
    subroutine yac_mpi_init_c () &
      bind ( c, name='yac_mpi_init' )
    end subroutine yac_mpi_init_c

    ! initialise yaxt
    subroutine yac_yaxt_init_c (comm) &
      bind ( c, name='yac_yaxt_init_f2c' )

      import :: YAC_MPI_FINT_KIND

      integer(kind=YAC_MPI_FINT_KIND), value :: comm
    end subroutine yac_yaxt_init_c

    ! check whether MPI is initialised
    function yac_mpi_is_initialised_c () &
      bind ( c, name='yac_mpi_is_initialised' )

      use, intrinsic :: iso_c_binding

      integer(kind=c_int) :: yac_mpi_is_initialised_c
    end function yac_mpi_is_initialised_c

    ! free internal buffers and finalize yaxt
    subroutine yac_mpi_cleanup_c () &
      bind ( c, name="yac_mpi_cleanup" )
    end subroutine yac_mpi_cleanup_c

    ! finalize MPI (if initialised by YAC)
    subroutine yac_mpi_finalize_c () &
      bind ( c, name='yac_mpi_finalize' )
    end subroutine yac_mpi_finalize_c

  end interface

  !-----------------------
  ! Handling of basic grid
  !-----------------------

  interface

    function yac_basic_grid_empty_new_c(name) &
      bind ( C, name='yac_basic_grid_empty_new' )

      use, intrinsic :: iso_c_binding

      character(kind=c_char) :: name(*)

      type(c_ptr) :: yac_basic_grid_empty_new_c
    end function yac_basic_grid_empty_new_c

    subroutine yac_basic_grid_delete_c(grid) &
      bind ( C, name='yac_basic_grid_delete' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: grid
    end subroutine yac_basic_grid_delete_c

    function yac_basic_grid_get_data_size_c(grid, location) &
      bind ( C, name='yac_basic_grid_get_data_size_f2c')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: grid
      integer(kind=c_int), value :: location

      integer(kind=c_size_t) :: yac_basic_grid_get_data_size_c
    end function yac_basic_grid_get_data_size_c

    function yac_basic_grid_add_coordinates_c( &
      grid, location, coordinates, count) &
      bind ( C, name='yac_basic_grid_add_coordinates_f2c')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: grid
      integer(kind=c_int), value    :: location
      real(kind=c_double)           :: coordinates(*)
      integer(kind=c_size_t), value :: count

      integer(kind=c_size_t) :: yac_basic_grid_add_coordinates_c
    end function yac_basic_grid_add_coordinates_c

    function yac_basic_grid_add_coordinates_nocpy_c( &
      grid, location, coordinates) &
      bind ( C, name='yac_basic_grid_add_coordinates_nocpy_f2c')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: grid
      integer(kind=c_int), value    :: location
      real(kind=c_double)           :: coordinates(*)

      integer(kind=c_size_t) :: yac_basic_grid_add_coordinates_nocpy_c
    end function yac_basic_grid_add_coordinates_nocpy_c

    function yac_basic_grid_add_mask_c( &
      grid, location, mask, count, name) &
      bind ( C, name='yac_basic_grid_add_mask_f2c')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: grid
      integer(kind=c_int), value    :: location
      integer(kind=c_int)           :: mask(*)
      integer(kind=c_size_t), value :: count
      character(kind=c_char)        :: name(*)

      integer(kind=c_size_t) :: yac_basic_grid_add_mask_c
    end function yac_basic_grid_add_mask_c

    function yac_basic_grid_add_mask_nocpy_c( &
      grid, location, mask, name) &
      bind ( C, name='yac_basic_grid_add_mask_nocpy_f2c')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: grid
      integer(kind=c_int), value    :: location
      integer(kind=c_int)           :: mask(*)
      character(kind=c_char)        :: name(*)

      integer(kind=c_size_t) :: yac_basic_grid_add_mask_nocpy_c
    end function yac_basic_grid_add_mask_nocpy_c

    function yac_basic_grid_reg_2d_new_c( &
      name, nbr_vertices, cyclic, lon_vertices, lat_vertices) &
      bind ( C, name='yac_basic_grid_reg_2d_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char) :: name(*)
      integer(kind=c_size_t) :: nbr_vertices(2)
      integer(kind=c_int)    :: cyclic(2)
      real(kind=c_double)    :: lon_vertices(*)
      real(kind=c_double)    :: lat_vertices(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_reg_2d_new_c
    end function yac_basic_grid_reg_2d_new_c

    function yac_basic_grid_reg_2d_deg_new_c( &
      name, nbr_vertices, cyclic, lon_vertices, lat_vertices) &
      bind ( C, name='yac_basic_grid_reg_2d_deg_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char) :: name(*)
      integer(kind=c_size_t) :: nbr_vertices(2)
      integer(kind=c_int)    :: cyclic(2)
      real(kind=c_double)    :: lon_vertices(*)
      real(kind=c_double)    :: lat_vertices(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_reg_2d_deg_new_c
    end function yac_basic_grid_reg_2d_deg_new_c

    function yac_basic_grid_curve_2d_new_c( &
      name, nbr_vertices, cyclic, lon_vertices, lat_vertices) &
      bind ( C, name='yac_basic_grid_curve_2d_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char) :: name(*)
      integer(kind=c_size_t) :: nbr_vertices(2)
      integer(kind=c_int)    :: cyclic(2)
      real(kind=c_double)    :: lon_vertices(*)
      real(kind=c_double)    :: lat_vertices(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_curve_2d_new_c
    end function yac_basic_grid_curve_2d_new_c

    function yac_basic_grid_curve_2d_deg_new_c( &
      name, nbr_vertices, cyclic, lon_vertices, lat_vertices) &
      bind ( C, name='yac_basic_grid_curve_2d_deg_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char) :: name(*)
      integer(kind=c_size_t) :: nbr_vertices(2)
      integer(kind=c_int)    :: cyclic(2)
      real(kind=c_double)    :: lon_vertices(*)
      real(kind=c_double)    :: lat_vertices(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_curve_2d_deg_new_c
    end function yac_basic_grid_curve_2d_deg_new_c

    function yac_basic_grid_unstruct_new_c( &
      name, nbr_vertices, nbr_cells, num_vertices_per_cell, &
      x_vertices, y_vertices, cell_to_vertex) &
      bind ( C, name='yac_basic_grid_unstruct_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_vertices
      integer(kind=c_size_t), value :: nbr_cells
      integer(kind=c_int)           :: num_vertices_per_cell(*)
      real(kind=c_double)           :: x_vertices(*)
      real(kind=c_double)           :: y_vertices(*)
      integer(kind=c_int)           :: cell_to_vertex(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_unstruct_new_c
    end function yac_basic_grid_unstruct_new_c

    function yac_basic_grid_unstruct_deg_new_c( &
      name, nbr_vertices, nbr_cells, num_vertices_per_cell, &
      x_vertices, y_vertices, cell_to_vertex) &
      bind ( C, name='yac_basic_grid_unstruct_deg_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_vertices
      integer(kind=c_size_t), value :: nbr_cells
      integer(kind=c_int)           :: num_vertices_per_cell(*)
      real(kind=c_double)           :: x_vertices(*)
      real(kind=c_double)           :: y_vertices(*)
      integer(kind=c_int)           :: cell_to_vertex(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_unstruct_deg_new_c
    end function yac_basic_grid_unstruct_deg_new_c

    function yac_basic_grid_unstruct_ll_new_c( &
      name, nbr_vertices, nbr_cells, num_vertices_per_cell, &
      x_vertices, y_vertices, cell_to_vertex) &
      bind ( C, name='yac_basic_grid_unstruct_ll_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_vertices
      integer(kind=c_size_t), value :: nbr_cells
      integer(kind=c_int)           :: num_vertices_per_cell(*)
      real(kind=c_double)           :: x_vertices(*)
      real(kind=c_double)           :: y_vertices(*)
      integer(kind=c_int)           :: cell_to_vertex(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_unstruct_ll_new_c
    end function yac_basic_grid_unstruct_ll_new_c

    function yac_basic_grid_unstruct_ll_deg_new_c( &
      name, nbr_vertices, nbr_cells, num_vertices_per_cell, &
      x_vertices, y_vertices, cell_to_vertex) &
      bind ( C, name='yac_basic_grid_unstruct_ll_deg_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_vertices
      integer(kind=c_size_t), value :: nbr_cells
      integer(kind=c_int)           :: num_vertices_per_cell(*)
      real(kind=c_double)           :: x_vertices(*)
      real(kind=c_double)           :: y_vertices(*)
      integer(kind=c_int)           :: cell_to_vertex(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_unstruct_ll_deg_new_c
    end function yac_basic_grid_unstruct_ll_deg_new_c

    function yac_basic_grid_unstruct_edge_new_c( &
      name, nbr_vertices, nbr_cells, nbr_edges, num_edges_per_cell, &
      x_vertices, y_vertices, cell_to_edge, edge_to_vertex) &
      bind ( C, name='yac_basic_grid_unstruct_edge_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_vertices
      integer(kind=c_size_t), value :: nbr_cells
      integer(kind=c_size_t), value :: nbr_edges
      integer(kind=c_int)           :: num_edges_per_cell(*)
      real(kind=c_double)           :: x_vertices(*)
      real(kind=c_double)           :: y_vertices(*)
      integer(kind=c_int)           :: cell_to_edge(*)
      integer(kind=c_int)           :: edge_to_vertex(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_unstruct_edge_new_c
    end function yac_basic_grid_unstruct_edge_new_c

    function yac_basic_grid_unstruct_edge_deg_new_c( &
      name, nbr_vertices, nbr_cells, nbr_edges, num_edges_per_cell, &
      x_vertices, y_vertices, cell_to_edge, edge_to_vertex) &
      bind ( C, name='yac_basic_grid_unstruct_edge_deg_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_vertices
      integer(kind=c_size_t), value :: nbr_cells
      integer(kind=c_size_t), value :: nbr_edges
      integer(kind=c_int)           :: num_edges_per_cell(*)
      real(kind=c_double)           :: x_vertices(*)
      real(kind=c_double)           :: y_vertices(*)
      integer(kind=c_int)           :: cell_to_edge(*)
      integer(kind=c_int)           :: edge_to_vertex(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_unstruct_edge_deg_new_c
    end function yac_basic_grid_unstruct_edge_deg_new_c

    function yac_basic_grid_unstruct_edge_ll_new_c( &
      name, nbr_vertices, nbr_cells, nbr_edges, num_edges_per_cell, &
      x_vertices, y_vertices, cell_to_edge, edge_to_vertex) &
      bind ( C, name='yac_basic_grid_unstruct_edge_ll_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_vertices
      integer(kind=c_size_t), value :: nbr_cells
      integer(kind=c_size_t), value :: nbr_edges
      integer(kind=c_int)           :: num_edges_per_cell(*)
      real(kind=c_double)           :: x_vertices(*)
      real(kind=c_double)           :: y_vertices(*)
      integer(kind=c_int)           :: cell_to_edge(*)
      integer(kind=c_int)           :: edge_to_vertex(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_unstruct_edge_ll_new_c
    end function yac_basic_grid_unstruct_edge_ll_new_c

    function yac_basic_grid_unstruct_edge_ll_deg_new_c( &
      name, nbr_vertices, nbr_cells, nbr_edges, num_edges_per_cell, &
      x_vertices, y_vertices, cell_to_edge, edge_to_vertex) &
      bind ( C, name='yac_basic_grid_unstruct_edge_ll_deg_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_vertices
      integer(kind=c_size_t), value :: nbr_cells
      integer(kind=c_size_t), value :: nbr_edges
      integer(kind=c_int)           :: num_edges_per_cell(*)
      real(kind=c_double)           :: x_vertices(*)
      real(kind=c_double)           :: y_vertices(*)
      integer(kind=c_int)           :: cell_to_edge(*)
      integer(kind=c_int)           :: edge_to_vertex(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_unstruct_edge_ll_deg_new_c
    end function yac_basic_grid_unstruct_edge_ll_deg_new_c

    function yac_basic_grid_cloud_new_c( &
      name, nbr_points, x_points, y_points) &
      bind ( C, name='yac_basic_grid_cloud_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_points
      real(kind=c_double)           :: x_points(*)
      real(kind=c_double)           :: y_points(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_cloud_new_c
    end function yac_basic_grid_cloud_new_c

    function yac_basic_grid_cloud_deg_new_c( &
      name, nbr_points, x_points, y_points) &
      bind ( C, name='yac_basic_grid_cloud_deg_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)        :: name(*)
      integer(kind=c_size_t), value :: nbr_points
      real(kind=c_double)           :: x_points(*)
      real(kind=c_double)           :: y_points(*)

      ! struct yac_basic_grid *
      type(c_ptr) :: yac_basic_grid_cloud_deg_new_c
    end function yac_basic_grid_cloud_deg_new_c

    function yac_basic_grid_reg_2d_rot_new_c( &
      name, nbr_vertices, cyclic, lon_vertices, lat_vertices, &
      north_pol_lon, north_pol_lat) &
      bind ( C, name='yac_basic_grid_reg_2d_rot_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)     :: name(*)
      integer(kind=c_size_t)     :: nbr_vertices(2)
      integer(kind=c_int)        :: cyclic(2)
      real(kind=c_double)        :: lon_vertices(*)
      real(kind=c_double)        :: lat_vertices(*)
      real(kind=c_double), value :: north_pol_lon
      real(kind=c_double), value :: north_pol_lat

      type(c_ptr) :: yac_basic_grid_reg_2d_rot_new_c
    end function yac_basic_grid_reg_2d_rot_new_c

    function yac_basic_grid_reg_2d_rot_deg_new_c( &
      name, nbr_vertices, cyclic, lon_vertices, lat_vertices, &
      north_pol_lon, north_pol_lat) &
      bind ( C, name='yac_basic_grid_reg_2d_rot_deg_new')

      use, intrinsic :: iso_c_binding

      character(kind=c_char)     :: name(*)
      integer(kind=c_size_t)     :: nbr_vertices(2)
      integer(kind=c_int)        :: cyclic(2)
      real(kind=c_double)        :: lon_vertices(*)
      real(kind=c_double)        :: lat_vertices(*)
      real(kind=c_double), value :: north_pol_lon
      real(kind=c_double), value :: north_pol_lat

      type(c_ptr) :: yac_basic_grid_reg_2d_rot_deg_new_c
    end function yac_basic_grid_reg_2d_rot_deg_new_c

    function yac_basic_grid_check_coordinates_c(grid, is_fatal) &
      bind ( C, name='yac_basic_grid_check_coordinates' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: grid
      integer(kind=c_int), value :: is_fatal

      integer(kind=c_int) :: yac_basic_grid_check_coordinates_c
    end function yac_basic_grid_check_coordinates_c

    subroutine yac_basic_grid_compute_cell_areas_c(grid, cell_areas) &
      bind ( C, name='yac_basic_grid_compute_cell_areas')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value  :: grid
      real(kind=c_double) :: cell_areas(*)
    end subroutine yac_basic_grid_compute_cell_areas_c

  end interface

  !------------------------------
  ! Handling of distributed grids
  !------------------------------

  interface

    function yac_dist_grid_pair_new_c(grid_a, grid_b, comm) &
      bind ( C, name='yac_dist_grid_pair_new_f2c' )

      use, intrinsic :: iso_c_binding
      import :: YAC_MPI_FINT_KIND

      type(c_ptr), value                     :: grid_a
      type(c_ptr), value                     :: grid_b
      integer(kind=YAC_MPI_FINT_KIND), value :: comm

      ! struct yac_dist_grid_pair *
      type(c_ptr) :: yac_dist_grid_pair_new_c
    end function yac_dist_grid_pair_new_c

    subroutine yac_dist_grid_pair_delete_c(grid_pair) &
      bind ( C, name='yac_dist_grid_pair_delete' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: grid_pair
    end subroutine yac_dist_grid_pair_delete_c

  end interface

  !-------------------------------
  ! Handling of interpolation grid
  !-------------------------------

  interface

    function yac_interp_grid_new_c( dist_grid_pair,            &
                                    src_grid_name,             &
                                    tgt_grid_name,             &
                                    num_src_fields,            &
                                    src_field_locations,       &
                                    src_field_coordinate_idxs, &
                                    src_field_masks_idxs,      &
                                    tgt_field_location,        &
                                    tgt_field_coordinate_idx,  &
                                    tgt_field_masks_idx)        &
      bind ( C, name='yac_interp_grid_new_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: dist_grid_pair
      character(kind=c_char)        :: src_grid_name(*)
      character(kind=c_char)        :: tgt_grid_name(*)
      integer(kind=c_size_t), value :: num_src_fields
      integer(kind=c_int)           :: src_field_locations(*)
      integer(kind=c_size_t)        :: src_field_coordinate_idxs(*)
      integer(kind=c_size_t)        :: src_field_masks_idxs(*)
      integer(kind=c_int), value    :: tgt_field_location
      integer(kind=c_size_t), value :: tgt_field_coordinate_idx
      integer(kind=c_size_t), value :: tgt_field_masks_idx

      ! struct yac_interp_grid *
      type(c_ptr) :: yac_interp_grid_new_c
    end function yac_interp_grid_new_c

    subroutine yac_interp_grid_delete_c(interp_grid) &
      bind ( C, name='yac_interp_grid_delete' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_grid
    end subroutine yac_interp_grid_delete_c

  end interface

  !---------------------------------------------------------------------
  ! Handling of datastructures required for extended spmap configuration
  !---------------------------------------------------------------------

  interface

    function yac_point_selection_bnd_circle_new_c( &
      center_lon, center_lat, inc_angle)           &
      bind ( C, name='yac_point_selection_bnd_circle_new' )

      use, intrinsic :: iso_c_binding

      real(kind=c_double), value :: center_lon
      real(kind=c_double), value :: center_lat
      real(kind=c_double), value :: inc_angle

      ! struct yac_point_selection *
      type(c_ptr) :: yac_point_selection_bnd_circle_new_c
    end function yac_point_selection_bnd_circle_new_c

    subroutine yac_point_selection_delete_c(point_select) &
      bind ( C, name='yac_point_selection_delete' )

      use, intrinsic :: iso_c_binding

      ! struct yac_point_selection *
      type(c_ptr), value :: point_select
    end subroutine yac_point_selection_delete_c

    function yac_interp_spmap_config_new_c( &
      spread_distance, max_search_distance, &
      weight_type, scale_config)            &
      bind ( C, name='yac_interp_spmap_config_new_f2c' )

      use, intrinsic :: iso_c_binding

      real(kind=c_double), value :: spread_distance
      real(kind=c_double), value :: max_search_distance
      integer(kind=c_int), value :: weight_type
      ! struct yac_spmap_scale_config *
      type(c_ptr), value         :: scale_config

      ! struct yac_interp_spmap_config *
      type(c_ptr) :: yac_interp_spmap_config_new_c
    end function yac_interp_spmap_config_new_c

    subroutine yac_interp_spmap_config_delete_c(spmap_config) &
      bind ( C, name='yac_interp_spmap_config_delete' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_spmap_config *
      type(c_ptr), value :: spmap_config
    end subroutine yac_interp_spmap_config_delete_c

    function yac_spmap_scale_config_new_c(                          &
      scale_type, source_cell_area_config, target_cell_area_config) &
      bind ( C, name='yac_spmap_scale_config_new_f2c' )

      use, intrinsic :: iso_c_binding

      integer(kind=c_int), value :: scale_type
      ! struct yac_spmap_cell_area_config *
      type(c_ptr), value         :: source_cell_area_config
      ! struct yac_spmap_cell_area_config *
      type(c_ptr), value         :: target_cell_area_config

      ! struct yac_spmap_scale_config *
      type(c_ptr) :: yac_spmap_scale_config_new_c
    end function yac_spmap_scale_config_new_c

    subroutine yac_spmap_scale_config_delete_c(scale_config) &
      bind ( C, name='yac_spmap_scale_config_delete' )

      use, intrinsic :: iso_c_binding

      ! struct yac_spmap_scale_config *
      type(c_ptr), value :: scale_config
    end subroutine yac_spmap_scale_config_delete_c

    function yac_spmap_cell_area_config_yac_new_c(sphere_radius) &
      bind ( C, name='yac_spmap_cell_area_config_yac_new' )

      use, intrinsic :: iso_c_binding

      real(kind=c_double), value :: sphere_radius

      ! struct yac_spmap_cell_area_config *
      type(c_ptr) :: yac_spmap_cell_area_config_yac_new_c
    end function yac_spmap_cell_area_config_yac_new_c

    function yac_spmap_cell_area_config_file_new_c( &
      filename, varname, min_global_id) &
      bind ( C, name='yac_spmap_cell_area_config_file_new_f2c' )

      use, intrinsic :: iso_c_binding

      character(kind=c_char)     :: filename(*)
      character(kind=c_char)     :: varname(*)
      integer(kind=c_int), value :: min_global_id

      ! struct yac_spmap_cell_area_config *
      type(c_ptr) :: yac_spmap_cell_area_config_file_new_c
    end function yac_spmap_cell_area_config_file_new_c

    subroutine yac_spmap_cell_area_config_delete_c(cell_area_config) &
      bind ( C, name='yac_spmap_cell_area_config_delete' )

      use, intrinsic :: iso_c_binding

      ! struct yac_spmap_cell_area_config *
      type(c_ptr), value :: cell_area_config
    end subroutine yac_spmap_cell_area_config_delete_c

    function yac_spmap_overwrite_config_new_c(src_point_selection, config) &
      bind ( C, name='yac_spmap_overwrite_config_new' )

      use, intrinsic :: iso_c_binding

      ! struct yac_point_selection *
      type(c_ptr), value :: src_point_selection
      ! struct yac_interp_spmap_config *
      type(c_ptr), value :: config

      ! struct yac_spmap_overwrite_config *
      type(c_ptr) :: yac_spmap_overwrite_config_new_c
    end function yac_spmap_overwrite_config_new_c

    subroutine yac_spmap_overwrite_config_delete_c(overwrite_config) &
      bind ( C, name='yac_spmap_overwrite_config_delete' )

      use, intrinsic :: iso_c_binding

      ! struct yac_spmap_overwrite_config *
      type(c_ptr), value :: overwrite_config
    end subroutine yac_spmap_overwrite_config_delete_c

    subroutine yac_spmap_overwrite_configs_delete_c(overwrite_configs) &
      bind ( C, name='yac_spmap_overwrite_configs_delete' )

      use, intrinsic :: iso_c_binding

      ! struct yac_spmap_overwrite_config **
      type(c_ptr), value :: overwrite_configs
    end subroutine yac_spmap_overwrite_configs_delete_c

  end interface

  !----------------------------------------------------
  ! Handling of interpolation method configurations
  !----------------------------------------------------

  interface

    function yac_interp_method_config_default_from_name_new_c(method_name) &
      bind ( C, name='yac_interp_method_config_default_from_name_new' )

      use, intrinsic :: iso_c_binding

      character(kind=c_char) :: method_name(*)

      ! struct yac_interp_method_config *
      type(c_ptr) :: yac_interp_method_config_default_from_name_new_c
    end function yac_interp_method_config_default_from_name_new_c

    subroutine yac_interp_method_config_delete_c(config) &
      bind ( C, name='yac_interp_method_config_delete' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config *
      type(c_ptr), value :: config
    end subroutine yac_interp_method_config_delete_c

    subroutine yac_interp_method_config_set_param_str_c( &
      config, path, value) &
      bind ( C, name='yac_interp_method_config_set_param_str' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config *
      type(c_ptr), value     :: config
      character(kind=c_char) :: path(*)
      character(kind=c_char) :: value(*)
    end subroutine yac_interp_method_config_set_param_str_c

    subroutine yac_interp_method_config_set_param_int_c( &
      config, path, value) &
      bind ( C, name='yac_interp_method_config_set_param_int' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config *
      type(c_ptr), value         :: config
      character(kind=c_char)     :: path(*)
      integer(kind=c_int), value :: value
    end subroutine yac_interp_method_config_set_param_int_c

    subroutine yac_interp_method_config_set_param_dble_c( &
      config, path, value) &
      bind ( C, name='yac_interp_method_config_set_param_dble' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config *
      type(c_ptr), value         :: config
      character(kind=c_char)     :: path(*)
      real(kind=c_double), value :: value
    end subroutine yac_interp_method_config_set_param_dble_c

    function yac_interp_method_config_get_param_int_c(config, path) &
      bind ( C, name='yac_interp_method_config_get_param_int' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config const *
      type(c_ptr), value     :: config
      character(kind=c_char) :: path(*)

      integer(kind=c_int) :: yac_interp_method_config_get_param_int_c
    end function yac_interp_method_config_get_param_int_c

    function yac_interp_method_config_get_param_dble_c(config, path) &
      bind ( C, name='yac_interp_method_config_get_param_dble' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config const *
      type(c_ptr), value     :: config
      character(kind=c_char) :: path(*)

      real(kind=c_double) :: yac_interp_method_config_get_param_dble_c
    end function yac_interp_method_config_get_param_dble_c

    subroutine yac_interp_method_config_get_param_str_c( &
      config, path, buf, buflen) &
      bind ( C, name='yac_interp_method_config_get_param_str_f2c' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config const *
      type(c_ptr), value         :: config
      character(kind=c_char)     :: path(*)
      character(kind=c_char)     :: buf(*)
      integer(kind=c_int), value :: buflen
    end subroutine yac_interp_method_config_get_param_str_c

    function yac_interp_method_config_get_list_size_c(config, path) &
      bind ( C, name='yac_interp_method_config_get_list_size' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config const *
      type(c_ptr), value     :: config
      character(kind=c_char) :: path(*)
      ! size_t (returned as c_size_t)
      integer(kind=c_size_t) :: yac_interp_method_config_get_list_size_c
    end function yac_interp_method_config_get_list_size_c

    function yac_interp_method_config_append_list_element_c(config, path) &
      bind ( C, name='yac_interp_method_config_append_list_element' )

      use, intrinsic :: iso_c_binding

      ! struct yac_interp_method_config *
      type(c_ptr), value     :: config
      character(kind=c_char) :: path(*)
      ! zero-based index of the new element (size_t)
      integer(kind=c_size_t) :: yac_interp_method_config_append_list_element_c
    end function yac_interp_method_config_append_list_element_c

    subroutine yac_interp_stack_config_add_c( &
      interp_stack_config, method_config) &
      bind ( C, name='yac_interp_stack_config_add' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_stack_config
      type(c_ptr), value :: method_config
    end subroutine yac_interp_stack_config_add_c

  end interface

  !--------------------------------
  ! Handling of interpolation stack
  !--------------------------------

  interface

    function yac_interp_stack_config_new_c() &
      bind ( C, name='yac_interp_stack_config_new' )

      use, intrinsic :: iso_c_binding

      type(c_ptr) :: yac_interp_stack_config_new_c
    end function yac_interp_stack_config_new_c

    function yac_interp_stack_config_copy_c(interp_stack_config) &
      bind ( C, name='yac_interp_stack_config_copy' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_stack_config

      type(c_ptr) :: yac_interp_stack_config_copy_c
    end function yac_interp_stack_config_copy_c

    subroutine yac_interp_stack_config_delete_c(interp_stack_config) &
      bind ( C, name='yac_interp_stack_config_delete' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_stack_config
    end subroutine yac_interp_stack_config_delete_c

    subroutine yac_interp_stack_config_add_average_c( &
      interp_stack_config, reduction_type, partial_coverage) &
      bind ( C, name='yac_interp_stack_config_add_average_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: interp_stack_config
      integer(kind=c_int), value :: reduction_type
      integer(kind=c_int), value :: partial_coverage
    end subroutine yac_interp_stack_config_add_average_c

    subroutine yac_interp_stack_config_add_ncc_c( &
      interp_stack_config, weight_type, partial_coverage) &
      bind ( C, name='yac_interp_stack_config_add_ncc_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: interp_stack_config
      integer(kind=c_int), value :: weight_type
      integer(kind=c_int), value :: partial_coverage
    end subroutine yac_interp_stack_config_add_ncc_c

    subroutine yac_interp_stack_config_add_dnn_c( &
      interp_stack_config, type, search_distance_type, search_distance, scale) &
      bind ( C, name='yac_interp_stack_config_add_dnn_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: interp_stack_config
      integer(kind=c_int), value :: type
      integer(kind=c_int), value :: search_distance_type
      real(kind=c_double), value :: search_distance
      real(kind=c_double), value :: scale
    end subroutine yac_interp_stack_config_add_dnn_c

    subroutine yac_interp_stack_config_add_nnn_c( &
      interp_stack_config, type, n, max_search_distance, scale) &
      bind ( C, name='yac_interp_stack_config_add_nnn_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: interp_stack_config
      integer(kind=c_int), value    :: type
      integer(kind=c_size_t), value :: n
      real(kind=c_double), value    :: max_search_distance
      real(kind=c_double), value    :: scale
    end subroutine yac_interp_stack_config_add_nnn_c

    subroutine yac_interp_stack_config_add_rbf_c( &
      interp_stack_config, n, max_search_distance, scale) &
      bind ( C, name='yac_interp_stack_config_add_rbf' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: interp_stack_config
      integer(kind=c_size_t), value :: n
      real(kind=c_double), value    :: max_search_distance
      real(kind=c_double), value    :: scale
    end subroutine yac_interp_stack_config_add_rbf_c

    subroutine yac_interp_stack_config_add_conservative_c(            &
      interp_stack_config, order, enforced_conserv, partial_coverage, &
      normalisation) &
      bind ( C, name='yac_interp_stack_config_add_conservative_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: interp_stack_config
      integer(kind=c_int), value :: order
      integer(kind=c_int), value :: enforced_conserv
      integer(kind=c_int), value :: partial_coverage
      integer(kind=c_int), value :: normalisation
    end subroutine yac_interp_stack_config_add_conservative_c

    subroutine yac_interp_stack_config_add_spmap_ext_c( &
      interp_stack_config, default_config, overwrite_configs) &
      bind ( C, name='yac_interp_stack_config_add_spmap_ext' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_stack_config
      type(c_ptr), value :: default_config
      type(c_ptr), value :: overwrite_configs
    end subroutine yac_interp_stack_config_add_spmap_ext_c

    subroutine yac_interp_stack_config_add_spmap_c( &
      interp_stack_config, spread_distance, max_search_distance, &
      weight_type, scale_type, &
      src_sphere_radius, src_filename, src_varname, src_min_global_id, &
      tgt_sphere_radius, tgt_filename, tgt_varname, tgt_min_global_id) &
      bind ( C, name='yac_interp_stack_config_add_spmap_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: interp_stack_config
      real(kind=c_double), value :: spread_distance
      real(kind=c_double), value :: max_search_distance
      integer(kind=c_int), value :: weight_type
      integer(kind=c_int), value :: scale_type
      real(kind=c_double), value :: src_sphere_radius
      character(kind=c_char)     :: src_filename(*)
      character(kind=c_char)     :: src_varname(*)
      integer(kind=c_int), value :: src_min_global_id
      real(kind=c_double), value :: tgt_sphere_radius
      character(kind=c_char)     :: tgt_filename(*)
      character(kind=c_char)     :: tgt_varname(*)
      integer(kind=c_int), value :: tgt_min_global_id
    end subroutine yac_interp_stack_config_add_spmap_c

    subroutine yac_interp_stack_config_add_hcsbb_c(interp_stack_config) &
      bind ( C, name='yac_interp_stack_config_add_hcsbb' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_stack_config
    end subroutine yac_interp_stack_config_add_hcsbb_c

    subroutine yac_interp_stack_config_add_user_file_c( &
      interp_stack_config, filename, on_missing_file, on_success) &
      bind ( C, name='yac_interp_stack_config_add_user_file_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: interp_stack_config
      character(kind=c_char)     :: filename(*)
      integer(kind=c_int), value :: on_missing_file
      integer(kind=c_int), value :: on_success
    end subroutine yac_interp_stack_config_add_user_file_c

    subroutine yac_interp_stack_config_add_fixed_c( &
      interp_stack_config, value) &
      bind ( C, name='yac_interp_stack_config_add_fixed' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: interp_stack_config
      real(kind=c_double), value :: value
    end subroutine yac_interp_stack_config_add_fixed_c

    subroutine yac_interp_stack_config_add_creep_c( &
      interp_stack_config, n) &
      bind ( C, name='yac_interp_stack_config_add_creep' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value         :: interp_stack_config
      integer(kind=c_int), value :: n
    end subroutine yac_interp_stack_config_add_creep_c

    subroutine yac_interp_stack_config_add_check_c( &
      interp_stack_config, constructor_key, do_search_key) &
      bind ( C, name='yac_interp_stack_config_add_check' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value     :: interp_stack_config
      character(kind=c_char) :: constructor_key(*)
      character(kind=c_char) :: do_search_key(*)
    end subroutine yac_interp_stack_config_add_check_c

    function yac_interp_stack_config_compare_c(a, b) &
      bind ( C, name='yac_interp_stack_config_compare' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: a
      type(c_ptr), value :: b

      integer(kind=c_int) :: yac_interp_stack_config_compare_c
    end function yac_interp_stack_config_compare_c

    function yac_interp_stack_config_generate_c(interp_stack_config) &
      bind ( C, name='yac_interp_stack_config_generate' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_stack_config

      ! struct interp_method **
      type(c_ptr) :: yac_interp_stack_config_generate_c
    end function yac_interp_stack_config_generate_c

  end interface

  !----------------------------------
  ! Handling of interpolation methods
  !----------------------------------

  interface

    function yac_interp_method_do_search_c(interp_method_stack, interp_grid) &
      bind ( C, name='yac_interp_method_do_search' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_method_stack
      type(c_ptr), value :: interp_grid

      ! struct yac_interp_weights *
      type(c_ptr) :: yac_interp_method_do_search_c
    end function yac_interp_method_do_search_c

    subroutine yac_interp_method_delete_c(interp_method_stack) &
      bind ( C, name='yac_interp_method_delete' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_method_stack
    end subroutine yac_interp_method_delete_c

    subroutine yac_interp_method_cleanup_c() &
      bind ( C, name='yac_interp_method_cleanup' )

    end subroutine yac_interp_method_cleanup_c

  end interface

  !----------------------------------
  ! Handling of collection selections
  !----------------------------------

  interface

    subroutine yac_collection_selection_delete_c(collection_selection) &
      bind ( C, name='yac_collection_selection_delete' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: collection_selection
    end subroutine yac_collection_selection_delete_c

  end interface

  !---------------------------------------------------
  ! Handling of interpolation generation configuration
  !---------------------------------------------------

  interface

    function yac_interpolation_gen_config_new_c() result(config) &
      bind(C, name='yac_interpolation_gen_config_new')

      use, intrinsic :: iso_c_binding

      type(c_ptr) :: config
    end function yac_interpolation_gen_config_new_c

    subroutine yac_interpolation_gen_config_delete_c(config) &
      bind(C, name='yac_interpolation_gen_config_delete')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: config
    end subroutine yac_interpolation_gen_config_delete_c

    function yac_interpolation_gen_config_copy_c(src) result(copy) &
      bind(C, name='yac_interpolation_gen_config_copy')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: src
      type(c_ptr) :: copy
    end function yac_interpolation_gen_config_copy_c

    subroutine yac_interpolation_gen_config_set_reorder_c(config, reorder) &
      bind(C, name='yac_interpolation_gen_config_set_reorder_f2c')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: config
      integer(kind=c_int), value :: reorder
    end subroutine yac_interpolation_gen_config_set_reorder_c

    subroutine yac_interpolation_gen_config_set_collection_size_c( &
      config, collection_size) &
      bind(C, name='yac_interpolation_gen_config_set_collection_size')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: config
      integer(kind=c_size_t), value :: collection_size
    end subroutine yac_interpolation_gen_config_set_collection_size_c

    subroutine yac_interpolation_gen_config_set_collection_selection_c(&
      config, collection_selection) &
      bind(C, name='yac_interpolation_gen_config_set_collection_selection')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: config
      type(c_ptr), value :: collection_selection
    end subroutine yac_interpolation_gen_config_set_collection_selection_c

    subroutine yac_interpolation_gen_config_set_frac_mask_fallback_value_c( &
      config, frac_mask_fallback_value) &
      bind(C, name='yac_interpolation_gen_config_set_frac_mask_fallback_value')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: config
      real(kind=c_double), value :: frac_mask_fallback_value
    end subroutine yac_interpolation_gen_config_set_frac_mask_fallback_value_c

    subroutine yac_interpolation_gen_config_set_scaling_factor_c( &
      config, scaling_factor) &
      bind(C, name='yac_interpolation_gen_config_set_scaling_factor')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: config
      real(kind=c_double), value :: scaling_factor
    end subroutine yac_interpolation_gen_config_set_scaling_factor_c

    subroutine yac_interpolation_gen_config_set_scaling_summand_c( &
      config, scaling_summand) &
      bind(C, name='yac_interpolation_gen_config_set_scaling_summand')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: config
      real(kind=c_double), value :: scaling_summand
    end subroutine yac_interpolation_gen_config_set_scaling_summand_c

    subroutine yac_interpolation_gen_config_set_yaxt_exchanger_name_c( &
      config, yaxt_exchanger_name) &
      bind(C, name='yac_interpolation_gen_config_set_yaxt_exchanger_name_f2c')

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: config
      character(kind=c_char) :: yaxt_exchanger_name(*)
    end subroutine yac_interpolation_gen_config_set_yaxt_exchanger_name_c

  end interface

  !----------------------------------
  ! Handling of interpolation weights
  !----------------------------------

  interface

    subroutine yac_interp_weights_delete_c(interp_weights) &
      bind ( C, name='yac_interp_weights_delete' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp_weights
    end subroutine yac_interp_weights_delete_c

    subroutine yac_interp_weights_write_to_file_c(interp_weights, &
                                                  filename,       &
                                                  src_grid_name,  &
                                                  tgt_grid_name,  &
                                                  src_grid_size,  &
                                                  tgt_grid_size,  &
                                                  on_existing)    &
      bind ( C, name='yac_interp_weights_write_to_file' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: interp_weights
      character(kind=c_char)        :: filename(*)
      character(kind=c_char)        :: src_grid_name(*)
      character(kind=c_char)        :: tgt_grid_name(*)
      integer(kind=c_size_t), value :: src_grid_size
      integer(kind=c_size_t), value :: tgt_grid_size
      integer(kind=c_int), value    :: on_existing
    end subroutine yac_interp_weights_write_to_file_c

    function yac_interp_weights_get_interpolation_c( &
      interp_weights, reorder, collection_size, frac_mask_fallback_value, &
      scaling_factor, scaling_summand, yaxt_exchanger_name, &
      is_source, is_target) &
      bind ( C, name='yac_interp_weights_get_interpolation_f2c' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: interp_weights
      integer(kind=c_int), value    :: reorder
      integer(kind=c_size_t), value :: collection_size
      real(kind=c_double), value    :: frac_mask_fallback_value
      real(kind=c_double), value    :: scaling_factor
      real(kind=c_double), value    :: scaling_summand
      character(kind=c_char)        :: yaxt_exchanger_name
      integer(kind=c_int), value    :: is_source
      integer(kind=c_int), value    :: is_target

      ! struct yac_interpolation *
      type(c_ptr) :: yac_interp_weights_get_interpolation_c
    end function yac_interp_weights_get_interpolation_c

    function yac_interp_weights_get_interpolation_ext_c( &
      interp_weights, interpolation_gen_config, is_source, is_target) &
      bind ( C, name='yac_interp_weights_get_interpolation_ext' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value            :: interp_weights
      type(c_ptr), value            :: interpolation_gen_config
      integer(kind=c_int), value    :: is_source
      integer(kind=c_int), value    :: is_target

      ! struct yac_interpolation *
      type(c_ptr) :: yac_interp_weights_get_interpolation_ext_c
    end function yac_interp_weights_get_interpolation_ext_c

  end interface

  !---------------------------
  ! Handling of interpolations
  !---------------------------

  interface

    subroutine yac_interpolation_delete_c(interp) &
      bind ( C, name='yac_interpolation_delete' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp
    end subroutine yac_interpolation_delete_c

    subroutine yac_interpolation_execute_c( &
      interp, src_fields, tgt_field) &
      bind ( C, name='yac_interpolation_execute' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp
      type(c_ptr), value :: src_fields
      type(c_ptr), value :: tgt_field
    end subroutine yac_interpolation_execute_c

    subroutine yac_interpolation_execute_frac_c( &
      interp, src_fields, src_frac_masks, tgt_field) &
      bind ( C, name='yac_interpolation_execute_frac' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp
      type(c_ptr), value :: src_fields
      type(c_ptr), value :: src_frac_masks
      type(c_ptr), value :: tgt_field
    end subroutine yac_interpolation_execute_frac_c

    subroutine yac_interpolation_execute_put_c(interp, src_fields) &
      bind ( C, name='yac_interpolation_execute_put' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp
      type(c_ptr), value :: src_fields
    end subroutine yac_interpolation_execute_put_c

    subroutine yac_interpolation_execute_put_frac_c( &
      interp, src_fields, src_frac_masks) &
      bind ( C, name='yac_interpolation_execute_put_frac' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp
      type(c_ptr), value :: src_fields
      type(c_ptr), value :: src_frac_masks
    end subroutine yac_interpolation_execute_put_frac_c

    subroutine yac_interpolation_execute_get_c(interp, tgt_field) &
      bind ( C, name='yac_interpolation_execute_get' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp
      type(c_ptr), value :: tgt_field
    end subroutine yac_interpolation_execute_get_c

    subroutine yac_interpolation_execute_get_async_c(interp, tgt_field) &
      bind ( C, name='yac_interpolation_execute_get_async' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp
      type(c_ptr), value :: tgt_field
    end subroutine yac_interpolation_execute_get_async_c

    function yac_interpolation_execute_put_test_c(interp) &
      bind ( C, name='yac_interpolation_execute_put_test' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp

      integer(kind=c_int) :: yac_interpolation_execute_put_test_c
    end function yac_interpolation_execute_put_test_c

    function yac_interpolation_execute_get_test_c(interp) &
      bind ( C, name='yac_interpolation_execute_get_test' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp

      integer(kind=c_int) :: yac_interpolation_execute_get_test_c
    end function yac_interpolation_execute_get_test_c

    subroutine yac_interpolation_execute_wait_c(interp) &
      bind ( C, name='yac_interpolation_execute_wait' )

      use, intrinsic :: iso_c_binding

      type(c_ptr), value :: interp
    end subroutine yac_interpolation_execute_wait_c

    function yac_interpolation_get_const_frac_mask_no_value_c() &
      bind ( C, name='yac_interpolation_get_const_frac_mask_no_value_c2f' )

      use, intrinsic :: iso_c_binding

      real(kind=c_double) :: &
        yac_interpolation_get_const_frac_mask_no_value_c
    end function yac_interpolation_get_const_frac_mask_no_value_c

    function yac_interpolation_get_const_frac_mask_undef_c() &
      bind ( C, name='yac_interpolation_get_const_frac_mask_undef_c2f' )

      use, intrinsic :: iso_c_binding

      real(kind=c_double) :: &
        yac_interpolation_get_const_frac_mask_undef_c
    end function yac_interpolation_get_const_frac_mask_undef_c

  end interface

  !--------------------
  ! Abort functionality
  !--------------------

  interface

     subroutine yac_abort_message_c ( text, file, line ) &
           bind ( c, name='yac_abort_message' )

       use, intrinsic :: iso_c_binding, only : c_int, c_char

       character ( kind=c_char ), dimension(*) :: text       !< [IN] error message
       character ( kind=c_char ), dimension(*) :: file       !< [IN] error message
       integer ( kind=c_int ), value           :: line       !< [IN] line number

     end subroutine yac_abort_message_c

  end interface

  !---------------------------------
  ! Setting of callback routines for
  ! check interpolation method
  !---------------------------------

  interface

     subroutine yac_interp_method_check_add_constructor_callback_c ( &
       constructor_callback, user_data, key ) &
       bind ( c, name='yac_interp_method_check_add_constructor_callback' )

       use, intrinsic :: iso_c_binding, only : c_funptr, c_ptr, c_char

       type(c_funptr), value                   :: constructor_callback
       type(c_ptr), value                      :: user_data
       character ( kind=c_char ), dimension(*) :: key

     end subroutine yac_interp_method_check_add_constructor_callback_c

     subroutine yac_interp_method_check_add_do_search_callback_c ( &
       do_search_callback, user_data, key ) &
       bind ( c, name='yac_interp_method_check_add_do_search_callback' )

       use, intrinsic :: iso_c_binding, only : c_funptr, c_ptr, c_char

       type(c_funptr), value                   :: do_search_callback
       type(c_ptr), value                      :: user_data
       character ( kind=c_char ), dimension(*) :: key

     end subroutine yac_interp_method_check_add_do_search_callback_c

  end interface

  !------------------------------------
  ! Setting of callback routines for
  ! region instrumentation
  !------------------------------------

  interface

     subroutine yac_instrument_set_callbacks_c ( &
       create_cb, start_cb, stop_cb, destroy_cb, user_data ) &
       bind ( c, name='yac_instrument_set_callbacks' )

       use, intrinsic :: iso_c_binding, only : c_funptr, c_ptr

       type(c_funptr), value :: create_cb  !< [IN] region create callback (may be c_null_funptr)
       type(c_funptr), value :: start_cb   !< [IN] region start callback (may be c_null_funptr)
       type(c_funptr), value :: stop_cb    !< [IN] region stop callback (may be c_null_funptr)
       type(c_funptr), value :: destroy_cb !< [IN] region destroy callback (may be c_null_funptr)
       type(c_ptr), value    :: user_data  !< [IN] user data passed to all callbacks

     end subroutine yac_instrument_set_callbacks_c

     subroutine yac_instrument_clear_callbacks_c () &
       bind ( c, name='yac_instrument_clear_callbacks' )
     end subroutine yac_instrument_clear_callbacks_c

  end interface

contains

  !----------------------------------
  ! Handling of collection selections
  !----------------------------------

  function yac_collection_selection_new_c(collection_size, &
                                          selection_indices)

    use, intrinsic :: iso_c_binding

    implicit none

    integer(kind=c_size_t), intent(in) :: collection_size
    integer(kind=c_size_t), target, optional, intent(in) :: selection_indices(*)
    type(c_ptr) :: yac_collection_selection_new_c

    interface
      function yac_collection_selection_new_c_(collection_size, &
                                               selection_indices) &
        bind ( C, name='yac_collection_selection_new' )

        use, intrinsic :: iso_c_binding

        integer(kind=c_size_t), value :: collection_size
        type(c_ptr), value            :: selection_indices

        type(c_ptr) :: yac_collection_selection_new_c_
      end function yac_collection_selection_new_c_
    end interface

    if (present(selection_indices)) then
      yac_collection_selection_new_c = &
        yac_collection_selection_new_c_( &
          collection_size, c_loc(selection_indices))
    else
      yac_collection_selection_new_c = &
        yac_collection_selection_new_c_( &
          collection_size, c_null_ptr)
    end if

  end function yac_collection_selection_new_c

  !----------------------------------
  ! Core version query
  !----------------------------------

  function yac_get_core_version_c () result (version_string)

    use, intrinsic :: iso_c_binding, only : c_ptr, c_char, &
        c_f_pointer, c_size_t

    implicit none

    interface
      function yac_get_core_version_c_ () &
        bind ( c, name='yac_get_core_version' )
        use, intrinsic :: iso_c_binding, only : c_ptr
        type(c_ptr) :: yac_get_core_version_c_
      end function yac_get_core_version_c_
    end interface

    interface
      function strlen_c(str_ptr) bind ( C, name = "strlen" ) result(len)
        use, intrinsic :: iso_c_binding
        type(c_ptr), value      :: str_ptr
        integer(kind=c_size_t)  :: len
      end function strlen_c
    end interface

    type(c_ptr)                    :: c_string_ptr
    character(len=:), allocatable  :: version_string
    character(kind=c_char), dimension(:), pointer :: chars
    integer(kind=c_size_t)         :: i, slen

    c_string_ptr = yac_get_core_version_c_()
    slen = strlen_c(c_string_ptr)
    call c_f_pointer(c_string_ptr, chars, [ slen ])
    allocate(character(len=slen) :: version_string)
    do i = 1, slen
      version_string(i:i) = chars(i)
    end do

  end function yac_get_core_version_c

  !----------------------------------
  ! IO configuration query
  !----------------------------------

  !> Determines the processes that do the file io
  !!
  !! The io processes are configured through the environment; by default all
  !! processes of `comm` do io.
  !!
  !! \remark `io_ranks` has the lower bound 0, because `io_rank_idx` counts
  !!         the positions within it the way the C interface does
  subroutine yac_get_io_ranks_c(comm, io_rank_idx, io_ranks)

    use, intrinsic :: iso_c_binding, only : c_int, c_ptr, c_f_pointer

    implicit none

    integer, intent(in)  :: comm         !< [IN]  communicator
    integer, intent(out) :: io_rank_idx  !< [OUT] position of the local rank
                                         !!       in `io_ranks`, or -1 if the
                                         !!       local rank performs no io
    integer, allocatable, intent(out) :: io_ranks(:) !< [OUT] ranks that perform io,
                                                     !!       in ascending
                                                     !!       order

    interface
      subroutine yac_get_io_ranks_c_( &
        comm, io_rank_idx, io_ranks, num_io_ranks) &
        bind ( c, name='yac_get_io_ranks_f2c' )

        use, intrinsic :: iso_c_binding, only : c_int, c_ptr
        import :: YAC_MPI_FINT_KIND

        integer(kind=YAC_MPI_FINT_KIND), value :: comm
        integer(kind=c_int), intent(out)       :: io_rank_idx
        ! int *
        type(c_ptr), intent(out)               :: io_ranks
        integer(kind=c_int), intent(out)       :: num_io_ranks
      end subroutine yac_get_io_ranks_c_
    end interface

    interface
      subroutine free_c(ptr) bind ( c, name='free' )
        use, intrinsic :: iso_c_binding, only : c_ptr
        type(c_ptr), value :: ptr
      end subroutine free_c
    end interface

    integer(kind=c_int)          :: io_rank_idx_c, num_io_ranks_c
    type(c_ptr)                  :: io_ranks_c_ptr
    integer(kind=c_int), pointer :: io_ranks_c(:)

    call yac_get_io_ranks_c_( &
      int(comm, YAC_MPI_FINT_KIND), io_rank_idx_c, io_ranks_c_ptr, &
      num_io_ranks_c)

    call c_f_pointer(io_ranks_c_ptr, io_ranks_c, [int(num_io_ranks_c)])

    io_rank_idx = int(io_rank_idx_c)
    allocate(io_ranks(0:int(num_io_ranks_c) - 1))
    io_ranks = int(io_ranks_c)

    call free_c(io_ranks_c_ptr)

  end subroutine yac_get_io_ranks_c

  !----------------------------------------
  ! Instrumentation region name query
  !----------------------------------------

  function yac_instrument_region_name_c (id) result (region_name)

    use, intrinsic :: iso_c_binding, only : c_int, c_ptr, c_char, &
        c_f_pointer, c_size_t

    implicit none

    integer(kind=c_int), value :: id !< [IN] instrumentation region ID

    interface
      function yac_instrument_region_name_c_ (id) &
        bind ( c, name='yac_instrument_region_name_f2c' ) &
        result(region_name)
        use, intrinsic :: iso_c_binding, only : c_int, c_ptr
        integer(kind=c_int), value :: id
        type(c_ptr) :: region_name
      end function yac_instrument_region_name_c_
    end interface

    interface
      function strlen_c(str_ptr) bind ( C, name = "strlen" ) result(len)
        use, intrinsic :: iso_c_binding
        type(c_ptr), value      :: str_ptr
        integer(kind=c_size_t)  :: len
      end function strlen_c
    end interface

    type(c_ptr)                    :: c_string_ptr
    character(len=:), allocatable  :: region_name
    character(kind=c_char), dimension(:), pointer :: chars
    integer(kind=c_size_t)         :: i, slen

    c_string_ptr = yac_instrument_region_name_c_(id)
    slen = strlen_c(c_string_ptr)
    call c_f_pointer(c_string_ptr, chars, [ slen ])
    allocate(character(len=slen) :: region_name)
    do i = 1, slen
      region_name(i:i) = chars(i)
    end do

  end function yac_instrument_region_name_c

end module yac_core
