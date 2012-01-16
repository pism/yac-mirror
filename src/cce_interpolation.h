#include "dep_list.h"
#include "interpolation.h"

/** \file .cce_interpolation.h
  * \brief Simple average taking all available values of a cell
  *
  * Values at corners, cells, and edges (cce) are averaged to obtain a
  * value for the traget point. All contributing source points get an
  * equal weight. 
  *
  * @param[in] interpolation      interpolation weights and search results
  * @param[in] deps               the dependencies contain for each target corner index
  *                               a source cell that is to be used for its interpolation
  * @param[in] src_points         list of source points 
  * @param[in] tgt_points         list of target points 
  *
 **/

void init_cce_interpolation (struct interpolation * interpolation,
                             struct points * src_points,
                             struct points tgt_points,
                             struct const_dep_list deps);
                             
