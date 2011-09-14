!>
!! Implementation of the YAC Fortran user interface
!!
!! @file finterface.F90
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
!! - yac_fdef_comp
!! - yac_fdef_grid
!! - yac_fdef_points
!! - yac_fdef_elements
!! - yac_fdef_cell_mask
!! - yac_fdef_point_mask
!! - yac_fdef_point_connectivity
!! - yac_fdef_process_location
!!
!! - yac_fdef_put
!! - yac_fdef_get
!!
!! For a detailed description of the interface please see mo_interface.F90
!!
!<
!
! -------------------------- init -------------------------------------

subroutine yac_finit ( )

  use mo_finterface, dummy => yac_finit

  call yac_init ( )

end subroutine yac_finit

! -------------------------- final -------------------------------------

subroutine yac_ffinalize ( )

  use mo_finterface, dummy => yac_ffinalize

  call yac_finalize ( )

end subroutine yac_ffinalize

! -------------------------- search -------------------------------------

subroutine yac_fsearch ( )

  use mo_finterface, dummy => yac_fsearch

  call yac_search ( )

end subroutine yac_fsearch

! ------------------------ def_comp ------------------------------------

subroutine yac_fdef_comp ( comp_name, comp_id )

#ifndef __WITHOUT_ISO_C_BINDING
  use, intrinsic :: iso_c_binding
#endif
  use mo_finterface, dummy => yac_fdef_comp

  character(len=YAC_MAX_CHARLEN), intent(in) :: comp_name  !< [IN]  grid type
  integer, intent(out)                       :: comp_id    !< [OUT] component identifier

