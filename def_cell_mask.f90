subroutine def_cell_mask ( grid_id,   &
                           nbr_cells, &
                           cell_mask, &
                           mask_id )

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_cells
  logical, intent(in)  :: cell_mask(nbr_cells)
  integer, intent(out) :: mask_id

  gptr => grids(grid_id)

  if ( gptr%nbr_cells /= nbr_cells ) then
     print *, 'Number of cells does not match with number of cells declared.'
  endif

  do mask_id_= 1, nbr_masks
     if ( .not. masks(mask_id)%l_mask_status ) exit
  enddo

  allocate(masks(mask_id)%cell_mask(nbr_cells))

  masks(mask_id)%grid_id      = grid_id
  masks(mask_id)%point_id     = -1
  masks(mask_id)%cell_mask(:) = cell_mask(:)

end subroutine def_cell_mask
