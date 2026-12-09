// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "test_cxc.h"
#include "test_expect_abort.h"

/** \file test_loncxlonc.c
 *  \test
 * This contains examples on \ref yac_loncxlonc_vec
 */

static void utest_loncxlonc(
   double lon_a, double lat_a, double lon_b, double lat_b,
   double lon_c, double lat_c, double lon_d, double lat_d,
   double lon_ref_p, double lat_ref_p,
   double lon_ref_q, double lat_ref_q, int ref_ret_val);

// yac_intersect_vec under the test abort handler
// (separate function: no loop variables across setjmp)
static int utest_intersect_expect(
   enum yac_test_abort_result expected,
   enum yac_edge_type edge_type_a, double const a[3], double const b[3],
   enum yac_edge_type edge_type_b, double const c[3], double const d[3]) {

   int test_failed;
   YAC_TEST_EXPECT_ABORT_SERIAL(
      test_failed, expected, "are not on the same meridian",
      {
         double p[3], q[3];
         yac_intersect_vec(edge_type_a, a, b, edge_type_b, c, d, p, q);
      });
   return test_failed;
}

int main (void) {

   int const p_between_ab = 1 << 0;
   int const q_between_ab = 1 << 1;
   int const p_between_cd = 1 << 2;
   int const q_between_cd = 1 << 3;
   int const circles_are_identically = 1 << 4;

   // two circles of longitude on the same plane that intersect

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2][2] = {{-10, 5}, {-5, 10}};
      utest_loncxlonc(0,  lat_coords[i][0],   // point a
                     0,  lat_coords[i][1],   // point b
                     0,  lat_coords[i^1][0], // point c
                     0,  lat_coords[i^1][1], // point d
                     0, -5,                 // reference point p
                     0,  5,                 // reference point q
                     p_between_ab + p_between_cd + q_between_ab + q_between_cd +
                     circles_are_identically); // reference return value
   }

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2][2] = {{20, 25}, {30, 10}};
      utest_loncxlonc(10,  lat_coords[i][0],   // point a
                     10,  lat_coords[i][1],   // point b
                     10,  lat_coords[i^1][0], // point c
                     10,  lat_coords[i^1][1], // point d
                     10, 20,                 // reference point p
                     10, 25,                 // reference point q
                     p_between_ab + p_between_cd + q_between_ab + q_between_cd +
                     circles_are_identically); // reference return value
   }

   // two circles of longitude on the same plane that do not intersect

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2][2] = {{-80, -70}, {20, 30}};
      utest_loncxlonc(30, lat_coords[i][0],         // point a
                     30, lat_coords[i][1],         // point b
                     30, lat_coords[i^1][0],       // point c
                     30, lat_coords[i^1][1],       // point d
                     30, (lat_coords[i][0] +
                          lat_coords[i][1])*0.5,   // reference point p
                     30, (lat_coords[i^1][0] +
                          lat_coords[i^1][1])*0.5, // reference point q
                     p_between_ab + q_between_cd +
                     circles_are_identically);     // reference return value
   }

   // two circles of longitude on different planes that do not intersect

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2][2] = {{-80, -70}, {20, 30}};
      utest_loncxlonc(-30,  lat_coords[i][0],   // point a
                     -30,  lat_coords[i][1],   // point b
                      30,  lat_coords[i^1][0], // point c
                      30,  lat_coords[i^1][1], // point d
                       0,  90,                 // reference point p
                       0, -90,                 // reference point q
                      0); // reference return value
   }

   // two circles of longitude on different planes that do not intersect
   // and one circle touches the north pole

   for (int i = 0; i < 2; ++i) {

      double lat_coords[2][2] = {{90, 80}, {-40, -30}};
      int ret_val[2] = {p_between_ab, p_between_cd};
      utest_loncxlonc(60, lat_coords[i][0],   // point a
                     60, lat_coords[i][1],   // point b
                     90, lat_coords[i^1][0], // point c
                     90, lat_coords[i^1][1], // point d
                      0,  90,                // reference point p
                      0, -90,                // reference point q
                     ret_val[i]); // reference return value
   }

   // two circles of longitude on different planes that do not intersect
   // one of the circles has length zero

   utest_loncxlonc( 0, -10, // point a
                   0,  10, // point b
                  10,   0, // point c
                  10,   0, // point d
                  -1,  -1, // reference point p
                  -1,  -1, // reference point q
                  -1);     // reference return value

   utest_loncxlonc(10, -10, // point a
                  10,  10, // point b
                   0,   0, // point c
                   0,   0, // point d
                  -1,  -1, // reference point p
                  -1,  -1, // reference point q
                  -1);     // reference return value

   utest_loncxlonc( 0,  10, // point a
                   0,  10, // point b
                  10,   0, // point c
                  10,   0, // point d
                  -1,  -1, // reference point p
                  -1,  -1, // reference point q
                  -1);     // reference return value

   utest_loncxlonc( 0,   0, // point a
                   0,   0, // point b
                  10,  10, // point c
                  10,  10, // point d
                  -1,  -1, // reference point p
                  -1,  -1, // reference point q
                  -1);     // reference return value

   // two circles of longitude on the same planes but do not intersect
   // both circles have length zero

   utest_loncxlonc( 0, 10, // point a
                   0, 10, // point b
                   0,  0, // point c
                   0,  0, // point d
                  -1, -1, // reference point p
                  -1, -1, // reference point q
                  -1);    // reference return value

   // two circles of longitude on the same planes
   // both circles have length zero and are at the same location

   utest_loncxlonc(  0, 0, // point a
                    0, 0, // point b
                    0, 0, // point c
                    0, 0, // point d
                    0, 0, // reference point p
                  180, 0, // reference point q
                  p_between_ab + p_between_cd); // reference return value

   // two circles of longitude, both have length zero and are on the poles

   for (int i = 0; i < 8; ++i) {
      double lon_coords[2] = {0 , 90};
      double lat_coords[2] = {-90, 90};

      utest_loncxlonc(lon_coords[i>>2], lat_coords[i&1],          // point a
                     lon_coords[i>>2], lat_coords[i&1],          // point b
                     lon_coords[(i>>2)^1], lat_coords[(i>>1)&1], // point c
                     lon_coords[(i>>2)^1], lat_coords[(i>>1)&1], // point d
                      0,  lat_coords[i&1],                       // reference point p
                      0, -lat_coords[i&1],                       // reference point q
                     (((i&1)==((i>>1)&1))?
                       (p_between_ab+p_between_cd):
                       (-1))); // reference return value
   }

   // two circles of longitude, one has length zero and is on the pole

   for (int j = 0; j < 2; ++j) {
      double lat_coords[2][2] = {{90, 90}, {-10, 10}};
      int ref_ret_val[2] = {p_between_ab, p_between_cd};
      for (int i = 0; i < 2; ++i) {
         double lon_coords[2] = {0, 10};
         utest_loncxlonc(lon_coords[i],   lat_coords[j][0],   // point a
                        lon_coords[i],   lat_coords[j][1],   // point b
                        lon_coords[i^1], lat_coords[j^1][0], // point c
                        lon_coords[i^1], lat_coords[j^1][1], // point d
                        0,                90,                // reference point p
                        0,               -90,                // reference point q
                        ref_ret_val[j]); // reference return value
      }
   }

   // two edges on different circles that touch at the poles

   for (int j = 0; j < 2; ++j) {
      double lon_coords[2] = {0, 60};
      for (int i = 0; i < 2; ++i) {
         double lat_coords[2][2] = {{-85, -90}, {85, 90}};
         utest_loncxlonc(lon_coords[j],   lat_coords[i][0],   // point a
                        lon_coords[j],   lat_coords[i][1],   // point b
                        lon_coords[j^1], lat_coords[i][0],   // point c
                        lon_coords[j^1], lat_coords[i][1],   // point d
                        0,               lat_coords[i][1],   // reference point p
                        0,               lat_coords[i^1][1], // reference point q
                        p_between_ab + p_between_cd);
      }
   }

   // two edges on identical circles that touch at the poles

   for (int i = 0; i < 2; ++i) {
      double lat_coords[2][2] = {{-85, -90}, {85, 90}};
      utest_loncxlonc(60,     lat_coords[i][0], // point a
                     60,     lat_coords[i][1], // point b
                     60+180, lat_coords[i][0], // point c
                     60+180, lat_coords[i][1], // point d
                     0,      lat_coords[i][1], // reference point p
                     0,      lat_coords[i][1], // reference point q
                     p_between_ab + p_between_cd +
                     q_between_ab + q_between_cd +
                     circles_are_identically);
   }

   for (int i = 0; i < 2; ++i) {
      for (int j = 0; j < 2; ++j) {
      double lat_coords[2][3] = {{-80, -85, -90}, {80, 85, 90}};
      utest_loncxlonc(60, lat_coords[i][j],   // point a
                     60, lat_coords[i][2],   // point b
                     60, lat_coords[i][j^1], // point c
                     60, lat_coords[i][2],   // point d
                     60, lat_coords[i][1],   // reference point p
                     60, lat_coords[i][2],   // reference point q
                     p_between_ab + p_between_cd +
                     q_between_ab + q_between_cd + circles_are_identically);
      }
   }

   for (int i = 0; i < 2; ++i) {
   double lat_coords[2][2] = {{-85, -90}, {85, 90}};
   utest_loncxlonc(60, lat_coords[i][0],   // point a
                  60, lat_coords[i][1],   // point b
                  60, lat_coords[i][0], // point c
                  60, lat_coords[i][1], // point d
                  60, lat_coords[i][0],   // reference point p
                  60, lat_coords[i][1],   // reference point q
                  p_between_ab + p_between_cd +
                  q_between_ab + q_between_cd + circles_are_identically);
   }

   { // edge on a circle of longitude whose vertices are on different
     // meridians, intersected with every kind of edge and with a point

      // longitude offset of the second vertex (deg) and whether its distance
      // from the meridian of the first one is within yac_angle_tol
      struct {
         double lon_offset;
         int is_valid;
      } offsets[] = {{.lon_offset = 1.0e-12, .is_valid = 1},
                     {.lon_offset = 1.0e-4, .is_valid = 0}};
      enum {NUM_OFFSETS = sizeof(offsets) / sizeof(offsets[0])};

      struct {
         enum yac_edge_type type;
         double ll[2][2];
      } other_edges[] =
         {{.type = YAC_LON_CIRCLE_EDGE, .ll = {{30.0, 40.0}, {30.0, 50.0}}},
          {.type = YAC_LAT_CIRCLE_EDGE, .ll = {{40.0, 45.0}, {50.0, 45.0}}},
          {.type = YAC_GREAT_CIRCLE_EDGE, .ll = {{40.0, 44.0}, {50.0, 46.0}}},
          {.type = YAC_GREAT_CIRCLE_EDGE, .ll = {{45.0, 45.0}, {45.0, 45.0}}}};
      enum {NUM_OTHER_EDGES = sizeof(other_edges) / sizeof(other_edges[0])};

      for (size_t i = 0; i < NUM_OFFSETS; ++i) {

         double a[3], b[3];
         LLtoXYZ_deg(45.0, 40.0, a);
         LLtoXYZ_deg(45.0 + offsets[i].lon_offset, 50.0, b);

         for (size_t j = 0; j < NUM_OTHER_EDGES; ++j) {

            double c[3], d[3];
            LLtoXYZ_deg(other_edges[j].ll[0][0], other_edges[j].ll[0][1], c);
            LLtoXYZ_deg(other_edges[j].ll[1][0], other_edges[j].ll[1][1], d);
            enum yac_edge_type type = other_edges[j].type;

            // lon edge as first and as second edge
            for (int order = 0; order < 2; ++order) {

               enum yac_test_abort_result expected =
                  offsets[i].is_valid ?
                     YAC_TEST_ABORT_NO_CALL : YAC_TEST_ABORT_EXPECTED;
               int test_failed =
                  (order == 0) ?
                     utest_intersect_expect(
                        expected, YAC_LON_CIRCLE_EDGE, a, b, type, c, d) :
                     utest_intersect_expect(
                        expected, type, c, d, YAC_LON_CIRCLE_EDGE, a, b);
               if (test_failed) {
                  fprintf(
                     stderr, "offset %zu, other edge %zu, order %d\n",
                     i, j, order);
                  PUT_ERR("error in yac_intersect_vec (lon edge off a "
                          "meridian)");
               }
            }
         }
      }
   }

   { // edge on a circle of longitude across a pole

      double a[3], b[3];
      LLtoXYZ_deg(45.0, 85.0, a);
      LLtoXYZ_deg(45.0 + 180.0, 85.0, b);

      struct {
         enum yac_edge_type type;
         double ll[2][2];
      } other_edges[] =
         {{.type = YAC_LON_CIRCLE_EDGE, .ll = {{30.0, 40.0}, {30.0, 50.0}}},
          {.type = YAC_LAT_CIRCLE_EDGE, .ll = {{40.0, 45.0}, {50.0, 45.0}}},
          {.type = YAC_GREAT_CIRCLE_EDGE, .ll = {{40.0, 44.0}, {50.0, 46.0}}},
          {.type = YAC_GREAT_CIRCLE_EDGE, .ll = {{45.0, 45.0}, {45.0, 45.0}}}};
      enum {NUM_OTHER_EDGES = sizeof(other_edges) / sizeof(other_edges[0])};

      for (size_t j = 0; j < NUM_OTHER_EDGES; ++j) {

         double c[3], d[3];
         LLtoXYZ_deg(other_edges[j].ll[0][0], other_edges[j].ll[0][1], c);
         LLtoXYZ_deg(other_edges[j].ll[1][0], other_edges[j].ll[1][1], d);
         enum yac_edge_type type = other_edges[j].type;

         // lon edge as first and as second edge
         for (int order = 0; order < 2; ++order) {

            int test_failed;
            YAC_TEST_EXPECT_ABORT_SERIAL(
               test_failed, YAC_TEST_ABORT_EXPECTED,
               "across a pole are not supported",
               {
                  double p[3], q[3];
                  if (order == 0) {
                     yac_intersect_vec(
                        YAC_LON_CIRCLE_EDGE, a, b, type, c, d, p, q);
                  } else {
                     yac_intersect_vec(
                        type, c, d, YAC_LON_CIRCLE_EDGE, a, b, p, q);
                  }
               });
            if (test_failed) {
               fprintf(stderr, "other edge %zu, order %d\n", j, order);
               PUT_ERR("error in yac_intersect_vec (lon edge across a pole)");
            }
         }
      }
   }

   { // short edge on a circle of longitude and a great circle edge
     // (the intersection has to be on the meridian of the vertices)

      double lon = 0.53, lat = 0.8, len = 1.0e-6;
      double a[3], b[3], c[3], d[3];
      LLtoXYZ(lon, lat, a);
      LLtoXYZ(lon, lat + len, b);
      LLtoXYZ(lon - len, lat + 0.5 * len, c);
      LLtoXYZ(lon + len, lat + 0.5 * len, d);

      // lon edge as first and as second edge
      for (int order = 0; order < 2; ++order) {

         double p[3], q[3];
         int ret_val =
            (order == 0) ?
               yac_intersect_vec(
                  YAC_LON_CIRCLE_EDGE, a, b, YAC_GREAT_CIRCLE_EDGE, c, d,
                  p, q) :
               yac_intersect_vec(
                  YAC_GREAT_CIRCLE_EDGE, c, d, YAC_LON_CIRCLE_EDGE, a, b,
                  p, q);

         double const * x;
         if (ret_val == (p_between_ab + p_between_cd)) {
            x = p;
         } else if (ret_val == (q_between_ab + q_between_cd)) {
            x = q;
         } else {
            fprintf(stderr, "order %d: return value %d\n", order, ret_val);
            PUT_ERR("error in yac_intersect_vec (short lon edge)");
            continue;
         }

         // distance of the intersection from the meridian of a
         double dist =
            fabs(x[0] * a[1] - x[1] * a[0]) / sqrt(a[0] * a[0] + a[1] * a[1]);
         if (dist > 1.0e-15) {
            fprintf(stderr, "order %d: distance %.3e\n", order, dist);
            PUT_ERR("error in yac_intersect_vec (short lon edge)");
         }
      }
   }

   return TEST_EXIT_CODE;
}

static void utest_loncxlonc(double lon_a, double lat_a, double lon_b, double lat_b,
                           double lon_c, double lat_c, double lon_d, double lat_d,
                           double lon_ref_p, double lat_ref_p,
                           double lon_ref_q, double lat_ref_q, int ref_ret_val) {

  utest_cxc(lon_a, lat_a, lon_b, lat_b, lon_c, lat_c, lon_d, lat_d,
           YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
           lon_ref_p, lat_ref_p, lon_ref_q, lat_ref_q, ref_ret_val);
}
