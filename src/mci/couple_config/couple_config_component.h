// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COUPLE_CONFIG_COMPONENT_H
#define COUPLE_CONFIG_COMPONENT_H

#include <stddef.h>

#include "yac_mpi_common.h"

/**
 * Describes a component in the coupling configuration.
 */
struct yac_couple_config_component {
  char const * name;
  char * metadata;
  struct yac_couple_config_field * fields;
  size_t num_fields;
};

struct yac_couple_config_couple;

/**
 * Initialise a component with the given name and zero fields.
 *
 * @param[in,out] component Component to initialise.
 * @param[in]     name      Component name (will be duplicated).
 */
void yac_couple_config_component_init(
  struct yac_couple_config_component * component, char const * name);

/**
 * Free all components and their dynamic data from a coupling configuration.
 *
 * @param[in,out] components     Component array.
 * @param[in,out] num_components Number of components.
 */
void yac_couple_config_components_free(
  struct yac_couple_config_component ** components,
  size_t * num_components);

/**
 * Set the metadata of a component.
 *
 * @param[in,out] component Component.
 * @param[in]     metadata  Metadata string (NULL is not allowed).
 */
void yac_couple_config_component_set_metadata_value(
  struct yac_couple_config_component * component, char const * metadata);

/**
 * Synchronize and merge all components (including their fields) across ranks
 * in the provided communicator.
 * @param[in,out] components     Component array.
 * @param[in,out] num_components Number of components.
 * @param[in,out] couples        Couple array.
 * @param[in]     num_couples    Number of couples.
 * @param[in]     comm           MPI communicator.
 */
void yac_couple_config_components_merge(
  struct yac_couple_config_component ** components, size_t * num_components,
  struct yac_couple_config_couple * couples, size_t num_couples,
  MPI_Comm comm);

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
 * Return the fractional mask fallback value of a field.
 *
 * @param[in] component  Component.
 * @param[in] grid_idx   Grid index.
 * @param[in] field_name Field name.
 *
 * @return Fractional mask fallback value.
 */
double yac_couple_config_component_get_field_frac_mask_fallback_value(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name);

/**
 * Set the fractional mask fallback value of a field.
 *
 * @param[in,out] component  Component.
 * @param[in]     grid_idx   Grid index.
 * @param[in]     field_name Field name.
 * @param[in]     value      Fractional mask fallback value to set.
 */
void yac_couple_config_component_set_field_frac_mask_fallback_value(
  struct yac_couple_config_component * component,
  size_t grid_idx, char const * field_name, double value);

/**
 * Return the collection size of a field.
 *
 * @param[in] component  Component.
 * @param[in] grid_idx   Grid index.
 * @param[in] field_name Field name.
 *
 * @return Collection size.
 */
size_t yac_couple_config_component_get_field_collection_size(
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

/**
 * Set the metadata of a field identified by grid index and field name.
 *
 * @param[in,out] component  Component.
 * @param[in]     grid_idx   Grid index.
 * @param[in]     field_name Field name.
 * @param[in]     metadata   Metadata string (NULL clears it).
 */
void yac_couple_config_component_set_field_metadata(
  struct yac_couple_config_component * component,
  size_t grid_idx, char const * field_name, char const * metadata);

/**
 * Update an existing field's timestep and collection size, or append it if it
 * does not yet exist.
 *
 * @param[in,out] component       Component.
 * @param[in]     field_name      Field name.
 * @param[in]     grid_idx        Grid index.
 * @param[in]     timestep        Timestep string.
 * @param[in]     collection_size Collection size.
 *
 * @return Index of the updated or appended field.
 */
size_t yac_couple_config_component_update_or_append_field(
  struct yac_couple_config_component * component,
  char const * field_name, size_t grid_idx,
  char const * timestep, size_t collection_size);

/**
 * Return the name of a field identified by index.
 *
 * @param[in] component Component.
 * @param[in] field_idx Field index.
 *
 * @return Field name.
 */
char const * yac_couple_config_component_get_field_name(
  struct yac_couple_config_component const * component,
  size_t field_idx);

/**
 * Return the grid index of a field identified by index.
 *
 * @param[in] component Component.
 * @param[in] field_idx Field index.
 *
 * @return Grid index.
 */
size_t yac_couple_config_component_get_field_grid_idx(
  struct yac_couple_config_component const * component,
  size_t field_idx);

/**
 * Update all fields' grid indices using an old-to-new grid index mapping.
 *
 * @param[in,out] component      Component.
 * @param[in]     old_to_new_idx Mapping from old to new grid indices.
 */
void yac_couple_config_component_update_all_grid_idx(
  struct yac_couple_config_component * component,
  size_t const * old_to_new_idx);

/**
 * Return the timestep of a field identified by grid index and field name.
 *
 * @param[in] component  Component.
 * @param[in] grid_idx   Grid index.
 * @param[in] field_name Field name.
 *
 * @return Timestep string, or NULL if not yet set.
 */
char const * yac_couple_config_component_get_field_timestep(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name);

/**
 * Return the timestep of a field identified by index.
 *
 * @param[in] component Component.
 * @param[in] field_idx Field index.
 *
 * @return Timestep string, or NULL if not yet set.
 */
char const * yac_couple_config_component_get_field_timestep_by_idx(
  struct yac_couple_config_component const * component,
  size_t field_idx);

/**
 * Check whether a field identified by index is fully defined (has a timestep
 * and a collection size).
 *
 * @param[in] component Component.
 * @param[in] field_idx Field index.
 *
 * @return Non-zero if the field is valid.
 */
int yac_couple_config_component_field_is_valid(
  struct yac_couple_config_component const * component,
  size_t field_idx);

/**
 * Return the collection size of a field identified by index.
 *
 * @param[in] component Component.
 * @param[in] field_idx Field index.
 *
 * @return Collection size.
 */
size_t yac_couple_config_component_get_field_collection_size_by_idx(
  struct yac_couple_config_component const * component,
  size_t field_idx);

/**
 * Return the fractional mask fallback value of a field identified by index.
 *
 * @param[in] component Component.
 * @param[in] field_idx Field index.
 *
 * @return Fractional mask fallback value.
 */
double
  yac_couple_config_component_get_field_frac_mask_fallback_value_by_idx(
    struct yac_couple_config_component const * component,
    size_t field_idx);

#endif // COUPLE_CONFIG_COMPONENT_H
