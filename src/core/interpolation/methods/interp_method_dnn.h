// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_DNN_H
#define INTERP_METHOD_DNN_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

/**
 * Weighting type for distance-nearest-neighbour interpolation
 */
enum yac_interp_dnn_weight_type {
  YAC_INTERP_DNN_WEIGHT_AVG   = 0, //!< average of source points within radius
  YAC_INTERP_DNN_WEIGHT_DIST  = 1, //!< distance weighted average of source points
  YAC_INTERP_DNN_WEIGHT_GAUSS = 2, //!< Gauss weighted average of source points
  YAC_INTERP_DNN_WEIGHT_RBF   = 3, //!< radial basis function weighted average
};

/**
 * Method for determining the search radius
 */
enum yac_interp_dnn_radius_type {
  //! use a fixed search radius (in radians)
  YAC_INTERP_DNN_RADIUS_FIXED = 0,
  //! compute radius from target cell area: polar angle of a spherical cap
  //! with the same area as the target cell, multiplied by a scale factor
  YAC_INTERP_DNN_RADIUS_CELL_AREA = 1,
};

// Default scaling values to be used if weight type is neither GAUSS nor RBF,
// to avoid uninitialized values in the config struct
#define YAC_INTERP_DNN_DUMMY_SCALE (0.0)

// Default scale values for gauss and rbf weight method
#define YAC_INTERP_DNN_GAUSS_SCALE_DEFAULT (0.1)
#define YAC_INTERP_DNN_RBF_SCALE_DEFAULT (1.487973e+01)

#define YAC_INTERP_DNN_RADIUS_FIXED_DEFAULT (0.0)
#define YAC_INTERP_DNN_RADIUS_CELL_AREA_DEFAULT (1.0)

// Cell area is the default radius type, because there is no fixed
// radius that works well for all cases. The cell area-based radius adapts to
// the local grid resolution.
#define YAC_INTERP_DNN_WEIGHT_DEFAULT (YAC_INTERP_DNN_WEIGHT_DIST)
#define YAC_INTERP_DNN_RADIUS_TYPE_DEFAULT (YAC_INTERP_DNN_RADIUS_CELL_AREA)
#define YAC_INTERP_DNN_RADIUS_DEFAULT (YAC_INTERP_DNN_RADIUS_CELL_AREA_DEFAULT)
#define YAC_INTERP_DNN_SCALE_DEFAULT (YAC_INTERP_DNN_DUMMY_SCALE)

/**
 * Configuration for distance-nearest-neighbour interpolation
 */
struct yac_dnn_config {
  //! weighting type
  enum yac_interp_dnn_weight_type type;
  //! method for determining the search radius
  enum yac_interp_dnn_radius_type radius_type;
  union {
    //! search radius in radians (valid range: (0.0, PI])
    //! only used when radius_type == YAC_INTERP_DNN_RADIUS_FIXED
    double fixed;
    //! scale factor applied to the computed radius
    //! only used when radius_type == YAC_INTERP_DNN_RADIUS_CELL_AREA
    double scale;
  } radius;
  union {
    //! scale factor for Gauss weighting
    double gauss;
    //! scale factor for RBF weighting
    double rbf;
  } scale;
};

/**
 * Creates a distance-nearest-neighbour (DNN) interpolation method.
 *
 * DNN interpolates target points using all source points
 * located within a given search radius (bounding circle) around each target point.
 *
 * The search radius can be either:
 * - A fixed value in radians (YAC_INTERP_DNN_RADIUS_FIXED)
 * - Computed from the target cell area (YAC_INTERP_DNN_RADIUS_CELL_AREA):
 *   The polar angle of a spherical cap with the same area as the target cell,
 *   multiplied by `radius_scale`.
 *
 * @param[in] config configuration for the interpolation method
 * @return interpolation method
 *
 * @remarks Target points for which no source points are found within
 *          the search radius will not be interpolated by this method.
 * @remarks When using YAC_INTERP_DNN_RADIUS_CELL_AREA, the target field
 *          location must be YAC_LOC_CELL.
 */
struct interp_method * yac_interp_method_dnn_new(struct yac_dnn_config config);

// YAC PUBLIC HEADER STOP

#endif // INTERP_METHOD_DNN_H
