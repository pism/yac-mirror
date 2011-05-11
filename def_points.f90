
subroutine fdef_points_real ( grid_id,       &
                              nbr_points,    &
                              location,      &
                              x_points_real, &
                              y_points_real, &
                              point_id )

  use mo_interface, dummy => fdef_points_real

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_points
  integer, intent(in)  :: location

  real, intent(in)     :: x_points_real(nbr_points)
  real, intent(in)     :: y_points_real(nbr_points)

  integer, intent(out) :: point_id

  double precision    ::  x_points(nbr_points)
  double precision    ::  y_points(nbr_points)

  x_points(:) = dble(x_points_real(:))
  y_points(:) = dble(y_points_real(:))

  call cdef_points  ( grid_id,    &
                      nbr_points, &
                      location,   &
                      x_points,   &
                      y_points,   &
                      point_id )  

end subroutine fdef_points_real

subroutine fdef_points_dble ( grid_id,    &
                              nbr_points, &
                              location,   &
                              x_points,   &
                              y_points,   &
                              point_id )

  use mo_interface, dummy => fdef_points_dble

  integer, intent(in)           :: grid_id
  integer, intent(in)           :: nbr_points
  integer, intent(in)           :: location

  double precision, intent(in)  :: x_points(nbr_points)
  double precision, intent(in)  :: y_points(nbr_points)

  integer, intent(out)          :: point_id

  call cdef_points  ( grid_id,    &
                      nbr_points, &
                      location,   &
                      x_points,   &
                      y_points,   &
                      point_id )  

end subroutine fdef_points_dble

