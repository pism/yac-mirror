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
 * Method used to estimate the derivatives required by HCSBB
 */
enum yac_interp_hcsbb_deriv_type {
  //! original estimator: a cubic spherical Bernstein-Bezier polynomial is
  //! fitted to Gauss points, whose values are interpolated from the source
  //! points with inverse distance weighting
  YAC_INTERP_HCSBB_DERIV_GAUSS_IDW = 0,
  //! least-squares fit of a cubic spherical Bernstein-Bezier polynomial
  //! directly to the n nearest source points (enlarged up to max_n points
  //! for degenerate stencils)
  YAC_INTERP_HCSBB_DERIV_LSQ = 1,
};

#define YAC_INTERP_HCSBB_DERIV_TYPE_DEFAULT (YAC_INTERP_HCSBB_DERIV_GAUSS_IDW)
#define YAC_INTERP_HCSBB_DERIV_LSQ_N_DEFAULT (16)
#define YAC_INTERP_HCSBB_DERIV_LSQ_N_MIN (10)
#define YAC_INTERP_HCSBB_DERIV_LSQ_MAX_N_DEFAULT (4096)

/**
 * Configuration of the derivative estimator of the HCSBB interpolation method
 */
struct yac_interp_method_hcsbb_config_deriv {
  //! derivative estimator
  enum yac_interp_hcsbb_deriv_type type;
  //! estimator specific parameters
  union {
    struct {
      //! number of nearest source points used for the least-squares fit
      int n;
      //! maximum number of nearest source points; stencils that are
      //! degenerate are enlarged up to this size
      int max_n;
    } lsq;
  } data;
};

/**
 * Configuration for HCSBB interpolation method
 */
struct yac_interp_method_hcsbb_config {
  //! derivative estimator (NULL: default estimator)
  struct yac_interp_method_hcsbb_config_deriv * deriv;
};

/**
 * @brief Creates an HCSBB interpolation method configuration with default
 *        parameters.
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_default_hcsbb_new(void);

#endif // INTERP_METHOD_HCSBB_H
