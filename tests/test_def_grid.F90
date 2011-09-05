#include "test_macros.inc"

program test_def_grid

  use utest
  use mo_finterface, only : yac_fdef_comp, yac_fdef_grid

  implicit none

  integer :: comp_id
  integer :: grid_id

  integer, parameter :: ndim = 3

  character(len=12) :: comp_name
  character(len=12) :: grid_name

  logical  :: result

  call start_test("def_grid")

  grid_id = -99

  comp_name = 'test_comp'

  call yac_fdef_comp ( comp_name, comp_id )

#ifdef VERBOSE
  print *, ' def_comp returned comp_id ', comp_id
#endif

  grid_name = 'Test_Grid'

  call yac_fdef_grid ( comp_id,    &
                       grid_name,  &
                       grid_id )

  result = ( grid_id /= -99 )

  call test ( result )

#ifdef VERBOSE
  print *, ' def_grid returned grid_id ', grid_id
#endif

  call yac_fdef_grid ( comp_id,    &
                       grid_name,  &
                       grid_id )

  result = ( grid_id /= -99 )

  call test ( result )

#ifdef VERBOSE
  print *, ' def_grid returned grid_id ', grid_id
#endif

  call stop_test

  call exit_tests

end program test_def_grid
