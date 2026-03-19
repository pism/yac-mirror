// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_FIXED_H
#define INTERP_METHOD_FIXED_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

#define YAC_INTERP_FIXED_VALUE_DEFAULT (DBL_MAX)

/**
 * Configuration for fixed value interpolation method
 */
struct yac_interp_method_fixed_config {
  double value;
};

struct interp_method * yac_interp_method_fixed_new(double value);

// YAC PUBLIC HEADER STOP

#endif // INTERP_METHOD_FIXED_H
