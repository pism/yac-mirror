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
#include "geometry.h"

void test_gcxlatc(double lon_a, double lat_a, double lon_b, double lat_b,
                  double lon_c, double lat_c, double lon_d, double lat_d,
                  double lon_ref_p, double lat_ref_p,
                  double lon_ref_q, double lat_ref_q, int ref_ret_val);
// tests whether two points are at the same location
int test_points(struct point p, struct point ref_p);
// checks results returned by gcxgc against given results
void test_results(struct point p,     struct point q,     int ret_val,
                  struct point ref_p, struct point ref_q,
                  unsigned ref_ret_value);

int main (void) {

   // simple example

   test_gcxlatc(-10, 10, // point a
                 10, 10, // point b
                -10,  0, // point c
                 10,  0, // point d
                 90,  0, // reference point p
                -90,  0, // reference point q
                0);      // reference return value

   // simple example

   test_gcxlatc(-10,  10, // point a
                 10, -10, // point b
                -10,   0, // point c
                 10,   0, // point d
                180,   0, // reference point p
                  0,   0, // reference point q
                10);      // reference return value

   // example from test program

   test_gcxlatc(  0,  90, // point a
                140,  60, // point b
                 90, -45, // point c
                 39, -45, // point d
                140, -45, // reference point p
                -40, -45, // reference point q
                0);       // reference return value

   // both circles do not intersect

   test_gcxlatc(-10, 10, // point a
                 10, 10, // point b
                -10, 70, // point c
                 10, 70, // point d
                -10, 70, // reference point p
                 10, 70, // reference point q
                -1);     // reference return value

   // the great circle only touches the circle of latitude

   test_gcxlatc(-90,  0, // point a
                  0, 45, // point b
                -10, 45, // point c
                 10, 45, // point d
                  0, 45, // reference point p
                  0, 45, // reference point q
                1 + 4);  // reference return value

   // the circle of latitude is on the pole and does not intersect the great circle

   test_gcxlatc(-90,  0, // point a
                  0, 45, // point b
                 10, 90, // point c
                 20, 90, // point d
                 10, 90, // reference point p
                 20, 90, // reference point q
                -1);     // reference return value

   // the circle of latitude is on the pole and does intersect the great circle

   test_gcxlatc(15      , 85, // point a
                180 + 15, 85, // point b
                10      , 90, // point c
                20      , 90, // point d
                      10, 90, // reference point p
                      10, 90, // reference point q
                1 + 4);       // reference return value

   // the circle of latitude is on the pole and does intersect the great circle

   test_gcxlatc(30, 90, // point a
                30, 70, // point b
                10, 90, // point c
                20, 90, // point d
                10, 90, // reference point p
                10, 90, // reference point q
                1 + 4);     // reference return value

   // the great circle edge has a length of zero and has no intersection with
   // the circle of latitude
   {
      struct point ref_p, ref_q;

      loncxlatc((struct edge){.points = {{.lon = 30*rad, .lat = 50*rad},
                                         {.lon = 30*rad, .lat = 70*rad}},
                              .edge_type = LON_CIRCLE},
                (struct edge){.points = {{.lon = 10*rad, .lat = 60*rad},
                                         {.lon = 40*rad, .lat = 60*rad}},
                              .edge_type = LAT_CIRCLE},
                &ref_p, &ref_q);

      test_gcxlatc(30, 70,                       // point a
                   30, 70,                       // point b
                   10, 60,                       // point c
                   20, 60,                       // point d
                   ref_p.lon*deg, ref_p.lat*deg, // reference point p
                   ref_q.lon*deg, ref_q.lat*deg, // reference point q
                   0);                           // reference return value
   }

   // the great circle edge has a length of zero and an intersection with
   // the circle of latitude
   {
      struct point ref_p, ref_q;

      loncxlatc((struct edge){.points = {{.lon = 15*rad, .lat = -30*rad},
                                         {.lon = 15*rad, .lat =  30*rad}},
                              .edge_type = LON_CIRCLE},
                (struct edge){.points = {{.lon = 10*rad, .lat = 10*rad},
                                         {.lon = 20*rad, .lat = 10*rad}},
                              .edge_type = LAT_CIRCLE},
                &ref_p, &ref_q);

      test_gcxlatc(15, 10,                       // point a
                   15, 10,                       // point b
                   10, 10,                       // point c
                   20, 10,                       // point d
                   ref_p.lon*deg, ref_p.lat*deg, // reference point p
                   ref_q.lon*deg, ref_q.lat*deg, // reference point q
                   1 + 4);                       // reference return value
   }

   // the latitude circle edge has a length of zero and has no intersection with
   // the great circle edge

   test_gcxlatc(-5, -5, // point a
                 5,  5, // point b
                10, 89, // point c
                10, 89, // point d
                -1, -1, // reference point p
                -1, -1, // reference point q
                -1);    // reference return value

   // the latitude circle edge has a length of zero and has no intersection with
   // the great circle edge

   test_gcxlatc(   -5, -5, // point a
                    5,  5, // point b
                   10,  0, // point c
                   10,  0, // point d
                    0,  0, // reference point p
                0+180,  0, // reference point q
                1);        // reference return value

   // the latitude circle edge has a length of zero and has an intersection with
   // the great circle edge

   test_gcxlatc(   -5, -5, // point a
                    5,  5, // point b
                    0,  0, // point c
                    0,  0, // point d
                    0,  0, // reference point p
                0+180,  0, // reference point q
                1 + 4);    // reference return value

   return TEST_EXIT_CODE;
}

