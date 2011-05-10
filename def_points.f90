
subroutine def_points_real ( grid_id,       &
                             nbr_points,    &
                             location,      &
                             x_points_real, &
                             y_points_real, &
                             point_id )

  use mo_interfaces, dummy => def_points_real

  integer, intent(in) :: grid_id
  integer, intent(in) :: nbr_points
  integer, intent(in) :: location

  real, intent(in)    :: x_points_real(nbr_points)
  real, intent(in)    :: y_points_real(nbr_points)

  integer, intent(in) :: point_id

  double precision    ::  x_points(nbr_points)
  double precision    ::  y_points(nbr_points)

  x_points(:) = dble(x_points_real(:))
  y_points(:) = dble(y_points_real(:))

  call def_points  ( grid_id,    &
                     nbr_points, &
                     location,   &
                     x_points,   &
                     y_points,   &
                     point_id )  

end subroutine def_points_real

subroutine def_points_dble ( grid_id,    &
                             nbr_points, &
                             location,   &
                             x_points,   &
                             y_points,   &
                             point_id )

  use mo_interfaces, dummy => def_points_dble

  integer, intent(in)          :: grid_id
  integer, intent(in)          :: nbr_points
  integer, intent(in)          :: location

  double precision, intent(in) :: x_points(nbr_points)
  double precision, intent(in) :: y_points(nbr_points)

  integer, intent(in)          :: point_id

  call def_points  ( grid_id,    &
                     nbr_points, &
                     location,   &
                     x_points,   &
                     y_points,   &
                     point_id )  

end subroutine def_points_dble

