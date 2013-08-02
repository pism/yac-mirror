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

   //---------------
   // setup
   //---------------
   double p[3], q[3], ref_p[3], ref_q[3];
   double a[3], b[3], c[3], d[3];
   int ret_val, ref_ret_value;

   unsigned const p_between_ab = 1 << 0;
   unsigned const q_between_ab = 1 << 1;
   unsigned const p_between_cd = 1 << 2;
   unsigned const q_between_cd = 1 << 3;
   unsigned const circles_are_identically = 1 << 4;

   // simple example
   LLtoXYZ_deg(-10,   0, a);
   LLtoXYZ_deg( 10,   0, b);
   LLtoXYZ_deg(  0,  10, c);
   LLtoXYZ_deg(  0, -10, d);

   LLtoXYZ_deg(  0, 0, ref_p);
   LLtoXYZ_deg(180, 0, ref_q);
   ref_ret_value = p_between_ab + p_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // d at north pole
   LLtoXYZ_deg(-10,   0, a);
   LLtoXYZ_deg( 10,   0, b);
   LLtoXYZ_deg(  0, -20, c);
   LLtoXYZ_deg(  0,  90, d);

   LLtoXYZ_deg(  0, 0, ref_p);
   LLtoXYZ_deg(180, 0, ref_q);
   ref_ret_value = p_between_ab + p_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // edge_a == edge_b
   LLtoXYZ_deg(-10, 0, a);
   LLtoXYZ_deg( 10, 0, b);
   LLtoXYZ_deg(-10, 0, c);
   LLtoXYZ_deg( 10, 0, d);

   LLtoXYZ_deg(-10, 0, ref_p);
   LLtoXYZ_deg(170, 0, ref_q);

   ref_ret_value = p_between_ab + p_between_cd + circles_are_identically;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // both circles on the same plane but no intersection
   LLtoXYZ_deg(-45,  45, a);
   LLtoXYZ_deg(  0,   0, b);
   LLtoXYZ_deg(225,  45, c);
   LLtoXYZ_deg(135, -45, d);

   LLtoXYZ_deg(-45,  45, ref_p);
   LLtoXYZ_deg(135, -45, ref_q);

   ref_ret_value = p_between_ab + circles_are_identically;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // normal case + some cyclic stuff
   LLtoXYZ_deg(  45,   3, a);
   LLtoXYZ_deg(  45, -10, b);
   LLtoXYZ_deg( -45,   0, c);
   LLtoXYZ_deg(-135, -45, d);

   LLtoXYZ_deg(  45,  45, ref_p);
   LLtoXYZ_deg(-135, -45, ref_q);

   ref_ret_value = q_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // normal case + some heavier cyclic stuff
   LLtoXYZ_deg( 67.5,  40, a);
   LLtoXYZ_deg( 67.5, -13, b);
   LLtoXYZ_deg(  405,   0, c);
   LLtoXYZ_deg(  450,   0, d);

   LLtoXYZ_deg(-112.5, 0, ref_p);
   LLtoXYZ_deg(  67.5, 0, ref_q);

   ref_ret_value = q_between_ab + q_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc_vec (a, b, c, d, p, q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // normal case + some heavier cyclic stuff + shifted end of edge b
   LLtoXYZ_deg(67.5,  40, a);
   LLtoXYZ_deg(67.5, -13, b);
   LLtoXYZ_deg(  45,   0, c);
   LLtoXYZ_deg( 450,   0, d);

   LLtoXYZ_deg(-112.5, 0, ref_p);
   LLtoXYZ_deg(  67.5, 0, ref_q);

   ref_ret_value = q_between_ab + q_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc_vec (a, b, c, d, p, q);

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

   int num_matching_points;
   int const mask_p = 1 + 4;
   int const mask_q = 2 + 8;
   int const shift_p_to_q = 1, shift_q_to_p = 1;
   int const identically_circles = 16;

   if (ref_ret_value == -1) {

      if (ret_val != -1) PUT_ERR("error in return value (does not indicate identically great circles)\n")

      return;
   }

   if (test_points(p, q)) PUT_ERR("error p and q are identically\n")

   if ((ret_val & identically_circles) ^ (ref_ret_value & identically_circles))
      PUT_ERR("error in ret_val (identically circles)\n")

   num_matching_points = 0;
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

   if (num_matching_points != 2) {
      PUT_ERR("p and/or q did not match\n")
   }

   if (ref_ret_value == 0 && ret_val != 0) PUT_ERR("error in return value (e)\n")
}
