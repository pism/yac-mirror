#define VERBOSE

/**
 * @file test_interpolation_plan.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *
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
 *
 */

#include "tests.h"
#include "interpolation_plan.h"

int main (void) {

   unsigned i;

   {
      struct interpolation_plan_element plan;

      unsigned num_points = 5;
      unsigned fixed_value = 1337.0;

      yac_init_interpolation_plan_element_fixed(&plan, num_points, fixed_value);

      struct interpolation_plan_element *plan_stack[] = {&plan, NULL};

      double output_data[] = {-1, -1, -1, -1, -1, -1};

      yac_execute_interpolation_plan_element(plan_stack, NULL, output_data);

      double ref_output_data[] = {fixed_value, fixed_value, fixed_value,
                                  fixed_value, fixed_value, -1};

      for (i = 0; i < sizeof(ref_output_data) / sizeof(ref_output_data[0]); ++i)
         if (ref_output_data[i] != output_data[i])
            PUT_ERR("error in output_data\n");

      yac_free_interpolation_plan_element(&plan);
   }

   {
      struct interpolation_plan_element plan_1, plan_2;

      unsigned num_points_1 = 5;
      unsigned num_src_per_tgt[5] = {1,2,3,2,1};
      unsigned src_indices[][3] = {{0,0,0}, {0,0,0},{0,0,1}, {0,0,0},{0,0,1},{0,0,2},
                                   {1,0,0},{1,0,1}, {1,0,0}};
      double weights[] = {1, 0.5,0.5, 0.25,0.25,0.25, 0.5,0.5, 1};
      unsigned num_remote_points = 3;

      yac_init_interpolation_plan_element_wpointsum(&plan_1, num_points_1,
                                                    (unsigned*)src_indices,
                                                    num_src_per_tgt, weights,
                                                    &num_remote_points, 1);

      unsigned num_points_2 = 3;
      unsigned fixed_value = 1337.0;

      yac_init_interpolation_plan_element_fixed(&plan_2, num_points_2, fixed_value);

      struct interpolation_plan_element *plan_stack[] = {&plan_1, &plan_2, NULL};

      double raw_input_data[] = {1,2,3, 4,5};
      double *subdomain_input_data[2][1] = {{raw_input_data+0}, {raw_input_data+3}};
      double **input_data[] = {subdomain_input_data[0], subdomain_input_data[1]};
      double output_data[] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};

      yac_execute_interpolation_plan_element(plan_stack, input_data, output_data);

      double ref_output_data[] = {1, 1.5, 1.5, 4.5, 4, fixed_value, fixed_value, fixed_value, -1};

      for (i = 0; i < sizeof(ref_output_data) / sizeof(ref_output_data[0]); ++i)
         if (ref_output_data[i] != output_data[i])
            PUT_ERR("error in output_data\n");

      yac_free_interpolation_plan_element(&plan_1);
      yac_free_interpolation_plan_element(&plan_2);
   }

   return TEST_EXIT_CODE;
}
