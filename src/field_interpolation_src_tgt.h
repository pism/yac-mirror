#ifndef FIELD_INTERPOLATION_SRC_TGT_H
#define FIELD_INTERPOLATION_SRC_TGT_H

#include "field_interpolation.h"

struct field_interpolation *
new_field_interpolation_src_tgt(struct coupling_field * field,
                                struct global_search * search,
                                char * other_field_name,
                                struct interpolation_method ** methods);

#endif // FIELD_INTERPOLATION_SRC_TGT_H
