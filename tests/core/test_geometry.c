// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "tests.h"

#include "geometry.h"

// Intel classic compiler: precise floating-point semantics for the inlined
// error-free transformations of geometry.h
#if defined __INTEL_COMPILER && !defined __INTEL_LLVM_COMPILER
#pragma float_control(precise, on)
#endif

/** \file test_geometry.c
 *  \test
 * This contains some tests for basic routines of \ref geometry.h.
 */

int main (void) {

  {
    double base_point[2] = {2.253 * YAC_RAD, 3.25 * YAC_RAD};
    double point_a[2] = {2 * YAC_RAD, 2 * YAC_RAD};
    double point_b[2] = {1 * YAC_RAD, 3 * YAC_RAD};

    double base_vector[3], vector_a[3], vector_b[3];

    LLtoXYZ(base_point[0], base_point[1], base_vector);
    LLtoXYZ(point_a[0], point_a[1], vector_a);
    LLtoXYZ(point_b[0], point_b[1], vector_b);

    double distance_a, distance_b;

    distance_a = get_vector_angle(base_vector, vector_a);
    distance_b = get_vector_angle(base_vector, vector_b);

    if (distance_a >= distance_b)
      PUT_ERR("error in distance calculation\n");
  }

  {
    double const tol = 1e-10;
    double angles[] = {-M_PI_2 + tol, -M_PI_4, -tol, 0,
                         tol, M_PI_4, M_PI_2 - tol};
    double offsets[] = {-6.0*M_PI, -4.0*M_PI, -2.0*M_PI, 0,
                         2.0*M_PI, 4.0*M_PI, 6.0*M_PI};
    double start[] = {-M_PI, -M_PI_2, -M_PI_4, -M_1_PI, -tol, 0,
                       tol, M_1_PI, M_PI_4, M_PI_2, M_PI};

    for (size_t i = 0; i < sizeof(angles) / sizeof(angles[0]); ++i) {
      for (size_t j = 0; j < sizeof(offsets) / sizeof(offsets[0]); ++j) {
        for (size_t k = 0; k < sizeof(offsets) / sizeof(offsets[0]); ++k) {
          for (size_t l = 0; l < sizeof(start) / sizeof(start[0]); ++l) {

            double a_lon = start[l] + offsets[j] + angles[i];
            double b_lon = start[l] + offsets[k];

            if (fabs(get_angle(a_lon, b_lon) - angles[i]) > tol)
              PUT_ERR("error in get_angle\n");
          }
        }
      }
    }
  }

  {
    struct bounding_circle a =
      {.base_vector = {0.0,0.0,1.0},
       .inc_angle   = SIN_COS_M_PI,
       .sq_crd      = DBL_MAX};
    struct bounding_circle b =
      {.base_vector = {0.0,0.0,-1.0},
       .inc_angle   = SIN_COS_M_PI,
       .sq_crd      = DBL_MAX};

    if (!yac_extents_overlap(&a, &b))
      PUT_ERR("error in yac_extents_overlap\n");
  }

  {
    struct bounding_circle a =
      {.base_vector = {0.0,0.0,1.0},
       .inc_angle   = SIN_COS_M_PI,
       .sq_crd      = DBL_MAX};
    struct bounding_circle b =
      {.base_vector = {0.0,0.0,-1.0},
       .inc_angle   = SIN_COS_M_PI,
       .sq_crd      = DBL_MAX};
    sub_angles(SIN_COS_M_PI, SIN_COS_LOW_TOL, &b.inc_angle);

    if (!yac_extents_overlap(&a, &b))
      PUT_ERR("error in yac_extents_overlap\n");
  }

  { // compute_sin_cos for angles outside of [-PI;PI]

    double const angles[] =
      {1.0, -2.5, 0.25 * M_PI, 0.75 * M_PI, -0.6 * M_PI};
    double const offsets[] =
      {2.0 * M_PI, -2.0 * M_PI, 4.0 * M_PI, -6.0 * M_PI, 20.0 * M_PI};
    enum {
      NUM_ANGLES = sizeof(angles) / sizeof(angles[0]),
      NUM_OFFSETS = sizeof(offsets) / sizeof(offsets[0])};

    for (size_t i = 0; i < NUM_ANGLES; ++i) {
      for (size_t j = 0; j < NUM_OFFSETS; ++j) {
        double sin_value, cos_value;
        compute_sin_cos(angles[i] + offsets[j], &sin_value, &cos_value);
        if ((fabs(sin_value - sin(angles[i])) > 1e-12) ||
            (fabs(cos_value - cos(angles[i])) > 1e-12)) {
          PUT_ERR("error in compute_sin_cos\n");
        }
      }
    }

    // multiples of PI/2 outside of [-PI;PI] give exact values
    struct {
      double angle, sin_value, cos_value;
    } const ref_values[] =
      {{ 2.0 * M_PI,  0.0,  1.0},
       {-2.0 * M_PI,  0.0,  1.0},
       { 3.0 * M_PI,  0.0, -1.0},
       { 3.0 * M_PI_2, -1.0,  0.0},
       {-3.0 * M_PI_2,  1.0,  0.0}};
    enum {NUM_REF_VALUES = sizeof(ref_values) / sizeof(ref_values[0])};

    for (size_t i = 0; i < NUM_REF_VALUES; ++i) {
      double sin_value, cos_value;
      compute_sin_cos(ref_values[i].angle, &sin_value, &cos_value);
      if ((sin_value != ref_values[i].sin_value) ||
          (cos_value != ref_values[i].cos_value)) {
        PUT_ERR("error in compute_sin_cos (multiple of PI/2)\n");
      }
    }

    // sin and cos of the unreduced angle
    // (reduction by 2 * M_PI changes the result for these angles)
    double const unreduced_angles[] = {4.0, -4.0, 6.0, 10.0};
    enum {
      NUM_UNREDUCED_ANGLES =
        sizeof(unreduced_angles) / sizeof(unreduced_angles[0])};
    for (size_t i = 0; i < NUM_UNREDUCED_ANGLES; ++i) {
      double sin_value, cos_value;
      compute_sin_cos(unreduced_angles[i], &sin_value, &cos_value);
      if ((sin_value != sin(unreduced_angles[i])) ||
          (cos_value != cos(unreduced_angles[i]))) {
        PUT_ERR("error in compute_sin_cos (unreduced angle)\n");
      }
    }
  }

  { // compute_sin_cos_deg

    // multiples of 90 give exact values without negative zeros
    struct {
      double angle, sin_value, cos_value;
    } const ref_values[] =
      {{   0.0,  0.0,  1.0},
       {  90.0,  1.0,  0.0},
       { 180.0,  0.0, -1.0},
       { 270.0, -1.0,  0.0},
       { -90.0, -1.0,  0.0},
       {-180.0,  0.0, -1.0},
       {-270.0,  1.0,  0.0},
       { 450.0,  1.0,  0.0},
       { 720.0,  0.0,  1.0},
       {-900.0,  0.0, -1.0},
       {  9.0e6, 0.0, 1.0}};
    enum {NUM_REF_VALUES = sizeof(ref_values) / sizeof(ref_values[0])};

    for (size_t i = 0; i < NUM_REF_VALUES; ++i) {
      double sin_value, cos_value;
      compute_sin_cos_deg(ref_values[i].angle, &sin_value, &cos_value);
      if ((sin_value != ref_values[i].sin_value) ||
          (cos_value != ref_values[i].cos_value)) {
        PUT_ERR("error in compute_sin_cos_deg (multiple of 90)\n");
      }
      if (((sin_value == 0.0) && signbit(sin_value)) ||
          ((cos_value == 0.0) && signbit(cos_value))) {
        PUT_ERR("error in compute_sin_cos_deg (negative zero)\n");
      }
    }

    // exact reduction: periodicity and quadrant symmetry hold bit for bit
    // (angles and their sums with the offsets are exact doubles)
    double const angles[] =
      {0.0625, 1.0, 30.0, 44.875, 45.125, 60.25, 89.5};
    double const offsets[] = {360.0, -360.0, 720.0, -1080.0, 36000.0};
    enum {
      NUM_ANGLES = sizeof(angles) / sizeof(angles[0]),
      NUM_OFFSETS = sizeof(offsets) / sizeof(offsets[0])};

    for (size_t i = 0; i < NUM_ANGLES; ++i) {

      double sin_value, cos_value;
      compute_sin_cos_deg(angles[i], &sin_value, &cos_value);

      for (size_t j = 0; j < NUM_OFFSETS; ++j) {
        double sin_offset, cos_offset;
        compute_sin_cos_deg(
          angles[i] + offsets[j], &sin_offset, &cos_offset);
        if ((sin_offset != sin_value) || (cos_offset != cos_value)) {
          PUT_ERR("error in compute_sin_cos_deg (periodicity)\n");
        }
      }

      // sin(a + 90) = cos(a), sin(180 - a) = sin(a), sin(-a) = -sin(a)
      double sin_90, cos_90, sin_180, cos_180, sin_neg, cos_neg;
      compute_sin_cos_deg(angles[i] + 90.0, &sin_90, &cos_90);
      compute_sin_cos_deg(180.0 - angles[i], &sin_180, &cos_180);
      compute_sin_cos_deg(-angles[i], &sin_neg, &cos_neg);
      if ((sin_90 != cos_value) || (cos_90 != -sin_value) ||
          (sin_180 != sin_value) || (cos_180 != -cos_value) ||
          (sin_neg != -sin_value) || (cos_neg != cos_value)) {
        PUT_ERR("error in compute_sin_cos_deg (symmetry)\n");
      }
    }

    // LLtoXYZ_deg: the same point for longitudes 360 apart
    double const lon = 45.875, lat = 41.875;
    double p[3], p_offset[3];
    LLtoXYZ_deg(lon, lat, p);
    LLtoXYZ_deg(lon + 360.0, lat, p_offset);
    if ((p[0] != p_offset[0]) || (p[1] != p_offset[1]) ||
        (p[2] != p_offset[2])) {
      PUT_ERR("error in LLtoXYZ_deg (periodicity)\n");
    }
  }

  // error-free transformations: accu + error is the exact result
  // (tiny = 2^-60 is below the precision of 1.0)
  double const tiny = ldexp(1.0, -60);

  { // accu_eft: small summand first, large summand second
    double accu = 0.0, error = 0.0;
    accu_eft(tiny, &accu, &error);
    accu_eft(1.0, &accu, &error);
    if ((accu != 1.0) || (error != tiny)) {
      PUT_ERR("error in accu_eft (small summand first)\n");
    }
    accu_eft(-1.0, &accu, &error);
    if ((accu != 0.0) || (error != tiny)) {
      PUT_ERR("error in accu_eft (cancellation)\n");
    }
  }

  { // accu_product_eft: (1 + 2^-30) * (1 - 2^-30) - 1 = -2^-60
    double const eps30 = ldexp(1.0, -30);
    double accu = 0.0, error = 0.0;
    accu_product_eft(1.0 + eps30, 1.0 - eps30, &accu, &error);
    accu_eft(-1.0, &accu, &error);
    if (accu + error != -tiny) {
      PUT_ERR("error in accu_product_eft\n");
    }
  }

  { // dotproduct_eft: -1 + (1 + 2^-30) * (1 - 2^-30) = -2^-60
    double const eps30 = ldexp(1.0, -30);
    double const a[3] = {1.0, 1.0 + eps30, 0.0};
    double const b[3] = {-1.0, 1.0 - eps30, 0.0};
    if (dotproduct_eft(a, b) != -tiny) {
      PUT_ERR("error in dotproduct_eft\n");
    }
  }

  { // crossproduct_kahan: 1 * 1 - (1 + 2^-30) * (1 - 2^-30) = 2^-60
    // (the rounded product (1 + 2^-30) * (1 - 2^-30) is 1.0, its rounding
    //  error -2^-60 has to be subtracted)
    double const eps30 = ldexp(1.0, -30);
    double const a[3] = {1.0, 1.0 + eps30, 0.0};
    double const b[3] = {1.0 - eps30, 1.0, 0.0};
    double cross[3];
    crossproduct_kahan(a, b, cross);
    if ((cross[0] != 0.0) || (cross[1] != 0.0) || (cross[2] != tiny)) {
      PUT_ERR("error in crossproduct_kahan\n");
    }
  }

  return TEST_EXIT_CODE;
}

