#ifndef FIELD_INTERPOLATION_SRC_H
#define FIELD_INTERPOLATION_SRC_H

#include "field_interpolation.h"

struct field_interpolation *
new_field_interpolation_src(struct coupling_field * field,
                            struct global_search * search,
                            char * other_field_name,
                            struct interpolation_method ** methods);

#endif // FIELD_INTERPOLATION_SRC_H
