
!  ---------------------------------------------------------------------
!> Fortran user interface for CHAM.
!>
!>  Interface descriptions for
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
  !>
  !!   Grid types
  !!
  !----------------------------------------------------------------------

  integer, parameter :: CHAM_UNDEFINED = 0
  integer, parameter :: CHAM_UNSTRUCT  = 1
  integer, parameter :: CHAM_REG2D     = 2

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

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the definition of grid elements
  !!
  !-----------------------------------------------------------------------
  
  interface cham_fdef_elements

     subroutine cham_fdef_elements_unstruct_real ( grid_id,               &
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

     end subroutine cham_fdef_elements_unstruct_real

     subroutine cham_fdef_elements_unstruct_dble ( grid_id,               &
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

     end subroutine cham_fdef_elements_unstruct_dble

     subroutine cham_fdef_elements_2dreg_real ( grid_id,               &
                                                nbr_vertices,          &
                                                cyclic,                &
                                                x_vertices,            &
                                                y_vertices )

       integer, intent(in)  :: grid_id                                 !< [IN]  grid identifier
       integer, intent(in)  :: nbr_vertices(2)                         !< [IN]  number of cells in each dimension
       integer, intent(in)  :: cyclic(2)                               !< [IN]  cyclic behavior of cells in each dimension

       real, intent(in)     :: x_vertices(nbr_vertices(1))             !< [IN]  longitudes of vertices
       real, intent(in)     :: y_vertices(nbr_vertices(2))             !< [IN]  latitudes of vertices

     end subroutine cham_fdef_elements_2dreg_real

     subroutine cham_fdef_elements_2dreg_dble ( grid_id,               &
                                                nbr_vertices,          &
                                                cyclic,                &
                                                x_vertices,            &
                                                y_vertices )

       integer, intent(in)          :: grid_id                         !< [IN]  grid identifier
       integer, intent(in)          :: nbr_vertices(2)                 !< [IN]  number of cells in each dimension
       integer, intent(in)          :: cyclic(2)                       !< [IN]  cyclic behavior of cells in each dimension

       double precision, intent(in) :: x_vertices(nbr_vertices(1))     !< [IN]  longitudes of vertices
       double precision, intent(in) :: y_vertices(nbr_vertices(2))     !< [IN]  latitudes of vertices

     end subroutine cham_fdef_elements_2dreg_dble

  end interface

  !-----------------------------------------------------------------------
  !>
  !!   Fortran interface for the definition of points
  !!
  !-----------------------------------------------------------------------
  
  interface cham_fdef_points

     subroutine cham_fdef_points_2dreg_real ( grid_id,       &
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

     end subroutine cham_fdef_points_2dreg_real

     subroutine cham_fdef_points_2dreg_dble ( grid_id,       &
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

     end subroutine cham_fdef_points_2dreg_dble

     subroutine cham_fdef_points_unstruct_real ( grid_id,       &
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

     end subroutine cham_fdef_points_unstruct_real

     subroutine cham_fdef_points_unstruct_dble ( grid_id,       &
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

     end subroutine cham_fdef_points_unstruct_dble

  end interface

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

end module mo_finterface
