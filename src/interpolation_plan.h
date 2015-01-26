/**
 * @file interpolation_plan.h
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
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

#ifndef INTERPLOATION_PLAN_H
#define INTERPLOATION_PLAN_H

/** \example test_interpolation_plan.c
 * This shows how to use interpolation plan elements
 */

/**
 * interpolation plan element data structure
 */
struct interpolation_plan_element {

   void (*do_interpolation)(struct interpolation_plan_element ** plan_stack,
                            double *** input_dat, double * output_data);
   void (*free_interpolation_plan_element)(struct interpolation_plan_element * plan);

   void * child_data;
};

/**
 * generates an interpolation plan element that assigns a given fixed
 * value to each point
 *
 * @param[in,out] plan        interpolation plan element
 * @param[in]     num_points  number of points to be interpolated
 * @param[in]     fixed_value fixed value to be assigned to each point
 */
void yac_init_interpolation_plan_element_fixed(struct interpolation_plan_element * plan,
                                               unsigned num_points,
                                               double fixed_value);

/**
 * generates an interpolation plan element that assigns a weighted sum
 * to each point
 *
 * @param[in,out] plan                    interpolation plan element
 * @param[in]     num_interpolated_points number of points to be interpolated
 * @param[in]     src_indices             specifies the source points that are
 *                                        to be used for the interpolation of each
 *                                        target point
 * @param[in]     num_src_per_tgt         contains for each target point the
 *                                        number of source points that are to be
 *                                        used for its interpolation
 * @param[in]     weights                 weights for each source-target relation
 * @param[in]     num_remote_points_per_points_set number of source points from other
 *                                        source processes that are required for
 *                                        the interpolation
 * @param[in]     num_pointsets           number of struct points per subdomain
 *
 * \remarks src_indices has size 3*SUM(num_src_per_tgt[0..num_interpolated_points-1]),
 *          each entry contains three values, which are the indices to the
 *          input_data argument of routine \ref yac_execute_interpolation_plan_element
 */
void yac_init_interpolation_plan_element_wpointsum(struct interpolation_plan_element * plan,
                                                   unsigned num_interpolated_points,
                                                   unsigned * src_indices,
                                                   unsigned * num_src_per_tgt, double * weights,
                                                   unsigned * num_remote_points_per_points_set,
                                                   unsigned num_pointsets);

/**
 * does an interpolation based on interpolation plans on the stack
 *
 * param[in]  plan_stack  stack containing all interpolation plans to be executed\n
 *                        the last entry has to be NULL
 * param[in]  input_data  field data of the local process\n
 *                        the first entry in input_data contains an array with data that
 *                        was received from other processes as specified by the
 *                        interpolation methods
 * param[out] output_data interpolated points/cells, the order is specified by the
 *                        interpolation method that generated the respective plan
 */
void yac_execute_interpolation_plan_element(struct interpolation_plan_element ** plan_stack,
                                            double *** input_data, double * output_data);

/**
 * frees all memory that is allocated within the given interpolation plan
 */
void yac_free_interpolation_plan_element(struct interpolation_plan_element * plan);

#endif // INTERPLOATION_PLAN_H
