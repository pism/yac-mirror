#ifndef INTERPOLATION_METHOD_FIXED_H
#define INTERPOLATION_METHOD_FIXED_H

#include "interpolation_method.h"
#include "communicator.h"

/** \file interpolation_method_fixed.h
 *  \brief interpolation method that assigns a fixed value
 *
 * Interpolates each target point by giving it a predefined fixed value that
 * was provided to \ref new_interpolation_method_fixed.
 */

/**
 * constructor for a interpolation method of type interpolation_method_fixed
 * @param[in] fixed_value value that is to be assigned to all points that need
 *                        to be interpolated
 * @param[in] search global search object
 * @param[in] comm communicator that contains a processes that are part of the
 *                 local domain in search
 * @return returns a pointer to an interpolation method
 */
struct interpolation_method *
new_interpolation_method_fixed(double fixed_value,
                               struct global_search * search,
                               struct communicator * comm);

#endif // INTERPOLATION_METHOD_FIXED_H
