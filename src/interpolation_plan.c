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

#include "utils.h"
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

static void get_link_data_fixed(struct interpolation_plan_element ** plan_stack,
                                int *** global_indices,
                                unsigned * num_links_per_plan,
                                unsigned * num_weights_per_link_per_plan,
                                unsigned ** num_links_per_tgt_per_plan,
                                int ** src_indices_per_plan,
                                unsigned ** pointset_indices_per_plan,
                                double ** weights_per_plan) {

  yac_internal_abort_message("ERROR(get_link_data_fixed): interpolation plan"
                             " get_link_data does not yet support interpolation fixed_value"
                             " for writing the interpolation stack into a file!",
                             __FILE__, __LINE__);
}

void yac_init_interpolation_plan_element_fixed(struct interpolation_plan_element * plan, unsigned num_points,
                                               double fixed_value) {

   struct interpolation_plan_element_fixed * plan_fixed;

   plan_fixed = malloc(1 * sizeof(*plan_fixed));

   plan_fixed->num_points = num_points;
   plan_fixed->fixed_value = fixed_value;

   plan->child_data = plan_fixed;
   plan->do_interpolation = do_interpolation_fixed;
   plan->get_link_data = get_link_data_fixed;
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

static void
get_link_data_wpointsum(struct interpolation_plan_element ** plan_stack,
                        int *** global_indices,
                        unsigned * num_links_per_plan,
                        unsigned * num_weights_per_link_per_plan,
                        unsigned ** num_links_per_tgt_per_plan,
                        int ** src_indices_per_plan,
                        unsigned ** pointset_indices_per_plan,
                        double ** weights_per_plan) {

  struct interpolation_plan_element_wpointsum * plan =
    plan_stack[0]->child_data;

  unsigned total_num_links = 0;

  for (unsigned i = 0; i < plan->num_interpolated_points; ++i)
    total_num_links += plan->num_src_per_tgt[i];

  *num_links_per_plan = total_num_links;
  *num_weights_per_link_per_plan = 1;
  *num_links_per_tgt_per_plan =
    malloc(plan->num_interpolated_points *
           sizeof(**num_links_per_tgt_per_plan));
  memcpy(*num_links_per_tgt_per_plan, plan->num_src_per_tgt,
         plan->num_interpolated_points *
         sizeof(**num_links_per_tgt_per_plan));
  *src_indices_per_plan =
    malloc(total_num_links * sizeof(**src_indices_per_plan));
  *pointset_indices_per_plan =
    malloc(total_num_links * sizeof(**pointset_indices_per_plan));
  *weights_per_plan = malloc(total_num_links * sizeof(**weights_per_plan));
  memcpy(*weights_per_plan, plan->weights,
         total_num_links * sizeof(**weights_per_plan));

  for (unsigned i = 0, k = 0; i < plan->num_interpolated_points; ++i) {
    for (unsigned j = 0; j < plan->num_src_per_tgt[i]; ++j, ++k) {
      (*src_indices_per_plan)[k] =
        global_indices[plan->src_indices[k*3+0]]
                      [plan->src_indices[k*3+1]]
                      [plan->src_indices[k*3+2]];
      (*pointset_indices_per_plan)[k] = plan->src_indices[k*3+1];
    }
  }

  for (unsigned i = 0; i < plan->num_pointsets; ++i)
    if (plan->num_remote_points_per_points_set[i] > 0)
      global_indices[0][i] += plan->num_remote_points_per_points_set[i];

  if (plan_stack[1] != NULL)
    plan_stack[1]->get_link_data(plan_stack+1, global_indices,
                                 num_links_per_plan+1,
                                 num_weights_per_link_per_plan+1,
                                 num_links_per_tgt_per_plan+1,
                                 src_indices_per_plan+1,
                                 pointset_indices_per_plan+1,
                                 weights_per_plan+1);

  for (unsigned i = 0; i < plan->num_pointsets; ++i)
    if (plan->num_remote_points_per_points_set[i] > 0)
      global_indices[0][i] -= plan->num_remote_points_per_points_set[i];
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

   plan_wp->num_interpolated_points          = num_interpolated_points;
   plan_wp->src_indices                      = malloc(3 * total_num_dependencies * sizeof(*(plan_wp->src_indices)));
   plan_wp->num_src_per_tgt                  = malloc(num_interpolated_points * sizeof(*(plan_wp->num_src_per_tgt)));
   plan_wp->weights                          = malloc(total_num_dependencies * sizeof(*(plan_wp->weights)));
   plan_wp->num_remote_points_per_points_set = malloc(num_pointsets * sizeof(*(plan_wp->num_remote_points_per_points_set)));
   plan_wp->num_pointsets                    = num_pointsets;
   memcpy(plan_wp->num_remote_points_per_points_set,
          num_remote_points_per_points_set,
          num_pointsets * sizeof(*(plan_wp->num_remote_points_per_points_set)));
   memcpy(plan_wp->weights,
          weights,
          total_num_dependencies * sizeof(*(plan_wp->weights)));
   memcpy(plan_wp->num_src_per_tgt,
          num_src_per_tgt,
          num_interpolated_points * sizeof(*(plan_wp->num_src_per_tgt)));
   memcpy(plan_wp->src_indices, src_indices, 3 * total_num_dependencies * sizeof(*(plan_wp->src_indices)));

   plan->child_data                          = plan_wp;
   plan->do_interpolation                    = do_interpolation_wpointsum;
   plan->get_link_data                       = get_link_data_wpointsum;
   plan->free_interpolation_plan_element     = free_interpolation_plan_element_wpointsum;
}

void yac_get_link_data(struct interpolation_plan_element ** plan_stack,
                       int *** global_indices,
                       unsigned ** num_links_per_point_set,
                       unsigned num_pointsets,
                       unsigned * num_weights_per_link,
                       unsigned ** num_links_per_tgt, int ** src_indices,
                       unsigned ** pointset_indices, double ** weights) {

  *num_links_per_point_set =
    calloc(num_pointsets, sizeof(**num_links_per_point_set));

  unsigned num_plans = 0;

  for (; plan_stack[num_plans] != NULL; ++num_plans);
  
  if (num_plans == 0) {

    *num_weights_per_link = 0;
    *num_links_per_tgt = NULL;
    *src_indices = NULL;
    *pointset_indices = NULL;
    *weights = NULL;
    return;
  }

  //----------------------------
  // get results from plan stack
  //----------------------------

  unsigned * num_links_per_plan = malloc(num_plans * sizeof(*num_links_per_plan));
  unsigned * num_weights_per_link_per_plan =
    malloc(num_plans * sizeof(*num_weights_per_link_per_plan));
  unsigned ** num_links_per_tgt_per_plan =
    calloc(num_plans, sizeof(*num_links_per_tgt_per_plan));
  int ** src_indices_per_plan =
    calloc(num_plans, sizeof(*src_indices_per_plan));
  unsigned ** pointset_indices_per_plan =
    calloc(num_plans, sizeof(*pointset_indices_per_plan));
  double ** weights_per_plan = calloc(num_plans, sizeof(*weights_per_plan));

  plan_stack[0]->get_link_data(plan_stack, global_indices,
                               num_links_per_plan,
                               num_weights_per_link_per_plan,
                               num_links_per_tgt_per_plan,
                               src_indices_per_plan, pointset_indices_per_plan,
                               weights_per_plan);

  unsigned total_num_links = 0;
  unsigned max_num_weights_per_link = 0;
  unsigned num_tgt = 0;

  //------------------------------
  // make results plan independant
  //------------------------------

  for (unsigned i = 0; i < num_plans; ++i) {

    unsigned curr_num_links = num_links_per_plan[i];
    unsigned curr_num_tgt = 0;
    total_num_links += curr_num_links;
    while(curr_num_links > 0) {
      curr_num_links -= num_links_per_tgt_per_plan[i][curr_num_tgt++];
    }
    num_tgt += curr_num_tgt;

    if (num_weights_per_link_per_plan[i] > max_num_weights_per_link)
      max_num_weights_per_link = num_weights_per_link_per_plan[i];

    for (unsigned j = 0; j < num_links_per_plan[i]; ++j)
      (*num_links_per_point_set)[pointset_indices_per_plan[i][j]]++;
  }
  *num_weights_per_link = max_num_weights_per_link;

  *num_links_per_tgt = malloc(num_tgt * sizeof(**num_links_per_tgt));
  *src_indices = malloc(total_num_links * sizeof(**src_indices));
  *pointset_indices = malloc(total_num_links * sizeof(**pointset_indices));
  *weights = malloc(max_num_weights_per_link * total_num_links *
                    sizeof(**weights));

  for (unsigned i = 0, k = 0, l = 0; i < num_plans; ++i) {

    unsigned curr_num_weights_per_link = num_weights_per_link_per_plan[i];

    for (unsigned j = 0, curr_num_links = num_links_per_plan[i];
         curr_num_links > 0; ++j, ++k) {

      unsigned curr_num_links_per_tgt = num_links_per_tgt_per_plan[i][j];
      curr_num_links -= curr_num_links_per_tgt;
      (*num_links_per_tgt)[k] = curr_num_links_per_tgt;
    }

    for (unsigned j = 0; j < num_links_per_plan[i]; ++j, ++l) {

      (*src_indices)[l] = src_indices_per_plan[i][j];
      (*pointset_indices)[l] = pointset_indices_per_plan[i][j];
      for (unsigned m = 0; m < curr_num_weights_per_link; ++m)
        (*weights)[l*max_num_weights_per_link + m] =
          weights_per_plan[i][j*curr_num_weights_per_link + m];
      for (unsigned m  = curr_num_weights_per_link;
           m < max_num_weights_per_link; ++m)
        (*weights)[l*max_num_weights_per_link + m] = 0;
    }
  }

  //---------
  // clean up
  //---------

  for (unsigned i = 0; i < num_plans; ++i) {
    free(num_links_per_tgt_per_plan[i]);
    free(src_indices_per_plan[i]);
    free(pointset_indices_per_plan[i]);
    free(weights_per_plan[i]);
  }

  free(num_links_per_plan);
  free(num_weights_per_link_per_plan);
  free(num_links_per_tgt_per_plan);
  free(src_indices_per_plan);
  free(pointset_indices_per_plan);
  free(weights_per_plan);
}
