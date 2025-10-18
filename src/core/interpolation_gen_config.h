// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_INTERPOLATION_GEN_CONFIG_H
#define YAC_INTERPOLATION_GEN_CONFIG_H

/**
 * @file interpolation_gen_config.h
 * @brief Configuration management for interpolation generation.
 *
 * This module defines the interface for creating, configuring, and querying
 * interpolation generation settings via ::yac_interpolation_gen_config.
 */

#include "interp_weights.h"

struct yac_interpolation_gen_config;
struct yac_collection_selection;

/**
 * @brief Allocate and initialise an interpolation generation configuration
 *        structure.
 *
 * The returned structure is allocated on the heap and must be released
 * using ::yac_interpolation_gen_config_delete.
 * It is initialised with default values.
 *
 * @return Pointer to a newly allocated configuration structure.
 */
struct yac_interpolation_gen_config *
  yac_interpolation_gen_config_new(void);

/**
 * @brief Release a interpolation generation configuration structure
 *        allocated by
 *        ::yac_interpolation_gen_config_new.
 *
 * @param[in,out] config Pointer to interpolation generation configuration
 *                       structure. May be NULL.
 */
void
yac_interpolation_gen_config_delete(
  struct yac_interpolation_gen_config *config);

/**
 * @brief Create a copy of an interpolation generation configuration.
 *
 * Allocates and returns a new configuration structure containing the same
 * parameter values as the provided source. The string pointer
 * ::yaxt_exchanger_name is copied by reference (not duplicated).
 *
 * The returned configuration must be released using
 * ::yac_interpolation_gen_config_delete.
 *
 * @param[in] src Pointer to a valid source configuration.
 *
 * @return Pointer to a newly allocated copy of the configuration.
 */
struct yac_interpolation_gen_config *
yac_interpolation_gen_config_copy(
  struct yac_interpolation_gen_config const * src);

/* --- Setter routines --- */

/**
 * @brief Set the reordering strategy for interpolation weights.
 *
 * @param[in,out] config Pointer to a valid configuration structure.
 * @param[in] reorder    Reordering strategy to apply. Must be either
 *                       ::YAC_MAPPING_ON_SRC or ::YAC_MAPPING_ON_TGT.
 */
void yac_interpolation_gen_config_set_reorder(
  struct yac_interpolation_gen_config * config,
  enum yac_interp_weights_reorder_type reorder);

/**
 * @brief Set the number of contiguous fields (starting at "0") in the
 *        field collection.
 *
 * @param[in,out] config          Pointer to a valid configuration structure.
 * @param[in]     collection_size Positive collection size (> 0) that must not
 *                                be equal to SIZE_MAX (reserved for "unset").
 */
void yac_interpolation_gen_config_set_collection_size(
  struct yac_interpolation_gen_config * config,
  size_t collection_size);

/**
 * @brief Set the collection selection of source field in the source field
 *        collection.
 *
 * @param[in,out] config               Pointer to a valid configuration structure.
 * @param[in]     collection_selection Collection selection that must not be
 *                                     NULL.
 */
void yac_interpolation_gen_config_set_collection_selection(
  struct yac_interpolation_gen_config * config,
  struct yac_collection_selection const * collection_selection);

/**
 * @brief Set the fractional mask fallback value.
 *
 * Defines the value to be used for masked target points in
 * fractional mask interpolations.
 *
 * @param[in,out] config                   Pointer to a valid configuration structure.
 * @param[in]     frac_mask_fallback_value Fallback value used in fractional
 *                                         masking. Must satisfy
 *                                         ::YAC_FRAC_MASK_VALUE_IS_VALID.
 */
void
yac_interpolation_gen_config_set_frac_mask_fallback_value(
  struct yac_interpolation_gen_config * config,
  double frac_mask_fallback_value);


/**
 * @brief Set the multiplicative scaling factor.
 *
 * The scaling factor is applied to interpolation results.
 * It must be a finite, normal floating-point number or 0.0.
 *
 * @param[in,out] config Pointer to a valid configuration structure.
 * @param[in]     scaling_factor Scaling factor to apply.
 */
void yac_interpolation_gen_config_set_scaling_factor(
  struct yac_interpolation_gen_config * config,
  double scaling_factor);

/**
 * @brief Set the additive scaling summand.
 *
 * The summand is added to interpolation results after applying
 * the scaling factor. It must be a finite, normal floating-point
 * number or 0.0.
 *
 * @param[in,out] config Pointer to a valid configuration structure.
 * @param[in]     scaling_summand Scaling summand to apply.
 */
void yac_interpolation_gen_config_set_scaling_summand(
  struct yac_interpolation_gen_config * config,
  double scaling_summand);

/**
 * @brief Set the name of the Yaxt exchanger.
 *
 * The provided string is stored by pointer (not copied).
 * May be NULL to indicate that the default exchanger should be used.
 *
 * @param[in,out] config              Pointer to a valid configuration
 *                                    structure.
 * @param[in]     yaxt_exchanger_name Pointer to a yaxt exchanger name string
 *                                    or NULL.
 */
void yac_interpolation_gen_config_set_yaxt_exchanger_name(
  struct yac_interpolation_gen_config * config,
  char const * yaxt_exchanger_name);

/* ---------------- Getters ---------------- */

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

#endif // YAC_INTERPOLATION_GEN_CONFIG_H
