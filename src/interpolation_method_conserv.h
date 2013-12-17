/**
 * @file interpolation_method_conserv.h
 * @brief n nearest neighbour interpolation method
 *
 * cell-based 1st order conservative remapping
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

#ifndef INTERPOLATION_METHOD_CONSERV_H
#define INTERPOLATION_METHOD_CONSERV_H

 /** \example test_interpolation_method_conserv.c
 * This shows how the conservative remapping interpolation works
 */

 /** \example test_interpolation_method_conserv_parallel.c
 * This shows how the parallel conservative remapping interpolation works
 */

#include "interpolation_method.h"

/** \file interpolation_method_conserv.h
 *  \brief 1st order conservative interpolation method
 *
 * cell interpolation method that searches for each target cell the overlapping
 * source cells. Polygon intersections are determined and partial areas are 
 * calculated. The target value is determined by adding up the partial contributions
 * from each overlapping source cell. Weights are provided as partial areas nomalised
 * by the target cell area.
 *
 * Currently it is assumend that the first struct points of each subdomain is of type
 * CELL. This is used for the interpolation.
 */

enum interpolation_method_conserv_mask_handing  {

   CONSERV_NO_INTERP, //!< target cells for which one or more associated source
                      //!< cells are masked will not be interpolated
   CONSERV_PARTIAL,   //!< if not all associated source cells are masked, the
                      //!< interpolated value will be determined by the contributions
                      //!< of the remaining cells
   CONSERV_IGNORE,    //!< ignores the mask (this is the default)
};

/**
 * constructor for a interpolation method of type interpolation_method_conserv
 * @param[in] search     global search object that is to be used for the interpolation
 * @param[in] field      sourcefield that is to be used for the interpolation
 * @param[in] points_idx which points set of the domain is to be used for the
 *                       interpolation
 */
struct interpolation_method *
new_interpolation_method_conserv ( struct global_search * search,
                                   struct coupling_field * field,
                                   unsigned points_idx );

/**
 * constructor for a interpolation method of type interpolation_method_conserv
 * @param[in] search        global search object that is to be used for the interpolation
 * @param[in] field         sourcefield that is to be used for the interpolation
 * @param[in] mask_handling specifies how to handle masked source cells
 * @param[in] points_idx    which points set of the domain is to be used for the
 *                          interpolation
 */
struct interpolation_method *
new_interpolation_method_conserv_mask ( struct global_search * search,
                                        struct coupling_field * field,
                                        unsigned points_idx,
                                        enum interpolation_method_conserv_mask_handing mask_handling );

#endif // INTERPOLATION_METHOD_CONSERV_H
