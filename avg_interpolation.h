#include "utils.h"
#include "interpolation.h"

// the dependencies contain for each target corner index the source coordinates
// that to be used for its interpolation
void init_avg_interpolation (struct interpolation * interpolation,
                             struct const_dep_list deps);
