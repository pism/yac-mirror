// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_UTILS_H
#define INTERP_METHOD_UTILS_H

#include "yac_types.h"
#include "interpolation/interp_grid_internal.h"
#include "interpolation/interpolation_utils.h"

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

// Validation macros for interpolation methods

// Helper macro to check if source fields exist
#define CHECK_INTERP_GRID_HAS_SRC_FIELDS(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_ASSERT( \
    INTERP_GRID, ROUTINE_NAME, \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) != 0, \
    "Number of source fields is 0.")

#define CHECK_SRC_FIELD_COUNT_SINGLE(INTERP_GRID, ROUTINE_NAME) \
  CHECK_INTERP_GRID_HAS_SRC_FIELDS(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_FIELD_ASSERT_F( \
    INTERP_GRID, ROUTINE_NAME, \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) == 1, \
    "Invalid number of source fields. Got %zu, expected 1.", \
    yac_interp_grid_get_num_src_fields(INTERP_GRID))

#define CHECK_SRC_FIELD_LOCATION_CORNER_OR_CELL(INTERP_GRID, ROUTINE_NAME) \
  CHECK_INTERP_GRID_HAS_SRC_FIELDS(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_FIELD_ASSERT( \
    INTERP_GRID, ROUTINE_NAME, \
    (yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CORNER) || \
    (yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CELL), \
    "This interpolation method only supports source fields defined as CORNER or CELL")

#define CHECK_SRC_FIELD_LOCATION_CELL(INTERP_GRID, ROUTINE_NAME) \
  CHECK_INTERP_GRID_HAS_SRC_FIELDS(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_FIELD_ASSERT( \
    INTERP_GRID, ROUTINE_NAME, \
    yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CELL, \
    "This interpolation method only supports source fields defined as CELL")

#define CHECK_TGT_FIELD_LOCATION_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_FIELD_ASSERT( \
    INTERP_GRID, ROUTINE_NAME, \
    yac_interp_grid_get_tgt_field_location(INTERP_GRID) == YAC_LOC_CELL, \
    "This interpolation method only supports target fields defined as CELL")

#endif // INTERP_METHOD_UTILS_H