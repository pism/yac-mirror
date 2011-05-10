#include "cfortran.h"

void def_point_mask ( int const point_id,
                      int const nbr_points,
                      int * const point_mask,
                      int * mask_id ) {

  *mask_id = 1;
  return;
}

FCALLSCSUB4 ( def_point_mask, DEF_POINT_MASK, def_point_mask, INT, INT, INTV, PINT )
