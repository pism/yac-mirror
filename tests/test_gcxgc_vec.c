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

   test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);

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

   test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);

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

   test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);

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

   test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);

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

   test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);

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

   test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);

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

   test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   return TEST_EXIT_CODE;
}
