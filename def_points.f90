subroutine def_points ( grid_id,    &
                        nbr_points, &
                        location,   &
                        x_points,   &
                        y_points,   &
                        point_id )

   integer, intent(in)  :: grid_id
   integer, intent(in)  :: nbr_points
   integer, intent(in)  :: location             ! location [center, vertex, edge]

   real(wp), intent(in) :: x_points(nbr_points) ! longitudes
   real(wp), intent(in) :: y_points(nbr_points) ! latitudes

   integer, intent(out) :: point_id

   do point_id_= 1, nbr_points
     if ( .not. points(point_id)%l_point_status ) exit
   enddo

   pptr => points(point_id)

   pptr%grid_id    = grid_id
   pptr%nbr_points = nbr_points
   pptr%location   = location

   allocate(pptr%x_points(nbr_points), &
            pptr%y_points(nbr_points))

   pptr%x_points = x_points
   pptr%y_points = y_points

end subroutine def_points
