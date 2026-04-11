// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <math.h>

#include "interpolation/methods/interp_method_utils.h"
#include "geometry.h"
#include "yac_assert.h"
#include "yac_lapack_interface.h"

#define GAUSS_WEIGHT_SUM_TOL (1e-9)

void yac_interp_compute_weights_avg(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords, size_t const n,
  double * weights, double const dummy) {

  UNUSED(tgt_coord);
  UNUSED(src_coords);
  UNUSED(dummy);

  double weight = 1.0 / (double)n;
  for (size_t i = 0; i < n; ++i) weights[i] = weight;
}

void yac_interp_compute_weights_dist(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords, size_t const n,
  double * weights, double const dummy) {

  UNUSED(dummy);

  for (size_t i = 0; i < n; ++i) {

    double distance = get_vector_angle(tgt_coord, (double*)(src_coords[i]));

    // if the target and source point are nearly identical
    if (distance < yac_angle_tol) {
      for (size_t j = 0; j < n; ++j) weights[j] = 0.0;
      weights[i] = 1.0;
      return;
    }

    weights[i] = 1.0 / distance;
  }

  // compute scaling factor for the weights
  double inv_distance_sum = 0.0;
  for (size_t i = 0; i < n; ++i) inv_distance_sum += weights[i];
  double scale = 1.0 / inv_distance_sum;

  for (size_t i = 0; i < n; ++i) weights[i] *= scale;
}

void yac_interp_compute_weights_gauss(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords, size_t const n,
  double * weights, double const gauss_scale) {

  // return early if there is only a single source point
  if (n == 1) {
    weights[0] = 1.0;
    return;
  }

  for (size_t i = 0; i < n; ++i) {

    double distance = get_vector_angle(tgt_coord, src_coords[i]);

    weights[i] = distance * distance;
  }

  // a) compute sum of source point distances
  double src_distances_sum = 0.0;
  double src_distances_count = 0.5 * (double)(n * n - n);
  for (size_t i = 0; i < n-1; ++i)
     for (size_t j = i + 1; j < n; ++j)
       src_distances_sum += get_vector_angle(src_coords[j], src_coords[i]);

  YAC_ASSERT_F(
    (n == 1) || (src_distances_sum > yac_angle_tol),
    "ERROR(yac_interp_compute_weights_gauss): "
    "all %zu source points for target point (tgt_coord: %.3lf; %.3lf; %.3lf) "
    "are nearly identical (src_coords[0]: %.3lf; %.3lf; %.3lf)",
    n, tgt_coord[0], tgt_coord[1], tgt_coord[2],
    src_coords[0][0], src_coords[0][1], src_coords[0][2]);

  // b) C = -1 / (c * d_mean^2)
  double src_distances_mean = src_distances_sum / src_distances_count;
  double scale = -1.0 / (gauss_scale * src_distances_mean * src_distances_mean);

  // c) calculate weights
  // w_i = e^(-d_i^2/(c*s^2))
  // w_i = e^(C * d_i^2)
  double weights_sum = 0.0;
  for (size_t i = 0; i < n; ++i) {
    weights[i] = exp(scale * weights[i]);
    weights_sum += weights[i];
  }

  // If the sum of the weights is very low, which can happen in case
  // the target point is very far away from the group of source points.
  if (fabs(weights_sum) < GAUSS_WEIGHT_SUM_TOL) {

    // Due to limited accuracy the exact contribution of each source
    // point cannot be computed. Therefore, the normalisation would
    // generate NaN's. Hence we fall back to inverse distance weighted
    // average for this target point.
    yac_interp_compute_weights_dist(
      tgt_coord, src_coords, n, weights, gauss_scale);
    return;
  }

  // d) scale weights such that SUM(w_i) == 1
  for (size_t i = 0; i < n; ++i) weights[i] /= weights_sum;
}

static void inverse(double * A, size_t n) {

// LAPACKE_dsytrf_work and LAPACKE_dsytri might not be available (see yac_lapack_interface.h).
#ifdef YAC_LAPACK_NO_DSYTR
  lapack_int ipiv[n+1];
  double work[n*n];

  for (size_t i = 0; i < n+1; ++i) ipiv[i] = 0;
  for (size_t i = 0; i < n*n; ++i) work[i] = 0;

  YAC_ASSERT(
    !LAPACKE_dgetrf(
      LAPACK_COL_MAJOR, (lapack_int) n, (lapack_int) n,
      A, (lapack_int) n, ipiv), "internal ERROR: dgetrf")

  YAC_ASSERT(
    !LAPACKE_dgetri_work(
      LAPACK_COL_MAJOR, (lapack_int) n, A, (lapack_int) n,
      ipiv, work, (lapack_int) (n * n)), "internal ERROR: dgetri")
#else
  lapack_int ipiv[n];
  double work[n];

  YAC_ASSERT(
    !LAPACKE_dsytrf_work(
      LAPACK_COL_MAJOR, 'L', (lapack_int) n , A,
      (lapack_int) n, ipiv, work, (lapack_int) n), "internal ERROR: dsytrf")

  YAC_ASSERT(
    !LAPACKE_dsytri_work(
      LAPACK_COL_MAJOR, 'L', (lapack_int) n , A,
      (lapack_int) n, ipiv, work), "internal ERROR: dsytri")

  for (size_t i = 0; i < n; ++i)
    for (size_t j = i + 1; j < n; ++j)
      A[j*n+i] = A[i*n+j];
#endif
}

void yac_interp_compute_weights_rbf(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords, size_t const n,
  double * weights, double const rbf_scale) {

  double A[n][n];
  double a[n];

  double sum_d = 0.0, scale_d = 1.0;

  // compute distance matrix for all found source points
  for (size_t i = 0; i < n; ++i) A[i][i] = 0.0;
  for (size_t i = 0; i < n - 1; ++i) {
    for (size_t j = i + 1; j < n; ++j) {
      double d = get_vector_angle(src_coords[i], src_coords[j]);
      A[i][j] = d;
      A[j][i] = d;
      sum_d += d;
    }
  }

  // compute and apply scale factor for distance matrix
  if (sum_d > 0.0)
    scale_d = ((double)((n - 1) * n)) / (2.0 * sum_d);
  scale_d /= rbf_scale;

  double sq_scale_d = scale_d * scale_d;

  // compute matrix A[n][n]
  // with A = rbf(A)
  //      rbf(a) => Radial basis function
  for (size_t i = 0; i < n; ++i) {
    for (size_t j = 0; j < n; ++j) {
      double d = A[i][j];
      // gauß rbf kernel
      A[i][j] = exp(-1.0 * d * d * sq_scale_d);
    }
  }

  // compute inverse of A
  inverse(&A[0][0], n);

  // compute a[NUM_NEIGH]
  // with a_i = rbf(d(x_i, y))
  //      x => vector containing the coordinates of the
  //           n nearest neighbours of the current
  //           target point
  //      y => coordinates of target point
  //      d(a, b) => great circle distance between point a and b
  //      rbf(a) => Radial basis function
  for (size_t i = 0; i < n; ++i) {
    double d = get_vector_angle(tgt_coord, src_coords[i]);
    // gauß rbf kernel
    a[i] = exp(-1.0 * d * d * sq_scale_d);
  }

  // compute weights
  // with w_i = SUM(A_inv[i][j]*a[j]) // j = 0..n-1
  for (size_t i = 0; i < n; ++i) {
    weights[i] = 0.0;
    for (size_t j = 0; j < n; ++j) weights[i] += A[i][j] * a[j];
  }
}
