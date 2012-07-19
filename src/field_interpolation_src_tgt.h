#ifndef FIELD_INTERPOLATION_SRC_TGT_H
#define FIELD_INTERPOLATION_SRC_TGT_H

#include "field_interpolation.h"
#include "field_interpolation_tgt.h"

/**
 * constructor for a field_interpolation where both sides are source and target
 * @param[in] field            field to be used in the interpolation
 * @param[in] search           global search used as the basis for the interpolation
 * @param[in] other_field_name name of the exchange partner field
 * @param[in] methods          interpolation method stack that is to be used for the interpolation
 * @param[in] points_idx       which points set is to of the domain is to interpolated
 * @return field interpolation object
 */
struct field_interpolation *
new_field_interpolation_src_tgt(struct coupling_field * field,
                                struct global_search * search,
                                char * other_field_name,
                                struct interpolation_method ** methods,
                                unsigned points_idx);

/**
 * constructor for a field_interpolation where both sides are source and target
 * @param[in] field            field to be used in the interpolation
 * @param[in] search           global search used as the basis for the interpolation
 * @param[in] other_field_name name of the exchange partner field
 * @param[in] methods          interpolation method stack that is to be used for the interpolation
 * @param[in] points_idx       which points set is to of the domain is to interpolated
 * @param[in] mask_handling    how to handle masked target points
 * @return field interpolation object
 */
struct field_interpolation *
new_field_interpolation_src_tgt_mask(struct coupling_field * field,
                                     struct global_search * search,
                                     char * other_field_name,
                                     struct interpolation_method ** methods,
                                     unsigned points_idx,
                                     enum field_interpolation_tgt_mask_handling mask_handling);

#endif // FIELD_INTERPOLATION_SRC_TGT_H
