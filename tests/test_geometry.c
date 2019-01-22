/**
 * @file test_geometry.c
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
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "tests.h"

#include "geometry.h"

int main (void) {

   {
      double base_point[2] = {2.253 * YAC_RAD, 3.25 * YAC_RAD};
      double point_a[2] = {2 * YAC_RAD, 2 * YAC_RAD};
      double point_b[2] = {1 * YAC_RAD, 3 * YAC_RAD};

      double base_vector[3], vector_a[3], vector_b[3];

      LLtoXYZ(base_point[0], base_point[1], base_vector);
      LLtoXYZ(point_a[0], point_a[1], vector_a);
      LLtoXYZ(point_b[0], point_b[1], vector_b);

      double distance_a, distance_b;

      distance_a = get_vector_angle(base_vector, vector_a);
      distance_b = get_vector_angle(base_vector, vector_b);

      if (distance_a >= distance_b)
         PUT_ERR("error in distance calculation\n");
   }

   {
      double const tol = 1e-10;
      double angles[] = {-M_PI_2 + tol, -M_PI_4, -tol, 0,
                         tol, M_PI_4, M_PI_2 - tol};
      double offsets[] = {-6.0*M_PI, -4.0*M_PI, -2.0*M_PI, 0,
                          2.0*M_PI, 4.0*M_PI, 6.0*M_PI};
      double start[] = {-M_PI, -M_PI_2, -M_PI_4, -M_1_PI, -tol, 0,
                        tol, M_1_PI, M_PI_4, M_PI_2, M_PI};

      for (size_t i = 0; i < sizeof(angles) / sizeof(angles[0]); ++i) {
         for (size_t j = 0; j < sizeof(offsets) / sizeof(offsets[0]); ++j) {
            for (size_t k = 0; k < sizeof(offsets) / sizeof(offsets[0]); ++k) {
               for (size_t l = 0; l < sizeof(start) / sizeof(start[0]); ++l) {

                  double a_lon = start[l] + offsets[j] + angles[i];
                  double b_lon = start[l] + offsets[k];

                  if (fabs(get_angle(a_lon, b_lon) - angles[i]) > tol)
                     PUT_ERR("error in get_angle\n");
               }
            }
         }
      }
   }

   return TEST_EXIT_CODE;
}

