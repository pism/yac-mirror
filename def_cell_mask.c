#include "cfortran.h"

void def_cell_mask ( int const cell_id,
                     int const nbr_cells,
                     int * const cell_mask,
                     int * mask_id ) {

  *mask_id = 1;
  return;
}

FCALLSCSUB4 ( def_cell_mask, DEF_CELL_MASK, def_cell_mask, INT, INT, INTV, PINT )
