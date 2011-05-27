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
  integer  :: grid_shape(2, ndim)
  logical  :: result

  call start_test("def_grid")

  comp_id = -99
  grid_id = -99

  comp_name = 'test_comp'

  call cham_fdef_comp ( comp_name, comp_id )
 
  print *, ' def_comp returned comp_id ', comp_id
  call flush()

  grid_type = CHAM_UNSTRUCT
  grid_shape(1,:) = 1
  grid_shape(2,:) = 10
  grid_name = 'Test_Grid'

  call cham_fdef_grid ( comp_id,    &
                        grid_type,  &
                        grid_name,  &
                        ndim,       &
                        grid_shape, &
                        grid_id )
  
  result = ( grid_id /= -99 )

  call test ( result )

  print *, ' def_grid returned grid_id ', grid_id

!!$  call cham_fdef_grid ( comp_id,    &
!!$                        grid_type,  &
!!$                        grid_name,  &
!!$                        ndim,       &
!!$                        grid_shape, &
!!$                        grid_id )
!!$  
!!$  result = ( grid_id /= -99 )
!!$
!!$  call test ( result )

  print *, ' def_grid returned grid_id ', grid_id

  call stop_test

end program test_def_grid
