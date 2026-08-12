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
//! a value of 0 is interpreted as "use the value of n"
#define YAC_INTERP_NNN_N_MIN_DEFAULT (0)
#define YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT (0.0)
#define YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT (0.1)

#define YAC_INTERP_RBF_N_DEFAULT (9)
//! a value of 0 is interpreted as "use the value of n"
#define YAC_INTERP_RBF_N_MIN_DEFAULT (0)
#define YAC_INTERP_RBF_MAX_SEARCH_DISTANCE_DEFAULT (0.0)
#define YAC_INTERP_RBF_SCALE_DEFAULT (1.487973e+01)
#define YAC_INTERP_RBF_KERNEL_DEFAULT (0)

struct yac_interp_method_nnn_config {
  enum yac_interp_nnn_weight_type type;
  //! number of source points searched for each target point
  //! (valid range: [1;INT_MAX])
  int n;
  //! minimum number of source points that have to be found within
  //! max_search_distance in order to interpolate a target point
  //! (valid range: [0;n], where a value of 0 selects n; optional, has to be
  //!  initialised with YAC_INTERP_NNN_N_MIN_DEFAULT respectively
  //!  YAC_INTERP_RBF_N_MIN_DEFAULT if the default is to be used)
  int n_min;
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
