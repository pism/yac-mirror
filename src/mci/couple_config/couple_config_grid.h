// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_GRID_H
#define YAC_COUPLE_CONFIG_GRID_H

#include <stddef.h>

/**
 * Describes a grid in the coupling configuration.
 */
struct yac_couple_config_grid {
  char const * name;
  char* metadata;
  char const * output_filename;
};

/**
 * Returns the vtable for a grid.
 */
struct yac_dist_merge_vtable yac_couple_config_grid_vtable();

#endif // YAC_COUPLE_CONFIG_GRID_H
