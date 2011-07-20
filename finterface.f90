!>
!! Implementation of the cham Fortran user interface
!!
!! @file finterface.f90
!!
!! @par Copyright
!!
!! 2010-20011 by DKRZ and MPI-M
!!
!! @par Warranty
!!
!! This code has been tested up to a certain level. Defects and weaknesses,
!! which may be included in the code, do not establish any warranties by the
!! authors. The authors do not make any warranty, express or implied, or assume any
!! liability or responsibility for the use, acquisition or application of this
!! software.
!!
!! @par Fortran User API
!!
!! - cham_fdef_comp
!! - cham_fdef_grid
!! - cham_fdef_points
!! - cham_fdef_elements
!! - cham_fdef_cell_mask
!! - cham_fdef_point_mask
!! - cham_fdef_point_connectivity
!!
!! For a detailed description of the interface please see mo_interface.f90
!!
!<
!
! -------------------------- init -------------------------------------

subroutine cham_finit ( )

  use mo_finterface, dummy => cham_finit

  call cham_cinit ( )

end subroutine cham_finit

! -------------------------- final -------------------------------------

subroutine cham_ffinalize ( )

  use mo_finterface, dummy => cham_ffinalize

  call cham_cfinalize ( )

end subroutine cham_ffinalize

! -------------------------- search -------------------------------------

subroutine cham_fsearch ( )

  use mo_finterface, dummy => cham_fsearch

  call cham_csearch ( )

end subroutine cham_fsearch

! ------------------------ def_comp ------------------------------------

subroutine cham_fdef_comp ( comp_name, comp_id )

  use mo_finterface, dummy => cham_fdef_comp

  character(len=*), intent(in) :: comp_name  !< [IN]  grid type
  integer, intent(out)         :: comp_id    !< [OUT] component identifier

  call cham_cdef_comp ( comp_name, comp_id )

end subroutine cham_fdef_comp

! ------------------------ def_grid ------------------------------------

subroutine cham_fdef_grid ( comp_id,    &
                            grid_name,  &
                            grid_id )

  use mo_finterface, dummy => cham_fdef_grid

  integer, intent(in)  :: comp_id
  character(len=*), intent(in) :: grid_name
  integer, intent(out) :: grid_id

  call cham_cdef_grid ( comp_id,    &
                        grid_name,  &
                        grid_id )

end subroutine cham_fdef_grid

! ------------------------- def_points ----------------------------------

subroutine cham_fdef_points_reg2d_r4 ( grid_id,       &
                                       nbr_points,    &
                                       location,      &
                                       x_points_real, &
                                       y_points_real, &
                                       point_id )

  use mo_finterface, dummy => cham_fdef_points_reg2d_r4

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_points(2)
  integer, intent(in)  :: location

  real, intent(in)     :: x_points_real(nbr_points(1))
  real, intent(in)     :: y_points_real(nbr_points(2))

  integer, intent(out) :: point_id

  double precision    ::  x_points(nbr_points(1))
  double precision    ::  y_points(nbr_points(2))

  x_points(:) = dble(x_points_real(:))
  y_points(:) = dble(y_points_real(:))

  call cham_cdef_points_reg2d ( grid_id,    &
                               nbr_points, &
                               location,   &
                               x_points,   &
                               y_points,   &
                               point_id )

end subroutine cham_fdef_points_reg2d_r4

subroutine cham_fdef_points_reg2d_r8 ( grid_id,    &
                                       nbr_points, &
                                       location,   &
                                       x_points,   &
                                       y_points,   &
                                       point_id )

  use mo_finterface, dummy => cham_fdef_points_reg2d_r8

  integer, intent(in)           :: grid_id
  integer, intent(in)           :: nbr_points(2)
  integer, intent(in)           :: location

  double precision, intent(in)  :: x_points(nbr_points(1))
  double precision, intent(in)  :: y_points(nbr_points(2))

  integer, intent(out)          :: point_id

  call cham_cdef_points_reg2d ( grid_id,    &
                                nbr_points, &
                                location,   &
                                x_points,   &
                                y_points,   &
                                point_id )

end subroutine cham_fdef_points_reg2d_r8