int test_points(struct point p, struct point ref_p) {

   double const shift [3] = {-2*M_PI, 0, 2*M_PI};
   double const tol = 1.0e-6;

   if (fabs(p.lat - ref_p.lat) < tol) {

      // for lat == 90 (Pi/2) lon does not matter
      if (fabs(fabs(p.lat) - M_PI_2) > tol) {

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

int test_points_vec(double p[3], double ref_p[3]) {

   double const tol = 1.0e-12;

   return get_vector_angle(p, ref_p) < tol;
}

void test_results_vec(double p[3], double q[3], int ret_val,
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
   if (test_points_vec(ref_q, ref_p)) {

      if (ret_val != ref_ret_value)
         PUT_ERR("error in ret_val (a)");

      if (test_points_vec(p, ref_p))
         ++num_matching_points;

      if (test_points_vec(q, ref_p))
         ++num_matching_points;

   } else {

      if (test_points_vec(p, ref_p)) {

         ++num_matching_points;
         if ((ret_val & mask_p)                 != (ref_ret_value & mask_p)) {
            PUT_ERR("error in ret_val (b)\n")
         }
      }
      if (test_points_vec(q, ref_p)) {

         ++num_matching_points;
         if ((ret_val & mask_q) >> shift_q_to_p != (ref_ret_value & mask_p)) {
            PUT_ERR("error in ret_val (c)\n")
         }
      }
      if (test_points_vec(p, ref_q)) {

         ++num_matching_points;
         if ((ret_val & mask_p) << shift_p_to_q != (ref_ret_value & mask_q)) {
            PUT_ERR("error in ret_val (d)\n")
         }
      }
      if (test_points_vec(q, ref_q)) {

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


void test_gcxlatc(double lon_a, double lat_a, double lon_b, double lat_b,
                  double lon_c, double lat_c, double lon_d, double lat_d,
                  double lon_ref_p, double lat_ref_p,
                  double lon_ref_q, double lat_ref_q, int ref_ret_val) {

   {
      struct point ref_p, ref_q;

      ref_p.lon = lon_ref_p*rad, ref_p.lat = lat_ref_p*rad;
      ref_q.lon = lon_ref_q*rad, ref_q.lat = lat_ref_q*rad;

      for (int i = 0; i < 4; ++i) {

         struct edge edge_a, edge_b;

         edge_a.points[i&1].lon = lon_a*rad, edge_a.points[i&1].lat = lat_a*rad;
         edge_a.points[(i&1)^1].lon = lon_b*rad, edge_a.points[(i&1)^1].lat = lat_b*rad;
         edge_b.points[i>>1].lon = lon_c*rad, edge_b.points[i>>1].lat = lat_c*rad;
         edge_b.points[(i>>1)^1].lon = lon_d*rad, edge_b.points[(i>>1)^1].lat = lat_d*rad;

         struct point p, q;
         int ret_val;

         ret_val = gcxlatc(edge_a, edge_b, &p, &q);
         test_results(p, q, ret_val, ref_p, ref_q, ref_ret_val);
      }
   }
   {
      double ref_p[3], ref_q[3];

      LLtoXYZ_deg(lon_ref_p, lat_ref_p, ref_p);
      LLtoXYZ_deg(lon_ref_q, lat_ref_q, ref_q);

      for (int i = 0; i < 4; ++i) {

         double edge_a[2][3], edge_b[2][3];

         LLtoXYZ_deg(lon_a, lat_a, edge_a[i&1]);
         LLtoXYZ_deg(lon_b, lat_b, edge_a[(i&1)^1]);
         LLtoXYZ_deg(lon_c, lat_c, edge_b[i>>1]);
         LLtoXYZ_deg(lon_d, lat_d, edge_b[(i>>1)^1]);

         double p[3], q[3];
         int ret_val;
         
         ret_val = gcxlatc_vec (edge_a[0], edge_a[1], edge_b[0], edge_b[1], p, q);
         test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_val);
      }
   }
}
