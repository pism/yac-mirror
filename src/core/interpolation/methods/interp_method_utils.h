// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_UTILS_H
#define INTERP_METHOD_UTILS_H

#include "yac_types.h"

/**
 * Function pointer type for weight computation functions
 *
 * @param[in]  tgt_coord  target coordinate
 * @param[in]  src_coords source coordinates
 * @param[in]  n          number of source points
 * @param[out] weights    weights array (size n)
 * @param[in]  scale      scale parameter (interpretation depends on function)
 */
typedef void (*yac_interp_compute_weights_func)(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords,
  size_t const n, double * weights, double const scale);

/**
 * Computes equal weights (simple average)
 *
 * @param[in]  tgt_coord   target coordinate (unused)
 * @param[in]  src_coords  source coordinates (unused)
 * @param[in]  n           number of source points
 * @param[out] weights     weights array (size n)
 * @param[in]  dummy       dummy parameter (unused)
 */
void yac_interp_compute_weights_avg(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords, size_t const n,
  double * weights, double const dummy);

/**
 * Computes inverse distance weighted average
 *
 * @param[in]  tgt_coord   target coordinate
 * @param[in]  src_coords  source coordinates
 * @param[in]  n           number of source points
 * @param[out] weights     weights array (size n)
 * @param[in]  dummy       dummy parameter (unused)
 */
void yac_interp_compute_weights_dist(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords, size_t const n,
  double * weights, double const dummy);

/**
 * Computes Gauss weighted average
 *
 * @param[in]  tgt_coord    target coordinate
 * @param[in]  src_coords   source coordinates
 * @param[in]  n            number of source points
 * @param[out] weights      weights array (size n)
 * @param[in]  gauss_scale  scale factor for Gauss weighting
 */
void yac_interp_compute_weights_gauss(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords, size_t const n,
  double * weights, double const gauss_scale);

/**
 * Computes radial basis function (RBF) weighted average
 *
 * @param[in]  tgt_coord   target coordinate
 * @param[in]  src_coords  source coordinates
 * @param[in]  n           number of source points
 * @param[out] weights     weights array (size n)
 * @param[in]  rbf_scale   scale factor for RBF weighting
 */
void yac_interp_compute_weights_rbf(
  double tgt_coord[3], yac_const_coordinate_pointer src_coords, size_t const n,
  double * weights, double const rbf_scale);

#endif // INTERP_METHOD_UTILS_H