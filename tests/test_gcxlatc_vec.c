#define VERBOSE
/**
 * @file test_gcxlatc.c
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

   //---------------
   // setup
   //---------------
   double p[3], q[3], ref_p[3], ref_q[3];
   double a[3], b[3], c[3], d[3];
   int ret_val, ref_ret_value;

   // simple example
   LLtoXYZ_deg(-10, 10, a);
   LLtoXYZ_deg( 10, 10, b);
   LLtoXYZ_deg(-10,  0, c);
   LLtoXYZ_deg( 10,  0, d);

   LLtoXYZ_deg( 90, 0, ref_p);
   LLtoXYZ_deg(-90, 0, ref_q);

   ref_ret_value = 0;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // simple example
   LLtoXYZ_deg(-10,  10, a);
   LLtoXYZ_deg( 10, -10, b);
   LLtoXYZ_deg(-10,   0, c);
   LLtoXYZ_deg( 10,   0, d);

   LLtoXYZ_deg(180, 0, ref_p);
   LLtoXYZ_deg(  0, 0, ref_q);

   ref_ret_value = 10;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // example from test program
   LLtoXYZ_deg(  0,  90, a);
   LLtoXYZ_deg(140,  60, b);
   LLtoXYZ_deg( 90, -45, c);
   LLtoXYZ_deg( 39, -45, d);

   LLtoXYZ_deg(140, -45, ref_p);
   LLtoXYZ_deg(-40, -45, ref_q);

   ref_ret_value = 0;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // both circles do not intersect
   LLtoXYZ_deg(-10, 10, a);
   LLtoXYZ_deg( 10, 10, b);
   LLtoXYZ_deg(-10, 70, c);
   LLtoXYZ_deg( 10, 70, d);

   LLtoXYZ_deg(-10, 70, ref_p);
   LLtoXYZ_deg( 10, 70, ref_q);

   ref_ret_value = -1;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the great circle only touches the circle of latitude
   LLtoXYZ_deg(-90,  0, a);
   LLtoXYZ_deg(  0, 45, b);
   LLtoXYZ_deg(-10, 45, c);
   LLtoXYZ_deg( 10, 45, d);

   LLtoXYZ_deg(0, 45, ref_p);
   LLtoXYZ_deg(0, 45, ref_q);

   ref_ret_value = 1 + 4;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the circle of latitude is on the pole and does not intersect the great circle
   LLtoXYZ_deg(-90,  0, a);
   LLtoXYZ_deg(  0, 45, b);
   LLtoXYZ_deg( 10, 90, c);
   LLtoXYZ_deg( 20, 90, d);

   LLtoXYZ_deg(10, 90, ref_p);
   LLtoXYZ_deg(20, 90, ref_q);

   ref_ret_value = -1;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the circle of latitude is on the pole and does intersect the great circle
   LLtoXYZ_deg(15, 85, a);
   LLtoXYZ_deg(180 + 15, 85, b);
   LLtoXYZ_deg(10,  90, c);
   LLtoXYZ_deg(20,  90, d);

   LLtoXYZ_deg(10, 90, ref_p);
   LLtoXYZ_deg(10, 90, ref_q);

   ref_ret_value = 1 + 4;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the circle of latitude is on the pole and does intersect the great circle
   LLtoXYZ_deg(30, 90, a);
   LLtoXYZ_deg(30, 70, b);
   LLtoXYZ_deg(10, 90, c);
   LLtoXYZ_deg(20, 90, d);

   LLtoXYZ_deg(10, 90, ref_p);
   LLtoXYZ_deg(10, 90, ref_q);

   ref_ret_value = 1 + 4;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // example taken from ICON-toy (had some accurarcy problems)
   a[0] = -0.00651482543123;
   a[1] =  0.00079081807685;
   a[2] =  0.99997846559632;
   b[0] = -0.00651330488028;
   b[1] =  0.00080333953535;
   b[2] =  0.99997846552070;
   c[0] = -0.02435666706290;
   c[1] =  0.00300410835371;
   c[2] =  0.99969881869620;
   d[0] = -0.02442305579977;
   d[1] =  0.00240546103999;
   d[2] =  0.99969881869620;

   ref_ret_value = 0;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   if (ret_val != 0)
     PUT_ERR("error in ret_val (should have been zero)\n");

   //---------------
   // setup
   //---------------
   // the great circle edge has a length of zero and has no intersection with
   // the circle of latitude
   LLtoXYZ_deg(30, 50, a);
   LLtoXYZ_deg(30, 70, b);
   LLtoXYZ_deg(10, 60, c);
   LLtoXYZ_deg(40, 60, d);

   loncxlatc_vec(a, b, c, d, ref_p, ref_q);


   LLtoXYZ_deg(30, 70, a);
   LLtoXYZ_deg(30, 70, b);
   LLtoXYZ_deg(10, 60, c);
   LLtoXYZ_deg(20, 60, d);

   ref_ret_value = 0;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the great circle edge has a length of zero and an intersection with
   // the circle of latitude

   LLtoXYZ_deg(15, -30, a);
   LLtoXYZ_deg(15, 30, b);
   LLtoXYZ_deg(10, 10, c);
   LLtoXYZ_deg(20, 10, d);

   loncxlatc_vec(a, b, c, d, ref_p, ref_q);
   
   LLtoXYZ_deg(15, 10, a);
   LLtoXYZ_deg(15, 10, b);
   LLtoXYZ_deg(10, 10, c);
   LLtoXYZ_deg(20, 10, d);

   ref_ret_value = 1 + 4;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the latitude circle edge has a length of zero and has no intersection with
   // the great circle edge
   LLtoXYZ_deg(-5, -5, a);
   LLtoXYZ_deg(5, 5, b);
   LLtoXYZ_deg(10, 89, c);
   LLtoXYZ_deg(10, 89, d);

   ref_ret_value = -1;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the latitude circle edge has a length of zero and has no intersection with
   // the great circle edge
   LLtoXYZ_deg(-5, -5, a);
   LLtoXYZ_deg(5, 5, b);
   LLtoXYZ_deg(10, 0, c);
   LLtoXYZ_deg(10, 0, d);

   LLtoXYZ_deg(0, 0, ref_p);
   LLtoXYZ_deg(0+180, 0, ref_q);

   ref_ret_value = 1;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the latitude circle edge has a length of zero and has an intersection with
   // the great circle edge
   LLtoXYZ_deg(-5, -5, a);
   LLtoXYZ_deg(5, 5, b);
   LLtoXYZ_deg(0, 0, c);
   LLtoXYZ_deg(0, 0, d);

   LLtoXYZ_deg(0, 0, ref_p);
   LLtoXYZ_deg(0+180, 0, ref_q);

   ref_ret_value = 1 + 4;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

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
            PUT_ERR("error in ret_val (b)\n")
         }
      }
      if (test_points(q, ref_p)) {

         ++num_matching_points;
         if ((ret_val & mask_q) >> shift_q_to_p != (ref_ret_value & mask_p)) {
            PUT_ERR("error in ret_val (c)\n")
         }
      }
      if (test_points(p, ref_q)) {

         ++num_matching_points;
         if ((ret_val & mask_p) << shift_p_to_q != (ref_ret_value & mask_q)) {
            PUT_ERR("error in ret_val (d)\n")
         }
      }
      if (test_points(q, ref_q)) {

         ++num_matching_points;
         if ((ret_val & mask_q)                 != (ref_ret_value & mask_q)) {
            PUT_ERR("error in ret_val (e)\n")
         }
      }
   }

   if (num_matching_points != 2) {
      PUT_ERR("p and/or q did not match\n")
   }

   if (ref_ret_value == 0 && ret_val != 0) PUT_ERR("error in return value (e)\n")
}
