
!  ---------------------------------------------------------------------
!> Fortran user interface for CHAM.
!>
!>  Interface descriptions for
!>
!>  - cham_init
!>  - cham_finalize
!>  - cham_search
!>
!>  - cham_fdef_grid
!>  - cham_fdef_elements
!>  - cham_fdef_points
!>  - cham_fdef_point_connectivity
!>  - cham_fdef_cell_mask
!>  - cham_fdef_point_mask
!<
!  ----------------------------------------------------------------------

module mo_finterface

  !----------------------------------------------------------------------
  !!
  !!   Grid types
  !!
  !----------------------------------------------------------------------

  integer, parameter :: CHAM_UNDEFINED = 0
  integer, parameter :: CHAM_UNSTRUCT  = 1
  integer, parameter :: CHAM_REG2D     = 2

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interface for cham collective routines
  !!
  !-----------------------------------------------------------------------

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the coupler initialisation
  !!
  !-----------------------------------------------------------------------

  interface cham_finit
     subroutine cham_finit ()
     end subroutine cham_finit
  end interface

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface to end the definition phase and start the search
  !!
  !-----------------------------------------------------------------------

  interface cham_fsearch
     subroutine cham_fsearch
     end subroutine cham_fsearch
  end interface

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface to finalise the coupling
  !!
  !-----------------------------------------------------------------------

  interface cham_ffinalize
     subroutine cham_ffinalize ()
     end subroutine cham_ffinalize
  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interface for the coupler initialisation
  !!
  !-----------------------------------------------------------------------

  interface cham_cinit
     subroutine cham_cinit () bind( c )
       use, intrinsic :: iso_c_binding
     end subroutine cham_cinit
  end interface

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interface to end the definition phase and start the search
  !!
  !-----------------------------------------------------------------------

  interface cham_csearch
     subroutine cham_csearch () bind( c )
       use, intrinsic :: iso_c_binding
     end subroutine cham_csearch
  end interface

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interface to finalise the coupling
  !!
  !-----------------------------------------------------------------------
  interface cham_cfinalize
     subroutine cham_cfinalize () bind( c )
       use, intrinsic :: iso_c_binding
     end subroutine cham_cfinalize
  end interface

#endif

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the component definition
  !!
  !-----------------------------------------------------------------------

  interface cham_fdef_comp
     
     subroutine cham_fdef_comp ( comp_name, comp_id )

       character(len=*), intent(in) :: comp_name !< [IN]   comp name 
       integer, intent(out)  :: comp_id          !< [OUT]  component identifier 

     end subroutine cham_fdef_comp

  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interface for the component definition
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_comp

     subroutine cham_cdef_comp ( comp_name, comp_id ) bind( c )
       use, intrinsic :: iso_c_binding
    
       character ( kind=c_char ) :: comp_name
       integer   ( kind=c_int )  :: comp_id

     end subroutine cham_cdef_comp

  end interface

#endif

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the grid definition
  !!
  !-----------------------------------------------------------------------
  
  interface cham_fdef_grid
     
     subroutine cham_fdef_grid ( comp_id,    &
       &                         grid_name,  &
       &                         grid_id )

       integer, intent(in)  :: comp_id            !< [IN]  component identifier 
       character(len=*), intent(in) :: grid_name  !< [IN]  grid name
       integer, intent(out) :: grid_id            !< [OUT] grid ID

     end subroutine cham_fdef_grid

  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interface for the grid definition
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_grid

     subroutine cham_cdef_grid ( comp_id, grid_name, grid_id ) bind( c )
       use, intrinsic :: iso_c_binding
    
       integer   ( kind=c_int ), value :: comp_id
       character ( kind=c_char )       :: grid_name
       integer   ( kind=c_int )        :: grid_id

     end subroutine cham_cdef_grid

  end interface

