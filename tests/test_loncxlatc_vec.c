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
#include "tests.h"
#include "search.h"

// tests whether two points are at the same location
int test_points(double p[3], double ref_p[3]);
// checks results returned by gcxgc agains given reference results
void test_results(double p[3], double q[3], int ret_val,
                  double ref_p[3], double ref_q[3],
                  int ref_ret_value);

int main (void) {

   unsigned const p_between_ab = 1 << 0;
   unsigned const q_between_ab = 1 << 1;
   unsigned const p_between_cd = 1 << 2;

   double p[3], q[3], ref_p[3], ref_q[3];
   double a[3], b[3], c[3], d[3];
   int ret_val, ref_ret_value;

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {-10, 10};
      double lon_coords[2] = {-10, 10};

      //---------------
      // setup
      //---------------
      // circles that intersect
      LLtoXYZ_deg(0, lat_coords[i&1], a);
      LLtoXYZ_deg(0, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], 0, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], 0, d);

      LLtoXYZ_deg(0, 0, ref_p);
      LLtoXYZ_deg(180, 0, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {35, 45};
      double lon_coords[2] = {60, 70};

      //---------------
      // setup
      //---------------
      // circles that intersect
      LLtoXYZ_deg(65, lat_coords[i&1], a);
      LLtoXYZ_deg(65, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], 40, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], 40, d);

      LLtoXYZ_deg(65, 40, ref_p);
      LLtoXYZ_deg(65+180, 40, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {-60, -70};
      double lon_coords[2] = {-31, -40};

      //---------------
      // setup
      //---------------
      // circles that intersect but the edges not
      LLtoXYZ_deg(-30, lat_coords[i&1], a);
      LLtoXYZ_deg(-30, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], -65, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], -65, d);

      LLtoXYZ_deg(-30, -65, ref_p);
      LLtoXYZ_deg(-30+180, -65, ref_q);
      ref_ret_value = p_between_ab;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {-60, -70};
      double lon_coords[2] = {-30, -40};

      //---------------
      // setup
      //---------------
      // circles that intersect and the edges touch
      LLtoXYZ_deg(-30, lat_coords[i&1], a);
      LLtoXYZ_deg(-30, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], -65, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], -65, d);

      LLtoXYZ_deg(-30, -65, ref_p);
      LLtoXYZ_deg(-30+180, -65, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {80, 90};
      double lon_coords[2] = {-40, -50};

      //---------------
      // setup
      //---------------
      // circles that intersect but the edges not
      LLtoXYZ_deg(-45, lat_coords[i&1], a);
      LLtoXYZ_deg(-45, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], 70, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], 70, d);

      LLtoXYZ_deg(-45, 70, ref_p);
      LLtoXYZ_deg(-45+180, 70, ref_q);
      ref_ret_value = p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {70, 90};
      double lon_coords[2] = {-40, -50};

      //---------------
      // setup
      //---------------
      // circles that intersect and the edges touch
      LLtoXYZ_deg(-45, lat_coords[i&1], a);
      LLtoXYZ_deg(-45, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], 70, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], 70, d);

      LLtoXYZ_deg(-45, 70, ref_p);
      LLtoXYZ_deg(-45+180, 70, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {80, 80};
      double lon_coords[2] = {20, 30};

      //---------------
      // setup
      //---------------
      // circles that intersect at the north pole and the lon
      // edge crosses the north pole
      LLtoXYZ_deg(-45, lat_coords[i&1], a);
      LLtoXYZ_deg(-45+180, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], 90, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], 90, d);

      LLtoXYZ_deg(0, 90, ref_p);
      LLtoXYZ_deg(0, 90, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {-80, -80};
      double lon_coords[2] = {20, 30};

      //---------------
      // setup
      //---------------
      // circles that intersect at the south pole and the lon
      // edge crosses the south pole
      LLtoXYZ_deg(-45, lat_coords[i&1], a);
      LLtoXYZ_deg(-45+180, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], -90, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], -90, d);

      LLtoXYZ_deg(0, -90, ref_p);
      LLtoXYZ_deg(0, -90, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {80, 85};
      double lon_coords[2] = {20, 30};

      //---------------
      // setup
      //---------------
      // circles that intersect at the north pole and the lon
      // edge does not cross the north pole
      LLtoXYZ_deg(-45, lat_coords[i&1], a);
      LLtoXYZ_deg(-45, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], 90, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], 90, d);

      LLtoXYZ_deg(0, 90, ref_p);
      LLtoXYZ_deg(0, 90, ref_q);
      ref_ret_value = p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {-80, -85};
      double lon_coords[2] = {20, 30};

      //---------------
      // setup
      //---------------
      // circles that intersect at the south pole and the lon
      // edge does not cross the south pole
      LLtoXYZ_deg(-45, lat_coords[i&1], a);
      LLtoXYZ_deg(-45, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], -90, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], -90, d);

      LLtoXYZ_deg(0, -90, ref_p);
      LLtoXYZ_deg(0, -90, ref_q);
      ref_ret_value = p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {-80, -90};
      double lon_coords[2] = {20, 30};

      //---------------
      // setup
      //---------------
      // circles that intersect at the south pole and the lon
      // edge touches the south pole
      LLtoXYZ_deg(-45, lat_coords[i&1], a);
      LLtoXYZ_deg(-45, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], -90, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], -90, d);

      LLtoXYZ_deg(0, -90, ref_p);
      LLtoXYZ_deg(0, -90, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {-80, -80};
      double lon_coords[2] = {50, 60};

      //---------------
      // setup
      //---------------
      // circles that intersect close to the south pole and the lon
      // edge intersects the lat circle twice
      LLtoXYZ_deg(0, lat_coords[i&1], a);
      LLtoXYZ_deg(180, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], -89, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], -89, d);

      LLtoXYZ_deg(0, -89, ref_p);
      LLtoXYZ_deg(180, -89, ref_q);
      ref_ret_value = p_between_ab + q_between_ab;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 4; ++i) {

      double lat_coords[2] = {-80, -80};
      double lon_coords[2] = {-10, 10};

      //---------------
      // setup
      //---------------
      // circles that intersect close to the south pole and the lon
      // edge intersects the lat circle twice
      LLtoXYZ_deg(0, lat_coords[i&1], a);
      LLtoXYZ_deg(180, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(lon_coords[i>>1], -89, c);
      LLtoXYZ_deg(lon_coords[(i>>1)^1], -89, d);

      LLtoXYZ_deg(0, -89, ref_p);
      LLtoXYZ_deg(180, -89, ref_q);
      ref_ret_value = p_between_ab + p_between_cd + q_between_ab;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 2; ++i) {

      double lon_coords[2] = {-5, 5};

      //---------------
      // setup
      //---------------
      // longitude circle consists of two identical points and is not on
      // the latitude circle
      LLtoXYZ_deg(0, 0, a);
      LLtoXYZ_deg(0, 0, b);
      LLtoXYZ_deg(lon_coords[i&1], 10, c);
      LLtoXYZ_deg(lon_coords[(i&1)^1], 10, d);

      LLtoXYZ_deg(0, 10, ref_p);
      LLtoXYZ_deg(180, 10, ref_q);
      ref_ret_value = p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 2; ++i) {

      double lon_coords[2] = {5, 10};

      //---------------
      // setup
      //---------------
      // longitude circle consists of two identical points and is not on
      // the latitude circle
      LLtoXYZ_deg(0, 0, a);
      LLtoXYZ_deg(0, 0, b);
      LLtoXYZ_deg(lon_coords[i&1], 10, c);
      LLtoXYZ_deg(lon_coords[(i&1)^1], 10, d);

      LLtoXYZ_deg(0, 10, ref_p);
      LLtoXYZ_deg(180, 10, ref_q);
      ref_ret_value = 0;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 2; ++i) {

      double lon_coords[2] = {-5, 5};

      //---------------
      // setup
      //---------------
      // longitude circle consists of two identical points and is on the
      // latitude circle
      LLtoXYZ_deg(0, 0, a);
      LLtoXYZ_deg(0, 0, b);
      LLtoXYZ_deg(lon_coords[i&1], 0, c);
      LLtoXYZ_deg(lon_coords[(i&1)^1], 0, d);

      LLtoXYZ_deg(0, 0, ref_p);
      LLtoXYZ_deg(180, 0, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2] = {-5, 5};

      //---------------
      // setup
      //---------------
      // latitude circle consists of two identical points and is not on
      // the longitude circle
      LLtoXYZ_deg(0, lat_coords[i&1], a);
      LLtoXYZ_deg(0, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(5, 0, c);
      LLtoXYZ_deg(5, 0, d);

      LLtoXYZ_deg(0, 0, ref_p);
      LLtoXYZ_deg(180, 0, ref_q);
      ref_ret_value = p_between_ab;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2] = {-5, 5};

      //---------------
      // setup
      //---------------
      // latitude circle consists of two identical points and is not on
      // the longitude circle
      LLtoXYZ_deg(0, lat_coords[i&1], a);
      LLtoXYZ_deg(0, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(5, 10, c);
      LLtoXYZ_deg(5, 10, d);

      LLtoXYZ_deg(0, 10, ref_p);
      LLtoXYZ_deg(180, 10, ref_q);
      ref_ret_value = 0;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2] = {-5, 5};

      //---------------
      // setup
      //---------------
      // longitude circle consists of two identical points and is on the
      // latitude circle
      LLtoXYZ_deg(0, lat_coords[i&1], a);
      LLtoXYZ_deg(0, lat_coords[(i&1)^1], b);
      LLtoXYZ_deg(0, 0, c);
      LLtoXYZ_deg(0, 0, d);

      LLtoXYZ_deg(0, 0, ref_p);
      LLtoXYZ_deg(180, 0, ref_q);
      ref_ret_value = p_between_ab + p_between_cd;

      //---------------
      // testing
      //---------------
      ret_val = loncxlatc_vec (a, b, c, d, p, q);

      test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);
   }

   return TEST_EXIT_CODE;
}

