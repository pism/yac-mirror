
/** \file wavg_interpolation.h
  * \brief Weighted average taking the values at the vertices
  *
  * For a target point falling into the cell values of the source cell
  * vertices are averaged to obtain a value for the target point. The
  * vertex points are weighted by their distance to the target point.
  *
 **/

#include "dep_list.h"
#include "interpolation.h"

/** 
  * the dependencies contain for each target corner index the source coordinates
  * that are to be used for its interpolation
  *
 **/
void init_wavg_interpolation (struct interpolation * interpolation,
                              struct grid src_grid, struct grid tgt_grid,
                              struct const_dep_list deps);