#endif

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the definition of grid elements
  !!
  !-----------------------------------------------------------------------

  interface cham_fdef_elements

     subroutine cham_fdef_elements_unstruct_r4 ( grid_id,               &
                                                 nbr_vertices,          &
                                                 nbr_cells,             &
                                                 nbr_vertices_per_cell, &
                                                 x_vertices,            &
                                                 y_vertices,            &
                                                 vertex_to_cell )

       integer, intent(in)  :: grid_id                           !< [IN]  grid identifier
       integer, intent(in)  :: nbr_vertices                      !< [IN]  number of vertices
       integer, intent(in)  :: nbr_cells                         !< [IN]  number of cells
       integer, intent(in)  :: nbr_vertices_per_cell(nbr_cells)  !< [IN]  number of vertices for each cell

       real, intent(in)     :: x_vertices(nbr_vertices)          !< [IN]  longitudes of vertices
       real, intent(in)     :: y_vertices(nbr_vertices)          !< [IN]  latitudes of vertices

       integer, intent(in)  :: vertex_to_cell(nbr_cells,nbr_vertices) !< [IN] connectivity between vertices and cells

     end subroutine cham_fdef_elements_unstruct_r4

     subroutine cham_fdef_elements_unstruct_r8 ( grid_id,               &
                                                 nbr_vertices,          &
                                                 nbr_cells,             &
                                                 nbr_vertices_per_cell, &
                                                 x_vertices,            &
                                                 y_vertices,            &
                                                 vertex_to_cell )

       integer, intent(in)          :: grid_id                          !< [IN]  grid identifier
       integer, intent(in)          :: nbr_vertices                     !< [IN]  number of vertices
       integer, intent(in)          :: nbr_cells                        !< [IN]  number of cells
       integer, intent(in)          :: nbr_vertices_per_cell(nbr_cells) !< [IN]  number of vertices for each cell

       double precision, intent(in) :: x_vertices(nbr_vertices)         !< [IN]  longitudes of vertices
       double precision, intent(in) :: y_vertices(nbr_vertices)         !< [IN]  latitudes of vertices

       integer, intent(in)          :: vertex_to_cell(nbr_cells,nbr_vertices) !< [IN] connectivity between vertices and cells

     end subroutine cham_fdef_elements_unstruct_r8

     subroutine cham_fdef_elements_reg2d_r4 ( grid_id,               &
                                              nbr_vertices,          &
                                              cyclic,                &
                                              x_vertices,            &
                                              y_vertices )

       integer, intent(in)  :: grid_id                                 !< [IN]  grid identifier
       integer, intent(in)  :: nbr_vertices(2)                         !< [IN]  number of cells in each dimension
       integer, intent(in)  :: cyclic(2)                               !< [IN]  cyclic behavior of cells in each dimension

       real, intent(in)     :: x_vertices(nbr_vertices(1))             !< [IN]  longitudes of vertices
       real, intent(in)     :: y_vertices(nbr_vertices(2))             !< [IN]  latitudes of vertices

     end subroutine cham_fdef_elements_reg2d_r4

     subroutine cham_fdef_elements_reg2d_r8 ( grid_id,               &
                                              nbr_vertices,          &
                                              cyclic,                &
                                              x_vertices,            &
                                              y_vertices )

       integer, intent(in)          :: grid_id                         !< [IN]  grid identifier
       integer, intent(in)          :: nbr_vertices(2)                 !< [IN]  number of cells in each dimension
       integer, intent(in)          :: cyclic(2)                       !< [IN]  cyclic behavior of cells in each dimension

       double precision, intent(in) :: x_vertices(nbr_vertices(1))     !< [IN]  longitudes of vertices
       double precision, intent(in) :: y_vertices(nbr_vertices(2))     !< [IN]  latitudes of vertices

     end subroutine cham_fdef_elements_reg2d_r8

  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interfaces for the definition of grid elements
  !!   for regular grids
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_elements_reg2d

     subroutine cham_cdef_elements_reg2d ( grid_id,      &
                                           nbr_vertices, &
                                           cyclic,       &
                                           x_vertices,   &
                                           y_vertices ) bind( c )

       use, intrinsic :: iso_c_binding
    
       integer ( kind=c_int    ), value :: grid_id
       integer ( kind=c_int    )        :: nbr_vertices(2)
       integer ( kind=c_int    )        :: cyclic(2)
       real    ( kind=c_double )        :: x_vertices(nbr_vertices(1))
       real    ( kind=c_double )        :: y_vertices(nbr_vertices(2))

     end subroutine cham_cdef_elements_reg2d

  end interface

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interfaces for the definition of grid elements
  !!   for unstructured grids
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_elements_unstruct

     subroutine cham_cdef_elements_unstruct ( grid_id,               &
                                              nbr_vertices,          &
                                              nbr_cells,             &
                                              nbr_vertices_per_cell, &
                                              x_vertices,            &
                                              y_vertices,            &
                                              vertex_to_cell ) bind( c )

       use, intrinsic :: iso_c_binding
    
       integer ( kind=c_int    ), value :: grid_id
       integer ( kind=c_int    ), value :: nbr_vertices
       integer ( kind=c_int    ), value :: nbr_cells
       integer ( kind=c_int    )        :: nbr_vertices_per_cell(nbr_cells)
       real    ( kind=c_double )        :: x_vertices(nbr_vertices)
       real    ( kind=c_double )        :: y_vertices(nbr_vertices)
       integer ( kind=c_int    )        :: vertex_to_cell(nbr_cells,nbr_vertices)

     end subroutine cham_cdef_elements_unstruct

  end interface

