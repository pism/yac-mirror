#include "test_macros.inc"

program test_def_elements

  use utest
  use mo_finterface, only : cham_fdef_comp, cham_fdef_grid, cham_fdef_elements, CHAM_UNSTRUCT

  implicit none

  integer, parameter :: ndim = 2
  integer, parameter :: nbr_vertices = 5
  integer, parameter :: nbr_cells    = 20

  integer :: grid_id
  integer :: comp_id
  integer :: grid_shape(2,ndim)
  integer :: grid_type

  character(len=12)  :: test_name

#ifdef __use_REAL
  real :: x_vertices(nbr_vertices)
  real :: y_vertices(nbr_vertices)
#else
  double precision :: x_vertices(nbr_vertices)
  double precision :: y_vertices(nbr_vertices)
#endif

  integer  :: cell_to_vertex(nbr_cells,nbr_vertices)
  integer  :: nbr_vertices_per_cell(nbr_cells)

  integer  :: i, j
  logical  :: result

  call start_test("cham_fdef_elements")

  comp_id = -99
  grid_id = -99

  grid_type = CHAM_UNSTRUCT

  test_name = 'dummy'

  nbr_vertices_per_cell(:) = 4

  do i = 1, nbr_vertices
      x_vertices(i) = 170.0
      y_vertices(i) = -80.0
  enddo

  do j = 1, nbr_vertices
     do i = 1, nbr_cells
         cell_to_vertex(i,j) = 1
     enddo
  enddo

  !
  ! Get a comp_id
  !
  call cham_fdef_comp ( test_name, comp_id )
  
  !
  ! Get a grid_id
  !
  grid_shape(1,:) = 1
  grid_shape(2,:) = 10

  call cham_fdef_grid ( comp_id,    &
                        grid_type,  &
                        test_name,  &
                        ndim,       &
                        grid_shape, &
                        grid_id )

  result = grid_id /= -99

  call test ( result )

  print *, ' cham_fdef_elements works with grid_id ', grid_id

  call cham_fdef_elements ( grid_id,               &
                            nbr_vertices,          &
                            nbr_cells,             &
                            nbr_vertices_per_cell, &
                            x_vertices,            &
                            y_vertices,            &
                            cell_to_vertex )

  ! perform another reasonable test for def_elements

  ! result = grid_id /= -99
  
  ! call test ( result )

  call stop_test

  print *, ' cham_fdef_elements worked with grid_id ', grid_id

end program test_def_elements
