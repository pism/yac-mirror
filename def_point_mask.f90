
subroutine fdef_point_lmask ( grid_id,     &
                              nbr_points,  &
                              point_lmask, &
                              mask_id )

  use mo_interface, dummy => fdef_point_lmask

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_points
  logical, intent(in)  :: point_lmask(nbr_points)
  integer, intent(out) :: mask_id

  integer :: i
  integer :: point_mask(nbr_points)

  do i = 1, nbr_points
     if ( point_lmask(i) ) then
        point_mask(i) = 1
     else
        point_mask(i) = 0
     endif
  enddo

  call cdef_point_mask ( grid_id,    &
                         nbr_points, &
                         point_mask, &
                         mask_id )  

end subroutine fdef_lpoint_mask

subroutine fdef_point_imask ( grid_id,     &
                              nbr_points,  &
                              point_imask, &
                              mask_id )

  use mo_interface, dummy => fdef_point_imask

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_points
  logical, intent(in)  :: point_imask(nbr_points)
  integer, intent(out) :: mask_id

  call cdef_point_mask ( grid_id,     &
                         nbr_points,  &
                         point_imask, &
                         mask_id )  

end subroutine fdef_ipoint_mask
