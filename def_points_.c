#include "cfortran.h"

     void def_points_ ( int const grid_id,
		        int const nbr_points,
		        int const nbr_cells,
		        double const *x_points,
		        double const *y_points,
		        int *point_id ) { 

  *point_id = 1;
  return;
}

FCALLSCSUB6 (def_points_, DEF_POINTS_, def_points_, INT, INT, INT, DOUBLEV, DOUBLEV, PINT )
