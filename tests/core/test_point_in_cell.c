// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <float.h>

#include "tests.h"
#include "grids/basic_grid.h"
#include "geometry.h"
#include "test_common.h"
#include "test_expect_abort.h"

/** \file test_point_in_cell.c
 *  \test
 * This contains examples on how to use point_in_cell.
 */

#define YAC_RAD (0.01745329251994329576923690768489) // M_PI / 180

//! number of cells per direction of an octagon patch
enum {PATCH_SIZE = 6};

//! patch of octagons: perturbed quads with an additional corner on each
//! edge, off the great circle of the edge
struct octagon_patch {
   double corners[PATCH_SIZE + 1][PATCH_SIZE + 1][3];
   double x_mids[PATCH_SIZE][PATCH_SIZE + 1][3];
   double y_mids[PATCH_SIZE + 1][PATCH_SIZE][3];
   double cell_xyz[PATCH_SIZE][PATCH_SIZE][8][3];
   enum yac_edge_type edge_types[8];
   struct yac_grid_cell cells[PATCH_SIZE][PATCH_SIZE];
   struct bounding_circle bnd_circles[PATCH_SIZE][PATCH_SIZE];
};

static double random_double(void) {
   return (double)rand() / ((double)RAND_MAX + 1.0);
}

// point on the great circle arc from a to b
static void interpolate_points(
   double const a[3], double const b[3], double s, double p[3]) {
   for (int k = 0; k < 3; ++k) {
      p[k] = (1.0 - s) * a[k] + s * b[k];
   }
   normalise_vector(p);
}

// normalised normal of the great circle through a and b
static void edge_normal(double const a[3], double const b[3], double n[3]) {
   crossproduct_kahan(a, b, n);
   normalise_vector(n);
}

// corner off the edge from a to b
static void generate_mid(
   double const a[3], double const b[3], double h, double mid[3]) {
   double p[3], n[3];
   interpolate_points(a, b, 0.3 + 0.4 * random_double(), p);
   edge_normal(a, b, n);
   double offset = 0.2 * h * (random_double() - 0.5);
   for (int k = 0; k < 3; ++k) {
      mid[k] = p[k] + offset * n[k];
   }
   normalise_vector(mid);
}

static void generate_octagon_patch(
   struct octagon_patch * patch, double h, double lon, double lat) {

   for (int i = 0; i <= PATCH_SIZE; ++i) {
      for (int j = 0; j <= PATCH_SIZE; ++j) {
         LLtoXYZ(
            lon + h * ((double)i + 0.3 * (random_double() - 0.5)) / cos(lat),
            lat + h * ((double)j + 0.3 * (random_double() - 0.5)),
            patch->corners[i][j]);
      }
   }
   for (int i = 0; i < PATCH_SIZE; ++i) {
      for (int j = 0; j <= PATCH_SIZE; ++j) {
         generate_mid(patch->corners[i][j], patch->corners[i + 1][j], h,
                      patch->x_mids[i][j]);
      }
   }
   for (int i = 0; i <= PATCH_SIZE; ++i) {
      for (int j = 0; j < PATCH_SIZE; ++j) {
         generate_mid(patch->corners[i][j], patch->corners[i][j + 1], h,
                      patch->y_mids[i][j]);
      }
   }
   for (int k = 0; k < 8; ++k) {
      patch->edge_types[k] = YAC_GREAT_CIRCLE_EDGE;
   }
   for (int i = 0; i < PATCH_SIZE; ++i) {
      for (int j = 0; j < PATCH_SIZE; ++j) {
         double const * corners[8] = {
            patch->corners[i][j], patch->x_mids[i][j],
            patch->corners[i + 1][j], patch->y_mids[i + 1][j],
            patch->corners[i + 1][j + 1], patch->x_mids[i][j + 1],
            patch->corners[i][j + 1], patch->y_mids[i][j]};
         for (int k = 0; k < 8; ++k) {
            for (int l = 0; l < 3; ++l) {
               patch->cell_xyz[i][j][k][l] = corners[k][l];
            }
         }
         struct yac_grid_cell * cell = &(patch->cells[i][j]);
         cell->coordinates_xyz = patch->cell_xyz[i][j];
         cell->edge_type = patch->edge_types;
         cell->num_corners = 8;
         cell->array_size = 8;
         yac_get_cell_bounding_circle(*cell, &(patch->bnd_circles[i][j]));
      }
   }
}

