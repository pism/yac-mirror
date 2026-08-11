// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_INTERPOLATION_GEN_CONFIG_INTERNAL_H
#define YAC_INTERPOLATION_GEN_CONFIG_INTERNAL_H

#include "interpolation/interpolation_gen_config.h"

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
 * @retval "exchanger name" if a non-default exchanger is configured
 * @retval NULL if the default exchanger is used.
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
 * @retval <0 if a orders before b
 * @retval  0 if a and b are considered equal
 * @retval >0 if a orders after b
 */
int yac_interpolation_gen_config_compare(
    struct yac_interpolation_gen_config const * a,
    struct yac_interpolation_gen_config const * b);

/**
 * @brief Get the MPI packing size of an interpolation generation configuration.
 *
 * Computes the number of bytes required to pack a
 * ::yac_interpolation_gen_config structure for MPI communication using
 * ::yac_interpolation_gen_config_pack.
 *
 * The returned size accounts for all structure members, including
 * nested objects such as the
 * ::yac_collection_selection and the optional exchanger name string.
 *
 * @param[in] config Pointer to the configuration structure (must not be NULL)
 * @param[in] comm   MPI communicator used for datatype size computation
 *
 * @return Total number of bytes required to pack the configuration.
 */
size_t yac_interpolation_gen_config_get_pack_size(
  struct yac_interpolation_gen_config const *config, MPI_Comm comm);

/**
 * @brief Pack an interpolation generation configuration into an MPI buffer.
 *
 * @param[in]     config       Pointer to configuration to pack
 *                             (must not be NULL)
 * @param[in,out] buffer       Destination buffer for packed data
 * @param[in]     buffer_size  Size of `buffer` in bytes
 * @param[in,out] position     Current position in the buffer (updated)
 * @param[in]     comm         MPI communicator used for datatype consistency
 */
void yac_interpolation_gen_config_pack(
  struct yac_interpolation_gen_config const * config,
  void * buffer, int buffer_size, int * position, MPI_Comm comm);

/**
 * @brief Unpack an interpolation generation configuration from an MPI buffer.
 *
 * Reconstructs a newly allocated ::yac_interpolation_gen_config structure
 * from a buffer previously filled by ::yac_interpolation_gen_config_pack.
 *
 * @param[in]     buffer        Source buffer containing packed data
 * @param[in]     buffer_size   Size of the packed buffer in bytes
 * @param[in,out] position      Current position in the buffer (updated)
 * @param[in]     comm          MPI communicator used for datatype consistency
 *
 * @return Newly allocated unpacked configuration object.
 */
struct yac_interpolation_gen_config * yac_interpolation_gen_config_unpack(
  void const * buffer, int buffer_size, int * position, MPI_Comm comm);

#endif // YAC_INTERPOLATION_GEN_CONFIG_INTERNAL_H
