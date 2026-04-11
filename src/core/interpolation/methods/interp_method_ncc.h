// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_NCC_H
#define INTERP_METHOD_NCC_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

enum yac_interp_ncc_weight_type {
  YAC_INTERP_NCC_AVG   = 0, //!< average of n source points
  YAC_INTERP_NCC_DIST  = 1, //!< distance weighted average of n source points
};

#define YAC_INTERP_NCC_WEIGHT_TYPE_DEFAULT (0)
#define YAC_INTERP_NCC_PARTIAL_COVERAGE_DEFAULT (0)

struct interp_method * yac_interp_method_ncc_new(
  enum yac_interp_ncc_weight_type weight_type,
  int partial_coverage);

// YAC PUBLIC HEADER STOP

// Modular config constructor for vtable-based config system

/**
 * Configuration for nearest corner cell interpolation method
 */
struct yac_interp_method_ncc_config {
  enum yac_interp_ncc_weight_type weight_type;
  int partial_coverage;
};

/**
 * @brief Creates a new nearest-cell-centre interpolation method configuration.
 *
 * @param[in] config Pointer to the ncc interpolation method config structure
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config * yac_interp_method_config_ncc_new(
  struct yac_interp_method_ncc_config const *config);

/**
 * @brief Unpacks a nearest-cell-centre interpolation method configuration from a buffer.
 *
 * @param[in] buffer      Buffer containing the packed configuration data
 * @param[in] buffer_size Size of the buffer
 * @param[in,out] position Current position in the buffer (will be updated)
 * @param[in] comm        MPI communicator for parallel unpacking
 * @return Pointer to the unpacked yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_ncc_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm);

#endif // INTERP_METHOD_NCC_H
