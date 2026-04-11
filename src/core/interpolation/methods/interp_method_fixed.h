// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_FIXED_H
#define INTERP_METHOD_FIXED_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

#define YAC_INTERP_FIXED_VALUE_DEFAULT (DBL_MAX)

struct interp_method * yac_interp_method_fixed_new(double value);

// YAC PUBLIC HEADER STOP

// Modular config constructor for vtable-based config system

/**
 * Configuration for fixed value interpolation method
 */
struct yac_interp_method_fixed_config {
  double value;
};

/**
 * @brief Creates a new fixed interpolation method configuration.
 *
 * @param[in] config Pointer to the fixed interpolation method config structure
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config * yac_interp_method_config_fixed_new(
  struct yac_interp_method_fixed_config const *config);

/**
 * @brief Unpacks a fixed interpolation method configuration from a buffer.
 *
 * @param[in] buffer      Buffer containing the packed configuration data
 * @param[in] buffer_size Size of the buffer
 * @param[in,out] position Current position in the buffer (will be updated)
 * @param[in] comm        MPI communicator for parallel unpacking
 * @return Pointer to the unpacked yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_fixed_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm);

#endif // INTERP_METHOD_FIXED_H
