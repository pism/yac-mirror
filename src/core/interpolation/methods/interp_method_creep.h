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
 * @brief Creates a creep-fill interpolation method configuration with
 *        default parameters.
 * @return Pointer to the created yac_interp_method_config structure
 */
struct yac_interp_method_config *yac_interp_method_config_default_creep_new(void);

#endif // INTERP_METHOD_CREEP_H
