
subroutine fdef_grid ( comp_id,    &
                       ndim,       &
                       grid_shape, &
                       grid_id )

  use mo_interface, dummy => fdef_grid

  integer, intent(in)  :: comp_id
  integer, intent(in)  :: ndim
  integer, intent(in)  :: grid_shape(2,ndim)
  integer, intent(out) :: grid_id

  call cdef_grid ( comp_id,    &
                   ndim,       &
                   grid_shape, &
                   grid_id )  

end subroutine fdef_grid
