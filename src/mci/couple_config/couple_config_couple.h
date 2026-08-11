// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_COUPLE_H
#define YAC_COUPLE_CONFIG_COUPLE_H

#include <stddef.h>

#include "couple_config_field_couple.h"

/**
 * Describes a pair of two coupled components ( = a couple ) in the coupling
 * configuration.
 *
 * A couple contains field couples that describe the coupling
 * between individual fields of the respective components.
 */
struct yac_couple_config_couple {
  size_t component_indices[2]; // Has to be stored in ascending order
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
 * Free a couple and all its dynamic data, including field couples.
 *
 * @param[in,out] couple Couple.
 */
void yac_couple_config_couple_free(struct yac_couple_config_couple * couple);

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
 * Update field indices of a couple and all contained field couples.
 *
 * @param[in,out] couples         Array of couples.
 * @param[in]     num_couples     Number of couples.
 * @param[in]     comp_idx        Associated component index.
 * @param[in]     old_to_new_idx  Mapping from old to new field index.
 */
void yac_couple_config_couple_update_field_indices(
  struct yac_couple_config_couple * couples,
  size_t num_couples, size_t comp_idx, size_t const * old_to_new_idx);

/**
 * Free all couples and their dynamic data.
 *
 * @param[in,out] couples     Array of couples.
 * @param[in,out] num_couples Number of couples in @p couples.
 */
void yac_couple_config_couples_free(
  struct yac_couple_config_couple ** couples, size_t * num_couples);

/**
 * Synchronize and merge all couples across ranks.
 *
 * @param[in,out] couple_config Coupling configuration.
 * @param[in]     comm          MPI communicator.
 */
void yac_couple_config_couples_merge(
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
 * Find the first couple whose component indices match the pattern.
 *
 * Only the @c component_indices of @p pattern are compared;
 * its other fields are ignored.
 *
 * @param[in] num_couples Number of couples in @p couples.
 * @param[in] couples     Array of couples to search.
 * @param[in] pattern     Couple with the component indices to match.
 *
 * @retval couple if a match is found
 * @retval NULL if none found.
 */
struct yac_couple_config_couple * yac_couple_config_couple_find(
  size_t num_couples,
  struct yac_couple_config_couple const * couples,
  struct yac_couple_config_couple const * pattern);

/**
 * Check whether a couple contains a given component index.
 *
 * @param[in] couple        Couple.
 * @param[in] component_idx Component index.
 *
 * @retval Nonzero if the component is part of the couple
 * @retval Zero otherwise.
 */
int yac_couple_config_couple_has_component(
  struct yac_couple_config_couple const * couple,
  size_t component_idx);

/**
 * Determine field role for a given field index pair within a couple.
 *
 * Scans field couples of the given couple and returns the first non-NONE role
 * for the provided component/field indices.
 *
 * Returns YAC_EXCHANGE_TYPE_INVALID if source and target match at once within
 * a single field couple.
 *
 * @param[in] couple        Couple.
 * @param[in] component_idx Component index.
 * @param[in] field_idx     Field index.
 *
 * @return Field role.
 */
int yac_couple_config_couple_get_field_role_from_field_idx(
  struct yac_couple_config_couple const * couple,
  size_t component_idx, size_t field_idx);

/**
 * Check whether a couple contains a field couple with the given source and
 * target
 *
 * @param[in] couple              Couple.
 * @param[in] src_component_idx   Source component index.
 * @param[in] src_field_idx       Source field index.
 * @param[in] tgt_component_idx   Target component index.
 * @param[in] tgt_field_idx       Target field index.
 *
 * @retval Nonzero if a matching field couple is found
 * @retval Zero otherwise.
 */
int yac_couple_config_couple_has_field_couple(
  struct yac_couple_config_couple const * couple,
  size_t src_component_idx, size_t src_field_idx,
  size_t tgt_component_idx, size_t tgt_field_idx);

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

/**
 * Get interpolation stack for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Interpolation stack configuration.
 */
struct yac_interp_stack_config * yac_couple_config_couple_get_interp_stack(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get mapping-on-source flag for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Mapping-on-source flag.
 */
int yac_couple_config_couple_get_mapping_on_source(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get source lag for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Source lag.
 */
int yac_couple_config_couple_get_source_lag(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get target lag for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Target lag.
 */
int yac_couple_config_couple_get_target_lag(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get coupling period string for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Coupling period string.
 */
char const * yac_couple_config_couple_get_coupling_period(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get coupling period reduction operation for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Reduction type.
 */
enum yac_reduction_type yac_couple_config_couple_get_coupling_period_operation(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Check whether writing a weight file is enforced for a field couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @retval Nonzero if weight file writing is enforced
 * @retval Zero otherwise.
 */
int yac_couple_config_couple_get_enforce_write_weight_file(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get weight file name for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Weight file name.
 */
char const * yac_couple_config_couple_get_weight_file_name(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get weight-file-on-existing policy for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Weight-file-on-existing policy.
 */
enum yac_weight_file_on_existing yac_couple_config_couple_get_weight_file_on_existing(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get scaling factor for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Scale factor.
 */
double yac_couple_config_couple_get_scale_factor(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get scaling summand for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Scale summand.
 */
double yac_couple_config_couple_get_scale_summand(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get source mask names for a field couple of this couple.
 *
 * @param[in]  couple           Couple.
 * @param[in]  field_couple_idx Field couple index.
 * @param[out] mask_names       Returned array of source mask names.
 * @param[out] num_mask_names   Returned number of source mask names.
 */
void yac_couple_config_couple_get_src_mask_names(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx,
  char const * const ** mask_names, size_t * num_mask_names);

/**
 * Get target mask name for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Target mask name.
 */
char const * yac_couple_config_couple_get_tgt_mask_name(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get YAxT exchanger name for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return yaxt exchanger name.
 */
char const * yac_couple_config_couple_get_yaxt_exchanger_name(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get collection selection for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Collection selection.
 */
struct yac_collection_selection const *
  yac_couple_config_couple_get_collection_selection(
    struct yac_couple_config_couple const * couple,
    size_t field_couple_idx);

/**
 * Get raw-exchange flag for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Raw-exchange flag.
 */
int yac_couple_config_couple_get_use_raw_exchange(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get source component index for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Source component index.
 */
size_t yac_couple_config_couple_get_source_component_idx(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get source field index for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Source field index.
 */
size_t yac_couple_config_couple_get_source_field_idx(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get target component index for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Target component index.
 */
size_t yac_couple_config_couple_get_target_component_idx(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Get target field index for a field couple of this couple.
 *
 * @param[in] couple           Couple.
 * @param[in] field_couple_idx Field couple index.
 *
 * @return Target field index.
 */
size_t yac_couple_config_couple_get_target_field_idx(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx);

/**
 * Find a field couple within a couple whose target matches the given
 * field, grid, and component names. Returns SIZE_MAX if no match is found.
 *
 * Asserts that at most one field couple matches.
 *
 * @param[in] couple         Couple to search in.
 * @param[in] couple_config  Coupling configuration.
 * @param[in] tgt_field_name Target field name.
 * @param[in] tgt_grid_name  Target grid name.
 * @param[in] tgt_comp_name  Target component name.
 *
 * @retval "field couple index" if a match is found
 * @retval SIZE_MAX if not found.
 */
size_t yac_couple_config_couple_find_field_couple_with_target(
  struct yac_couple_config_couple const * couple,
  struct yac_couple_config const * couple_config,
  char const * tgt_field_name, char const * tgt_grid_name,
  char const * tgt_comp_name);

#endif // YAC_COUPLE_CONFIG_COUPLE_H
