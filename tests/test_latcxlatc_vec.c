/**
 * @file test_gcxgc.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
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
#include "test_cxc.h"
#include "search.h"

// tests whether two points are at the same location
int test_points_vec(double p[3], double ref_p[3]);
// checks results returned by gcxgc agains given reference results
void test_results_vec(double p[3], double q[3], int ret_val,
                      double ref_p[3], double ref_q[3],
                      int ref_ret_value);

int main (void) {

   unsigned const p_between_ab = 1 << 0;
   unsigned const q_between_ab = 1 << 1;
   unsigned const p_between_cd = 1 << 2;
   unsigned const q_between_cd = 1 << 3;
   unsigned const circles_are_identically = 1 << 4;

   double p[3], q[3], ref_p[3], ref_q[3];
   double a[3], b[3], c[3], d[3];
   int ret_val, ref_ret_value;

   for (int i = 0; i < 8; ++i) {

      double lon_coords[2][2] = {{-10, 5}, {-5, 10}};

      //---------------
      // setup
      //---------------
      // two circles of latitude on the same plane that intersect
      LLtoXYZ_deg(lon_coords[i>>2][i&1], 30, a);
      LLtoXYZ_deg(lon_coords[i>>2][(i&1)^1], 30, b);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][(i>>1)&1], 30, c);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][((i>>1)&1)^1], 30, d);

      LLtoXYZ_deg(-5, 30, ref_p);
      LLtoXYZ_deg(5, 30, ref_q);
      ref_ret_value = p_between_ab + p_between_cd + q_between_ab + q_between_cd +
                      circles_are_identically;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 8; ++i) {

      double lon_coords[2][2] = {{20, 25}, {30, 10}};

      //---------------
      // setup
      //---------------
      // two circles of latitude on the same plane that intersect

      // simple example
      LLtoXYZ_deg(lon_coords[i>>2][i&1], -15, a);
      LLtoXYZ_deg(lon_coords[i>>2][(i&1)^1], -15, b);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][(i>>1)&1], -15, c);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][((i>>1)&1)^1], -15, d);

      LLtoXYZ_deg(20, -15, ref_p);
      LLtoXYZ_deg(25, -15, ref_q);
      ref_ret_value = p_between_ab + p_between_cd + q_between_ab + q_between_cd +
                      circles_are_identically;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 8; ++i) {

      double lon_coords[2][2] = {{-80, -70}, {20, 30}};

      //---------------
      // setup
      //---------------
      // two circles of latitude on the same plane that do not intersect

      // simple example
      LLtoXYZ_deg(lon_coords[i>>2][i&1], 10, a);
      LLtoXYZ_deg(lon_coords[i>>2][(i&1)^1], 10, b);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][(i>>1)&1], 10, c);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][((i>>1)&1)^1], 10, d);

      LLtoXYZ_deg(lon_coords[i>>2][i&1], 10, ref_p);
      LLtoXYZ_deg(lon_coords[i>>2][(i&1)^1], 10, ref_q);
      ref_ret_value = p_between_ab + q_between_ab + circles_are_identically;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 8; ++i) {

      double lon_coords[2][2] = {{-80, -70}, {20, 30}};

      //---------------
      // setup
      //---------------
      // two circles of latitude on different planes that do not intersect

      // simple example
      LLtoXYZ_deg(lon_coords[i>>2][i&1], 0, a);
      LLtoXYZ_deg(lon_coords[i>>2][(i&1)^1], 0, b);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][(i>>1)&1], 5, c);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][((i>>1)&1)^1], 5, d);

      LLtoXYZ_deg(0, 0, ref_p);
      LLtoXYZ_deg(180, 0, ref_q);
      ref_ret_value = -1;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 8; ++i) {

      double lon_coords[2][2] = {{20, 30}, {20, 30}};

      //---------------
      // setup
      //---------------
      // two circles of latitude on different planes that do not intersect

      // simple example
      LLtoXYZ_deg(lon_coords[i>>2][i&1], 0, a);
      LLtoXYZ_deg(lon_coords[i>>2][(i&1)^1], 0, b);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][(i>>1)&1], 5, c);
      LLtoXYZ_deg(lon_coords[(i>>2)^1][((i>>1)&1)^1], 5, d);

      LLtoXYZ_deg(0, 0, ref_p);
      LLtoXYZ_deg(180, 0, ref_q);
      ref_ret_value = -1;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 16; ++i) {

      double lon_coords[2][2] = {{0, 10}, {180, 190}};
      double lat_coords[2] = {90, -90};

      //---------------
      // setup
      //---------------
      // two circles of latitude on the north pole

      // simple example
      LLtoXYZ_deg(lon_coords[(i>>2)&1][i&1], lat_coords[i>>3], a);
      LLtoXYZ_deg(lon_coords[(i>>2)&1][(i&1)^1], lat_coords[i>>3], b);
      LLtoXYZ_deg(lon_coords[((i>>2)^1)&1][(i>>1)&1], lat_coords[i>>3], c);
      LLtoXYZ_deg(lon_coords[((i>>2)^1)&1][((i>>1)&1)^1], lat_coords[i>>3], d);

      LLtoXYZ_deg(lon_coords[(i>>2)&1][i&1], lat_coords[i>>3], ref_p);
      LLtoXYZ_deg(lon_coords[(i>>2)&1][i&1], lat_coords[i>>3], ref_q);
      ref_ret_value = p_between_ab + p_between_cd + circles_are_identically;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 16; ++i) {

      double lon_coords[2][2] = {{0, 10}, {5, 15}};
      double lat_coords[2] = {90, -90};

      //---------------
      // setup
      //---------------
      // two circles of latitude on the north pole

      // simple example
      LLtoXYZ_deg(lon_coords[(i>>2)&1][i&1], lat_coords[i>>3], a);
      LLtoXYZ_deg(lon_coords[(i>>2)&1][(i&1)^1], lat_coords[i>>3], b);
      LLtoXYZ_deg(lon_coords[((i>>2)^1)&1][(i>>1)&1], lat_coords[i>>3], c);
      LLtoXYZ_deg(lon_coords[((i>>2)^1)&1][((i>>1)&1)^1], lat_coords[i>>3], d);

      LLtoXYZ_deg(lon_coords[(i>>2)&1][i&1], lat_coords[i>>3], ref_p);
      LLtoXYZ_deg(lon_coords[(i>>2)&1][i&1], lat_coords[i>>3], ref_q);
      ref_ret_value = p_between_ab + p_between_cd + circles_are_identically;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2] = {-10, 10};

      //---------------
      // setup
      //---------------
      // two circles of latitude on different planes with length zero

      // simple example
      LLtoXYZ_deg(45, lat_coords[i], a);
      LLtoXYZ_deg(45, lat_coords[i], b);
      LLtoXYZ_deg(90, lat_coords[i^1], c);
      LLtoXYZ_deg(90, lat_coords[i^1], d);

      ref_ret_value = -1;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   {
      //---------------
      // setup
      //---------------
      // two circles of latitude on the same plane that do not intersect
      // with length zero

      // simple example
      LLtoXYZ_deg(45, 10, a);
      LLtoXYZ_deg(45, 10, b);
      LLtoXYZ_deg(90, 10, c);
      LLtoXYZ_deg(90, 10, d);

      LLtoXYZ_deg(45, 10, ref_p);
      LLtoXYZ_deg(45+180, 10, ref_q);
      ref_ret_value = p_between_ab + circles_are_identically;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   {
      //---------------
      // setup
      //---------------
      // two circles of latitude on the same plane that do intersect
      // with length zero

      // simple example
      LLtoXYZ_deg(90, 10, a);
      LLtoXYZ_deg(90, 10, b);
      LLtoXYZ_deg(90, 10, c);
      LLtoXYZ_deg(90, 10, d);

      LLtoXYZ_deg(90, 10, ref_p);
      LLtoXYZ_deg(90, 10, ref_q);
      ref_ret_value = p_between_ab + p_between_cd +
                      circles_are_identically;

      //---------------
      // testing
      //---------------
      ret_val = latcxlatc_vec (a, b, c, d, p, q);

      test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   return TEST_EXIT_CODE;
}
