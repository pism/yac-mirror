#include "test_macros.inc"

program test_def_grid

  use utest
  use mo_finterface, only : fdef_grid

  implicit none

  integer :: comp_id
  integer :: grid_id

  integer, parameter :: ndim = 3

  integer  :: grid_shape(2, ndim)
  logical  :: result

  call start_test("def_grid")

  comp_id = 1
  grid_id = 99

  grid_shape(1,:) = 1
  grid_shape(2,:) = 10

  call fdef_grid ( comp_id,    &
                   ndim,       &
                   grid_shape, &
                   grid_id )
  
  result = ( grid_id == 1 )

  call test ( result )

  call stop_test

  print *, ' def_grid returned grid_id ', grid_id

end program test_def_grid
