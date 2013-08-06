/**
 * @file interpolation_method_avg.h
 * @brief simple average interpolation method
 *
 * point interpolation method that search for each target point the source cell into
 * which it falls. It then uses the average of the values of the respective cells
 * to interpolate the target points.
 *
 * Currently it is assumend that the first struct points of each subdomain is of type
 * CORNER. This is used for the interpolation.
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#ifndef INTERPOLATION_METHOD_AVG_H
#define INTERPOLATION_METHOD_AVG_H

#include "interpolation_method.h"

enum interpolation_method_avg_mask_handing  {

   AVG_NO_INTERP, //!< target points for which one or more associated target
                  //!< points are masked will not be interpolated
   AVG_PARTIAL,   //!< if not all associated source points are masked, the
                  //!< interpolated value will be computed by the average of
                  //!< of the remaining points
   AVG_IGNORE,    //!< ignores the mask (this is the default)
};

/**
 * constructor for a interpolation method of type interpolation_method_avg
 * @param[in] search     global search object that is to be used for the interpolation
 * @param[in] field      sourcefield that is to be used for the interpolation
 * @param[in] points_idx which points set of the domain is to be used for the
 *                       interpolation
 */
struct interpolation_method *
new_interpolation_method_avg(struct global_search * search,
                             struct coupling_field * field,
                             unsigned points_idx);

/**
 * constructor for a interpolation method of type interpolation_method_avg
 * @param[in] search        global search object that is to be used for the interpolation
 * @param[in] field         sourcefield that is to be used for the interpolation
 * @param[in] mask_handling specifies how to handle masked source points
 * @param[in] points_idx    which points set of the domain is to be used for the
 *                          interpolation
 */
struct interpolation_method *
new_interpolation_method_avg_mask(struct global_search * search,
                                  struct coupling_field * field,
                                  unsigned points_idx,
                                  enum interpolation_method_avg_mask_handing mask_handling);

#endif // INTERPOLATION_METHOD_AVG_H
