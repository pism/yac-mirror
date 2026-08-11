// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COUPLE_CONFIG_FIELD_H
#define COUPLE_CONFIG_FIELD_H

#include <stddef.h>

#include "yac_mpi_common.h"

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
 * Free all dynamic data owned by a field.
 *
 * @param[in,out] field Field.
 */
void yac_couple_config_field_free(struct yac_couple_config_field * field);

/**
 * Synchronize and merge fields across ranks.
 *
 * @param[in,out] num_fields      Number of fields.
 * @param[in,out] fields          Array of fields.
 * @param[in]     comm            MPI communicator.
 * @param[out]    old_to_new_idx  Mapping from old to new field indices.
 */
void yac_couple_config_fields_merge(
  size_t * num_fields,
  struct yac_couple_config_field ** fields,
  MPI_Comm comm,
  size_t ** old_to_new_idx);

/**
 * Search for a matching field in an array.
 *
 * @param[in] num_fields Number of fields.
 * @param[in] fields     Array of fields to search in.
 * @param[in] field      Field to search for.
 *
 * @retval field if a match is found
 * @retval NULL if not found.
 */
struct yac_couple_config_field * yac_couple_config_field_find(
  size_t num_fields,
  struct yac_couple_config_field * fields,
  struct yac_couple_config_field const * field);

/**
 * Initialize a yac_couple_config_field.
 *
 * @param[in,out] field           Field.
 * @param[in]     name            Field name.
 * @param[in]     grid_idx        Grid index.
 * @param[in]     timestep        Timestep string.
 * @param[in]     collection_size Collection size.
 */
void yac_couple_config_field_init(
  struct yac_couple_config_field * field, char const * name, size_t grid_idx,
  char const * timestep, size_t collection_size);

/**
 * Set or validate the timestep of a field.
 *
 * @param[in,out] field    Field.
 * @param[in]     timestep Timestep string.
 */
void yac_couple_config_field_set_timestep(
  struct yac_couple_config_field * field, char const * timestep);

/**
 * Return the timestep of a field.
 *
 * @param[in] field Field.
 * @retval timestep of the field
 * @retval NULL if timestep is not set.
 */
char const * yac_couple_config_field_get_timestep(
  struct yac_couple_config_field const * field);

/**
 * Set or validate the collection size of a field.
 *
 * @param[in,out] field           Field.
 * @param[in]     collection_size Collection size.
 */
void yac_couple_config_field_set_collection_size(
  struct yac_couple_config_field * field, size_t collection_size);

/**
 * Return the collection size of a field.
 *
 * @param[in] field Field.
 *
 * @return Collection size.
 */
size_t yac_couple_config_field_get_collection_size(
  struct yac_couple_config_field const * field);

/**
 * Set or validate the metadata of a field.
 *
 * @param[in,out] field     Field.
 * @param[in]     metadata  Metadata string (NULL is not allowed).
 */
void yac_couple_config_set_field_metadata_value(
  struct yac_couple_config_field * field, char const * metadata);

/**
 * Return the metadata of a field.
 *
 * @param[in] field Field.
 *
 * @retval metadata of the field
 * @retval NULL if metadata is not set.
 */
char const * yac_couple_config_field_get_metadata(
  struct yac_couple_config_field const * field);

/**
 * Set the fractional mask fallback value of a field.
 *
 * @param[in,out] field Field.
 * @param[in]     value Fractional mask fallback value to set.
 */
void yac_couple_config_field_set_frac_mask_fallback_value(
  struct yac_couple_config_field * field, double value);

/**
 * Return the fractional mask fallback value of a field.
 *
 * @param[in] field Field.
 *
 * @return Fractional mask fallback value.
 */
double yac_couple_config_field_get_frac_mask_fallback_value(
  struct yac_couple_config_field const * field);

/**
 * Check if a field has a valid definition.
 *
 * A field has a valid definition if it has a defined
 * timestep and collection size.
 *
 * @param[in] field Field.
 * @retval Nonzero if the field has a valid definition
 * @retval Zero otherwise
 */
int yac_couple_config_field_has_valid_definition(
  struct yac_couple_config_field const * field);

#endif // COUPLE_CONFIG_FIELD_H