subroutine cham_fdef_points_unstruct_r4 ( grid_id,       &
                                          nbr_points,    &
                                          location,      &
                                          x_points_real, &
                                          y_points_real, &
                                          point_id )

  use mo_finterface, dummy => cham_fdef_points_unstruct_r4

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_points
  integer, intent(in)  :: location

  real, intent(in)     :: x_points_real(nbr_points)
  real, intent(in)     :: y_points_real(nbr_points)

  integer, intent(out) :: point_id

  double precision    ::  x_points(nbr_points)
  double precision    ::  y_points(nbr_points)

  x_points(:) = dble(x_points_real(:))
  y_points(:) = dble(y_points_real(:))

  call cham_cdef_points_unstruct ( grid_id,    &
                                   nbr_points, &
                                   location,   &
                                   x_points,   &
                                   y_points,   &
                                   point_id )

end subroutine cham_fdef_points_unstruct_r4

subroutine cham_fdef_points_unstruct_r8 ( grid_id,    &
                                          nbr_points, &
                                          location,   &
                                          x_points,   &
                                          y_points,   &
                                          point_id )

  use mo_finterface, dummy => cham_fdef_points_unstruct_r8

  integer, intent(in)           :: grid_id
  integer, intent(in)           :: nbr_points
  integer, intent(in)           :: location

  double precision, intent(in)  :: x_points(nbr_points)
  double precision, intent(in)  :: y_points(nbr_points)

  integer, intent(out)          :: point_id

  call cham_cdef_points_unstruct  ( grid_id,    &
                                    nbr_points, &
                                    location,   &
                                    x_points,   &
                                    y_points,   &
                                    point_id )

end subroutine cham_fdef_points_unstruct_r8

! ------------------------- def_elements -------------------------------

subroutine cham_fdef_elements_unstruct_r4 ( grid_id,               &
                                            nbr_vertices,          &
                                            nbr_cells,             &
                                            nbr_vertices_per_cell, &
                                            x_vertices_real,       &
                                            y_vertices_real,       &
                                            cell_to_vertex )

  use mo_finterface, dummy => cham_fdef_elements_unstruct_r4

  integer, intent(in) :: grid_id
  integer, intent(in) :: nbr_vertices
  integer, intent(in) :: nbr_cells
  integer, intent(in) :: nbr_vertices_per_cell(nbr_cells)

  real, intent(in)    :: x_vertices_real(nbr_vertices)
  real, intent(in)    :: y_vertices_real(nbr_vertices)

  integer, intent(in) :: cell_to_vertex(nbr_cells,nbr_vertices)

  double precision    ::  x_vertices(nbr_vertices)
  double precision    ::  y_vertices(nbr_vertices)

  x_vertices(:) = dble(x_vertices_real(:))
  y_vertices(:) = dble(y_vertices_real(:))

  call cham_cdef_elements_unstruct  ( grid_id,               &
                                      nbr_vertices,          &
                                      nbr_cells,             &
                                      nbr_vertices_per_cell, &
                                      x_vertices,            &
                                      y_vertices,            &
                                      cell_to_vertex )

end subroutine cham_fdef_elements_unstruct_r4

subroutine cham_fdef_elements_unstruct_r8 ( grid_id,               &
                                            nbr_vertices,          &
                                            nbr_cells,             &
                                            nbr_vertices_per_cell, &
                                            x_vertices,            &
                                            y_vertices,            &
                                            cell_to_vertex )

  use mo_finterface, dummy => cham_fdef_elements_unstruct_r8

  integer, intent(in)          :: grid_id
  integer, intent(in)          :: nbr_vertices
  integer, intent(in)          :: nbr_cells
  integer, intent(in)          :: nbr_vertices_per_cell(nbr_cells)

  double precision, intent(in) :: x_vertices(nbr_vertices)
  double precision, intent(in) :: y_vertices(nbr_vertices)

  integer, intent(in)          :: cell_to_vertex(nbr_cells,nbr_vertices)

  call cham_cdef_elements_unstruct  ( grid_id,               &
                                      nbr_vertices,          &
                                      nbr_cells,             &
                                      nbr_vertices_per_cell, &
                                      x_vertices,            &
                                      y_vertices,            &
                                      cell_to_vertex )

end subroutine cham_fdef_elements_unstruct_r8

