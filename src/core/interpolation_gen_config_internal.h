// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_INTERPOLATION_GEN_CONFIG_INTERNAL_H
#define YAC_INTERPOLATION_GEN_CONFIG_INTERNAL_H

#include "interpolation_gen_config.h"

/**
 * @brief Get the configured reordering strategy.
 *
 * @param[in] config Pointer to a valid configuration structure.
 * @return The configured reorder type.
 */
enum yac_interp_weights_reorder_type
yac_interpolation_gen_config_get_reorder(
  struct yac_interpolation_gen_config const * config);

/**
 * @brief Get the configured collection selection.
 *
 * @param[in] config Pointer to a valid configuration structure.
 * @return The collection selection.
 *
 * @note The value must have been explicitly set before querying.
 */
struct yac_collection_selection const *
  yac_interpolation_gen_config_get_collection_selection(
  struct yac_interpolation_gen_config const * config);

/**
 * @brief Get the configured fractional mask fallback value.
 *
 * @param[in] config Pointer to a valid configuration structure.
 * @return The fractional mask fallback value.
 */
double yac_interpolation_gen_config_get_frac_mask_fallback_value(
  struct yac_interpolation_gen_config const * config);

/**
 * @brief Get the configured scaling factor.
 *
 * @param[in] config Pointer to a valid configuration structure.
 * @return The scaling factor.
 */
double yac_interpolation_gen_config_get_scaling_factor(
  struct yac_interpolation_gen_config const * config);

/**
 * @brief Get the configured scaling summand.
 *
 * @param[in] config Pointer to a valid configuration structure.
 * @return The scaling summand.
 */
double yac_interpolation_gen_config_get_scaling_summand(
  struct yac_interpolation_gen_config const * config);

/**
 * @brief Get the configured Yaxt exchanger name.
 *
 * @param[in] config Pointer to a valid configuration structure.
 * @return Pointer to the configured exchanger name string,
 *         or NULL if the default exchanger is used.
 */
const char * yac_interpolation_gen_config_get_yaxt_exchanger_name(
  struct yac_interpolation_gen_config const * config);

/**
 * @brief Compare two interpolation configuration structures.
 *
 * Compares two ::yac_interpolation_gen_config objects and returns an integer
 * describing their relative order.
 *
 * Rules:
 *  - `0` if both configurations are equivalent or both are NULL
 *  - `<0` if `a` is considered less than `b`
 *  - `>0` if `a` is considered greater than `b`
 *
 * Property:
 *   compare(a, b) == -compare(b, a)
 *
 * @param[in] a  First configuration selection (may be NULL)
 * @param[in] b  Second configuration selection (may be NULL)
 * @return 0 if equal, negative if a<b, positive if a>b
 */
int yac_interpolation_gen_config_compare(
    struct yac_interpolation_gen_config const * a,
    struct yac_interpolation_gen_config const * b);

#endif // YAC_INTERPOLATION_GEN_CONFIG_INTERNAL_H
