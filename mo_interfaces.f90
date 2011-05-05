module mo_interfaces

  interface def_elements

     subroutine def_elements_real ( grid_id,      &
                                    nbr_vertices, &
                                    nbr_cells,    &
                                    x_vertices,   &
                                    y_vertices,   &
                                    vertex_to_cell )

       integer, intent(in)  :: grid_id
       integer, intent(in)  :: nbr_vertices
       integer, intent(in)  :: nbr_cells

       real, intent(in)     :: x_vertices(nbr_vertices)
       real, intent(in)     :: y_vertices(nbr_vertices)

       integer, intent(in)  :: vertex_to_cell(nbr_cells,nbr_vertices)

     end subroutine def_elements_real

     subroutine def_elements_dble ( grid_id,      &
                                    nbr_vertices, &
                                    nbr_cells,    &
                                    x_vertices,   &
                                    y_vertices,   &
                                    vertex_to_cell )

       integer, intent(in)          :: grid_id
       integer, intent(in)          :: nbr_vertices
       integer, intent(in)          :: nbr_cells

       double precision, intent(in) :: x_vertices(nbr_vertices)
       double precision, intent(in) :: y_vertices(nbr_vertices)

       integer, intent(in)          :: vertex_to_cell(nbr_cells,nbr_vertices)

     end subroutine def_elements_dble

  end interface

end module mo_interfaces
