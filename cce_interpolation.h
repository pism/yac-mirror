#include "utils.h"
#include "interpolation.h"

// the dependencies contain for each target corner index a source cell
// that is to be used for its interpolation
void init_cce_interpolation (struct interpolation * interpolation,
                             struct points * src_points,
                             struct points tgt_points,
                             struct const_dep_list deps);
                             