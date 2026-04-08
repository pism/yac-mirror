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
 * Free all components and their dynamic data from a coupling configuration.
 *
 * @param[in,out] couple_config Coupling configuration.
 */
void yac_couple_config_components_free_all(
  struct yac_couple_config * couple_config);

/**
 * Synchronize and merge all components (including their fields) across ranks.
 *
 * @param[in,out] couple_config Coupling configuration.
 * @param[in]     comm          MPI communicator.
 */
void yac_couple_config_merge_components(
  struct yac_couple_config * couple_config, MPI_Comm comm);

/**
 * Returns the field idx for a given name belonging to the specified component
 * and grid from the coupling configuration.
 *
 * @param[in] component  Component.
 * @param[in] grid_idx   Grid index.
 * @param[in] field_name Field name.
 */
size_t yac_couple_config_component_get_field_idx(
  struct yac_couple_config_component const * component, size_t grid_idx,
  char const * field_name);

/**
 * Return a field by index from a component.
 *
 * @param[in] component Component.
 * @param[in] field_idx Field index.
 *
 * @return Pointer to the field.
 */
struct yac_couple_config_field * yac_couple_config_component_get_field(
  struct yac_couple_config_component const * component,
  size_t field_idx);

/**
 * Return the metadata for a field identified by grid index and field name.
 *
 * @param[in] component  Component.
 * @param[in] grid_idx   Grid index.
 * @param[in] field_name Field name.
 *
 * @return Field metadata string, or NULL if metadata is not set.
 */
char const * yac_couple_config_component_get_field_metadata(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name);

/**
 * Search for a field by grid index and name within a component.
 *
 * @param[in] component  Component to search in.
 * @param[in] grid_idx   Grid index of the field.
 * @param[in] field_name Name of the field.
 *
 * @return Pointer to the matching field, or NULL if not found.
 */
struct yac_couple_config_field * yac_couple_config_component_find_field(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name);

/**
 * Append a new field to a component.
 *
 * @param[in,out] component       Component to append to.
 * @param[in]     field_name      Field name.
 * @param[in]     grid_idx        Grid index.
 * @param[in]     timestep        Timestep string.
 * @param[in]     collection_size Collection size.
 *
 * @return Index of the appended field.
 */
size_t yac_couple_config_component_append_field(
  struct yac_couple_config_component * component,
  char const * field_name, size_t grid_idx,
  char const * timestep, size_t collection_size);

#endif // COUPLE_CONFIG_COMPONENT_H