#endif

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the definition of points
  !!
  !-----------------------------------------------------------------------

  interface cham_fdef_points

     subroutine cham_fdef_points_reg2d_r4 ( grid_id,       &
                                            nbr_points,    &
                                            location,      &
                                            x_points_real, &
                                            y_points_real, &
                                            point_id )

       integer, intent(in)  :: grid_id                      !< [IN]  grid identifier
       integer, intent(in)  :: nbr_points(2)                !< [IN]  number of points
       integer, intent(in)  :: location                     !< [IN]  location, one of center/edge/vertex

       real, intent(in)     :: x_points_real(nbr_points(1)) !< [IN]  longitudes of points
       real, intent(in)     :: y_points_real(nbr_points(2)) !< [IN]  latitudes of points

       integer, intent(out) :: point_id                     !< [OUT] point identifier

     end subroutine cham_fdef_points_reg2d_r4

     subroutine cham_fdef_points_reg2d_r8 ( grid_id,       &
                                            nbr_points,    &
                                            location,      &
                                            x_points_real, &
                                            y_points_real, &
                                            point_id )

       integer, intent(in)  :: grid_id                              !< [IN]  grid identifier
       integer, intent(in)  :: nbr_points(2)                        !< [IN]  number of points
       integer, intent(in)  :: location                             !< [IN]  location, one of center/edge/vertex

       double precision, intent(in) :: x_points_real(nbr_points(1)) !< [IN]  longitudes of points
       double precision, intent(in) :: y_points_real(nbr_points(2)) !< [IN]  latitudes of points

       integer, intent(out) :: point_id                             !< [OUT] point identifier

     end subroutine cham_fdef_points_reg2d_r8

     subroutine cham_fdef_points_unstruct_r4 ( grid_id,       &
                                               nbr_points,    &
                                               location,      &
                                               x_points_real, &
                                               y_points_real, &
                                               point_id )

       integer, intent(in)  :: grid_id                   !< [IN]  grid identifier
       integer, intent(in)  :: nbr_points                !< [IN]  number of points
       integer, intent(in)  :: location                  !< [IN]  location, one of center/edge/vertex

       real, intent(in)     :: x_points_real(nbr_points) !< [IN]  longitudes of points
       real, intent(in)     :: y_points_real(nbr_points) !< [IN]  latitudes of points

       integer, intent(out) :: point_id                  !< [OUT] point identifier

     end subroutine cham_fdef_points_unstruct_r4

     subroutine cham_fdef_points_unstruct_r8 ( grid_id,       &
                                               nbr_points,    &
                                               location,      &
                                               x_points_real, &
                                               y_points_real, &
                                               point_id )

       integer, intent(in)  :: grid_id                   !< [IN]  grid identifier
       integer, intent(in)  :: nbr_points                !< [IN]  number of points
       integer, intent(in)  :: location                  !< [IN]  location, one of center/edge/vertex

       double precision, intent(in) :: x_points_real(nbr_points) !< [IN]  longitudes of points
       double precision, intent(in) :: y_points_real(nbr_points) !< [IN]  latitudes of points

       integer, intent(out) :: point_id                  !< [OUT] point identifier

     end subroutine cham_fdef_points_unstruct_r8

  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interfaces for the definition of points on regular grids
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_points_reg2d

     subroutine cham_cdef_points_reg2d ( grid_id,    &
                                         nbr_points, &
                                         location,   &
                                         x_points,   &
                                         y_points,   &
                                         point_id ) bind(c)

       use, intrinsic :: iso_c_binding

       integer ( kind=c_int ), value :: grid_id
       integer ( kind=c_int )        :: nbr_points(2)
       integer ( kind=c_int ), value :: location

       real    ( kind=c_double )     :: x_points(nbr_points(1))
       real    ( kind=c_double )     :: y_points(nbr_points(2))

       integer ( kind=c_int )        :: point_id

     end subroutine cham_cdef_points_reg2d

  end interface

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interface for the definition of points on unstructured grids
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_points_unstruct

     subroutine cham_cdef_points_unstruct ( grid_id,    &
                                            nbr_points, &
                                            location,   &
                                            x_points,   &
                                            y_points,   &
                                            point_id ) bind(c)

       use, intrinsic :: iso_c_binding

       integer (kind=c_int), value :: grid_id
       integer (kind=c_int), value :: nbr_points
       integer (kind=c_int), value :: location

       real    (kind=c_double)     :: x_points(nbr_points)
       real    (kind=c_double)     :: y_points(nbr_points)

       integer (kind=c_int)        :: point_id

     end subroutine cham_cdef_points_unstruct

  end interface

