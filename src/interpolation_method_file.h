/**
 * @file interpolation_method_file.h
 * @brief weight file based interpolation method
 *
 * point interpolation method that reads weights from a file in SCRIP format
 *
 * @copyright Copyright  (C)  2015 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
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

#ifndef INTERPOLATION_METHOD_FILE_H
#define INTERPOLATION_METHOD_FILE_H

#include "interpolation_method.h"

 /** \example test_interpolation_method_file.c
 * This shows how the file interpolation works
 */

/** \example test_interpolation_method_file_parallel.c
 * This contains a parallel example for the file interpolation method. The
 * example uses four source processes and one target process.
 */
 
/**
 * constructor for a interpolation method of type interpolation_method_file
 * @param[in] search        global search object that is to be used for the
 *                          interpolation
 * @param[in] domain        %domain of the local process
 * @param[in] stack_name    name of the interpolation stack
 * @param[in] num_pointsets number of point sets of the field
 * @param[in] points_idx    which points set of the field is to be used for the
 *                          interpolation
 * @param[in] location      location of the data points
 * @param[in] filenname     name of file that contains the link and weights
 *                          information
 */
struct interpolation_method *
yac_new_interpolation_method_file(struct global_search * search,
                                  struct domain * domain,
                                  char const * stack_name,
                                  unsigned num_pointsets,
                                  unsigned points_idx,
                                  enum yac_location location,
                                  char const * file_name);

#endif // INTERPOLATION_METHOD_FILE_H
