// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_NNN_H
#define INTERP_METHOD_NNN_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

enum yac_interp_nnn_weight_type {
  YAC_INTERP_NNN_AVG   = 0, //!< average of n source points
  YAC_INTERP_NNN_DIST  = 1, //!< distance weighted average of n source points
  YAC_INTERP_NNN_GAUSS = 2, //!< distance with Gauss weights of n source points
  YAC_INTERP_NNN_RBF   = 3, //!< radial basis functions
  YAC_INTERP_NNN_ZERO  = 4, //!< all weights are set to zero
};

#define YAC_INTERP_NNN_WEIGHTED_DEFAULT (YAC_INTERP_NNN_AVG)
#define YAC_INTERP_NNN_N_DEFAULT (1)
#define YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT (0.0)
#define YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT (0.1)

#define YAC_INTERP_RBF_N_DEFAULT (9)
#define YAC_INTERP_RBF_MAX_SEARCH_DISTANCE_DEFAULT (0.0)
#define YAC_INTERP_RBF_SCALE_DEFAULT (1.487973e+01)
#define YAC_INTERP_RBF_KERNEL_DEFAULT (0)

struct yac_interp_method_nnn_config {
  enum yac_interp_nnn_weight_type type;
  size_t n;
  double max_search_distance;
  union {
    double rbf_scale;
    double gauss_scale;
  } data;
};

struct interp_method * yac_interp_method_nnn_new(
  struct yac_interp_method_nnn_config config);

// YAC PUBLIC HEADER STOP

// Modular config constructor for vtable-based config system

/**
 * @brief Unpacks a nearest-neighbor interpolation method configuration from a buffer.
 *
 * @param[in] buffer      Buffer containing the packed configuration data
 * @param[in] buffer_size Size of the buffer
 * @param[in,out] position Current position in the buffer (will be updated)
 * @param[in] comm        MPI communicator for parallel unpacking
 * @return Pointer to the unpacked yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_nnn_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm);

/**
 * @brief Creates a nearest-neighbour interpolation method configuration with
 *        default parameters.
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_default_nnn_new(void);

/**
 * @brief Creates a radial-basis-function interpolation method configuration
 *        with default parameters.
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_default_rbf_new(void);

#endif // INTERP_METHOD_NNN_H