#endif

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the definition of cell or element masks
  !!
  !-----------------------------------------------------------------------
  
  interface cham_fdef_cell_mask

     subroutine cham_fdef_cell_imask ( grid_id,    &
                                       nbr_cells,  &
                                       cell_imask, &
                                       mask_id )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_cells
       integer, intent(in)  :: cell_imask(nbr_cells)
       integer, intent(out) :: mask_id

     end subroutine cham_fdef_cell_imask

     subroutine cham_fdef_cell_lmask ( grid_id,    &
                                       nbr_cells,  &
                                       cell_lmask, &
                                       mask_id )

       integer, intent(in)  :: grid_id               !< [IN]  grid identifier
       integer, intent(in)  :: nbr_cells             !< [IN]  number of cells
       logical, intent(in)  :: cell_lmask(nbr_cells) !< [IN]  mask array
       integer, intent(out) :: mask_id               !< [OUT] mask identifier

     end subroutine cham_fdef_cell_lmask

  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interfaces for the definition of masks for cells
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_cell_mask

     subroutine cham_cdef_cell_mask ( grid_id,    &
                                      nbr_cells,  &
                                      mask,       &
                                      mask_id ) bind(c)

       use, intrinsic :: iso_c_binding

       integer ( kind=c_int ), value :: grid_id
       integer ( kind=c_int ), value :: nbr_cells
       integer ( kind=c_int )        :: mask(nbr_cells)
       integer ( kind=c_int )        :: mask_id

     end subroutine cham_cdef_cell_mask

  end interface

