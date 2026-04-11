// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CREEP_H
#define INTERP_METHOD_CREEP_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

#define YAC_INTERP_CREEP_DISTANCE_DEFAULT (-1)

struct interp_method * yac_interp_method_creep_new(int creep_distance);

// YAC PUBLIC HEADER STOP

/**
 * Configuration for creep interpolation method
 */
struct yac_interp_method_creep_config {
  int creep_distance;
};

// Modular config constructor for vtable-based config system

/**
 * @brief Creates a new creep interpolation method configuration.
 *
 * @param[in] config Pointer to the creep interpolation method config structure
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config * yac_interp_method_config_creep_new(
  struct yac_interp_method_creep_config const *config);

/**
 * @brief Unpacks a creep interpolation method configuration from a buffer.
 *
 * @param[in] buffer      Buffer containing the packed configuration data
 * @param[in] buffer_size Size of the buffer
 * @param[in,out] position Current position in the buffer (will be updated)
 * @param[in] comm        MPI communicator for parallel unpacking
 * @return Pointer to the unpacked yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_creep_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm);

#endif // INTERP_METHOD_CREEP_H
