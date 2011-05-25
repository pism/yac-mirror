#include "test_macros.inc"

program test_def_points

  use utest
  use mo_finterface, only : cham_fdef_points

  implicit none

  integer :: grid_id
  integer :: point_id
  integer :: location

  integer, parameter :: nbr_points = 5

#ifdef __use_REAL
  real :: x_points(nbr_points)
  real :: y_points(nbr_points)
#else
  double precision :: x_points(nbr_points)
  double precision :: y_points(nbr_points)
#endif

  integer  :: i
  logical  :: result

  call start_test("def_points")

  location = 0

  do i = 1, nbr_points
      x_points(i) = 170.0 + float(i)
      y_points(i) =  10.0 + float(i)
  enddo

  grid_id  = 1
  point_id = 99

  call cham_fdef_points ( grid_id,    &
                          nbr_points, &
                          location,   &
                          x_points,   &
                          y_points,   &
                          point_id )
  
  result = point_id == 1

  call test ( result )

  call stop_test

  print *, ' def_points returned point_id ', point_id

end program test_def_points
