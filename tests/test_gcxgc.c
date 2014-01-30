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
int test_points(struct point p, struct point ref_p);
// checks results returned by gcxgc agains given reference results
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

   unsigned const p_between_ab = 1 << 0;
   unsigned const q_between_ab = 1 << 1;
   unsigned const p_between_cd = 1 << 2;
   unsigned const q_between_cd = 1 << 3;
   unsigned const circles_are_identically = 1 << 4;

   edge_a.edge_type = GREAT_CIRCLE;
   edge_b.edge_type = GREAT_CIRCLE;

   // simple example
   edge_a.points[0].lon = -10*rad, edge_a.points[0].lat =   0*rad;
   edge_a.points[1].lon =  10*rad, edge_a.points[1].lat =   0*rad;
   edge_b.points[0].lon =   0*rad, edge_b.points[0].lat =  10*rad;
   edge_b.points[1].lon =   0*rad, edge_b.points[1].lat = -10*rad;

   ref_p.lon =   0*rad, ref_p.lat = 0*rad;
   ref_q.lon = 180*rad, ref_q.lat = 0*rad;
   ref_ret_value = p_between_ab + p_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // d at north pole
   edge_a.points[0].lon = -10*rad, edge_a.points[0].lat =   0*rad;
   edge_a.points[1].lon =  10*rad, edge_a.points[1].lat =   0*rad;
   edge_b.points[0].lon =   0*rad, edge_b.points[0].lat = -20*rad;
   edge_b.points[1].lon =   0*rad, edge_b.points[1].lat =  90*rad;

   ref_p.lon =   0*rad, ref_p.lat = 0*rad;
   ref_q.lon = 180*rad, ref_q.lat = 0*rad;
   ref_ret_value = p_between_ab + p_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // edge_a == edge_b
   edge_a.points[0].lon = -10*rad, edge_a.points[0].lat =   0*rad;
   edge_a.points[1].lon =  10*rad, edge_a.points[1].lat =   0*rad;
   edge_b = edge_a;

   ref_p = edge_a.points[0];
   ref_q.lon = ref_p.lon + 180*rad, ref_q.lat = - ref_p.lat;
   ref_ret_value = p_between_ab + p_between_cd + circles_are_identically;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // both circles on the same plane but no intersection
   edge_a.points[0].lon = -45*rad, edge_a.points[0].lat =  45*rad;
   edge_a.points[1].lon =   0*rad, edge_a.points[1].lat =   0*rad;
   edge_b.points[0].lon = 225*rad, edge_b.points[0].lat =  45*rad;
   edge_b.points[1].lon = 135*rad, edge_b.points[1].lat = -45*rad;

   ref_p = edge_a.points[0];
   ref_q.lon = ref_p.lon + 180*rad, ref_q.lat = - ref_p.lat;
   ref_ret_value = p_between_ab + circles_are_identically;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // normal case + some cyclic stuff
   edge_a.points[0].lon =   45*rad, edge_a.points[0].lat =   3*rad;
   edge_a.points[1].lon =   45*rad, edge_a.points[1].lat = -10*rad;
   edge_b.points[0].lon =  -45*rad, edge_b.points[0].lat =   0*rad;
   edge_b.points[1].lon = -135*rad, edge_b.points[1].lat = -45*rad;

   ref_p.lon =   45*rad, ref_p.lat =  45*rad;
   ref_q.lon = -135*rad, ref_q.lat = -45*rad;
   ref_ret_value = q_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // normal case + some heavier cyclic stuff
   edge_a.points[0].lon = 67.5*rad, edge_a.points[0].lat =  40*rad;
   edge_a.points[1].lon = 67.5*rad, edge_a.points[1].lat = -13*rad;
   edge_b.points[0].lon =  405*rad, edge_b.points[0].lat =   0*rad; //45*rad, 0*rad
   edge_b.points[1].lon =  450*rad, edge_b.points[1].lat =   0*rad; //90*rad, 0*rad

   ref_p.lon = -112.5*rad, ref_p.lat = 0*rad;
   ref_q.lon =   67.5*rad, ref_q.lat = 0*rad;
   ref_ret_value = q_between_ab + q_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   //---------------
   // setup
   //---------------
   // normal case + some heavier cyclic stuff + shifted end of edge b
   edge_a.points[0].lon = 67.5*rad, edge_a.points[0].lat =  40*rad;
   edge_a.points[1].lon = 67.5*rad, edge_a.points[1].lat = -13*rad;
   edge_b.points[0].lon =   45*rad, edge_b.points[0].lat =   0*rad;
   edge_b.points[1].lon =  450*rad, edge_b.points[1].lat =   0*rad; //90*rad, 0*rad

   ref_p.lon = -112.5*rad, ref_p.lat = 0*rad;
   ref_q.lon =   67.5*rad, ref_q.lat = 0*rad;
   ref_ret_value = q_between_ab + q_between_cd;

   //---------------
   // testing
   //---------------
   ret_val = gcxgc (edge_a, edge_b, &p, &q);

   test_results(p, q, ret_val, ref_p, ref_q, ref_ret_value);

   return TEST_EXIT_CODE;
}
