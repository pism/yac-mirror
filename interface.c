#include <stdlib.h>
#include <stdio.h>
#include "interface.h"
#include "grid.h"

     void cdef_grid ( int const comp_id,
                      int const ndim,
                      int * grid_shape,
                      int * grid_id ) {

       struct grid * grid;

       grid = malloc (1 * sizeof(grid[0]));

       *grid_id = (unsigned)grid;

       return;
}

/* -------------------------------------------------------------------------------- */

     void cdef_points  ( int const grid_id,
                         int const nbr_points,
                         int const nbr_cells,
                         double const *x_points,
                         double const *y_points,
                         int *point_id ) {

       *point_id = 1;
       return;
}

/* -------------------------------------------------------------------------------- */

     void cdef_elements ( int const grid_id,
                          int const nbr_vertices,
                          int const nbr_cells,
                          int *num_vertices_per_cell,
                          double *x_vertices,
                          double *y_vertices,
                          int *cell_to_vertex_in ) {

       unsigned int *nbr_vertices_per_cell;
       unsigned int *cell_to_vertex_dep;

       struct dep_list cell_to_vertex;
       struct grid unstruct_grid;

       /*  This causes compiler warnings. How do we get from signed to
           unsigned int as this is what set_dependencies requires? */

       nbr_vertices_per_cell = (unsigned *)num_vertices_per_cell;
       cell_to_vertex_dep = (unsigned *)cell_to_vertex_in;

       init_dep_list ( &cell_to_vertex );

       set_dependencies ( &cell_to_vertex,
                          nbr_cells,
                          nbr_vertices_per_cell,
                          cell_to_vertex_dep );

       init_unstruct_grid ( &unstruct_grid,
                            x_vertices,
                            y_vertices,
                            nbr_vertices,
                            cell_to_vertex);
       return;
}

/* -------------------------------------------------------------------------------- */

void cdef_cell_mask ( int const cell_id,
                      int const nbr_cells,
                      int * const cell_mask,
                      int * mask_id ) {

  *mask_id = 1;

  return;
}


/* -------------------------------------------------------------------------------- */

void cdef_point_mask ( int const point_id,
                       int const nbr_points,
                       int * const point_mask,
                       int * mask_id ) {

  *mask_id = 1;
  return;
}

/* -------------------------------------------------------------------------------- */

void cdef_point_connectivity ( int const point_id,
                               int const  nbr_points,
                               int * const nbr_connections,
                               int const nbr_entries,
                               int * const point_connectivity ) {

  return;
}

