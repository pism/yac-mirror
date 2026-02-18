// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_UTILS_H
#define INTERP_METHOD_UTILS_H

#include "yac_types.h"
#include "interpolation/interp_grid_internal.h"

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

#define CHECK_SRC_FIELD_COUNT_SINGLE(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) != 0, \
    "ERROR(" #ROUTINE_NAME "): Number of source fields is 0. " \
    "(source grid: %s; target grid: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID)) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) == 1, \
    "ERROR(" #ROUTINE_NAME "): Invalid number of source fields. " \
    "Got %zu, expected 1. " \
    "(source grid: %s; source field location: %s; target grid: %s; " \
    "target field location: %s)", \
    yac_interp_grid_get_num_src_fields(INTERP_GRID), \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_SRC_FIELD_LOCATION_CORNER_OR_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    (yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CORNER) || \
    (yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CELL), \
    "ERROR(" #ROUTINE_NAME "): This interpolation method only supports source " \
    "fields defined as CORNER or CELL (source grid: %s; source field " \
    "location: %s; target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_SRC_FIELD_LOCATION_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CELL, \
    "ERROR(" #ROUTINE_NAME "): This interpolation method only supports source " \
    "fields defined as CELL (source grid: %s; source field location: %s; " \
    "target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_TGT_FIELD_LOCATION_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_tgt_field_location(INTERP_GRID) == YAC_LOC_CELL, \
    "ERROR(" #ROUTINE_NAME "): This interpolation method only supports target " \
    "fields defined as CELL (source grid: %s; source field location: %s; " \
    "target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#endif // INTERP_METHOD_UTILS_H