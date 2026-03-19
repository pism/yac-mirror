// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_HCSBB_H
#define INTERP_METHOD_HCSBB_H

#include "interpolation/methods/interp_method.h"

// YAC PUBLIC HEADER START

/**
 * Configuration for HCSBB interpolation method (no parameters)
 */
struct yac_interp_method_hcsbb_config {
  /* empty */
};

struct interp_method * yac_interp_method_hcsbb_new();

// YAC PUBLIC HEADER STOP

#endif // INTERP_METHOD_HCSBB_H
