// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COUPLE_CONFIG_FIELD_COUPLE_H
#define COUPLE_CONFIG_FIELD_COUPLE_H

#include <stddef.h>

#include "couple_config_component.h"
#include "couple_config_field.h"
#include "couple_config_internal.h"
#include "yac.h"

/**
 * Describes a coupling between two fields in the coupling configuration.
 *
 * One field acts as source while another field acts as target.
 *
 * The configuration of the coupling between source and target is further
 * specified in this struct.
 */
struct yac_couple_config_field_couple {
  struct {
    size_t component_idx;
    size_t field_idx;
    int lag;
  } source, target;

  int mapping_on_source;
  struct yac_interp_stack_config * interp_stack;
  enum yac_reduction_type coupling_period_operation;
  char const * coupling_period;
  int enforce_write_weight_file;
  char const * weight_file_name;
  enum yac_weight_file_on_existing weight_file_on_existing;
  double scale_factor, scale_summand;
  char ** src_mask_names;
  size_t num_src_mask_names;
  char * tgt_mask_name;
  char * yaxt_exchanger_name;
  int use_raw_exchange;
  struct yac_collection_selection * collection_selection;
};

/**
 * Free all dynamic data owned by a field couple.
 *
 * @param[in,out] field_couple Field couple.
 */
void yac_couple_config_field_couple_free(
  struct yac_couple_config_field_couple * field_couple);

/**
 * Synchronize and merge field couples across ranks.
 *
 * @param[in,out] num_field_couples Number of field couples.
 * @param[in,out] field_couples     Array of field couples.
 * @param[in]     comm              MPI communicator.
 */
void yac_couple_config_field_couples_merge(
  size_t * num_field_couples,
  struct yac_couple_config_field_couple ** field_couples,
  MPI_Comm comm);

/**
 * Search for a matching field couple in an array.
 *
 * @param[in] num_field_couples Number of field couples.
 * @param[in] field_couples     Array of field couples to search in.
 * @param[in] field_couple      Field couple to search for.
 *
 * @return Pointer to matching field couple, or NULL if not found.
 */
struct yac_couple_config_field_couple * yac_couple_config_field_couple_find(
  size_t num_field_couples,
  struct yac_couple_config_field_couple * field_couples,
  struct yac_couple_config_field_couple const * field_couple);

/**
 * Insert a new field couple or merge it into an existing one.
 *
 * @param[in,out] num_field_couples Number of field couples.
 * @param[in,out] field_couples     Array of field couples.
 * @param[in,out] field_couple      Field couple to insert/merge.
 * @param[in]     comm              MPI communicator.
 */
void yac_couple_config_field_couples_append_or_merge(
  size_t * num_field_couples,
  struct yac_couple_config_field_couple ** field_couples,
  struct yac_couple_config_field_couple * field_couple,
  MPI_Comm comm);

/**
 * Compare two field couples.
 *
 * @param[in] a First field couple.
 * @param[in] b Second field couple.
 *
 * @return 0 if both field couples are equal, non-zero otherwise.
 */
int yac_couple_config_field_couple_compare(
  void const * a, void const * b);

/**
 * Get source component of a field couple.
 */
struct yac_couple_config_component *
  yac_couple_config_field_couple_get_source_component(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Get source field of a field couple.
 */
struct yac_couple_config_field *
  yac_couple_config_field_couple_get_source_field(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Check if source of a field couple matches given field and component names.
 */
int yac_couple_config_field_couple_has_source(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name);

/**
 * Get target component of a field couple.
 */
struct yac_couple_config_component *
  yac_couple_config_field_couple_get_target_component(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Get target field of a field couple.
 */
struct yac_couple_config_field *
  yac_couple_config_field_couple_get_target_field(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Check if target of a field couple matches given field and component names.
 */
int yac_couple_config_field_couple_has_target(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name);

/**
 * Check if field couple matches given field and component names and return
 * field role.
 *
 * If any of the source/target fields of the couple is not DEFINED, the field
 * role is set to YAC_EXCHANGE_TYPE_NONE, even if the field couple matches the
 * given field and component names.
 */
int yac_couple_config_field_couple_get_field_role(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name);

/**
 * Update source/target component indices using a remapping table.
 *
 * @param[in,out] field_couple   Field couple.
 * @param[in]     old_to_new_idx Mapping from old to new component index.
 */
void yac_couple_config_field_couple_update_component_indices(
  struct yac_couple_config_field_couple * field_couple,
  size_t const * old_to_new_idx);

// Initializer for yac_couple_config_field_couple
void yac_couple_config_field_couple_init(
  struct yac_couple_config_field_couple * field_couple,
  size_t src_comp_idx, size_t src_field_idx, int src_lag,
  size_t tgt_comp_idx, size_t tgt_field_idx, int tgt_lag,
  const char * coupling_period, enum yac_reduction_type time_reduction,
  struct yac_interp_stack_config * interp_stack,
  int mapping_on_source, const char * weight_file_name, double scale_factor,
  double scale_summand,
  enum yac_weight_file_on_existing weight_file_on_existing,
  size_t num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name, const char * yaxt_exchanger_name,
  struct yac_collection_selection const * collection_selection,
  int use_raw_exchange);

#endif // COUPLE_CONFIG_FIELD_COUPLE_H
