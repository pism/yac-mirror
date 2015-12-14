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
   void (*get_link_data)(struct interpolation_plan_element ** plan_stack,
                         int *** global_indices,
                         unsigned * num_links_per_plan,
                         unsigned * num_weights_per_link_per_plan,
                         unsigned ** num_links_per_tgt_per_plan,
                         int ** src_indices_per_plan,
                         unsigned ** pointset_indices_per_plan,
                         double ** weights_per_plan);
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
 * @param[in]  plan_stack  stack containing all interpolation plans to be executed\n
 *                         the last entry has to be NULL
 * @param[in]  input_data  field data of the local process\n
 *                         the first entry in input_data contains an array with data that
 *                         was received from other processes as specified by the
 *                         interpolation methods
 * @param[out] output_data interpolated points/cells, the order is specified by the
 *                         interpolation method that generated the respective plan
 */
void yac_execute_interpolation_plan_element(struct interpolation_plan_element ** plan_stack,
                                            double *** input_data, double * output_data);

/**
 * returns link data for a given interpolation plan stack
 *
 * @param[in] plan_stack               stack containing all interpolation plans to
 *                                     be executed\n the last entry has to be NULL
 * @param[in] global_indices           global indices of the local process\n the
 *                                     first entry in global_indices contains an
 *                                     array with remote global indices requested
 *                                     by the respective interpolation method (see
 *                                     argument input_data of
 *                                     \ref yac_execute_interpolation_plan_element)
 * @param[out] num_links_per_point_set number of links per point set
 * @param[in]  num_pointsets           number of point set
 * @param[out] num_weights_per_link    number of weights stored per link
 * @param[out] num_links_per_tgt       number of links stored per target point
 * @param[out] src_indices             source indices of all links
 * @param[out] pointset_indices        point set index for each source point
 * @param[out] weights                 weights for each link
 *
 * @remark the target index for each link can be determined by the
 *         global_indices returned by \ref yac_do_search_interpolation_method in
 *         combination with num_links_per_tgt_per_plan
 * @remark the routine allocates all output array internally and the user must
 *         ensure that they are freed once they are not needed anymore
 * @remark not all interpolation plan types support this method (e.g. fixed)
 */
void yac_get_link_data(struct interpolation_plan_element ** plan_stack,
                       int *** global_indices,
                       unsigned ** num_links_per_point_set,
                       unsigned num_pointsets,
                       unsigned * num_weights_per_link,
                       unsigned ** num_links_per_tgt, int ** src_indices,
                       unsigned ** pointset_indices, double ** weights);

/**
 * frees all memory that is allocated within the given interpolation plan
 */
void yac_free_interpolation_plan_element(struct interpolation_plan_element * plan);

#endif // INTERPLOATION_PLAN_H
