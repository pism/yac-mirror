subroutine def_elements ( grid_id,      &
                          nbr_vertices, &
                          nbr_cells,    &
                          x_vertices,   &
                          y_vertices,   &
                          vertex_to_cell )

   integer, intent(in)  :: grid_id
   integer, intent(in)  :: nbr_vertices
   integer, intent(in)  :: nbr_cells

   real(wp), intent(in) :: x_vertices(nbr_vertices)
   real(wp), intent(in) :: y_vertices(nbr_vertices)

   real(wp), intent(in) :: vertex_to_cell(nbr_cells,nbr_vertices)

   gptr => grids(grid_id)

   gptr%nbr_vertices   = nbr_vertices
   gptr%nbr_cells      = nbr_cells

   allocate(gptr%x_vertices(nbr_vertices), &
            gptr%y_vertices(nbr_vertices))

   allocate(gptr%vertex_to_cell(nbr_cells,nbr_vertices))

   gptr%x_vertices     = x_vertices
   gptr%y_vertices     = y_vertices
   gptr%vertex_to_cell = vertex_to_cell

end subroutine def_elements
