module mo_finterface

  interface fdef_grid

     subroutine fdef_grid ( comp_id,    &
                            ndim,       &
                            grid_shape, &
                            grid_id )

       integer, intent(in)  :: comp_id
       integer, intent(in)  :: ndim
       integer, intent(in)  :: grid_shape(2,ndim)
       integer, intent(out) :: grid_id

     end subroutine fdef_grid

  end interface


  interface fdef_elements

     subroutine fdef_elements_real ( grid_id,               &
                                     nbr_vertices,          &
                                     nbr_cells,             &
                                     nbr_vertices_per_cell, &
                                     x_vertices,            &
                                     y_vertices,            &
                                     vertex_to_cell )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_vertices
       integer, intent(in)  :: nbr_cells
       integer, intent(in)  :: nbr_vertices_per_cell(nbr_cells)

       real, intent(in)     :: x_vertices(nbr_vertices)
       real, intent(in)     :: y_vertices(nbr_vertices)

       integer, intent(in)  :: vertex_to_cell(nbr_cells,nbr_vertices)

     end subroutine fdef_elements_real

     subroutine fdef_elements_dble ( grid_id,               &
                                     nbr_vertices,          &
                                     nbr_cells,             &
                                     nbr_vertices_per_cell, &
                                     x_vertices,            &
                                     y_vertices,            &
                                     vertex_to_cell )

       integer, intent(in)          :: grid_id
       integer, intent(in)          :: nbr_vertices
       integer, intent(in)          :: nbr_cells
       integer, intent(in)          :: nbr_vertices_per_cell(nbr_cells)

       double precision, intent(in) :: x_vertices(nbr_vertices)
       double precision, intent(in) :: y_vertices(nbr_vertices)

       integer, intent(in)          :: vertex_to_cell(nbr_cells,nbr_vertices)

     end subroutine fdef_elements_dble

  end interface

  ! --------------------------------------------------------------------
  
  interface fdef_points

     subroutine fdef_points_real ( grid_id,       &
                                   nbr_points,    &
                                   location,      &
                                   x_points_real, &
                                   y_points_real, &
                                   point_id )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_points
       integer, intent(in)  :: location

       real, intent(in)     :: x_points_real(nbr_points)
       real, intent(in)     :: y_points_real(nbr_points)

       integer, intent(out) :: point_id

     end subroutine fdef_points_real

     subroutine fdef_points_dble ( grid_id,       &
                                   nbr_points,    &
                                   location,      &
                                   x_points_real, &
                                   y_points_real, &
                                   point_id )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_points
       integer, intent(in)  :: location

       double precision, intent(in) :: x_points_real(nbr_points)
       double precision, intent(in) :: y_points_real(nbr_points)

       integer, intent(out) :: point_id

     end subroutine fdef_points_dble

  end interface

  ! --------------------------------------------------------------------

  interface fdef_cell_mask

     subroutine fdef_cell_imask ( grid_id,    &
                                  nbr_cells,  &
                                  cell_imask, &
                                  mask_id )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_cells
       integer, intent(in)  :: cell_imask(nbr_cells)
       integer, intent(out) :: mask_id

     end subroutine fdef_cell_imask

     subroutine fdef_cell_lmask ( grid_id,    &
                                  nbr_cells,  &
                                  cell_lmask, &
                                  mask_id )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_cells
       logical, intent(in)  :: cell_lmask(nbr_cells)
       integer, intent(out) :: mask_id

     end subroutine fdef_cell_lmask

  end interface

  ! --------------------------------------------------------------------

  interface fdef_point_mask

     subroutine fdef_point_imask ( grid_id,     &
                                   nbr_cells,   &
                                   point_imask, &
                                   mask_id )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_cells
       integer, intent(in)  :: point_imask(nbr_cells)
       integer, intent(out) :: mask_id

     end subroutine fdef_point_imask

     subroutine fdef_point_lmask ( grid_id,     &
                                   nbr_cells,   &
                                   point_lmask, &
                                   mask_id )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_cells
       logical, intent(in)  :: point_lmask(nbr_cells)
       integer, intent(out) :: mask_id

     end subroutine fdef_point_lmask

  end interface

  ! --------------------------------------------------------------------

  interface fdef_point_connectivity

     subroutine fdef_point_connectivity ( point_id,            &
                                          nbr_points,          &
                                          nbr_connections,     &
                                          nbr_entries,         &
                                          point_connectivity )

       integer, intent (in) :: point_id
       integer, intent (in) :: nbr_points
       integer, intent (in) :: nbr_connections(nbr_points)
       integer, intent (in) :: nbr_entries
       integer, intent (in) :: point_connectivity(nbr_entries)

     end subroutine fdef_point_connectivity

  end interface

end module mo_finterface
