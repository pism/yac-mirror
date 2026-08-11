// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_INTERP_OPERATOR_H
#define YAC_INTERP_OPERATOR_H

#include <stddef.h>

/**
 * @file interp_operator.h
 * @brief Internal structures for interpolation operators (vtable-based).
 *
 * This header defines the internal representation of interpolation
 * operators in YAC. The main structure, ::yac_interp_operator, acts
 * as an abstract base class with a virtual function table
 * (::yac_interp_operator_vtable). Each
 * \ref yac_interpolation_operators "interpolation operator constructor"
 * returns a concrete instance of this type.
 *
 * The vtable provides polymorphic behavior for:
 * - Determining source/target participation
 * - Executing interpolation (synchronous/asynchronous)
 * - Managing put/get phases
 * - Copying and deleting the operator
 *
 * Users generally interact with interpolation operators via the public
 * API in interpolation.h. This header is mainly used internally by
 * the library.
 */

/**
 * @defgroup yac_interpolation_operators Interpolation Operators
 * @brief Collection of constructors for interpolation operators .
 *
 * This group contains all public interpolation operator constructors
 * that can be used to create interpolation objects for distributed
 * data remapping. Operators include:
 *
 * - Fixed-value interpolation (@ref yac_interp_operator_fixed_new)
 * - Direct redistribution (@ref yac_interp_operator_direct_new)
 * - Multi-field direct redistribution (@ref yac_interp_operator_direct_mf_new)
 * - Sum/MVP at source (@ref yac_interp_operator_sum_mvp_at_src_new)
 * - Sum/MVP at target (@ref yac_interp_operator_sum_mvp_at_tgt_new)
 *
 * These operators can be combined to build complex interpolation
 * objects, which can then be executed with
 * ::yac_interpolation_execute or its variants.
 */

enum YAC_INTERP_TEST_STATUS {
  YAC_INTERP_INCOMPLETE = 0,
  YAC_INTERP_COMPLETE   = 1,
};

struct yac_interp_operator;

/**
 * @brief Checks if the current process holds source data for the interpolation
 *        operator.
 *
 * This function determines whether the calling process is responsible for
 * providing source data in the context of the given interpolation operator.
 *
 * @param interp Pointer to the interpolation operator structure.
 * @retval Nonzero if the current process holds source data
 * @retval Zero otherwise.
 */
int yac_interp_operator_is_source(struct yac_interp_operator *interp);

/**
 * @brief Checks if the current process holds target data for the
 *        interpolation operator.
 *
 * This function determines whether the calling process is responsible for
 * receiving or processing target data in the context of the given interpolation
 * operator.
 *
 * @param interp Pointer to the interpolation operator structure.
 * @retval Nonzero if the current process holds target data
 * @retval Zero otherwise.
 */
int yac_interp_operator_is_target(struct yac_interp_operator *interp);

/**
 * Execute interpolation synchronously and write results to target fields.
 *
 * @param[in,out] interp                   Interpolation object.
 * @param[in]     src_fields               Source field data.\n
 *                                         dimensions: [collection_idx][field_idx][local_idx]
 * @param[in]     src_frac_masks           Fractional mask data.\n
 *                                         dimensions: [collection_idx][field_idx][local_idx]
 * @param[in,out] tgt_field                Target field data.\n
 *                                         dimensions: [collection_idx][local_idx]
 * @param[in]     frac_mask_fallback_value Value for targets for which the sum of
 *                                         fractional mask value of associated
 *                                         source points is zero.
 * @param[in]     scale_factor             Scaling factor for interpolated targets.
 * @param[in]     scale_summand            Summand added to interpolated targets.
 */
void yac_interp_operator_execute(
  struct yac_interp_operator *interp,
  double ***src_fields, double ***src_frac_masks,
  double **tgt_field, double frac_mask_fallback_value,
  double scale_factor, double scale_summand);

 /**
  * Execute the put phase asynchronously.
  *
  * @param[in,out] interp                Interpolation object.
  * @param[in]     src_fields            Source field data.\n
  *                                      dimensions: [collection_idx][field_idx][local_idx].
  * @param[in]     src_frac_masks        Fractional mask data.\n
  *                                      dimensions: [collection_idx][field_idx][local_idx].
  * @param[in]     is_target             Nonzero if process holds target data.
  * @param[in]     frac_mask_fallback_value Fallback value for fractional masks.
  * @param[in]     scale_factor          Scaling factor for interpolated targets.
  * @param[in]     scale_summand         Summand added to interpolated targets.
  */
