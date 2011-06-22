#include "utils.h"
#include "interpolation.h"

// the dependencies contain for each target corner index the source coordinates
// that to be used for its interpolation
void init_wavg_interpolation (struct interpolation * interpolation,
                              struct grid src_grid, struct grid tgt_grid,
                              struct const_dep_list deps);