// whether an edge of the cell is within dist of the point
static int point_is_close_to_cell_edge(
   double const p[3], struct yac_grid_cell cell, double dist) {
   for (size_t k = 0; k < cell.num_corners; ++k) {
      double n[3];
      edge_normal(cell.coordinates_xyz[k],
                  cell.coordinates_xyz[(k + 1) % cell.num_corners], n);
      if (fabs(n[0] * p[0] + n[1] * p[1] + n[2] * p[2]) <= dist) {
         return 1;
      }
   }
   return 0;
}

// number of cells of the patch containing the point; *ambiguous is set,
// if more than one cell contains the point and it is more than
// dist away from the edges of one of these cells
static int count_claims(
   struct octagon_patch * patch, double p[3], double dist, int * ambiguous) {
   int num_claims = 0;
   int all_close = 1;
   for (int i = 0; i < PATCH_SIZE; ++i) {
      for (int j = 0; j < PATCH_SIZE; ++j) {
         if (yac_point_in_cell2(
               p, patch->cells[i][j], patch->bnd_circles[i][j])) {
            num_claims++;
            all_close &=
               point_is_close_to_cell_edge(p, patch->cells[i][j], dist);
         }
      }
   }
   *ambiguous = (num_claims > 1) && !all_close;
   return num_claims;
}

// yac_point_in_cell2 under the test abort handler
// (separate function: no loop variables across setjmp)
static int point_in_cell2_expect_abort(
  double point_coords[3], struct yac_grid_cell cell,
  struct bounding_circle bnd_circle) {

   int test_failed;
   YAC_TEST_EXPECT_ABORT_SERIAL(
      test_failed, YAC_TEST_ABORT_EXPECTED,
      "bounding circle of 90 degree or more",
      {
         yac_point_in_cell2(point_coords, cell, bnd_circle);
      });
   return test_failed;
}

