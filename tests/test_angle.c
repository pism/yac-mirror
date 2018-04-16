/**
 * @file test_angle.c
 *
 * @copyright Copyright  (C)  2018 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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
#include "geometry.h"
#include "tests.h"

#define NUM_TESTS (1000)

static void generate_rand_angle(
  double * angle, struct sin_cos_angle * sin_cos_angle);

static struct sin_cos_angle compute_sin_cos_angle(double angle);
static int compare_double(double a, double b);
static void check_angle_sum_sub(
  struct sin_cos_angle a, struct sin_cos_angle b,
  double ref_sum, double ref_sub);

int main (void) {

  srand(1337);

  struct sin_cos_angle sin_cos_angle;
  double angle;

  // multiples of PI
  double angles[] = {0.0, 0.24, 0.26, 0.5, 0.8, 1.0, 1.1, 1.5, 1.6, 1.9};
  for (size_t i = 0; i < sizeof(angles) / sizeof(angles[0]); ++i)
    angles[i] *= M_PI;

  { // test routine compute_angle
    for (size_t i = 0; i < sizeof(angles) / sizeof(angles[0]); ++i)
      if (fabs(compute_angle(compute_sin_cos_angle(angles[i])) - angles[i]) >
          yac_angle_tol)
        PUT_ERR("error in compute_angle");

    for (size_t i = 0; i < NUM_TESTS; ++i) {
      double angle;
      generate_rand_angle(&angle, &sin_cos_angle);
      if (fabs(angle - compute_angle(sin_cos_angle)) > yac_angle_tol)
        PUT_ERR("error in compute_angle");
    }
  }

  { // test routine compare_angles
    for (size_t i = 0; i < sizeof(angles)/sizeof(angles[0]); ++i)
      for (size_t j = 0; j < sizeof(angles)/sizeof(angles[0]); ++j)
        if (compare_double(angles[i], angles[j]) !=
            compare_angles(compute_sin_cos_angle(angles[i]),
                          compute_sin_cos_angle(angles[j])))
          PUT_ERR("error in compare_angles");

    for (size_t i = 0; i < NUM_TESTS; ++i) {
      double angles[2];
      struct sin_cos_angle sin_cos_angles[2];
      for (size_t j = 0; j < 2; ++j)
        generate_rand_angle(&(angles[j]), &(sin_cos_angles[j]));
      for (size_t j = 0; j < 2; ++j)
        for (size_t k = 0; k < 2; ++k)
          if (compare_double(angles[j], angles[k]) !=
              compare_angles(sin_cos_angles[j], sin_cos_angles[k]))
            PUT_ERR("error in compare_angles");
    }
  }

  { // test routine sum_angles, sub_angles
    for (size_t i = 0; i < sizeof(angles)/sizeof(angles[0]); ++i)
      for (size_t j = 0; j < sizeof(angles)/sizeof(angles[0]); ++j)
        check_angle_sum_sub(
          compute_sin_cos_angle(angles[i]),
          compute_sin_cos_angle(angles[j]),
          angles[i] + angles[j], angles[i] - angles[j]);

    for (size_t i = 0; i < NUM_TESTS; ++i) {
      double angles[2];
      struct sin_cos_angle sin_cos_angles[2];
      for (size_t j = 0; j < 2; ++j)
        generate_rand_angle(&(angles[j]), &(sin_cos_angles[j]));
      for (size_t j = 0; j < 2; ++j)
        for (size_t k = 0; k < 2; ++k)
          check_angle_sum_sub(
            sin_cos_angles[j], sin_cos_angles[k],
            angles[j] + angles[k], angles[j] - angles[k]);
    }
  }

  { // test routine half_angle
    for (size_t i = 0; i < sizeof(angles)/sizeof(angles[0]); ++i)
      if (fabs(angles[i] * 0.5 -
               compute_angle(half_angle(compute_sin_cos_angle(angles[i])))) >
          yac_angle_tol)
        PUT_ERR("error in half_angle");

    for (size_t i = 0; i < NUM_TESTS; ++i) {
      generate_rand_angle(&angle, &sin_cos_angle);
      if (fabs(angle * 0.5 -
               compute_angle(half_angle(sin_cos_angle))) > yac_angle_tol)
        PUT_ERR("error in half_angle");
    }
  }

  { // test routine quarter_angle
    for (size_t i = 0; i < sizeof(angles)/sizeof(angles[0]); ++i)
      if (fabs(angles[i] * 0.25 -
               compute_angle(quarter_angle(compute_sin_cos_angle(angles[i])))) >
          yac_angle_tol)
        PUT_ERR("error in quarter_angle");

    if (fabs(M_PI * 0.25 - compute_angle(quarter_angle(SIN_COS_M_PI))) >
        yac_angle_tol) PUT_ERR("error in quarter_angle");

    for (size_t i = 0; i < NUM_TESTS; ++i) {
      generate_rand_angle(&angle, &sin_cos_angle);
      if (fabs(angle * 0.25 -
               compute_angle(quarter_angle(sin_cos_angle))) > yac_angle_tol)
        PUT_ERR("error in quarter_angle");
    }
  }

  return TEST_EXIT_CODE;
}

static void generate_rand_angle(
  double * angle, struct sin_cos_angle * sin_cos_angle) {

  *angle = (2.0 * M_PI) * ((double)rand() / (double)RAND_MAX);
  *sin_cos_angle = compute_sin_cos_angle(*angle);
}

static struct sin_cos_angle compute_sin_cos_angle(double angle) {

  return sin_cos_angle_new(sin(angle), cos(angle));
}

static int compare_double(double a, double b) {

  return (a > b) - (a < b);
}

static void check_angle_sum_sub(
  struct sin_cos_angle a, struct sin_cos_angle b,
  double ref_sum, double ref_sub) {

  struct sin_cos_angle sum;
  int big_sum = sum_angles(a, b, &sum);

  double angle_sum = compute_angle(sum) + ((big_sum)?(2.0*M_PI):0.0);

  if (fabs(angle_sum - ref_sum) > yac_angle_tol) PUT_ERR("error sum_angles");

  struct sin_cos_angle sub;
  int neg = sub_angles(a, b, &sub);

  double angle_sub = compute_angle(sub) - ((neg)?(2.0*M_PI):0.0);

  if (fabs(angle_sub - ref_sub) > yac_angle_tol) PUT_ERR("error sub_angles");
}