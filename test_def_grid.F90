#include "test_macros.inc"

program test_def_grid

  use utest
  use mo_finterface, only : cham_fdef_comp, cham_fdef_grid, CHAM_UNSTRUCT

  implicit none

  integer :: comp_id
  integer :: grid_id

  integer, parameter :: ndim = 3

  character(len=12) :: comp_name
  character(len=12) :: grid_name

  integer  :: grid_type
  logical  :: result

  call start_test("def_grid")

  grid_id = -99

  comp_name = 'test_comp'

  call cham_fdef_comp ( comp_name, comp_id )
 
  grid_type = CHAM_UNSTRUCT
  grid_name = 'Test_Grid'

  call cham_fdef_grid ( comp_id,    &
                        grid_type,  &
                        grid_name,  &
                        grid_id )
  
  result = ( grid_id /= -99 )

  call test ( result )

  print *, ' def_grid returned grid_id ', grid_id

  call cham_fdef_grid ( comp_id,    &
                        grid_type,  &
                        grid_name,  &
                        grid_id )
  
  result = ( grid_id /= -99 )

  call test ( result )

  print *, ' def_grid returned grid_id ', grid_id

  call stop_test

end program test_def_grid
