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
