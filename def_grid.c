#include "cfortran.h"

void def_grid ( int comp_id,
                int ndim,
                int * grid_shape,
                int * grid_id ) {

  *grid_id = 1;
  return;
}

FCALLSCSUB4 ( def_grid, DEF_GRID, def_grid, INT, INT, INTV, PINT )