void yac_interp_operator_execute_put(
  struct yac_interp_operator *interp,
  double ***src_fields, double ***src_frac_masks,
  int is_target, double frac_mask_fallback_value,
  double scale_factor, double scale_summand);

/**
 * Complete the get phase synchronously and write results to target fields.
 *
 * @param[in,out] interp                Interpolation object.
 * @param[out]    tgt_field             Target field data.\n
 *                                      dimensions: [collection_idx][local_idx]
 * @param[in]     frac_mask_fallback_value Fallback value for fractional masks.
 * @param[in]     scale_factor          Scaling factor for interpolated targets.
 * @param[in]     scale_summand         Summand added to interpolated targets.
 */
void yac_interp_operator_execute_get(
  struct yac_interp_operator *interp,
  double **tgt_field, double frac_mask_fallback_value,
  double scale_factor, double scale_summand);

/** Execute get phase asynchronously.
 *
 * @param[in,out] interp                Interpolation object.
 * @param[out]    tgt_field             Target field data.\n
 *                                      dimensions: [collection_idx][local_idx]
 * @param[in]     frac_mask_fallback_value Fallback value for fractional masks.
 * @param[in]     scale_factor          Scaling factor for interpolated targets.
 * @param[in]     scale_summand         Summand added to interpolated targets.
 */
void yac_interp_operator_execute_get_async(
  struct yac_interp_operator *interp,
  double **tgt_field, double frac_mask_fallback_value,
  double scale_factor, double scale_summand);

/**
 * @brief Test whether the put phase has completed.
 *
 * This function returns the current status of the asynchronous put phase.
 * It does not block; the caller can use it to poll completion before calling
 * ::execute_get or ::execute_wait.
 *
 * @param[in] interp Interpolation object.
 * @return ::YAC_INTERP_COMPLETE if no open put operation is in
 *         progress, ::YAC_INTERP_INCOMPLETE otherwise.
 */
enum YAC_INTERP_TEST_STATUS yac_interp_operator_execute_put_test(
  struct yac_interp_operator *interp);

/**
 * @brief Test whether the get phase has completed.
 *
 * This function returns the current status of the asynchronous get phase.
 * It does not block; the caller can use it to poll completion before calling
 * ::execute_wait or accessing the target data.
 *
 * @param[in] interp Interpolation object.
 * @return ::YAC_INTERP_COMPLETE if no open get operation is in
 *         progress, ::YAC_INTERP_INCOMPLETE otherwise.
 */
enum YAC_INTERP_TEST_STATUS yac_interp_operator_execute_get_test(
  struct yac_interp_operator *interp);

/**
 * @brief Wait for all pending put/get operations to finish.
 *
 * This function blocks until any outstanding asynchronous put and get phases
 * associated with the interpolation object have completed.
 * It ensures the target fields are safe to access.
 *
 * @param[in] interp Interpolation object.
 */
void yac_interp_operator_execute_wait(
  struct yac_interp_operator *interp);

/**
 * @brief Create a deep copy of the interpolation operator.
 *
 * This function produces a new interpolation object with the same internal
 * state as @p interp. The returned object can be modified or executed
 * independently.
 *
 * @param[in] interp Interpolation object to copy.
 * @return Newly allocated deep copy of the interpolation object.
 */
struct yac_interp_operator *yac_interp_operator_copy(
  struct yac_interp_operator *interp);

/**
 * @brief Delete the interpolation operator and free resources.
 *
 * This function releases all memory and handles associated with the
 * interpolation object. After calling this function, the object must
 * no longer be used.
 *
 * @param[in] interp Interpolation object to delete.
 */
void yac_interp_operator_delete(struct yac_interp_operator *interp);

#endif // YAC_INTERP_OPERATOR_H
