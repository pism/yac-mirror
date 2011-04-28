subroutine def_grid ( comp_id,    &
                      ndim,       &
                      grid_shape, &
                      grid_id )

  implicit none

  integer, intent(in)  :: comp_id            !<  component id
  integer, intent(in)  :: ndim               !<  dimensions of the grid array
  integer, intent(in)  :: grid_shape(2,ndim) !<  shape of index array

  integer, intent(out) :: grid_id            !<  grid ID

  type(t_grid), pointer :: gptr

  ! -------------------------------------------------------------------
  ! Initialise variables
  ! -------------------------------------------------------------------

  ! -------------------------------------------------------------------
  ! Initialise grid
  ! -------------------------------------------------------------------

  do grid_id = 1, nbr_grids
     if ( .not. grids(grid_id)%l_grid_status ) exit
  enddo

  if ( grid_id > nbr_grids ) then
     write ( * , * ) 'number of requested grids exceeds maximum of ', nbr_grids
  endif

  gptr => grids(grid_id)

  ! -------------------------------------------------------------------
  ! Store grid parameters and global index list
  ! -------------------------------------------------------------------

  gptr%comp_id       = comp_id
  gptr%l_grid_status = .true.

  gptr%ndim          = ndim

  allocate(gptr%grid_shape(2,ndim))
  gptr%grid_shape    = grid_shape

  nbr_active_grids = nbr_active_grids + 1

end subroutine def_grid