#ifndef __WITHOUT_ISO_C_BINDING
  call yac_cdef_comp ( TRIM(comp_name) // c_null_char, comp_id )
#else
  call yac_cdef_comp ( TRIM(comp_name), comp_id )
#endif
end subroutine yac_fdef_comp

! ------------------------ def_grid ------------------------------------

subroutine yac_fdef_grid ( comp_id, grid_name, grid_id )

  use mo_finterface, dummy => yac_fdef_grid

  integer, intent(in)                        :: comp_id
  character(len=YAC_MAX_CHARLEN), intent(in) :: grid_name
  integer, intent(out)                       :: grid_id

  call yac_cdef_grid ( comp_id,    &
                       grid_name,  &
                       grid_id )

end subroutine yac_fdef_grid

! ------------------------- def_points ----------------------------------

subroutine yac_fdef_points_reg2d_r4 ( grid_id,       &
                                      nbr_points,    &
                                      location,      &
                                      x_points_real, &
                                      y_points_real, &
                                      point_id )

  use mo_finterface, dummy => yac_fdef_points_reg2d_r4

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

  call yac_cdef_points_reg2d ( grid_id,    &
                               nbr_points, &
                               location,   &
                               x_points,   &
                               y_points,   &
                               point_id )

end subroutine yac_fdef_points_reg2d_r4

subroutine yac_fdef_points_reg2d_r8 ( grid_id,    &
                                      nbr_points, &
                                      location,   &
                                      x_points,   &
                                      y_points,   &
                                      point_id )

  use mo_finterface, dummy => yac_fdef_points_reg2d_r8

  integer, intent(in)           :: grid_id
  integer, intent(in)           :: nbr_points(2)
  integer, intent(in)           :: location

  double precision, intent(in)  :: x_points(nbr_points(1))
  double precision, intent(in)  :: y_points(nbr_points(2))

  integer, intent(out)          :: point_id

  call yac_cdef_points_reg2d ( grid_id,    &
                                nbr_points, &
                                location,   &
                                x_points,   &
                                y_points,   &
                                point_id )

end subroutine yac_fdef_points_reg2d_r8


subroutine yac_fdef_points_unstruct_r4 ( grid_id,       &
                                         nbr_points,    &
                                         location,      &
                                         x_points_real, &
                                         y_points_real, &
                                         point_id )

  use mo_finterface, dummy => yac_fdef_points_unstruct_r4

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

  call yac_cdef_points_unstruct ( grid_id,    &
                                  nbr_points, &
                                  location,   &
                                  x_points,   &
                                  y_points,   &
                                  point_id )

end subroutine yac_fdef_points_unstruct_r4

subroutine yac_fdef_points_unstruct_r8 ( grid_id,    &
                                         nbr_points, &
                                         location,   &
                                         x_points,   &
                                         y_points,   &
                                         point_id )

  use mo_finterface, dummy => yac_fdef_points_unstruct_r8

  integer, intent(in)           :: grid_id
  integer, intent(in)           :: nbr_points
  integer, intent(in)           :: location

  double precision, intent(in)  :: x_points(nbr_points)
  double precision, intent(in)  :: y_points(nbr_points)

  integer, intent(out)          :: point_id

  call yac_cdef_points_unstruct  ( grid_id,    &
                                   nbr_points, &
                                   location,   &
                                   x_points,   &
                                   y_points,   &
                                   point_id )

end subroutine yac_fdef_points_unstruct_r8

! ------------------------- def_elements -------------------------------

subroutine yac_fdef_elements_unstruct_r4 ( grid_id,               &
                                           nbr_vertices,          &
                                           nbr_cells,             &
                                           nbr_vertices_per_cell, &
                                           x_vertices_real,       &
                                           y_vertices_real,       &
                                           cell_to_vertex,        &
                                           block_id )

  use mo_finterface, dummy => yac_fdef_elements_unstruct_r4

  integer, intent(in)    :: grid_id
  integer, intent(in)    :: nbr_vertices
  integer, intent(in)    :: nbr_cells
  integer, intent(in)    :: nbr_vertices_per_cell(nbr_cells)

  real, intent(in)       :: x_vertices_real(nbr_vertices)
  real, intent(in)       :: y_vertices_real(nbr_vertices)

  integer, intent(in)    :: cell_to_vertex(nbr_cells,nbr_vertices)

  double precision       ::  x_vertices(nbr_vertices)
  double precision       ::  y_vertices(nbr_vertices)

  integer, intent(out)   :: block_id

  x_vertices(:) = dble(x_vertices_real(:))
  y_vertices(:) = dble(y_vertices_real(:))

  call yac_cdef_elements_unstruct  ( grid_id,               &
                                     nbr_vertices,          &
                                     nbr_cells,             &
                                     nbr_vertices_per_cell, &
                                     x_vertices,            &
                                     y_vertices,            &
                                     cell_to_vertex,        &
                                     block_id )

end subroutine yac_fdef_elements_unstruct_r4

subroutine yac_fdef_elements_unstruct_r8 ( grid_id,               &
                                           nbr_vertices,          &
                                           nbr_cells,             &
                                           nbr_vertices_per_cell, &
                                           x_vertices,            &
                                           y_vertices,            &
                                           cell_to_vertex,        &
                                           block_id )

  use mo_finterface, dummy => yac_fdef_elements_unstruct_r8

  integer, intent(in)          :: grid_id
  integer, intent(in)          :: nbr_vertices
  integer, intent(in)          :: nbr_cells
  integer, intent(in)          :: nbr_vertices_per_cell(nbr_cells)

  double precision, intent(in) :: x_vertices(nbr_vertices)
  double precision, intent(in) :: y_vertices(nbr_vertices)

  integer, intent(in)          :: cell_to_vertex(nbr_cells,nbr_vertices)

  integer, intent(out)         :: block_id

  call yac_cdef_elements_unstruct  ( grid_id,               &
                                     nbr_vertices,          &
                                     nbr_cells,             &
                                     nbr_vertices_per_cell, &
                                     x_vertices,            &
                                     y_vertices,            &
                                     cell_to_vertex,        &
                                     block_id )

end subroutine yac_fdef_elements_unstruct_r8

subroutine yac_fdef_elements_reg2d_r4 ( grid_id,               &
                                        nbr_vertices,          &
                                        cyclic,                &
                                        x_vertices_real,       &
                                        y_vertices_real,       &
                                        block_id )

  use mo_finterface, dummy => yac_fdef_elements_reg2d_r4

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_vertices(2)
  integer, intent(in)  :: cyclic(2)

  real, intent(in)     :: x_vertices_real(nbr_vertices(1))
  real, intent(in)     :: y_vertices_real(nbr_vertices(2))

  double precision     ::  x_vertices(nbr_vertices(1))
  double precision     ::  y_vertices(nbr_vertices(2))

  integer, intent(out) :: block_id

  x_vertices(:) = dble(x_vertices_real(:))
  y_vertices(:) = dble(y_vertices_real(:))

  call yac_cdef_elements_reg2d ( grid_id,               &
                                 nbr_vertices,          &
                                 cyclic,                &
                                 x_vertices,            &
                                 y_vertices,            &
                                 block_id )

end subroutine yac_fdef_elements_reg2d_r4

subroutine yac_fdef_elements_reg2d_r8 ( grid_id,               &
                                        nbr_vertices,          &
                                        cyclic,                &
                                        x_vertices,            &
                                        y_vertices,            &
                                        block_id )

  use mo_finterface, dummy => yac_fdef_elements_reg2d_r8

  integer, intent(in)          :: grid_id
  integer, intent(in)          :: nbr_vertices(2)
  integer, intent(in)          :: cyclic(2)

  double precision, intent(in) :: x_vertices(nbr_vertices(1))
  double precision, intent(in) :: y_vertices(nbr_vertices(2))

  integer, intent(out)         :: block_id

  call yac_cdef_elements_reg2d ( grid_id,               &
                                 nbr_vertices,          &
                                 cyclic,                &
                                 x_vertices,            &
                                 y_vertices,            &
                                 block_id )

end subroutine yac_fdef_elements_reg2d_r8

! ------------------------- def_point_mask ------------------------------

subroutine yac_fdef_point_lmask ( grid_id,     &
                                  nbr_points,  &
                                  point_lmask, &
                                  mask_id )

  use mo_finterface, dummy => yac_fdef_point_lmask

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

  call yac_cdef_point_mask ( grid_id,    &
                             nbr_points, &
                             point_mask, &
                             mask_id )

end subroutine yac_fdef_point_lmask

subroutine yac_fdef_point_imask ( grid_id,     &
                                  nbr_points,  &
                                  point_imask, &
                                  mask_id )

  use mo_finterface, dummy => yac_fdef_point_imask

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_points
  integer, intent(in)  :: point_imask(nbr_points)
  integer, intent(out) :: mask_id

  call yac_cdef_point_mask ( grid_id,     &
                             nbr_points,  &
                             point_imask, &
                             mask_id )

end subroutine yac_fdef_point_imask

! ------------------------- def_cell_mask -------------------------------

subroutine yac_fdef_cell_lmask ( grid_id,    &
                                 nbr_cells,  &
                                 cell_lmask, &
                                 mask_id )

  use mo_finterface, dummy => yac_fdef_cell_lmask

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

  call yac_cdef_cell_mask ( grid_id,    &
                            nbr_cells,  &
                            cell_mask,  &
                            mask_id )

end subroutine yac_fdef_cell_lmask

subroutine yac_fdef_cell_imask ( grid_id,    &
                                 nbr_cells,  &
                                 cell_imask, &
                                 mask_id )

  use mo_finterface, dummy => yac_fdef_cell_imask

  integer, intent(in)  :: grid_id
  integer, intent(in)  :: nbr_cells
  integer, intent(in)  :: cell_imask(nbr_cells)
  integer, intent(out) :: mask_id

  call yac_cdef_cell_mask ( grid_id,     &
                             nbr_cells,   &
                             cell_imask,  &
                             mask_id )

end subroutine yac_fdef_cell_imask

! ------------------------- def_point_connectivity ----------------------

subroutine yac_fdef_point_connectivity ( point_id,            &
                                         nbr_points,          &
                                         nbr_connections,     &
                                         nbr_entries,         &
                                         point_connectivity )

  use mo_finterface, dummy => yac_fdef_point_connectivity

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

  call yac_cdef_point_connectivity ( point_id,            &
                                     nbr_points,          &
                                     nbr_connections,     &
                                     nbr_entries,         &
                                     point_connectivity )

end subroutine yac_fdef_point_connectivity

! ------------------------- def_process_location ------------------------

subroutine yac_fdef_process_location ( grid_id,           &
                                       nbr_entries,       &
                                       process_locations )

  use mo_finterface, dummy => yac_fdef_process_location

  integer, intent (in) :: grid_id
  integer, intent (in) :: nbr_entries
  integer, intent (in) :: process_locations(nbr_entries)

  call yac_cdef_process_location ( grid_id,            &
                                   nbr_entries,        &
                                   process_locations )
 
end subroutine yac_fdef_process_location

! ----------------------------- def_field -------------------------------

subroutine yac_fdef_field ( field_name,      &
                            grid_id,         &
                            point_ids,       &
                            mask_ids,        &
                            field_id )

  use mo_finterface, dummy => yac_fdef_field

  !
  ! Definition of coupling fields
  !
  character(len=*), intent (in) :: field_name      !< [IN] short name of the field
  integer, intent (in)  :: grid_id                 !< [IN] grid identifier
  integer, intent (in)  :: point_ids(*)            !< [IN] point identifier
  integer, intent (in)  :: mask_ids(*)             !< [IN] mask identifier
  integer, intent (out) :: field_id                !< [OUT] returned field handle

  call yac_cdef_field ( field_name,      &
                        grid_id,         &
                        point_ids,       &
                        mask_ids,        &
                        field_id )

end subroutine yac_fdef_field

! ---------------------------------- put --------------------------------

subroutine yac_fput_r4 ( field_id,         &
     &                   nbr_hor_points,   &
     &                   nbr_bundles,      &
     &                   send_field,       &
     &                   ierror )

  use mo_finterface, dummy => yac_fput_r4

  integer, intent (in)          :: field_id          !< [IN] field identifier
  integer, intent (in)          :: nbr_hor_points    !< [IN] number of horizontal points
  integer, intent (in)          :: nbr_bundles       !< [IN] number of vertical level or bundles
  real, intent (in)             :: send_field(nbr_hor_points,nbr_bundles)
                                                     !< [IN] returned field
  integer, intent (out)         :: ierror

  double precision :: send_buffer(nbr_hor_points, nbr_bundles)

  send_buffer = DBLE(send_field)

  call yac_cput ( field_id,         &
     &            nbr_hor_points,   &
     &            nbr_bundles,      &
     &            send_buffer,      &
     &            ierror )

end subroutine yac_fput_r4

subroutine yac_fput_r8 ( field_id,         &
     &                   nbr_hor_points,   &
     &                   nbr_bundles,      &
     &                   send_field,       &
     &                   ierror )

  use mo_finterface, dummy => yac_fput_r8

  integer, intent (in)          :: field_id         !< [IN] field identifier
  integer, intent (in)          :: nbr_hor_points   !< [IN] number of horizontal points
  integer, intent (in)          :: nbr_bundles      !< [IN] number of vertical level or bundles
  double precision, intent (in) :: send_field(nbr_hor_points,nbr_bundles)
                                                    !< [IN] returned field
  integer, intent (out)         :: ierror

  call yac_cput ( field_id,         &
     &            nbr_hor_points,   &
     &            nbr_bundles,      &
     &            send_field,       &
     &            ierror )

end subroutine yac_fput_r8

! ---------------------------------- get -------------------------------

subroutine yac_fget_r4 ( field_id,         &
     &                   nbr_hor_points,   &
     &                   nbr_bundles,      &
     &                   recv_field,       &
     &                   info,             &
     &                   ierror )

  use mo_finterface, dummy => yac_fget_r4

  integer, intent (in)          :: field_id         !< [IN] field identifier
  integer, intent (in)          :: nbr_hor_points   !< [IN] number of horizontal points
  integer, intent (in)          :: nbr_bundles      !< [IN] number of vertical level or bundles
  real, intent (out)            :: recv_field(nbr_hor_points,nbr_bundles)
                                                    !< [OUT] returned field
  integer, intent (out)         :: info             !< [OUT] returned info
  integer, intent (out)         :: ierror           !< [OUT] returned error

  double precision :: recv_buffer(nbr_hor_points, nbr_bundles)

  call yac_cget ( field_id,         &
     &            nbr_hor_points,   &
     &            nbr_bundles,      &
     &            recv_buffer,      &
     &            info,             &
     &            ierror )

  recv_field = REAL(recv_buffer)



end subroutine yac_fget_r4

subroutine yac_fget_r8 ( field_id,         &
     &                   nbr_hor_points,   &
     &                   nbr_bundles,      &
     &                   recv_field,       &
     &                   info,             &
     &                   ierror )

  use mo_finterface, dummy => yac_fget_r8

  integer, intent (in)          :: field_id         !< [IN] field identifier
  integer, intent (in)          :: nbr_hor_points   !< [IN] number of horizontal points
  integer, intent (in)          :: nbr_bundles      !< [IN] number of vertical level or bundles
  double precision, intent (in) :: recv_field(nbr_hor_points,nbr_bundles)
                                                    !< [OUT] returned field
  integer, intent (out)         :: info             !< [OUT] returned info
  integer, intent (out)         :: ierror           !< [OUT] returned error

  call yac_cget ( field_id,         &
     &            nbr_hor_points,   &
     &            nbr_bundles,      &
     &            recv_field,       &
     &            info,             &
     &            ierror )

end subroutine yac_fget_r8

! ----------------------------------------------------------------------

subroutine yac_fget_localcomm ( local_communicator, comp_id )

   use mo_finterface, dummy => yac_fget_localcomm

   integer, intent (out) :: local_communicator
   integer, intent (in)  :: comp_id

   call get_localcomm ( local_communicator, comp_id )

end subroutine yac_fget_localcomm
