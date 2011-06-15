#include "utils.h"
#include "interpolation.h"

void init_avg_interpolation (struct avg_interpolation * interpolation,
                             struct const_dep_list deps);

void do_avg_interpolation (struct avg_interpolation interpolation,
                           double * src_data_points,
                           double * tgt_data_points);
