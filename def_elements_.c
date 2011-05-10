#include "cfortran.h"

     void def_elements_ ( int const grid_id,
			  int const nbr_vertices,
			  int const nbr_cells,
			  double const *x_vertices,
			  double const *y_vertices,
			  double const *vertex_to_cell ) {
  return; 
}

FCALLSCSUB6 (def_elements_, DEF_ELEMENTS_, def_elements_, INT, INT, INT, DOUBLEV, DOUBLEV, INTVV )
