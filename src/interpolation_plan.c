/**
 * @file interpolation_plan.c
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

#include <stdlib.h>
#include <string.h>

#include "interpolation_plan.h"

void yac_execute_interpolation_plan_element(struct interpolation_plan_element ** plan_stack,
                                            double *** input_data, double * output_data) {

   if (plan_stack[0] != NULL)
      plan_stack[0]->do_interpolation(plan_stack, input_data, output_data);
}

void yac_free_interpolation_plan_element(struct interpolation_plan_element * plan) {

   if (plan == NULL)
      return;

   plan->free_interpolation_plan_element(plan);
}

//-------------------------------------------------------------------------
// interpolation plan that assigning a fixed value a number of points/cells
//-------------------------------------------------------------------------

struct interpolation_plan_element_fixed {

   unsigned num_points;
   double fixed_value;
};

static void do_interpolation_fixed(struct interpolation_plan_element ** plan_stack,
                                   double *** input_data, double * output_data) {

   struct interpolation_plan_element_fixed * plan;

   plan = plan_stack[0]->child_data;

   unsigned i;

   for (i = 0; i < plan->num_points; ++i)
      output_data[i] = plan->fixed_value;

   if (plan_stack[1] != NULL)
      plan_stack[1]->do_interpolation(plan_stack+1, input_data, output_data+plan->num_points);
}

static void free_interpolation_plan_element_basic(struct interpolation_plan_element * plan) {

   free(plan->child_data);
}

void yac_init_interpolation_plan_element_fixed(struct interpolation_plan_element * plan, unsigned num_points,
                                               double fixed_value) {

   struct interpolation_plan_element_fixed * plan_fixed;

   plan_fixed = malloc(1 * sizeof(*plan_fixed));

   plan_fixed->num_points = num_points;
   plan_fixed->fixed_value = fixed_value;

   plan->child_data = plan_fixed;
   plan->do_interpolation = do_interpolation_fixed;
   plan->free_interpolation_plan_element = free_interpolation_plan_element_basic;
}

//----------------------------------------------------------------------------------
// interpolation plan that generates the output values by the sum of some input data
// points that are multiplied by a predefined value
//----------------------------------------------------------------------------------

struct interpolation_plan_element_wpointsum {

   unsigned num_interpolated_points;
   unsigned * src_indices;
   unsigned * num_src_per_tgt;
   double * weights;
   unsigned * num_remote_points_per_points_set;
   unsigned num_pointsets;
};

static void do_interpolation_wpointsum(struct interpolation_plan_element ** plan_stack,
                                       double *** input_data, double * output_data) {

   unsigned i, j, k;

   struct interpolation_plan_element_wpointsum * plan;

   plan = plan_stack[0]->child_data;

   for (i = 0, k = 0; i < plan->num_interpolated_points; ++i) {

      double sum = 0;

      for (j = 0; j < plan->num_src_per_tgt[i]; ++j, ++k)
         sum += input_data[plan->src_indices[k*3+0]][plan->src_indices[k*3+1]][plan->src_indices[k*3+2]] *
            plan->weights[k];

      output_data[i] = sum;
   }

   for (i = 0; i < plan->num_pointsets; ++i)
      if (plan->num_remote_points_per_points_set[i] > 0)
         input_data[0][i] += plan->num_remote_points_per_points_set[i];
   output_data += plan->num_interpolated_points;

   if (plan_stack[1] != NULL)
      plan_stack[1]->do_interpolation(plan_stack+1, input_data, output_data);

   for (i = 0; i < plan->num_pointsets; ++i)
      if (plan->num_remote_points_per_points_set[i] > 0)
         input_data[0][i] -= plan->num_remote_points_per_points_set[i];
}

static void free_interpolation_plan_element_wpointsum(struct interpolation_plan_element * plan) {

   struct interpolation_plan_element_wpointsum * plan_wp;

   plan_wp = plan->child_data;

   free(plan_wp->src_indices);
   free(plan_wp->num_src_per_tgt);
   free(plan_wp->weights);
   free(plan_wp->num_remote_points_per_points_set);

   free(plan_wp);
}

void yac_init_interpolation_plan_element_wpointsum(struct interpolation_plan_element * plan,
                                                   unsigned num_interpolated_points,
                                                   unsigned * src_indices,
                                                   unsigned * num_src_per_tgt, double * weights,
                                                   unsigned * num_remote_points_per_points_set,
                                                   unsigned num_pointsets) {

   struct interpolation_plan_element_wpointsum * plan_wp;

   plan_wp = malloc(1 * sizeof(*plan_wp));

   unsigned i;
   unsigned total_num_dependencies;

   for (i = 0, total_num_dependencies = 0; i < num_interpolated_points; ++i)
      total_num_dependencies += num_src_per_tgt[i];

   plan_wp->num_interpolated_points = num_interpolated_points;
   plan_wp->src_indices = malloc(3 * total_num_dependencies * sizeof(*(plan_wp->src_indices)));
   memcpy(plan_wp->src_indices, src_indices, 3 * total_num_dependencies * sizeof(*(plan_wp->src_indices)));
   plan_wp->num_src_per_tgt = malloc(num_interpolated_points * sizeof(*(plan_wp->num_src_per_tgt)));
   memcpy(plan_wp->num_src_per_tgt, num_src_per_tgt, num_interpolated_points * sizeof(*(plan_wp->num_src_per_tgt)));
   plan_wp->weights = malloc(total_num_dependencies * sizeof(*(plan_wp->weights)));
   memcpy(plan_wp->weights, weights, total_num_dependencies * sizeof(*(plan_wp->weights)));
   plan_wp->num_remote_points_per_points_set = malloc(num_pointsets *
                                                      sizeof(*(plan_wp->num_remote_points_per_points_set)));
   memcpy(plan_wp->num_remote_points_per_points_set, num_remote_points_per_points_set,
          num_pointsets * sizeof(*(plan_wp->num_remote_points_per_points_set)));
   plan_wp->num_pointsets = num_pointsets;

   plan->child_data = plan_wp;
   plan->do_interpolation = do_interpolation_wpointsum;
   plan->free_interpolation_plan_element = free_interpolation_plan_element_wpointsum;
}
