#include "dep_list.h"
#include "interpolation.h"

/** \file avg_interpolation.h
  * \brief Simple average taking the values at the vertices
  *
  * For a target point falling into the cell values of the source cell
  * vertices are averaged to obtain a value for the target point. All
  * contributing vertex point get an equal weight. 
  *
  * @param[in] interpolation      interpolation weights and search results
  * @param[in] deps               the dependencies contain for each target corner index
  *                               the source coordinates that to be used for its interpolation
  *
 **/

// the dependencies contain for each target corner index the source coordinates
// that to be used for its interpolation

void init_avg_interpolation (struct interpolation * interpolation,
                             struct const_dep_list deps);
