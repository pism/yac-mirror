// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_AVG_H
#define INTERP_METHOD_AVG_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

enum yac_interp_avg_weight_type {
  YAC_INTERP_AVG_ARITHMETIC  = 0,  // simple average
  YAC_INTERP_AVG_DIST = 1, // distance weighted
  YAC_INTERP_AVG_BARY = 2, // barycentric coordinate based
};

#define YAC_INTERP_AVG_WEIGHT_TYPE_DEFAULT (0)
#define YAC_INTERP_AVG_PARTIAL_COVERAGE_DEFAULT (0)

struct interp_method * yac_interp_method_avg_new(
  enum yac_interp_avg_weight_type weight_type,
  int partial_coverage);

// YAC PUBLIC HEADER STOP

// Modular config constructor for vtable-based config system

/**
 * Configuration for average interpolation method
 */
struct yac_interp_method_avg_config {
  enum yac_interp_avg_weight_type weight_type;
  int partial_coverage;
};

/**
 * @brief Creates a new average interpolation method configuration.
 *
 * @param[in] config Pointer to the average interpolation method config structure
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config * yac_interp_method_config_avg_new(
  struct yac_interp_method_avg_config const *config);

/**
 * @brief Unpacks an average interpolation method configuration from a buffer.
 *
 * @param[in] buffer      Buffer containing the packed configuration data
 * @param[in] buffer_size Size of the buffer
 * @param[in,out] position Current position in the buffer (will be updated)
 * @param[in] comm        MPI communicator for parallel unpacking
 * @return Pointer to the unpacked yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_avg_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm);

// YAC PUBLIC HEADER STOP

#endif // INTERP_METHOD_AVG_H
