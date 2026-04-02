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
 * Search for a matching field couple in a couple.
 *
 * @param[in] couple       Couple to search in.
 * @param[in] field_couple Field couple to search for.
 *
 * @return Pointer to matching field couple, or NULL if not found.
 */
struct yac_couple_config_field_couple * yac_couple_config_couple_find_field_couple(
  struct yac_couple_config_couple const * couple,
  struct yac_couple_config_field_couple const * field_couple);

#endif // YAC_COUPLE_CONFIG_COUPLE_H
