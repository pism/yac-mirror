#include "interface.h"

     void def_grid ( int const comp_id,
		     int const ndim,
		     int * grid_shape,
		     int * grid_id ) {

  *grid_id = 1;
  return;
}

/* -------------------------------------------------------------------------------- */

     void def_points  ( int const grid_id,
			int const nbr_points,
			int const nbr_cells,
			double const *x_points,
			double const *y_points,
			int *point_id ) {

  *point_id = 1;
  return;
}

/* -------------------------------------------------------------------------------- */

     void def_elements ( int const grid_id,
			 int const nbr_vertices,
			 int const nbr_cells,
			 double const *x_vertices,
			 double const *y_vertices,
			 double const *vertex_to_cell ) {
  return; 
}

/* -------------------------------------------------------------------------------- */



void def_cell_mask ( int const cell_id,
                     int const nbr_cells,
                     int * const cell_mask,
                     int * mask_id ) {

  *mask_id = 1;
  return;
}


/* -------------------------------------------------------------------------------- */

void def_point_mask ( int const point_id,
                      int const nbr_points,
                      int * const point_mask,
                      int * mask_id ) {

  *mask_id = 1;
  return;
}

/* -------------------------------------------------------------------------------- */

void def_point_connectivity ( int const point_id,
                              int const  nbr_points,
                              int * const nbr_connections,
                              int const nbr_entries,
                              int * const point_connectivity ) {

  return;
}

