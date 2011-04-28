subroutine def_point_connectivity ( point_id,            &
                                    nbr_points,          &
                                    nbr_connections,     &
                                    nbr_entries,         &
                                    point_connectivity )

  implicit none

  ! Store the connectivity between vertices
  !
  ! In general, different vertices can be connected
  ! to different numbers of neighbouring vertices
  ! This will help to construct the OASIS4 method grid in case where
  ! points are located on vertices rather than centers of an element.

  integer, intent (in) :: point_id
  integer, intent (in) :: nbr_points
  integer, intent (in) :: nbr_connections(nbr_points) ! number of connections for each vertex
  integer, intent (in) :: nbr_entries
  integer, intent (in) :: point_connectivity(nbr_entries)

  pptr => points(point_id)

  if ( nbr_points /= pptr%nbr_points ) then
    print *, 'Number of points does not match with def_points call for point_id ', point_id
  endif

  allocate(pptr%nbr_connections(nbr_points))

  pptr%nbr_connections(:) = nbr_connections(:)

  allocate(pptr%point_connectivity(nbr_entries))

  pptr%point_connectivity(:) = point_connectivity(:)

end subroutine def_point_connectivity
