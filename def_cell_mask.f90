
subroutine fdef_cell_lmask ( grid_id,    &
                             nbr_cells,  &
                             cell_lmask, &
                             mask_id )

  use mo_interface, dummy => fdef_cell_lmask

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_cells
  logical, intent(in)  :: cell_lmask(nbr_cells)
  integer, intent(out) :: mask_id

  integer :: i
  integer :: cell_mask(nbr_cells)

  do i = 1, nbr_cells
     if ( cell_lmask(i) ) then
         cell_mask(i) = 1
     else
         cell_mask(i) = 0
     endif
  enddo

  call cdef_cell_mask ( grid_id,    &
                        nbr_cells,  &
                        cell_mask,  &
                        mask_id )  

end subroutine fdef_lcell_mask

subroutine fdef_cell_imask ( grid_id,    &
                             nbr_cells,  &
                             cell_imask, &
                             mask_id )

  use mo_interface, dummy => fdef_cell_imask

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_cells
  logical, intent(in)  :: cell_imask(nbr_cells)
  integer, intent(out) :: mask_id

  call cdef_cell_mask ( grid_id,     &
                        nbr_cells,   &
                        cell_imask,  &
                        mask_id )  

end subroutine fdef_icell_mask