int test_points(double p[3], double ref_p[3]) {

   double const tol = 1.0e-12;

   return get_vector_angle(p, ref_p) < tol;
}

void test_results(double p[3], double q[3], int ret_val,
                  double ref_p[3], double ref_q[3],
                  int ref_ret_value) {

   int num_matching_points = 0;
   int const mask_p = 1 + 4;
   int const mask_q = 2 + 8;
   int const shift_p_to_q = 1, shift_q_to_p = 1;
   int const identically_circles = 16;

   if (ref_ret_value == -1) {

      if (ret_val != -1) PUT_ERR("error in return value (does not indicate identically great circles)\n")

      return;
   }

   if ((ret_val & identically_circles) ^ (ref_ret_value & identically_circles))
      PUT_ERR("error in ret_val (identically circles)\n")

   // if there is only one intersection point
   if (test_points(ref_q, ref_p)) {

      if (ret_val != ref_ret_value)
         PUT_ERR("error in ret_val (a)");

      if (test_points(p, ref_p))
         ++num_matching_points;

      if (test_points(q, ref_p))
         ++num_matching_points;

   } else {

      if (test_points(p, ref_p)) {

         ++num_matching_points;
         if ((ret_val & mask_p)                 != (ref_ret_value & mask_p)) {
            PUT_ERR("error in ret_val (a)\n")
         }
      }
      if (test_points(q, ref_p)) {

         ++num_matching_points;
         if ((ret_val & mask_q) >> shift_q_to_p != (ref_ret_value & mask_p)) {
            PUT_ERR("error in ret_val (b)\n")
         }
      }
      if (test_points(p, ref_q)) {

         ++num_matching_points;
         if ((ret_val & mask_p) << shift_p_to_q != (ref_ret_value & mask_q)) {
            PUT_ERR("error in ret_val (c)\n")
         }
      }
      if (test_points(q, ref_q)) {

         ++num_matching_points;
         if ((ret_val & mask_q)                 != (ref_ret_value & mask_q)) {
            PUT_ERR("error in ret_val (d)\n")
         }
      }
   }

   if (num_matching_points != 2) {
      PUT_ERR("p and/or q did not match\n")
   }

   if (ref_ret_value == 0 && ret_val != 0) PUT_ERR("error in return value (e)\n")
}
