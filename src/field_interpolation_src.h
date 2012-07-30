#ifndef FIELD_INTERPOLATION_SRC_H
#define FIELD_INTERPOLATION_SRC_H

#include "field_interpolation.h"

/**
 * constructor for a field_interpolation on the source side
 * @param[in] field            field to be used in the interpolation
 * @param[in] search           global search used as the basis for the interpolation
 * @param[in] other_field_name name of the source field
 * @param[in] methods          interpolation method stack that is to be used for the interpolation
 * @return field interpolation object
 *
 * @remarks The interpolation starts by applying the first entry in methods to the points
 *          that are to be interpolated. All points that could not be interpolated are
 *          are passed to next interpolation in methods. This is done recursively until
 *          until the last entry in methods is reached.
 * @remarks the last entry in methods has to be NULL
 */
struct field_interpolation *
new_field_interpolation_src(struct coupling_field * field,
                            struct global_search * search,
                            char * other_field_name,
                            struct interpolation_method ** methods);

#endif // FIELD_INTERPOLATION_SRC_H
