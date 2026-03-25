// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_H
#define INTERP_METHOD_H

#include "interpolation/interp_weights.h"
#include "interpolation/interp_grid.h"
#include "yac_types.h"

// YAC PUBLIC HEADER START

#define YAC_MAX_ROUTINE_NAME_LENGTH (256)
#define YAC_MAX_FILE_NAME_LENGTH (512)

enum yac_interpolation_list {
   YAC_UNDEFINED                 = 0,
   YAC_AVERAGE                   = 1,
   YAC_N_NEAREST_NEIGHBOR        = 2,
   YAC_CONSERVATIVE              = 3,
   YAC_SOURCE_TO_TARGET_MAP      = 4,
   YAC_FIXED_VALUE               = 5,
   YAC_USER_FILE                 = 6,
   YAC_CHECK                     = 7,
   YAC_BERNSTEIN_BEZIER          = 8,
   YAC_RADIAL_BASIS_FUNCTION     = 9,
   YAC_CREEP                     = 10,
   YAC_USER_CALLBACK             = 11,
   YAC_NEAREST_CORNER_CELLS      = 12,
   YAC_DISTANCE_NEAREST_NEIGHBOR = 13,
};

struct interp_method;

struct yac_interp_weights * yac_interp_method_do_search(
  struct interp_method ** method, struct yac_interp_grid * grid);

void yac_interp_method_delete(struct interp_method ** method);

/**
 * frees internal buffers of all interpolation methods
 */
void yac_interp_method_cleanup();

// YAC PUBLIC HEADER STOP

#endif // INTERP_METHOD_H