subroutine cham_fdef_elements_reg2d_r4 ( grid_id,               &
                                           nbr_vertices,          &
                                           cyclic,                &
                                           x_vertices_real,       &
                                           y_vertices_real )

  use mo_finterface, dummy => cham_fdef_elements_reg2d_r4

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_vertices(2)
  integer, intent(in)  :: cyclic(2)

  real, intent(in)     :: x_vertices_real(nbr_vertices(1))
  real, intent(in)     :: y_vertices_real(nbr_vertices(2))

  double precision    ::  x_vertices(nbr_vertices(1))
  double precision    ::  y_vertices(nbr_vertices(1))

  x_vertices(:) = dble(x_vertices_real(:))
  y_vertices(:) = dble(y_vertices_real(:))

  call cham_cdef_elements_reg2d ( grid_id,               &
                                  nbr_vertices,          &
                                  cyclic,                &
                                  x_vertices,            &
                                  y_vertices )

end subroutine cham_fdef_elements_reg2d_r4

subroutine cham_fdef_elements_reg2d_r8 ( grid_id,               &
                                         nbr_vertices,          &
                                         cyclic,                &
                                         x_vertices,            &
                                         y_vertices )

  use mo_finterface, dummy => cham_fdef_elements_reg2d_r8

  integer, intent(in)          :: grid_id
  integer, intent(in)          :: nbr_vertices(2)
  integer, intent(in)          :: cyclic(2)

  double precision, intent(in) :: x_vertices(nbr_vertices(1))
  double precision, intent(in) :: y_vertices(nbr_vertices(2))

  call cham_cdef_elements_reg2d ( grid_id,               &
                                  nbr_vertices,          &
                                  cyclic,                &
                                  x_vertices,            &
                                  y_vertices )

end subroutine cham_fdef_elements_reg2d_r8

! ------------------------- def_point_mask ------------------------------

subroutine cham_fdef_point_lmask ( grid_id,     &
                                   nbr_points,  &
                                   point_lmask, &
                                   mask_id )

  use mo_finterface, dummy => cham_fdef_point_lmask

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

  call cham_cdef_point_mask ( grid_id,    &
                              nbr_points, &
                              point_mask, &
                              mask_id )

end subroutine cham_fdef_point_lmask

subroutine cham_fdef_point_imask ( grid_id,     &
                                   nbr_points,  &
                                   point_imask, &
                                   mask_id )

  use mo_finterface, dummy => cham_fdef_point_imask

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_points
  integer, intent(in)  :: point_imask(nbr_points)
  integer, intent(out) :: mask_id

  call cham_cdef_point_mask ( grid_id,     &
                              nbr_points,  &
                              point_imask, &
                              mask_id )

end subroutine cham_fdef_point_imask

! ------------------------- def_cell_mask -------------------------------

subroutine cham_fdef_cell_lmask ( grid_id,    &
                                  nbr_cells,  &
                                  cell_lmask, &
                                  mask_id )

  use mo_finterface, dummy => cham_fdef_cell_lmask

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

  call cham_cdef_cell_mask ( grid_id,    &
                             nbr_cells,  &
                             cell_mask,  &
                             mask_id )

end subroutine cham_fdef_cell_lmask

subroutine cham_fdef_cell_imask ( grid_id,    &
                                  nbr_cells,  &
                                  cell_imask, &
                                  mask_id )

  use mo_finterface, dummy => cham_fdef_cell_imask

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_cells
  integer, intent(in)  :: cell_imask(nbr_cells)
  integer, intent(out) :: mask_id

  call cham_cdef_cell_mask ( grid_id,     &
                             nbr_cells,   &
                             cell_imask,  &
                             mask_id )

end subroutine cham_fdef_cell_imask

! ------------------------- def_point_connectivity ----------------------

subroutine cham_fdef_point_connectivity ( point_id,            &
                                          nbr_points,          &
                                          nbr_connections,     &
                                          nbr_entries,         &
                                          point_connectivity )

  use mo_finterface, dummy => cham_fdef_point_connectivity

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

  call cham_cdef_point_connectivity ( point_id,            &
                                      nbr_points,          &
                                      nbr_connections,     &
                                      nbr_entries,         &
                                      point_connectivity )

end subroutine cham_fdef_point_connectivity

! ----------------------------------------------------------------------

subroutine cham_fget_localcomm ( local_communicator, comp_id )

   use mo_finterface, dummy => cham_fget_localcomm

   integer, intent (out) :: local_communicator
   integer, intent (in)  :: comp_id

   call get_localcomm ( local_communicator, comp_id )

end subroutine cham_fget_localcomm
