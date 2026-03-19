// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CREEP_H
#define INTERP_METHOD_CREEP_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

#define YAC_INTERP_CREEP_DISTANCE_DEFAULT (-1)

/**
 * Configuration for creep interpolation method
 */
struct yac_interp_method_creep_config {
	int creep_distance;
};

struct interp_method * yac_interp_method_creep_new(int creep_distance);

// YAC PUBLIC HEADER STOP

#endif // INTERP_METHOD_CREEP_H
