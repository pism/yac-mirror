#ifndef INTERPOLATION_METHOD_AVG_H
#define INTERPOLATION_METHOD_AVG_H

#include "interpolation_method.h"

struct interpolation_method *
new_interpolation_method_avg(struct global_search * search,
                             struct coupling_field * field);

#endif // INTERPOLATION_METHOD_AVG_H
