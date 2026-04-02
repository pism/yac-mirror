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
 * Initialize a couple.
 *
 * The component index convention is enforced internally:
 * `component_indices[0] <= component_indices[1]`.
 *
 * @param[in,out] couple          Couple.
 * @param[in]     component_idx_a First component index.
 * @param[in]     component_idx_b Second component index.
 */
void yac_couple_config_couple_init(
  struct yac_couple_config_couple * couple,
  size_t component_idx_a, size_t component_idx_b);

/**
 * Normalize component index order for an existing couple.
 *
 * Ensures `component_indices[0] <= component_indices[1]` without modifying
 * `field_couples` or `num_field_couples`.
 *
 * @param[in,out] couple Couple.
 */
void yac_couple_config_couple_normalize_component_indices(
  struct yac_couple_config_couple * couple);

/**
 * Update component indices of a couple and all contained field couples.
 *
 * @param[in,out] couple          Couple.
 * @param[in]     old_to_new_idx  Mapping from old to new component index.
 */
void yac_couple_config_couple_update_component_indices(
  struct yac_couple_config_couple * couple,
  size_t const * old_to_new_idx);

/**
 * Free all couples and their dynamic data from a coupling configuration.
 *
 * @param[in,out] couple_config Coupling configuration.
 */
void yac_couple_config_couples_free_all(
  struct yac_couple_config * couple_config);

/**
 * Synchronize and merge all couples across ranks.
 *
 * @param[in,out] couple_config Coupling configuration.
 * @param[in]     comm          MPI communicator.
 */
void yac_couple_config_merge_couples(
  struct yac_couple_config * couple_config, MPI_Comm comm);

/**
 * Append a new couple to the coupling configuration.
 *
 * @param[in,out] couple_config    Coupling configuration.
 * @param[in]     component_idx_a  First component index.
 * @param[in]     component_idx_b  Second component index.
 *
 * @return Index of the appended couple.
 */
size_t yac_couple_config_couples_append(
  struct yac_couple_config * couple_config,
  size_t component_idx_a, size_t component_idx_b);

/**
 * Search for a couple with matching component indices.
 *
 * @param[in] num_couples Number of couples in the array.
 * @param[in] couples     Array of couples to search in.
 * @param[in] couple      Couple to search for (matched by component_indices).
 *
 * @return Pointer to matching couple, or NULL if not found.
 */
struct yac_couple_config_couple * yac_couple_config_couple_find(
  size_t num_couples,
  struct yac_couple_config_couple const * couples,
  struct yac_couple_config_couple const * couple);

/**
 * Append a field couple to a couple or merge into an existing matching one.
 *
 * @param[in,out] couple       Couple to modify.
 * @param[in,out] field_couple Field couple to append or merge.
 */
void yac_couple_config_couple_append_or_merge_field_couple(
  struct yac_couple_config_couple * couple,
  struct yac_couple_config_field_couple * field_couple);

/**
 * Construct a field couple from parameters and append/merge it into a couple.
 *
 * @param[in,out] couple                   Couple to modify.
 * @param[in]     src_comp_idx             Source component index.
 * @param[in]     src_field_idx            Source field index.
 * @param[in]     src_lag                  Source lag.
 * @param[in]     tgt_comp_idx             Target component index.
 * @param[in]     tgt_field_idx            Target field index.
 * @param[in]     tgt_lag                  Target lag.
 * @param[in]     coupling_period          Coupling period string.
 * @param[in]     time_reduction           Time reduction type.
 * @param[in]     interp_stack             Interpolation stack.
 * @param[in]     mapping_on_source        Mapping flag.
 * @param[in]     weight_file_name         Weight file name.
 * @param[in]     scale_factor             Scale factor.
 * @param[in]     scale_summand            Scale summand.
 * @param[in]     weight_file_on_existing  Existing weight-file handling.
 * @param[in]     num_src_mask_names       Number of source mask names.
 * @param[in]     src_mask_names           Source mask names.
 * @param[in]     tgt_mask_name            Target mask name.
 * @param[in]     yaxt_exchanger_name      YAxT exchanger name.
 * @param[in]     collection_selection     Collection selection.
 * @param[in]     use_raw_exchange         Raw exchange flag.
 */
void yac_couple_config_couple_append_or_merge_field_couple_from_definition(
  struct yac_couple_config_couple * couple,
  size_t src_comp_idx, size_t src_field_idx, int src_lag,
  size_t tgt_comp_idx, size_t tgt_field_idx, int tgt_lag,
  char const * coupling_period, int time_reduction,
  struct yac_interp_stack_config * interp_stack,
  int mapping_on_source, const char * weight_file_name,
  double scale_factor, double scale_summand,
  int weight_file_on_existing,
  size_t num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name, char const * yaxt_exchanger_name,
  struct yac_collection_selection const * collection_selection,
  int use_raw_exchange);

#endif // YAC_COUPLE_CONFIG_COUPLE_H
