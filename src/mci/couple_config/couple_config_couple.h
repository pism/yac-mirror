// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_COUPLE_H
#define YAC_COUPLE_CONFIG_COUPLE_H

#include "couple_config_field_couple.h"

#include <stddef.h>

/**
 * Describes a pair of two coupled components ( = a couple ) in the coupling
 * configuration.
 *
 * A couple contains field couples that describe the coupling
 * between individual fields of the respective components.
 */
struct yac_couple_config_couple {
  size_t component_indices[2];
  struct yac_couple_config_field_couple * field_couples;
  size_t num_field_couples;
};

/**
 * Returns the vtable for a couple.
 */
struct yac_dist_merge_vtable yac_couple_config_couple_vtable();

#endif // YAC_COUPLE_CONFIG_COUPLE_H
