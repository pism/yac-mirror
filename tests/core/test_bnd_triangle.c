// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#include "tests.h"
#include "geometry.h"

/** \file test_bnd_triangle.c
 *  \test
 * Tests for \ref yac_compute_bnd_triangle.
 */

#define NUM_VERTICES (7)
#define NUM_TESTS (16)
#define NUM_PERTURBATIONS (200)

// test vertices: centre point and a regular hexagon around it
static void generate_hexagon(
  double lon, double lat, double radius, double ring_scale[6],
  double vertices[NUM_VERTICES][3]);

// moves each coordinate by -max_ulps..max_ulps units in the last place
static void perturb_vertices(
  double vertices[NUM_VERTICES][3], int max_ulps, unsigned * seed);

// checks whether all vertices are within the triangle
static void check_containment(
  double vertices[NUM_VERTICES][3], double triangle[3][3]);

static double max_triangle_diff(double a[3][3], double b[3][3]);

int main (void) {

  { // regular hexagon (equal distances from the centre, mirror-symmetric
    // test rotations): result has to be invariant under rounding differences

    double ring_scale[6] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
    double lon_lat[][2] = {{23.4, 37.1}, {-120.0, -60.5}, {0.0, 0.0}};
    double radii[] = {1.0e-2, 1.0e-3, 1.0e-4};

    for (size_t i = 0; i < sizeof(lon_lat) / sizeof(lon_lat[0]); ++i) {
      for (size_t j = 0; j < sizeof(radii) / sizeof(radii[0]); ++j) {

        double vertices[NUM_VERTICES][3];
        generate_hexagon(
          lon_lat[i][0], lon_lat[i][1], radii[j], ring_scale, vertices);

        double ref_triangle[3][3];
        yac_compute_bnd_triangle(
          &(vertices[0][0]), NUM_VERTICES, ref_triangle, NUM_TESTS);
        check_containment(vertices, ref_triangle);

        unsigned seed = 1;
        size_t num_changed = 0;
        for (size_t k = 0; k < NUM_PERTURBATIONS; ++k) {

          double perturbed_vertices[NUM_VERTICES][3];
          memcpy(perturbed_vertices, vertices, sizeof(vertices));
          perturb_vertices(perturbed_vertices, 4, &seed);

          double triangle[3][3];
          yac_compute_bnd_triangle(
            &(perturbed_vertices[0][0]), NUM_VERTICES, triangle, NUM_TESTS);
          check_containment(perturbed_vertices, triangle);

          // the alternative triangles differ by O(radii[j])
          if (max_triangle_diff(ref_triangle, triangle) > 1e-3 * radii[j]) {
            ++num_changed;
          }
        }

        if (num_changed > 0) {
          PUT_ERR_F(
            "bounding triangle depends on rounding "
            "(lon %.1f lat %.1f radius %.0e: %zu of %d perturbations)",
            lon_lat[i][0], lon_lat[i][1], radii[j], num_changed,
            NUM_PERTURBATIONS);
        }
      }
    }
  }

  { // irregular hexagon (no ties): containment

    double ring_scale[6] = {1.0, 1.3, 0.8, 1.1, 0.9, 1.2};
    double vertices[NUM_VERTICES][3];
    generate_hexagon(10.0, 50.0, 1.0e-2, ring_scale, vertices);

    double triangle[3][3];
    yac_compute_bnd_triangle(
      &(vertices[0][0]), NUM_VERTICES, triangle, NUM_TESTS);
    check_containment(vertices, triangle);
  }

  return TEST_EXIT_CODE;
}

static void generate_hexagon(
  double lon, double lat, double radius, double ring_scale[6],
  double vertices[NUM_VERTICES][3]) {

  double centre[3], e_lon[3], e_lat[3];
  double lon_rad = lon * YAC_RAD, lat_rad = lat * YAC_RAD;
  LLtoXYZ(lon_rad, lat_rad, centre);
  e_lon[0] = -sin(lon_rad);
  e_lon[1] = cos(lon_rad);
  e_lon[2] = 0.0;
  e_lat[0] = -sin(lat_rad) * cos(lon_rad);
  e_lat[1] = -sin(lat_rad) * sin(lon_rad);
  e_lat[2] = cos(lat_rad);

  // centre in the middle of the input order
  for (size_t i = 0, j = 0; i < NUM_VERTICES; ++i) {
    if (i == NUM_VERTICES / 2) {
      memcpy(vertices[i], centre, sizeof(centre));
      continue;
    }
    double r = radius * ring_scale[j];
    double phi = (double)j * (M_PI / 3.0) + 0.3;
    for (size_t k = 0; k < 3; ++k) {
      vertices[i][k] =
        cos(r) * centre[k] +
        sin(r) * (cos(phi) * e_lon[k] + sin(phi) * e_lat[k]);
    }
    normalise_vector(vertices[i]);
    ++j;
  }
}

static void perturb_vertices(
  double vertices[NUM_VERTICES][3], int max_ulps, unsigned * seed) {

  for (size_t i = 0; i < NUM_VERTICES; ++i) {
    for (size_t j = 0; j < 3; ++j) {
      *seed = *seed * 1103515245u + 12345u;
      int num_ulps =
        (int)((*seed >> 16) % (unsigned)(2 * max_ulps + 1)) - max_ulps;
      double direction = (num_ulps < 0) ? -INFINITY : INFINITY;
      for (int k = 0; k < abs(num_ulps); ++k) {
        vertices[i][j] = nextafter(vertices[i][j], direction);
      }
    }
  }
}

static void check_containment(
  double vertices[NUM_VERTICES][3], double triangle[3][3]) {

  double edge_norms[3][3];
  for (size_t i = 0; i < 3; ++i) {
    crossproduct_d(triangle[i], triangle[(i + 1) % 3], edge_norms[i]);
    normalise_vector(edge_norms[i]);
  }

  // orientation of the triangle
  double sign = 0.0;
  for (size_t i = 0; i < 3; ++i) {
    for (size_t j = 0; j < 3; ++j) {
      sign += edge_norms[i][j] * triangle[(i + 2) % 3][j];
    }
  }
  sign = (sign < 0.0) ? -1.0 : 1.0;

  for (size_t i = 0; i < NUM_VERTICES; ++i) {
    for (size_t j = 0; j < 3; ++j) {
      double dot = sign * (edge_norms[j][0] * vertices[i][0] +
                           edge_norms[j][1] * vertices[i][1] +
                           edge_norms[j][2] * vertices[i][2]);
      if (dot < -1e-12) {
        PUT_ERR("vertex is outside of the bounding triangle");
      }
    }
  }
}

static double max_triangle_diff(double a[3][3], double b[3][3]) {

  double max_diff = 0.0;
  for (size_t i = 0; i < 3; ++i) {
    for (size_t j = 0; j < 3; ++j) {
      double diff = fabs(a[i][j] - b[i][j]);
      if (diff > max_diff) {
        max_diff = diff;
      }
    }
  }
  return max_diff;
}
