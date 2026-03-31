// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COUPLE_CONFIG_COMPONENT_H
#define COUPLE_CONFIG_COMPONENT_H

#include <stddef.h>

#include "couple_config.h"
#include "yac.h"

/**
 * Describes a component in the coupling configuration.
 */
struct yac_couple_config_component {
  struct yac_couple_config_field * fields;
  size_t num_fields;
  char const * name;
  char * metadata;
};

/**
 * Returns the vtable for a component.
 */
struct yac_dist_merge_vtable yac_couple_config_component_vtable();

/**
 * Returns the field idx for a given name belonging to the specified component
 * and grid from the coupling configuration.
 */
size_t yac_couple_config_component_get_field_idx(
  const struct yac_couple_config_component * component, size_t grid_idx,
  char const * field_name);

#endif // COUPLE_CONFIG_COMPONENT_H
