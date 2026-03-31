// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COUPLE_CONFIG_FIELD_H
#define COUPLE_CONFIG_FIELD_H

#include <stddef.h>

#include "couple_config.h"
#include "yac.h"

/**
 * Describes a field in the coupling configuration.
 */
struct yac_couple_config_field {
  char const * name;
  size_t grid_idx;
  char const * timestep;
  char * metadata;
  double frac_mask_fallback_value;
  size_t collection_size;
};

/**
 * Returns the vtable for a field.
 */
struct yac_dist_merge_vtable yac_couple_config_field_vtable();

// Initializer for yac_couple_config_field
void yac_couple_config_field_init(
  struct yac_couple_config_field * field,
  char * name, size_t grid_idx, char * timestep, size_t collection_size);

#endif // COUPLE_CONFIG_FIELD_H
