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

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "tests.h"

#include "geometry.h"

static double const rad = 3.14159265358979323846 / 180.0;

int main (void) {

   {
      double base_point[2] = {2.253 * rad, 3.25 * rad};
      double point_a[2] = {2 * rad, 2 * rad};
      double point_b[2] = {1 * rad, 3 * rad};

      double base_vector[3], vector_a[3], vector_b[3];

      LLtoXYZ_rad(base_point[0], base_point[1], base_vector);
      LLtoXYZ_rad(point_a[0], point_a[1], vector_a);
      LLtoXYZ_rad(point_b[0], point_b[1], vector_b);

      double distance_a, distance_b;

      distance_a = get_vector_angle_rad(base_vector, vector_a);
      distance_b = get_vector_angle_rad(base_vector, vector_b);

      if (distance_a >= distance_b)
         PUT_ERR("error in distance calculation\n");
   }

   return TEST_EXIT_CODE;
}
