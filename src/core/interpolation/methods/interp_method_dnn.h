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
  YAC_INTERP_DNN_WEIGHT_AVG   = 0, //!< average of source points within search distance
  YAC_INTERP_DNN_WEIGHT_DIST  = 1, //!< distance weighted average of source points
  YAC_INTERP_DNN_WEIGHT_GAUSS = 2, //!< Gauss weighted average of source points
  YAC_INTERP_DNN_WEIGHT_RBF   = 3, //!< radial basis function weighted average
};

/**
 * Method for determining the search distance
 */
enum yac_interp_dnn_search_distance_type {
  //! use a fixed search distance (in radians)
  YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED = 0,
  //! compute search distance from target cell area: polar angle of a spherical cap
  //! with the same area as the target cell, multiplied by a scale factor
  YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA = 1,
  //! undefined search distance type
  YAC_INTERP_DNN_SEARCH_DISTANCE_UNDEFINED = 2,
};

// Default scaling values to be used if weight type is neither GAUSS nor RBF,
// to avoid uninitialized values in the config struct
#define YAC_INTERP_DNN_DUMMY_SCALE (0.0)

// Default scale values for gauss and rbf weight method
#define YAC_INTERP_DNN_GAUSS_SCALE_DEFAULT (0.1)
#define YAC_INTERP_DNN_RBF_SCALE_DEFAULT (1.487973e+01)

#define YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED_DEFAULT (0.0)
#define YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA_DEFAULT (1.0)

// Cell area is the default search distance type, because there is no fixed
// search distance that works well for all cases. The cell area-based search distance adapts to
// the local grid resolution.
#define YAC_INTERP_DNN_WEIGHT_DEFAULT (YAC_INTERP_DNN_WEIGHT_DIST)
#define YAC_INTERP_DNN_SEARCH_DISTANCE_TYPE_DEFAULT (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA)
#define YAC_INTERP_DNN_SEARCH_DISTANCE_DEFAULT (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA_DEFAULT)
#define YAC_INTERP_DNN_SCALE_DEFAULT (YAC_INTERP_DNN_DUMMY_SCALE)

struct yac_interp_method_dnn_config_search_distance {
  //! method for determining the search distance
  enum yac_interp_dnn_search_distance_type type;
  union {
    //! search distance in radians (valid range: (0.0, PI])
    //! only used when type == YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED
    double fixed;
    //! scale factor applied to the computed search distance
    //! only used when type == YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA
    double scale;
  } search_distance;
};

/**
 * Configuration for distance-nearest-neighbour interpolation
 */
struct yac_interp_method_dnn_config {
  //! weighting type
  enum yac_interp_dnn_weight_type type;
  struct yac_interp_method_dnn_config_search_distance * search_distance;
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
 * located within a given search distance (bounding circle) around each target point.
 *
 * The search distance can be either:
 * - A fixed value in radians (YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED)
 * - Computed from the target cell area (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA):
 *   The polar angle of a spherical cap with the same area as the target cell,
 *   multiplied by `search_distance_scale`.
 *
 * @param[in] config configuration for the interpolation method
 * @return interpolation method
 *
 * @remarks Target points for which no source points are found within
 *          the search distance will not be interpolated by this method.
 * @remarks When using YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA, the target field
 *          location must be YAC_LOC_CELL.
 */
struct interp_method * yac_interp_method_dnn_new(
  struct yac_interp_method_dnn_config config);

// YAC PUBLIC HEADER STOP

// Modular config constructor for vtable-based config system

/**
 * @brief Unpacks a distance-to-nearest-neighbor interpolation method configuration from a buffer.
 *
 * @param[in] buffer      Buffer containing the packed configuration data
 * @param[in] buffer_size Size of the buffer
 * @param[in,out] position Current position in the buffer (will be updated)
 * @param[in] comm        MPI communicator for parallel unpacking
 * @return Pointer to the unpacked yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_dnn_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm);

/**
 * @brief Creates a distance-nearest-neighbour (DNN) interpolation method
 *        configuration with default parameters.
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_default_dnn_new(void);

#endif // INTERP_METHOD_DNN_H
