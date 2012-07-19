#ifndef FIELD_INTERPOLATION_TGT_H
#define FIELD_INTERPOLATION_TGT_H

#include "field_interpolation.h"

enum field_interpolation_tgt_mask_handling {

   TGT_IGNORE_MASK, //!< ignores the mask (this is the default)
   TGT_NO_INTERP,   //!< masked target points will no be
                    //!< interpolated
};

struct field_interpolation *
new_field_interpolation_tgt(struct coupling_field * field,
                            struct global_search * search,
                            char * other_field_name);

struct field_interpolation *
new_field_interpolation_tgt_mask(struct coupling_field * field,
                                 struct global_search * search,
                                 char * other_field_name,
                                 enum field_interpolation_tgt_mask_handling mask_handling);

#endif // FIELD_INTERPOLATION_TGT_H
