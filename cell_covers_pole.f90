function cell_covers_pole (nbr_corners, corners_x, corners_y)

  use coupham_structs, only : wp

  !-----------------------------------------------------------------------
  !
  !  Detect elements that contain the pole
  !
  !  1st: Take differences of latitudes for each pair of
  !       corner points that is connected by an edge of the element
  !  2nd: A pole is included if each difference has the same sign.
  !
  !  The element numbers of elements containing the pole point are
  !  stored in array pole_array.
  !
  !-----------------------------------------------------------------------

  integer, intent(in)  :: nbr_corners
  real(wp), intent(in) :: corners_x(nbr_corners)
  real(wp), intent(in) :: corners_y(nbr_corners)

  logical :: cell_covers_pole
  real(wp):: angle

  integer :: sense, edge

  ! test if any corner is directly on the pole

  if ( any(abs(corners_y) == 90.0) ) then
     cell_covers_pole = .true.
     return
  endif

  sense = 0

  ! for all edges

  do edge = 1, nbr_corners - 1
     angle = corners_x(edge+1) - corners_x(edge)
     sense = sense + sign(1.0_wp,mod(angle-180.0_wp,360.0_wp)+180.0_wp)
  enddo

  angle = corners_x(1) - corners_x(nbr_corners)
  sense = sense + sign(1.0_wp,mod(angle-180.0_wp,360.0_wp)+180.0_wp)

  cell_covers_pole = abs(sense) == nbr_corners

end function cell_covers_pole



