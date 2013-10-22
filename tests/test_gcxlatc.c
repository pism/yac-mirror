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
int test_points(struct point p, struct point ref_p);
// checks results returned by gcxgc against given results
void test_results(struct point p,     struct point q,     int ret_val,
                  struct point ref_p, struct point ref_q,
                  unsigned ref_ret_value);

int main (void) {

   //---------------
   // setup
   //---------------
   struct point p, q, ref_p, ref_q;
   struct edge edge_a, edge_b;
   int ret_val, ref_ret_value;

   // simple example
   edge_a.points[0].lon = -10*rad, edge_a.points[0].lat =  10*rad;
   edge_a.points[1].lon =  10*rad, edge_a.points[1].lat =  10*rad;
   edge_b.points[0].lon = -10*rad, edge_b.points[0].lat =   0*rad;
   edge_b.points[1].lon =  10*rad, edge_b.points[1].lat =   0*rad;

   ref_p.lon =  90*rad, ref_p.lat = 0*rad;
   ref_q.lon = -90*rad, ref_q.lat = 0*rad;
   ref_ret_value = 0;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // simple example
   edge_a.points[0].lon = -10*rad, edge_a.points[0].lat =  10*rad;
   edge_a.points[1].lon =  10*rad, edge_a.points[1].lat = -10*rad;
   edge_b.points[0].lon = -10*rad, edge_b.points[0].lat =   0*rad;
   edge_b.points[1].lon =  10*rad, edge_b.points[1].lat =   0*rad;

   ref_p.lon = 180*rad, ref_p.lat = 0*rad;
   ref_q.lon =   0*rad, ref_q.lat = 0*rad;
   ref_ret_value = 10;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // example from test program
   edge_a.points[0].lon =   0*rad, edge_a.points[0].lat =  90*rad;
   edge_a.points[1].lon = 140*rad, edge_a.points[1].lat =  60*rad;
   edge_b.points[0].lon =  90*rad, edge_b.points[0].lat = -45*rad;
   edge_b.points[1].lon =  39*rad, edge_b.points[1].lat = -45*rad;

   ref_p.lon = 140*rad, ref_p.lat = -45*rad;
   ref_q.lon = -40*rad, ref_q.lat = -45*rad;
   ref_ret_value = 0;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // both circles do not intersect
   edge_a.points[0].lon = -10*rad, edge_a.points[0].lat = 10*rad;
   edge_a.points[1].lon =  10*rad, edge_a.points[1].lat = 10*rad;
   edge_b.points[0].lon = -10*rad, edge_b.points[0].lat = 70*rad;
   edge_b.points[1].lon =  10*rad, edge_b.points[1].lat = 70*rad;

   ref_p.lon = -10*rad, ref_p.lat = 70*rad;
   ref_q.lon =  10*rad, ref_q.lat = 70*rad;
   ref_ret_value = -1;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the great circle only touches the circle of latitude
   edge_a.points[0].lon = -90*rad, edge_a.points[0].lat =  0*rad;
   edge_a.points[1].lon =   0*rad, edge_a.points[1].lat = 45*rad;
   edge_b.points[0].lon = -10*rad, edge_b.points[0].lat = 45*rad;
   edge_b.points[1].lon =  10*rad, edge_b.points[1].lat = 45*rad;

   ref_p.lon = 0*rad, ref_p.lat = 45*rad;
   ref_q.lon = 0*rad, ref_q.lat = 45*rad;

   ref_ret_value = 1 + 4;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // the great circle only touches the circle of latitude
   edge_a.points[0].lon = -20*rad, edge_a.points[0].lat = 59*rad;
   edge_a.points[1].lon =   0*rad, edge_a.points[1].lat = 80*rad;
   edge_b.points[0].lon = -20*rad, edge_b.points[0].lat = 60*rad;
   edge_b.points[1].lon =  20*rad, edge_b.points[1].lat = 60*rad;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc (edge_a, edge_b, &p, &q);

   if (ret_val != 1 + 4 && ret_val != 2 + 8)
      PUT_ERR("error in return value\n")

   //---------------
   // setup
   //---------------
   // the great circle only touches the circle of latitude
   edge_a.points[0].lon = -20*rad, edge_a.points[0].lat = 59*rad;
   edge_a.points[1].lon =   0*rad, edge_a.points[1].lat = 80*rad;
   edge_b.points[0].lon =  20*rad, edge_b.points[0].lat = 60*rad;
   edge_b.points[1].lon = -20*rad, edge_b.points[1].lat = 60*rad;

   //---------------
   // testing
   //---------------
   ret_val = gcxlatc (edge_a, edge_b, &p, &q);

   if (ret_val != 1 + 4 && ret_val != 2 + 8)
      PUT_ERR("error in return value\n")

   return TEST_EXIT_CODE;
}

int test_points(struct point p, struct point ref_p) {

   double const shift [3] = {-2*M_PI, 0, 2*M_PI};
   double const tol = 1.0e-6;

   if (fabs(p.lat - ref_p.lat) < tol) {

      // for lat == 90 (Pi/2) lon does not matter
      if (fabs(abs(p.lat) - M_PI_2) > tol) {

         if (!(fabs(p.lon - ref_p.lon + shift[0]) < tol ||
               fabs(p.lon - ref_p.lon + shift[1]) < tol ||
               fabs(p.lon - ref_p.lon + shift[2]) < tol)) {

            return 0;
         }
      }
   } else
      return 0;

   return 1;
}

void test_results(struct point p,     struct point q,     int ret_val,
                  struct point ref_p, struct point ref_q,
                  unsigned ref_ret_value) {

   unsigned num_matching_points = 0;
   unsigned const mask_p = 1 + 4;
   unsigned const mask_q = 2 + 8;
   unsigned const shift_p_to_q = 1, shift_q_to_p = 1;

   if (ref_ret_value == (unsigned)-1) {

      if (ret_val != -1) PUT_ERR("error in return value (does not indicate identically great circles)\n")

      return;
   }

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
#ifdef VERBOSE
      printf("ref points (%.2f, %.2f) (%.2f, %.2f)\n", ref_p.lon, ref_p.lat, ref_q.lon, ref_q.lat);
      printf("    points (%.2f, %.2f) (%.2f, %.2f)\n", p.lon, p.lat, q.lon, q.lat);
#endif
   }

   if (ref_ret_value == 0 && ret_val != 0) PUT_ERR("error in return value (e)\n")
}