#endif

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the definition of point masks
  !!
  !-----------------------------------------------------------------------
  
  interface cham_fdef_point_mask

     subroutine cham_fdef_point_imask ( grid_id,     &
                                        nbr_cells,   &
                                        point_imask, &
                                        mask_id )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_cells
       integer, intent(in)  :: point_imask(nbr_cells)
       integer, intent(out) :: mask_id

     end subroutine cham_fdef_point_imask

     subroutine cham_fdef_point_lmask ( grid_id,     &
                                        nbr_cells,   &
                                        point_lmask, &
                                        mask_id )

       integer, intent(in)  :: grid_id                !< [IN]  grid identifier
       integer, intent(in)  :: nbr_cells              !< [IN]  number of cells
       logical, intent(in)  :: point_lmask(nbr_cells) !< [IN]  mask array
       integer, intent(out) :: mask_id                !< [OUT] mask identifier

     end subroutine cham_fdef_point_lmask

  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interfaces for the definition of masks for cells
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_point_mask

     subroutine cham_cdef_point_mask ( grid_id,    &
                                       nbr_points, &
                                       mask,       &
                                       mask_id ) bind(c)

       use, intrinsic :: iso_c_binding

       integer ( kind=c_int ), value :: grid_id
       integer ( kind=c_int ), value :: nbr_points
       integer ( kind=c_int )        :: mask(nbr_points)
       integer ( kind=c_int )        :: mask_id

     end subroutine cham_cdef_point_mask

  end interface

#endif

  !-----------------------------------------------------------------------------------
  !>
  !!   Fortran interface for the definition of connectivity between vertices and cells
  !!
  !-----------------------------------------------------------------------------------
  
  interface cham_fdef_point_connectivity

     subroutine cham_fdef_point_connectivity ( point_id,            &
                                               nbr_points,          &
                                               nbr_connections,     &
                                               nbr_entries,         &
                                               point_connectivity )

       integer, intent (in) :: point_id                        !< [IN] point identifier
       integer, intent (in) :: nbr_points                      !< [IN] number of points
       integer, intent (in) :: nbr_connections(nbr_points)     !< [IN] number of connections for each point
       integer, intent (in) :: nbr_entries                     !< [IN] sum nbr_points in nbr_connections
       integer, intent (in) :: point_connectivity(nbr_entries) !< [IN] connetivity between points

     end subroutine cham_fdef_point_connectivity

  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interfaces for the definition of connectivity
  !!
  !-----------------------------------------------------------------------

  interface cham_cdef_point_connectivity

     subroutine cham_cdef_point_connectivity ( point_id,        &
                                               nbr_points,      &
                                               nbr_connections, &
                                               nbr_entries,     &
                                               point_connectivity ) bind(c)

       use, intrinsic :: iso_c_binding

       integer ( kind=c_int ), value :: point_id
       integer ( kind=c_int ), value :: nbr_points
       integer ( kind=c_int )        :: nbr_connections(nbr_points)
       integer ( kind=c_int )        :: nbr_entries
       integer ( kind=c_int )        :: point_connectivity(nbr_entries)

     end subroutine cham_cdef_point_connectivity

  end interface

#endif

  !-----------------------------------------------------------------------------------
  !>
  !!   Fortran interface for getting back a local MPI communicator
  !!
  !-----------------------------------------------------------------------------------
  
  interface cham_fget_localcomm

     subroutine cham_fget_localcomm ( local_communicator, comp_id )

       integer, intent (out) :: local_communicator             !< [OUT] MPI communicator
       integer, intent (in)  :: comp_id                        !< [IN]  component ID

     end subroutine cham_fget_localcomm

  end interface

#ifndef __WITHOUT_ISO_C_BINDING

  !-----------------------------------------------------------------------
  !>
  !!   Fortran2C interface for getting back a local MPI communicator
  !!
  !-----------------------------------------------------------------------

  interface get_localcomm

     subroutine get_localcomm ( local_communicator, comp_id ) bind(c)

       use, intrinsic :: iso_c_binding

       integer ( kind=c_int ), value :: local_communicator
       integer ( kind=c_int ), value :: comp_id

     end subroutine get_localcomm

  end interface

#endif

end module mo_finterface