int main (void) {

   enum yac_edge_type gc_edges[8] =
     {YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE,
      YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE,
      YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE,
      YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE};
   enum yac_edge_type latlon_edges[4] =
     {YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE};

   double point_3d[3];
   struct yac_grid_cell cell;

   { // simple inside test
      LLtoXYZ(0, 0, point_3d);
      cell = utest_generate_cell_deg((double[]){-1,1,1,-1},
                               (double[]){-1,-1,1,1}, gc_edges, 4);

      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (simple inside test)\n")
      yac_free_grid_cell(&cell);
   }

   { // simple outside test
      LLtoXYZ_deg(0, 1.5, point_3d);
      cell = utest_generate_cell_deg((double[]){-1,1,1,-1},
                               (double[]){-1,-1,1,1}, gc_edges, 4);

      if (yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (simple outside test)\n")
      yac_free_grid_cell(&cell);
   }

   { // test point on edge
      LLtoXYZ_deg(0, 1, point_3d);
      cell = utest_generate_cell_deg((double[]){-1,1,1,-1},
                               (double[]){-1,-1,1,1}, gc_edges, 4);
      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (test point on edge)\n")
      yac_free_grid_cell(&cell);
   }

   { // test near the pole
      LLtoXYZ_deg(22.5, 85.1, point_3d);
      cell = utest_generate_cell_deg((double[]){0,45,45,0},
                               (double[]){85,85,88,88}, latlon_edges, 4);

      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (lon-lat cell near the pole)\n")
      yac_free_grid_cell(&cell);
   }

   { // test near the pole
      LLtoXYZ_deg(22.5, 85.1, point_3d);
      cell = utest_generate_cell_deg((double[]){0,45,45,0},
                               (double[]){85,85,88,88}, gc_edges, 4);

      if (yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (great circle cell near the pole)\n")
      yac_free_grid_cell(&cell);
   }

   { // simple test at the pole
      LLtoXYZ_deg(45, 88.3, point_3d);
      cell = utest_generate_cell_deg((double[]){0,90,180,270},
                               (double[]){88,88,88,88},
                               (enum yac_edge_type[]){
                                  YAC_LAT_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
                                  YAC_LAT_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE}, 4);

      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (lon-lat cell on the pole)\n")
      yac_free_grid_cell(&cell);
   }

   { // simple test at the pole
      LLtoXYZ_deg(45, 88.3, point_3d);
      cell = utest_generate_cell_deg((double[]){0,90,180,270},
                               (double[]){88,88,88,88}, gc_edges, 4);

      if (yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (great circle cell on the pole)\n")
      yac_free_grid_cell(&cell);
   }

   { // point and cell at pole
      for (int i = -1; i <= 1; i += 2) {
         for (int j = -1; j <= 1; j += 2) {
            LLtoXYZ_deg(45, 90.0 * (double)i, point_3d);
            double lat_coords[5] = {88.0, 88.0, 88.0, 88.0, 88.0};
            for (int k = 0; k < 5; ++k) lat_coords[k] *= (double)j;
            cell = utest_generate_cell_deg((double[]){0,60,120,180,240},
                                     lat_coords, gc_edges, 5);

            if (yac_point_in_cell(point_3d, cell) ^ (i == j))
               PUT_ERR("error in point_in_cell (great circle cell on the pole)\n")
            yac_free_grid_cell(&cell);
         }
      }
   }

   { // test point on cell corner and edge
      LLtoXYZ_deg(1, 1, point_3d);
      cell = utest_generate_cell_deg((double[]){0,1,1,0},
                               (double[]){0,0,1,1}, latlon_edges, 4);

      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (point on corner of lon-lat cell)\n")

      LLtoXYZ_deg(0.5, 0, point_3d);

      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (point on edge of lon-lat cell)\n")
      yac_free_grid_cell(&cell);
   }

   { // test point on cell corner
      LLtoXYZ_deg(1, 1, point_3d);
      cell = utest_generate_cell_deg((double[]){0,1,0,-1},
                               (double[]){0,1,2,1}, gc_edges, 4);

      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (point on corner of great circle cell)\n")

      LLtoXYZ_deg(0, 2, point_3d);

      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (point on corner of great circle cell)\n")

      LLtoXYZ_deg(0, 1, point_3d);

      if (!yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (point in cell)\n")

      LLtoXYZ_deg(0, 3, point_3d);

      if (yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell (point in cell)\n")
      yac_free_grid_cell(&cell);
   }

   { // test point outside of cell
      LLtoXYZ(1.5, 0.5, point_3d);
      cell = utest_generate_cell_deg((double[]){0,1,1,0},
                               (double[]){0,0,1,1}, latlon_edges, 4);

      if (yac_point_in_cell(point_3d, cell))
         PUT_ERR("error in point_in_cell\n")
      yac_free_grid_cell(&cell);
   }

   { // test point on longitude edge of cell


      for (unsigned i = 0; i < 2; ++i) {
         for (int j = 0; j < 3; ++j) {

            enum yac_edge_type edge_type[2][3] =
               {{YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE},
                {YAC_LON_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE}};

            double point_lat[3] = {40, 45, 50};

            LLtoXYZ_deg(0.0, point_lat[j], point_3d);
            cell = utest_generate_cell_deg((double[]){0,0,5},
                                     (double[]){40,50,45}, edge_type[i], 3);

            if (!yac_point_in_cell(point_3d, cell))
               PUT_ERR("error in point_in_cell\n")
            yac_free_grid_cell(&cell);
         }
      }
   }

   { // test point on latitude edge of cell

      for (unsigned i = 0; i < 2; ++i) {

         LLtoXYZ_deg(5.0, 10, point_3d);
         double y_coords[2][3] = {{10,10,15}, {10,10,5}};
         cell = utest_generate_cell_deg((double[]){0,10,0}, y_coords[i],
                                  (enum yac_edge_type[])
                                    {YAC_LAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE,
                                     YAC_GREAT_CIRCLE_EDGE}, 3);

         if (!yac_point_in_cell(point_3d, cell))
            PUT_ERR("error in point_in_cell\n")
         yac_free_grid_cell(&cell);
      }
   }

   { // test point equator edge of cell

      for (unsigned i = 0; i < 2; ++i) {

         LLtoXYZ_deg(5.0, 0, point_3d);
         double y_coords[2][3] = {{0,0,5}, {0,0,-5}};
         cell = utest_generate_cell_deg((double[]){0,10,0},
                                  y_coords[i], gc_edges, 3);

         if (!yac_point_in_cell(point_3d, cell))
            PUT_ERR("error in point_in_cell\n")
         yac_free_grid_cell(&cell);
      }
   }

   { // test point outside of cell


      for (unsigned i = 0; i < 2; ++i) {

         LLtoXYZ_deg(0.0, 11, point_3d);
         enum yac_edge_type edge_type[2][3] =
            {{YAC_LON_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE},
             {YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE}};
         cell = utest_generate_cell_deg((double[]){0,0,5},
                                  (double[]){5,10,20},
                                  edge_type[i], 3);

         if (yac_point_in_cell(point_3d, cell))
            PUT_ERR("error in point_in_cell\n")
         yac_free_grid_cell(&cell);
      }
   }

   { // test point inside of concave cell

      for (unsigned i = 0; i < 2; ++i) {

         LLtoXYZ_deg(0.0, 7.0, point_3d);
         enum yac_edge_type edge_type[2][4] =
            {{YAC_LON_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE,
              YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE},
             {YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE,
              YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE}};
         cell = utest_generate_cell_deg((double[]){0, 0, -5, 5},
                                  (double[]){0, 5, 10, 10},
                                  edge_type[i], 4);

         if (!yac_point_in_cell(point_3d, cell))
            PUT_ERR("error in point_in_cell\n")
         yac_free_grid_cell(&cell);
      }
   }

   { // test point outside of concave cell

      for (unsigned i = 0; i < 2; ++i) {

         LLtoXYZ_deg(-2.5, 6.0, point_3d);
         enum yac_edge_type edge_type[2][4] =
            {{YAC_LON_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE,
              YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE},
             {YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE,
              YAC_GREAT_CIRCLE_EDGE, YAC_GREAT_CIRCLE_EDGE}};
         cell = utest_generate_cell_deg((double[]){0, 0, -5, 5},
                                  (double[]){0, 5, 10, 10},
                                  edge_type[i], 4);

         if (yac_point_in_cell(point_3d, cell))
            PUT_ERR("error in point_in_cell\n")
         yac_free_grid_cell(&cell);
      }
   }

   { // from Renes clipping tests

      double x_coords[] = { 0.0, 0.5, 0.0,-0.5};
      double y_coords[] = {-0.5, 0.0, 0.5, 0.0};
      cell = utest_generate_cell_deg(x_coords, y_coords, gc_edges, 4);

      for (unsigned i = 0; i < 4; ++i) {
         LLtoXYZ_deg(x_coords[i], y_coords[i], point_3d);
         if (!yac_point_in_cell(point_3d, cell))
            PUT_ERR("error in point_in_cell\n")
      }
      yac_free_grid_cell(&cell);
   }

   { // example from toy

      cell = utest_generate_cell_rad((double[]){-2.4523357834544868,
                                          -2.5132741228718340,
                                          -2.5742124622891822},
                               (double[]){-0.8955349680874743,
                                          -0.8292526951666540,
                                          -0.8955349680874748},
                               gc_edges, 3);

      LLtoXYZ(-2.5132741229357842, -0.8511807007280388, point_3d);
      if (!yac_point_in_cell(point_3d, cell))
            PUT_ERR("error in point_in_cell\n");
      yac_free_grid_cell(&cell);
   }

   { // example from scrip toy

      cell = utest_generate_cell_3d((double[][3]){{-0.98109801397208807,
                                             -1.4373158006630782e-09,
                                             -0.19351146472502487},
                                            {-0.98296571213463857,
                                             -0.016290939681434788,
                                             -0.18306560040580719},
                                            {-0.98550150905720235,
                                             -0.016447047624685553,
                                             -0.16886761166786302},
                                            {-0.98739170499602125,
                                             -1.9584538881393463e-09,
                                             -0.15829599143708675},
                                            {-0.98550150905854683,
                                             0.016447044383749162,
                                             -0.16886761197567171},
                                            {-0.98296571214686901,
                                             0.016290936203869018,
                                             -0.18306560064960375}},
                               gc_edges, 6);

      if (!yac_point_in_cell((double[]){-0.98437791422272558,
                                        -1.2055152618042087e-16,
                                        -0.17606851504603632}, cell))
            PUT_ERR("error in point_in_cell\n");
      yac_free_grid_cell(&cell);
   }

   { // test degenerated triangles (with one very short edge)

      double lon[3] = {0,0 + yac_angle_tol,0};
      double lat[3] = {0,0,1};
      struct {
        double lon, lat, xyz[3];
        int is_inside;
      } test_points[] =
        {{.lon = lon[0],              .lat = lat[0], .is_inside = 1},
         {.lon = lon[1],              .lat = lat[1], .is_inside = 1},
         {.lon = lon[2],              .lat = lat[2], .is_inside = 1},
         {.lon = yac_angle_tol * 0.5, .lat = 0,      .is_inside = 1},
         {.lon = yac_angle_tol * 0.5, .lat = 0.5,    .is_inside = 1},
         {.lon = -0.01,               .lat = 0,      .is_inside = 0},
         {.lon = 0.01,                .lat = 0,      .is_inside = 0},
         {.lon = 0,                   .lat = 1.001,  .is_inside = 0},
         {.lon = -0.01,               .lat = 0.5,    .is_inside = 0}};
      enum{num_test_points = sizeof(test_points) / sizeof(test_points[0])};
      for (size_t i = 0; i < num_test_points; ++i)
        LLtoXYZ_deg(test_points[i].lon, test_points[i].lat, test_points[i].xyz);

      // bounding circle that contains all points and the cell
      struct bounding_circle bnd_circle;
      LLtoXYZ_deg(0.0, 0.5, bnd_circle.base_vector);
      bnd_circle.inc_angle =
         sin_cos_angle_from_rad(1.0 * YAC_RAD);
      bnd_circle.sq_crd = DBL_MAX;

      for (int direction = -1; direction <= 1; direction += 2) {

        for (int start = 0; start < 3; ++start) {

          double temp_lon[3], temp_lat[3];
          for (int edge_idx = start, i = 0; i < 3; ++i, edge_idx += direction) {
            temp_lon[i] = lon[(edge_idx + 3) % 3];
            temp_lat[i] = lat[(edge_idx + 3) % 3];
          }
          cell = utest_generate_cell_deg(temp_lon, temp_lat, gc_edges, 3);

          for (size_t i = 0; i < num_test_points; ++i) {
            if (yac_point_in_cell(test_points[i].xyz, cell) !=
                test_points[i].is_inside)
               PUT_ERR("error in point_in_cell\n")
            if (yac_point_in_cell2(test_points[i].xyz, cell, bnd_circle) !=
                test_points[i].is_inside)
               PUT_ERR("error in point_in_cell2\n")
          }

          yac_free_grid_cell(&cell);
        }
      }
   }

   { // test degenerated triangles (with three very short edges)

      double lon[3] = {0,0 + yac_angle_tol,0};
      double lat[3] = {0,0,0 + yac_angle_tol};
      struct {
        double lon, lat, xyz[3];
        int is_inside;
      } test_points[] =
        {{.lon = lon[0],              .lat = lat[0], .is_inside = 1},
         {.lon = lon[1],              .lat = lat[1], .is_inside = 1},
         {.lon = lon[2],              .lat = lat[2], .is_inside = 1},
         {.lon = yac_angle_tol * 0.5, .lat = 0,      .is_inside = 1},
         {.lon = 0,                   .lat = yac_angle_tol * 0.5,
                                                     .is_inside = 1},
         {.lon = -0.001,              .lat = 0,      .is_inside = 0},
         {.lon = 0.001,               .lat = 0,      .is_inside = 0},
         {.lon = 0,                   .lat = 0.001,  .is_inside = 0},
         {.lon = 0,                   .lat = -0.001, .is_inside = 0}};
      size_t num_test_points = sizeof(test_points) / sizeof(test_points[0]);
      for (size_t i = 0; i < num_test_points; ++i)
        LLtoXYZ_deg(test_points[i].lon, test_points[i].lat, test_points[i].xyz);

      // bounding circle that contains all points and the cell
      struct bounding_circle bnd_circle;
      LLtoXYZ_deg(0.0, 0.0, bnd_circle.base_vector);
      bnd_circle.inc_angle =
         sin_cos_angle_from_rad(0.5 * YAC_RAD);
      bnd_circle.sq_crd = DBL_MAX;

      for (int direction = -1; direction <= 1; direction += 2) {

        for (int start = 0; start < 3; ++start) {

          double temp_lon[3], temp_lat[3];
          for (int edge_idx = start, i = 0; i < 3; ++i, edge_idx += direction) {
            temp_lon[i] = lon[(edge_idx + 3) % 3];
            temp_lat[i] = lat[(edge_idx + 3) % 3];
          }
          cell = utest_generate_cell_deg(temp_lon, temp_lat, gc_edges, 3);

          for (size_t i = 0; i < num_test_points; ++i) {
            if (yac_point_in_cell(test_points[i].xyz, cell) !=
                test_points[i].is_inside)
               PUT_ERR("error in point_in_cell\n")
            if (yac_point_in_cell2(test_points[i].xyz, cell, bnd_circle) !=
                test_points[i].is_inside)
               PUT_ERR("error in point_in_cell2\n")
          }

          yac_free_grid_cell(&cell);
        }
      }
   }

   { // example from HD

      cell = utest_generate_cell_3d((double[][3]){{0.39177807766083478,
                                             0.48669359266172357,
                                             0.78079400915120067},
                                            {0.39106981008544894,
                                             0.48726288480996138,
                                             0.78079400915120067},
                                            {0.39178019297633498,
                                             0.48814800354785914,
                                             0.77988448312789571},
                                            {0.39248974712806789,
                                             0.48757767727376555,
                                             0.77988448312789571}},
                               latlon_edges, 4);

      if (!yac_point_in_cell((double[]){0.39178019303094858,
                                        0.48814800355996663,
                                        0.77988448309288172}, cell))
            PUT_ERR("error in point_in_cell\n");
      yac_free_grid_cell(&cell);
   }

   { // great circle quad with a corner on the edge between its neighbours

      // corners a, b, c on the equator, b perturbed by a few ulps in z,
      // d north of b; reference is the triangle a, c, d
      double a[3], c[3], d[3];
      LLtoXYZ_deg(-1.0, 0.0, a);
      LLtoXYZ_deg(1.0, 0.0, c);
      LLtoXYZ_deg(0.0, 1.0, d);

      // points: base (lon, lat in degree) plus an offset of
      // offset_dist (radian) in direction offset_dir (degree from east)
      double base_lon[] = {-1.0, -1.0, 0.0, 0.0, -0.5, 0.0, 0.0, 0.9};
      double base_lat[] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.5, -0.5, 0.5};
      double offset_dist[] = {2.5e-9, 2.5e-9, 2.5e-9, 2.5e-9, 0, 0, 0, 0};
      double offset_dir[] = {61.875, 292.5, 247.5, 292.5, 0, 0, 0, 0};
      int ref_expected[] = {0, 0, 0, 0, 1, 1, 0, 0};
      enum {NUM_POINTS = sizeof(base_lon) / sizeof(base_lon[0])};
      double points[NUM_POINTS][3];
      for (size_t i = 0; i < NUM_POINTS; ++i) {
         LLtoXYZ(
           base_lon[i] * YAC_RAD +
             offset_dist[i] * cos(offset_dir[i] * YAC_RAD),
           base_lat[i] * YAC_RAD +
             offset_dist[i] * sin(offset_dir[i] * YAC_RAD), points[i]);
      }

      struct yac_grid_cell triangle =
        utest_generate_cell_3d(
          (double[][3]){{a[0], a[1], a[2]},
                        {c[0], c[1], c[2]},
                        {d[0], d[1], d[2]}}, gc_edges, 3);
      int ref[NUM_POINTS];
      for (size_t i = 0; i < NUM_POINTS; ++i) {
         ref[i] = yac_point_in_cell(points[i], triangle);
         if (ref[i] != ref_expected[i]) {
            PUT_ERR("error in point_in_cell (collinear quad reference)\n");
         }
      }
      yac_free_grid_cell(&triangle);

      for (int ulps = -4; ulps <= 4; ++ulps) {

         double b[3] = {1.0, 0.0, (double)ulps * DBL_EPSILON};

         for (int reverse = 0; reverse <= 1; ++reverse) {

            double corners[4][3];
            for (int k = 0; k < 3; ++k) {
               corners[reverse ? 3 : 0][k] = a[k];
               corners[reverse ? 2 : 1][k] = b[k];
               corners[reverse ? 1 : 2][k] = c[k];
               corners[reverse ? 0 : 3][k] = d[k];
            }
            cell = utest_generate_cell_3d(corners, gc_edges, 4);

            for (size_t i = 0; i < NUM_POINTS; ++i) {
               if (yac_point_in_cell(points[i], cell) != ref[i]) {
                  PUT_ERR("error in point_in_cell (collinear quad)\n");
               }
            }
            yac_free_grid_cell(&cell);
         }
      }
   }

   { // points on the edges of small hexagons (generic algorithm)

      double const radius = 1.0e-4; // radian
      enum {NUM_CELLS = 20, NUM_POINTS_PER_EDGE = 50};
      int num_outside = 0;

      for (int c = 0; c < NUM_CELLS; ++c) {

         double center_lon = (double)(17 * c) * YAC_RAD;
         double center_lat = (double)(9 * c - 85) * YAC_RAD;
         double corners[6][3];
         for (int k = 0; k < 6; ++k) {
            double angle = (double)k * M_PI / 3.0 + 0.1 * (double)c;
            LLtoXYZ(center_lon + radius * cos(angle) / cos(center_lat),
                    center_lat + radius * sin(angle), corners[k]);
         }
         cell = utest_generate_cell_3d(corners, gc_edges, 6);

         for (int k = 0; k < 6; ++k) {
            double const * a = corners[k];
            double const * b = corners[(k + 1) % 6];
            for (int j = 0; j < NUM_POINTS_PER_EDGE; ++j) {
               double s = ((double)j + 0.5) / (double)NUM_POINTS_PER_EDGE;
               double point[3] = {(1.0 - s) * a[0] + s * b[0],
                                  (1.0 - s) * a[1] + s * b[1],
                                  (1.0 - s) * a[2] + s * b[2]};
               normalise_vector(point);
               if (!yac_point_in_cell(point, cell)) {
                  num_outside++;
               }
            }
         }
         yac_free_grid_cell(&cell);
      }

      if (num_outside > 0) {
         PUT_ERR("error in point_in_cell (points on hexagon edges)\n");
      }
   }

   { // point next to the western corner of a small hexagon, which is
     // close to the meridian through the point; the great circles of the
     // edges at this corner cross the meridian about 2e-8 radian beyond
     // the corner

      double const radius = 1.0e-5;   // radian
      double const corner_x = 5.0e-9; // radian east of the point
      double const point_y = 2.0e-9;  // radian towards the equator

      for (int hemisphere = -1; hemisphere <= 1; hemisphere += 2) {

         double base_lat = 0.5 * (double)hemisphere;
         double corners[6][3];
         for (int k = 0; k < 6; ++k) {
            double angle = M_PI + (double)k * M_PI / 3.0;
            double x =
              corner_x + ((k == 0) ? 0.0 : radius * (0.7 + cos(angle)));
            double y = radius * sin(angle);
            LLtoXYZ(x / cos(base_lat), base_lat + y, corners[k]);
         }
         cell = utest_generate_cell_3d(corners, gc_edges, 6);

         LLtoXYZ(0.0, base_lat - (double)hemisphere * point_y, point_3d);
         if (yac_point_in_cell(point_3d, cell)) {
            PUT_ERR("error in point_in_cell (point next to a corner)\n");
         }
         yac_free_grid_cell(&cell);
      }
   }

   { // concave great circle quad with a bounding circle above 45 degree
     // (generic algorithm)

      cell = utest_generate_cell_deg((double[]){-60, 0, 60, 0},
                                     (double[]){-30, -10, -30, 50},
                                     gc_edges, 4);
      double lon[] = {0.0, 0.0, -20.0, 20.0, 0.0};
      double lat[] = {10.0, -20.0, 0.0, 0.0, 60.0};
      int ref[] = {1, 0, 1, 1, 0};
      for (size_t i = 0; i < sizeof(ref) / sizeof(ref[0]); ++i) {
         LLtoXYZ_deg(lon[i], lat[i], point_3d);
         if (yac_point_in_cell(point_3d, cell) != ref[i]) {
            PUT_ERR("error in point_in_cell (large concave quad)\n");
         }
      }
      yac_free_grid_cell(&cell);
   }

   { // great circle octagon around the south pole reaching into the
     // northern hemisphere, bounding circle containing the south pole
     // (generic algorithm, ray towards the north pole)

      cell = utest_generate_cell_deg(
        (double[]){0, 40, 90, 140, 180, 220, 270, 320},
        (double[]){30, 10, -30, -60, -70, -60, -30, 10}, gc_edges, 8);
      struct bounding_circle bnd_circle;
      LLtoXYZ_deg(0.0, -40.0, bnd_circle.base_vector);
      bnd_circle.inc_angle = sin_cos_angle_from_rad(85.0 * YAC_RAD);
      bnd_circle.sq_crd = DBL_MAX;
      double lon[] = {10.0, 10.0, 60.0, 180.0, 180.0, 100.0, 100.0};
      double lat[] = {35.0, 15.0, 20.0, -80.0, -50.0, -45.0, -35.0};
      int ref[] = {0, 1, 0, 1, 0, 1, 0};
      for (size_t i = 0; i < sizeof(ref) / sizeof(ref[0]); ++i) {
         LLtoXYZ_deg(lon[i], lat[i], point_3d);
         if (yac_point_in_cell2(point_3d, cell, bnd_circle) != ref[i]) {
            PUT_ERR("error in point_in_cell2 (cell around the pole)\n");
         }
      }
      yac_free_grid_cell(&cell);
   }

   { // great circle octagon around the north pole containing (1, 0, 0)
     // (generic algorithm, ray from the north pole to (-1, 0, 0))

      cell = utest_generate_cell_deg(
        (double[]){0, 45, 90, 135, 180, 225, 270, 315},
        (double[]){-5, 30, 55, 70, 75, 70, 55, 30}, gc_edges, 8);
      double lon[] = {0.0, 0.0, 0.0, 180.0};
      double lat[] = {90.0, -90.0, 0.0, 0.0};
      int ref[] = {1, 0, 1, 0};
      for (size_t i = 0; i < sizeof(ref) / sizeof(ref[0]); ++i) {
         LLtoXYZ_deg(lon[i], lat[i], point_3d);
         if (yac_point_in_cell(point_3d, cell) != ref[i]) {
            PUT_ERR("error in point_in_cell (point on the pole)\n");
         }
      }
      yac_free_grid_cell(&cell);
   }

   { // bounding circle of 90 degree is not supported

      cell = utest_generate_cell_deg(
        (double[]){0, 120, 240}, (double[]){0, 0, 0}, gc_edges, 3);
      struct bounding_circle bnd_circle;
      LLtoXYZ_deg(0.0, 90.0, bnd_circle.base_vector);
      bnd_circle.inc_angle = sin_cos_angle_from_rad(90.0 * YAC_RAD);
      bnd_circle.sq_crd = DBL_MAX;
      LLtoXYZ_deg(0.0, 45.0, point_3d);
      if (point_in_cell2_expect_abort(point_3d, cell, bnd_circle)) {
         PUT_ERR("error in point_in_cell2 (bounding circle of 90 degree)\n");
      }
      yac_free_grid_cell(&cell);
   }

   { // points on and close to the shared edges of a patch of octagons

      static struct octagon_patch patch;
      int num_lost = 0, num_ambiguous = 0;
      srand(3);

      for (int t = 0; t < 10; ++t) {

         double h = pow(10.0, -6.0 + 4.0 * random_double()); // radian
         generate_octagon_patch(
            &patch, h, 2.0 * M_PI * random_double(),
            asin(1.8 * random_double() - 0.9));

         // half edges shared by two cells, away from the patch boundary
         for (int i = 1; i < PATCH_SIZE - 1; ++i) {
            for (int j = 1; j < PATCH_SIZE - 1; ++j) {
               double const * half_edges[4][2] = {
                  {patch.corners[i + 1][j], patch.y_mids[i + 1][j]},
                  {patch.y_mids[i + 1][j], patch.corners[i + 1][j + 1]},
                  {patch.corners[i][j + 1], patch.x_mids[i][j + 1]},
                  {patch.x_mids[i][j + 1], patch.corners[i + 1][j + 1]}};

               for (int e = 0; e < 4; ++e) {
                  double const * a = half_edges[e][0];
                  double const * b = half_edges[e][1];
                  double n[3];
                  edge_normal(a, b, n);

                  for (int k = 0; k < 10; ++k) {

                     // inner part of the edge or close to a corner
                     double s =
                        (k < 6)?(0.05 + 0.9 * random_double()):
                                pow(10.0, -4.0 + 2.0 * random_double());
                     if (k >= 8) s = 1.0 - s;
                     // on the edge, 1e-11 off for inner points,
                     // 1e-8 off close to corners
                     double dist = (k < 6)?1.0e-11:1.0e-8;
                     double p[3];
                     interpolate_points(a, b, s, p);

                     int ambiguous;
                     if (count_claims(&patch, p, 1.0e-11, &ambiguous) < 1) {
                        num_lost++;
                     }
                     for (int side = -1; side <= 1; side += 2) {
                        double q[3];
                        for (int l = 0; l < 3; ++l) {
                           q[l] = p[l] + (double)side * dist * n[l];
                        }
                        normalise_vector(q);
                        if (count_claims(&patch, q, 1.0e-11, &ambiguous) < 1) {
                           num_lost++;
                        }
                        if (ambiguous) num_ambiguous++;
                     }
                  }
               }
            }
         }
      }

      if (num_lost > 0) {
         PUT_ERR("error in point_in_cell (octagon patch, point in no cell)\n");
      }
      if (num_ambiguous > 0) {
         PUT_ERR(
            "error in point_in_cell (octagon patch, point in several cells)\n");
      }
   }

   return TEST_EXIT_CODE;
}

