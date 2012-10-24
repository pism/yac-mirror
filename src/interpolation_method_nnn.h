#ifndef INTERPOLATION_METHOD_NNN_H
#define INTERPOLATION_METHOD_NNN_H

#include "interpolation_method.h"

/** \file interpolation_method_nnn.h
 *  \brief n nearest neighbour interpolation method
 *
 * point interpolation method that assigns each target point the average of
 * the n nearest non-masked source points. If the algorithm does not find n
 * source point, no value is assigned.
 */

 /** \example test_interpolation_method_nnn.c
 * This shows how the n-nearest-neighbour interpolation works
 */

/** \example test_interpolation_method_nnn_parallel.c
 * This contains a parallel example for the n-nearest-neighbour interpolation
 * method. The example uses four source processes and one target process.
 */

/**
 * constructor for a interpolation method of type interpolation_method_nnn
 * @param[in] search     global search object that is to be used for the interpolation
 * @param[in] field      sourcefield that is to be used for the interpolation
 * @param[in] n          number of nearest neighbours per target point
 * @param[in] points_idx which points set of the domain is to be used for the
 *                       interpolation
 *
 * \remarks all subdomains need to have a halo of at least one cell in order to be able to 
 */
struct interpolation_method *
new_interpolation_method_nnn(struct global_search * search,
                             struct coupling_field * field,
                             unsigned n, unsigned points_idx);

#endif // INTERPOLATION_METHOD_NNN_H
