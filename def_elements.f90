
subroutine fdef_elements_real ( grid_id,         &
                                nbr_vertices,    &
                                nbr_cells,       &
                                x_vertices_real, &
                                y_vertices_real, &
                                vertex_to_cell )

  use mo_interface, dummy => fdef_elements_real

  integer, intent(in) :: grid_id
  integer, intent(in) :: nbr_vertices
  integer, intent(in) :: nbr_cells

  real, intent(in)    :: x_vertices_real(nbr_vertices)
  real, intent(in)    :: y_vertices_real(nbr_vertices)

  integer, intent(in) :: vertex_to_cell(nbr_cells,nbr_vertices)

  double precision    ::  x_vertices(nbr_vertices)
  double precision    ::  y_vertices(nbr_vertices)

  x_vertices(:) = dble(x_vertices_real(:))
  y_vertices(:) = dble(y_vertices_real(:))

  call cdef_elements  ( grid_id,      &
                        nbr_vertices, &
                        nbr_cells,    &
                        x_vertices,   &
                        y_vertices,   &
                        vertex_to_cell )  

end subroutine fdef_elements_real

subroutine fdef_elements_dble ( grid_id,      &
                                nbr_vertices, &
                                nbr_cells,    &
                                x_vertices,   &
                                y_vertices,   &
                                vertex_to_cell )

  use mo_interface, dummy => fdef_elements_dble

  integer, intent(in)          :: grid_id
  integer, intent(in)          :: nbr_vertices
  integer, intent(in)          :: nbr_cells

  double precision, intent(in) :: x_vertices(nbr_vertices)
  double precision, intent(in) :: y_vertices(nbr_vertices)

  integer, intent(in)          :: vertex_to_cell(nbr_cells,nbr_vertices)

  call cdef_elements  ( grid_id,      &
                        nbr_vertices, &
                        nbr_cells,    &
                        x_vertices,   &
                        y_vertices,   &
                        vertex_to_cell )  

end subroutine fdef_elements_dble

