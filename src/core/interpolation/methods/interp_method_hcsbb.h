// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_HCSBB_H
#define INTERP_METHOD_HCSBB_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

struct interp_method * yac_interp_method_hcsbb_new();

// YAC PUBLIC HEADER STOP

// Modular config constructor for vtable-based config system

/**
 * Configuration for HCSBB interpolation method (no parameters)
 */
struct yac_interp_method_hcsbb_config {
  /* empty */
  char _dummy;
};

/**
 * @brief Creates a new HCSBB interpolation method configuration.
 *
 * @param[in] config Pointer to the HCSBB interpolation method config structure
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config * yac_interp_method_config_hcsbb_new(
  struct yac_interp_method_hcsbb_config const *config);

/**
 * @brief Unpacks a HCSBB interpolation method configuration from a buffer.
 *
 * @param[in] buffer      Buffer containing the packed configuration data
 * @param[in] buffer_size Size of the buffer
 * @param[in,out] position Current position in the buffer (will be updated)
 * @param[in] comm        MPI communicator for parallel unpacking
 * @return Pointer to the unpacked yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_hcsbb_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm);

#endif // INTERP_METHOD_HCSBB_H
