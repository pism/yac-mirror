subroutine def_point_mask ( point_id,   &
     nbr_points, &
     point_mask, &
     mask_id )

  integer, intent(in)  :: point_id
  integer, intent(in)  :: nbr_points
  logical, intent(in)  :: point_mask(nbr_points)
  integer, intent(out) :: mask_id

  pptr => points(point_id)

  pptr%nbr_points = nbr_points

  if ( pptr%nbr_points /= nbr_points ) then
     print *, 'Number of points does not match with number of points declared.'
  endif

  do mask_id_= 1, nbr_masks
     if ( .not. masks(mask_id)%l_mask_status ) exit
  enddo

  allocate(masks(mask_id)%point_mask(nbr_cells))

  masks(mask_id)%grid_id       = pptr%grid_id
  masks(mask_id)%point_id      = point_id
  masks(mask_id)%point_mask(:) = point_mask(:)

end subroutine def_point_mask
