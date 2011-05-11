subroutine fdef_point_connectivity ( point_id,            &
                                     nbr_points,          &
                                     nbr_connections,     &
                                     nbr_entries,         &
                                     point_connectivity )

  implicit none

  ! Store the connectivity between points
  !
  ! In general, different points can be connected
  ! to different numbers of neighbouring points
  ! This will help to construct the OASIS4 method grid in case where
  ! points are located on points rather than centers of an element.

  integer, intent (in) :: point_id
  integer, intent (in) :: nbr_points
  integer, intent (in) :: nbr_connections(nbr_points) ! number of connections for each point
  integer, intent (in) :: nbr_entries
  integer, intent (in) :: point_connectivity(nbr_entries)

  call cdef_point_connectivity ( point_id,            &
                                 nbr_points,          &
                                 nbr_connections,     &
                                 nbr_entries,         &
                                 point_connectivity )

end subroutine def_point_connectivity
