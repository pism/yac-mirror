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

enum {
  YAC_EXCHANGE_TYPE_INVALID = -1,
};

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
 * Merge field couple b into field couple a and validate consistency.
 *
 * @param[in,out] a    Destination field couple.
 * @param[in,out] b    Source field couple.
 * @param[in]     comm MPI communicator.
 */
void yac_couple_config_field_couple_merge(
  void * a, void * b, MPI_Comm comm);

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
 *
 * @param[in] couple_config Coupling configuration.
 * @param[in] field_couple  Field couple.
 *
 * @return Source component.
 */
struct yac_couple_config_component const *
  yac_couple_config_field_couple_get_source_component(
    struct yac_couple_config const * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Get source field of a field couple.
 *
 * @param[in] couple_config Coupling configuration.
 * @param[in] field_couple  Field couple.
 *
 * @return Source field.
 */
struct yac_couple_config_field const *
  yac_couple_config_field_couple_get_source_field(
    struct yac_couple_config const * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Check if source of a field couple matches given field and component names.
 *
 * @param[in] couple_config Coupling configuration.
 * @param[in] field_couple  Field couple.
 * @param[in] field_name    Field name.
 * @param[in] grid_name     Grid name.
 * @param[in] component_name Component name.
 *
 * @return Non-zero if the source matches.
 */
int yac_couple_config_field_couple_has_source(
  struct yac_couple_config const * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name);

/**
 * Get target component of a field couple.
 *
 * @param[in] couple_config Coupling configuration.
 * @param[in] field_couple  Field couple.
 *
 * @return Target component.
 */
struct yac_couple_config_component const *
  yac_couple_config_field_couple_get_target_component(
    struct yac_couple_config const * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Get target field of a field couple.
 *
 * @param[in] couple_config Coupling configuration.
 * @param[in] field_couple  Field couple.
 *
 * @return Target field.
 */
struct yac_couple_config_field const *
  yac_couple_config_field_couple_get_target_field(
    struct yac_couple_config const * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Check if target of a field couple matches given field, grid, and component name.
 *
 * @param[in] couple_config  Coupling configuration.
 * @param[in] field_couple   Field couple.
 * @param[in] field_name     Field name.
 * @param[in] grid_name      Grid name.
 * @param[in] component_name Component name.
 *
 * @return Non-zero if the target matches.
 */
int yac_couple_config_field_couple_has_target(
  struct yac_couple_config const * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name);

/**
 * Check if field couple matches given field indices and return field role.
 *
 * If any of the source/target fields of the couple is not DEFINED, the field
 * role is set to YAC_EXCHANGE_TYPE_NONE, even if the field couple matches the
 * given field and component idx.
 *
 * Returns YAC_EXCHANGE_TYPE_INVALID if the given field index pair matches
 * both source and target of the same field couple.
 *
 * @param[in] field_couple  Field couple.
 * @param[in] component_idx Component index.
 * @param[in] field_idx     Field index.
 *
 * @return Field role.
 */
int yac_couple_config_field_couple_get_field_role_from_field_idx(
  struct yac_couple_config_field_couple const * field_couple,
  size_t component_idx, size_t field_idx);

/**
 * Update source/target component indices using a remapping table.
 *
 * @param[in,out] field_couple   Field couple.
 * @param[in]     old_to_new_idx Mapping from old to new component index.
 */
void yac_couple_config_field_couple_update_component_indices(
  struct yac_couple_config_field_couple * field_couple,
  size_t const * old_to_new_idx);

/**
 * Initialize a field couple.
 *
 * @param[in,out] field_couple          Field couple.
 * @param[in]     src_comp_idx          Source component index.
 * @param[in]     src_field_idx         Source field index.
 * @param[in]     src_lag               Source lag.
 * @param[in]     tgt_comp_idx          Target component index.
 * @param[in]     tgt_field_idx         Target field index.
 * @param[in]     tgt_lag               Target lag.
 * @param[in]     coupling_period       Coupling period string.
 * @param[in]     time_reduction        Time reduction type.
 * @param[in]     interp_stack          Interpolation stack.
 * @param[in]     mapping_on_source     Mapping flag.
 * @param[in]     weight_file_name      Weight file name.
 * @param[in]     scale_factor          Scale factor.
 * @param[in]     scale_summand         Scale summand.
 * @param[in]     weight_file_on_existing Existing weight-file handling.
 * @param[in]     num_src_mask_names    Number of source mask names.
 * @param[in]     src_mask_names        Source mask names.
 * @param[in]     tgt_mask_name         Target mask name.
 * @param[in]     yaxt_exchanger_name   YAxT exchanger name.
 * @param[in]     collection_selection  Collection selection.
 * @param[in]     use_raw_exchange      Raw exchange flag.
 */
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
