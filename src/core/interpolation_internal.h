// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @file interpolation_internal.h
 * @brief Internal structures for interpolation operators (vtable-based) and
 *        internal basic interpolation definitions.
 *
 * This header defines the internal representation of interpolation
 * operators in YAC. The main structure, ::yac_interpolation_type, acts
 * as an abstract base class with a virtual function table
 * (::yac_interpolation_type_vtable). Each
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

#ifndef INTERPOLATION_INTERNAL_H
#define INTERPOLATION_INTERNAL_H

#include "interpolation.h"

extern double const YAC_FRAC_MASK_UNDEF; //!< Value indicating that fractional
                                         //!< mask behavious

/**
 * @brief Test whether a fractional mask value is explicitly set.
 *
 * Evaluates to nonzero, if the value is either not a normal number
 * (e.g. NaN/Inf) or differs from ::YAC_FRAC_MASK_UNDEF.
 */
#define YAC_FRAC_MASK_VALUE_IS_SET(value) \
  (!isnormal(value) || ((value) != YAC_FRAC_MASK_UNDEF))

/**
 * @brief Test whether a fractional mask value is valid.
 *
 * Evaluates to nonzero if the value is either not a normal number,
 * or is different from both ::YAC_FRAC_MASK_UNDEF and
 * ::YAC_FRAC_MASK_NO_VALUE.
 */
#define YAC_FRAC_MASK_VALUE_IS_VALID(value) \
  (!isnormal(value) || \
   (((value) != YAC_FRAC_MASK_UNDEF) && ((value) != YAC_FRAC_MASK_NO_VALUE)))

/** @brief Status returned by test routines. */
enum YAC_INTERP_TEST_STATUS {
  YAC_INTERP_INCOMPLETE = 0, //!< Operation still in progress.
  YAC_INTERP_COMPLETE   = 1, //!< No ongoing operation.
};

/**
 * @brief Return the collection selection associated with an interpolation.
 *
 * The returned pointer is owned by the interpolation object; the caller
 * must not free it. If `interp` is NULL the function returns NULL.
 *
 * @param[in] interp Pointer to interpolation object (may be NULL).
 * @return Pointer to the collection selection (const), or NULL.
 */
struct yac_collection_selection const *
yac_interpolation_get_collection_selection(
  struct yac_interpolation const * interp);

struct yac_interpolation_type;

/**
 * @brief Virtual function table for an interpolation operator.
 *
 * Each concrete interpolation operator provides implementations for
 * these functions. They define the operator's behavior for execution,
 * put/get phases, and object management.
 */
struct yac_interpolation_type_vtable {

  /** Return nonzero if the current process holds source data. */
  int (*is_source)(struct yac_interpolation_type * interp);

  /** Return nonzero if the current process holds target data. */
  int (*is_target)(struct yac_interpolation_type * interp);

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
  void (*execute)(struct yac_interpolation_type * interp,
                  double *** src_fields, double *** src_frac_masks,
                  double ** tgt_field, double frac_mask_fallback_value,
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
  void (*execute_put)(struct yac_interpolation_type * interp,
                      double *** src_fields, double *** src_frac_masks,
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
  void (*execute_get)(struct yac_interpolation_type * interp,
                      double ** tgt_field, double frac_mask_fallback_value,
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
  void (*execute_get_async)(struct yac_interpolation_type * interp,
                            double ** tgt_field, double frac_mask_fallback_value,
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
  enum YAC_INTERP_TEST_STATUS (*execute_put_test)
    (struct yac_interpolation_type * interp);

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
  enum YAC_INTERP_TEST_STATUS (*execute_get_test)
    (struct yac_interpolation_type * interp);

  /**
   * @brief Wait for all pending put/get operations to finish.
   *
   * This function blocks until any outstanding asynchronous put and get phases
   * associated with the interpolation object have completed.
   * It ensures the target fields are safe to access.
   *
   * @param[in] interp Interpolation object.
   */
  void (*execute_wait)(struct yac_interpolation_type * interp);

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
  struct yac_interpolation_type * (*copy)(
    struct yac_interpolation_type * interp);

  /**
   * @brief Delete the interpolation operator and free resources.
   *
   * This function releases all memory and handles associated with the
   * interpolation object. After calling this function, the object must
   * no longer be used.
   *
   * @param[in] interp Interpolation object to delete.
   */
  void (*delete)(struct yac_interpolation_type * interp);
};

/**
 * @brief Abstract interpolation operator type.
 *
 * Acts as a base class for all concrete interpolation operators.
 * Polymorphic behavior is provided via the vtable.
 */
struct yac_interpolation_type {
  /** Pointer to the operator's virtual function table. */
  struct yac_interpolation_type_vtable const * const vtable;
};

#endif // INTERPOLATION_INTERNAL_H
