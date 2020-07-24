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
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef INTERPOLATION_METHOD_AVG_H
#define INTERPOLATION_METHOD_AVG_H

#include "interpolation_method.h"

/**
 * constructor for a interpolation method of type interpolation_method_avg
 * @param[in] search           global search object that is to be used for the
 *                             interpolation
 * @param[in] domain           %domain of the local process
 * @param[in] stack_name       name of the interpolation stack
 * @param[in] points           points to be used for the weight generation
 * @param[in] masks            mask to be used for the weight generation
 * @param[in] num_pointsets    number of point sets
 * @param[in] points_idx       which points set of the domain is to be used for
 *                             the interpolation
 * @param[in] distance_weighted specifies whether a distance weighted average is
 *                              to be used instead of a simple average
 * @param[in] partial_coverage specifies how to handle masked source points
 * \remark masks is only used if use_source_mask is true
 */
struct interpolation_method *
yac_new_interpolation_method_avg(struct global_search * search,
                                 struct domain * domain,
                                 char const * stack_name,
                                 struct points *** points,
                                 struct mask *** masks,
                                 unsigned num_pointsets,
                                 unsigned points_idx,
                                 unsigned distance_weighted,
                                 unsigned partial_coverage);

/**
 * constructor for a interpolation method of type interpolation_method_avg
 * @param[in] search           global search object that is to be used for the
 *                             interpolation
 * @param[in] domain           %domain of the local process
 * @param[in] stack_name       name of the interpolation stack
 * @param[in] points           points to be used for the weight generation
 * @param[in] masks            mask to be used for the weight generation
 * @param[in] num_pointsets    number of point sets
 * @param[in] points_idx       which points set of the domain is to be used for
 *                             the interpolation
 * @param[in] distance_weighted specifies whether a distance weighted average is
 *                              to be used instead of a simple average
 * @param[in] use_source_mask  specifies how to handle masked source points
 * @param[in] partial_coverage specifies how to handle masked source points
 */
struct interpolation_method *
yac_new_interpolation_method_avg_mask(struct global_search * search,
                                      struct domain * domain,
                                      char const * stack_name,
                                      struct points *** points,
                                      struct mask *** masks,
                                      unsigned num_pointsets,
                                      unsigned points_idx,
                                      unsigned distance_weighted,
                                      unsigned use_source_mask,
                                      unsigned partial_coverage);

#endif // INTERPOLATION_METHOD_AVG_H

