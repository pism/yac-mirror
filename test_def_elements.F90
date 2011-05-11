#include "test_macros.inc"

program test_def_elements

  use utest
  use mo_finterface, only : fdef_elements

  implicit none

  integer :: grid_id

  integer, parameter :: nbr_vertices = 5
  integer, parameter :: nbr_cells    = 20

#ifdef __use_REAL
  real :: x_vertices(nbr_vertices)
  real :: y_vertices(nbr_vertices)
#else
  double precision :: x_vertices(nbr_vertices)
  double precision :: y_vertices(nbr_vertices)
#endif

  integer  :: vertex_to_cell(nbr_cells,nbr_vertices)

  integer  :: i, j
  logical  :: result

  call start_test("fdef_elements")

  grid_id = 1

  do i = 1, nbr_vertices
      x_vertices(i) = 170.0
      y_vertices(i) = -80.0
  enddo

  do j = 1, nbr_vertices
     do i = 1, nbr_cells
         vertex_to_cell(i,j) = 1
     enddo
  enddo

  call fdef_elements ( grid_id,      &
                       nbr_vertices, &
                       nbr_cells,    &
                       x_vertices,   &
                       y_vertices,   &
                       vertex_to_cell )
  
  result = grid_id == 1

  call test ( result )

  call stop_test

  print *, ' fdef_elements returned grid_id ', grid_id

end program test_def_elements
