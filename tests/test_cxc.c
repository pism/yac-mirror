/**
 * @file test_cxc.c
 *
 *
 * @copyright Copyright  (C)  2014 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdlib.h>
#include <math.h>

#include "utils.h"
#include "geometry.h"
#include "test_cxc.h"

static int test_points(struct point p, struct point ref_p) {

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

static void test_results(struct point p,     struct point q,     int ret_val,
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

static int test_points_vec(double p[3], double ref_p[3]) {

   double const tol = 1.0e-12;

   return get_vector_angle(p, ref_p) < tol;
}

static void test_results_vec(double p[3], double q[3], int ret_val,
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

void test_cxc_rad(double lon_a, double lat_a, double lon_b, double lat_b,
                  double lon_c, double lat_c, double lon_d, double lat_d,
                  enum yac_edge_type edge_type_a, enum yac_edge_type edge_type_b,
                  double lon_ref_p, double lat_ref_p,
                  double lon_ref_q, double lat_ref_q, int ref_ret_val,
                  int (*intersect_func)(struct edge, struct edge,
                                        struct point *, struct point *),
                  int (*intersect_func_vec)(double *, double *, double *,
                                            double *, double *, double *)) {

   {
      int const mask_p = 1 + 4;
      int const mask_q = 2 + 8;

      for (int i = 0; i < 4; ++i) {

         double edge_a_vec[2][3], edge_b_vec[2][3];

         LLtoXYZ(lon_a, lat_a, edge_a_vec[i&1]);
         LLtoXYZ(lon_b, lat_b, edge_a_vec[(i&1)^1]);
         LLtoXYZ(lon_c, lat_c, edge_b_vec[i>>1]);
         LLtoXYZ(lon_d, lat_d, edge_b_vec[(i>>1)^1]);

         struct edge edge_a, edge_b;

         edge_a.points[i&1].lon      = lon_a;
         edge_a.points[i&1].lat      = lat_a;
         edge_a.points[(i&1)^1].lon  = lon_b;
         edge_a.points[(i&1)^1].lat  = lat_b;
         edge_a.edge_type = edge_type_a;
         edge_b.points[i>>1].lon     = lon_c;
         edge_b.points[i>>1].lat     = lat_c;
         edge_b.points[(i>>1)^1].lon = lon_d;
         edge_b.points[(i>>1)^1].lat = lat_d;
         edge_b.edge_type = edge_type_b;

         if (yac_do_intersect(edge_a, edge_a_vec[0], edge_a_vec[1],
                              edge_b, edge_b_vec[0], edge_b_vec[1]) ^
             ((((ref_ret_val & mask_p) == mask_p) ||
               ((ref_ret_val & mask_q) == mask_q)) && (ref_ret_val != -1)))
            PUT_ERR("error in do_intersect");
         if (yac_do_intersect(edge_b, edge_b_vec[0], edge_b_vec[1],
                              edge_a, edge_a_vec[0], edge_a_vec[1]) ^
             ((((ref_ret_val & mask_p) == mask_p) ||
               ((ref_ret_val & mask_q) == mask_q)) && (ref_ret_val != -1)))
            PUT_ERR("error in do_intersect");
      }
   }

   {
      struct point ref_p, ref_q;

      ref_p.lon = lon_ref_p, ref_p.lat = lat_ref_p;
      ref_q.lon = lon_ref_q, ref_q.lat = lat_ref_q;

      for (int i = 0; i < 4; ++i) {

         struct edge edge_a, edge_b;

         edge_a.points[i&1].lon      = lon_a;
         edge_a.points[i&1].lat      = lat_a;
         edge_a.points[(i&1)^1].lon  = lon_b;
         edge_a.points[(i&1)^1].lat  = lat_b;
         edge_b.points[i>>1].lon     = lon_c;
         edge_b.points[i>>1].lat     = lat_c;
         edge_b.points[(i>>1)^1].lon = lon_d;
         edge_b.points[(i>>1)^1].lat = lat_d;

         struct point p, q;
         int ret_val;

         ret_val = intersect_func(edge_a, edge_b, &p, &q);
         test_results(p, q, ret_val, ref_p, ref_q, ref_ret_val);
      }
   }
   {
      double ref_p[3], ref_q[3];

      LLtoXYZ(lon_ref_p, lat_ref_p, ref_p);
      LLtoXYZ(lon_ref_q, lat_ref_q, ref_q);

      for (int i = 0; i < 4; ++i) {

         double edge_a[2][3], edge_b[2][3];

         LLtoXYZ(lon_a, lat_a, edge_a[i&1]);
         LLtoXYZ(lon_b, lat_b, edge_a[(i&1)^1]);
         LLtoXYZ(lon_c, lat_c, edge_b[i>>1]);
         LLtoXYZ(lon_d, lat_d, edge_b[(i>>1)^1]);

         double p[3], q[3];
         int ret_val;
         
         ret_val = intersect_func_vec(edge_a[0], edge_a[1],
                                      edge_b[0], edge_b[1], p, q);
         test_results_vec(p, q, ret_val, ref_p, ref_q, ref_ret_val);
      }
   }
}

void test_cxc(double lon_a, double lat_a, double lon_b, double lat_b,
              double lon_c, double lat_c, double lon_d, double lat_d,
              enum yac_edge_type edge_type_a, enum yac_edge_type edge_type_b,
              double lon_ref_p, double lat_ref_p,
              double lon_ref_q, double lat_ref_q, int ref_ret_val,
              int (*intersect_func)(struct edge, struct edge,
                                    struct point *, struct point *),
              int (*intersect_func_vec)(double *, double *, double *,
                                        double *, double *, double *)) {

   test_cxc_rad(lon_a*YAC_RAD, lat_a*YAC_RAD, lon_b*YAC_RAD, lat_b*YAC_RAD,
                lon_c*YAC_RAD, lat_c*YAC_RAD, lon_d*YAC_RAD, lat_d*YAC_RAD,
                edge_type_a, edge_type_b, lon_ref_p*YAC_RAD, lat_ref_p*YAC_RAD,
                lon_ref_q*YAC_RAD, lat_ref_q*YAC_RAD, ref_ret_val,
                intersect_func, intersect_func_vec);
}

