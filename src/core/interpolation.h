// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @file interpolation.h
 * @brief Public interface for interpolation execution in YAC.
 *
 * This header provides the API for building, composing, and executing
 * distributed interpolation operators. Interpolation
 * objects encapsulate both numerical operators (fixed values, direct
 * redistribution, sums, weighted sums) and the communication patterns
 * required to apply them in parallel across MPI processes.
 *
 * An interpolation object may consist of multiple operators that are
 * applied in sequence. At runtime, users can put source fields into the
 * interpolation, optionally provide fractional masks, and obtain the
 * interpolated results on the target fields.
 *
 * The API supports both synchronous and asynchronous execution, as well
 * as source- and target-side accumulation strategies.
 */

#ifndef INTERPOLATION_H
#define INTERPOLATION_H

// YAC PUBLIC HEADER START

#include <yaxt.h>
#include <math.h>

extern double const YAC_FRAC_MASK_NO_VALUE; //!< Value used to indicate that not
                                            //!< fractional masking is to be use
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

struct yac_interpolation;
struct yac_collection_selection;

/**
 * @brief Create a new interpolation object.
 *
 * This constructor initializes a new interpolation structure operating on
 * the provided source collection selection. The target field space is
 * assumed to be contiguous with a collection size equal to the number of
 * selected source collections.
 *
 * @param[in] collection_selection     Selection of field collections to which this
 *                                     interpolation applies. Must not be NULL.
 * @param[in] frac_mask_fallback_value Value to be assigned to target points whose
 *                                     sum of fractional mask values of all
 *                                     contributing source points is zero.\n
 *                                     If the value ::YAC_FRAC_MASK_NO_VALUE is
 *                                     provided, fractional masking is deactivated
 *                                     for this interpolation object.
 * @param[in] scale_factor             Scaling factor applied to all interpolated
 *                                     target points (except those receiving a
 *                                     fixed value).
 * @param[in] scale_summand            Scaling summand added to all interpolated
 *                                     target points (except those receiving a
 *                                     fixed value).
 *
 * @return Newly allocated interpolation object.
 *
 * @remarks
 *   - The `collection_selection` applies exclusively to the **source** side.
 *   - The **target** side always assumes a contiguous field collection layout,
 *     with size equal to
 *     `yac_collection_selection_get_size(collection_selection)`.
 */
struct yac_interpolation * yac_interpolation_new(
  struct yac_collection_selection const * collection_selection,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);

/**
 * @brief Increase the reference count of an interpolation.
 *
 * @param[in,out] interpolation Interpolation object.
 */
void yac_interpolation_inc_ref_count(struct yac_interpolation * interpolation);

/**
 * @brief Query whether interpolation uses fractional masks.
 *
 * @param[in] interpolation Interpolation object.
 * @return Nonzero if fractional masking is enabled, 0 otherwise.
 */
int yac_interpolation_with_frac_mask(
  struct yac_interpolation * interpolation);

/**
 * @brief Add a fixed-value operator to an interpolation.
 *
 * @param[in,out] interp Interpolation object.
 * @param[in] value      Fixed value to assign.
 * @param[in] count      Number of target positions to assign.
 * @param[in] pos        Array of target indices of length @p count.
 */
void yac_interpolation_add_fixed(
  struct yac_interpolation * interp, double value, size_t count, size_t * pos);


/**
 * @brief Add a direct redistribution operator.
 *
 * @param[in,out] interp Interpolation object.
 * @param[in] redist     Redistribution handle from yaxt.
 */
void yac_interpolation_add_direct(
  struct yac_interpolation * interp, Xt_redist redist);

/**
 * @brief Add a direct redistribution operator for multiple source fields.
 *
 * @param[in,out] interp         Interpolation object.
 * @param[in]     redists        Array of redistribution handles
 *                               (length = num_src_fields).
 * @param[in]     num_src_fields Number of source fields to redistribute.
 */
void yac_interpolation_add_direct_mf(
  struct yac_interpolation * interp, Xt_redist * redists, size_t num_src_fields);

/**
 * @brief Add a sum operator where accumulation occurs on source processes.
 *
 * @param[in,out] interp           Interpolation object.
 * @param[in]     halo_redists     Redistribution handles for halo exchanges.
 * @param[in]     tgt_count        Number of target points.
 * @param[in]     num_src_per_tgt  Array giving number of source points per
 *                                 target.
 * @param[in]     src_field_idx    Array of source field indices.
 * @param[in]     src_idx          Array of source local indices.
 * @param[in]     num_src_fields   Number of source fields.
 * @param[in]     result_redist    Redistribution handle for final results.
 */
void yac_interpolation_add_sum_at_src(
  struct yac_interpolation * interp, Xt_redist * halo_redists,
  size_t tgt_count, size_t * num_src_per_tgt,
  size_t * src_field_idx, size_t * src_idx,
  size_t num_src_fields, Xt_redist result_redist);

/**
 * @brief Add a sum operator where accumulation occurs on target processes.
 *
 * @param[in,out] interp           Interpolation object.
 * @param[in]     src_redists      Redistribution handles for source fields.
 * @param[in]     tgt_pos          Target positions.
 * @param[in]     tgt_count        Number of target points.
 * @param[in]     num_src_per_tgt  Array giving number of source points per
 *                                 target.
 * @param[in]     src_field_idx    Array of source field indices.
 * @param[in]     src_idx          Array of source local indices.
 * @param[in]     num_src_fields   Number of source fields.
 */
void yac_interpolation_add_sum_at_tgt(
  struct yac_interpolation * interp, Xt_redist * src_redists,
  size_t * tgt_pos, size_t tgt_count, size_t * num_src_per_tgt,
  size_t * src_field_idx, size_t * src_idx,
  size_t num_src_fields);


/**
 * @brief Add a weighted sum operator (distributed matrix-vector product), which
 *        computes the productes at the source processes.
 *
 * @param[in,out] interp           Interpolation object.
 * @param[in]     halo_redists     Redistribution handles for halo exchanges.
 * @param[in]     tgt_count        Number of target points.
 * @param[in]     num_src_per_tgt  Array giving number of source points per target.
 * @param[in]     weights          Array of interpolation weights.
 * @param[in]     src_field_idx    Array of source field indices.
 * @param[in]     src_idx          Array of source local indices.
 * @param[in]     num_src_fields   Number of source fields.
 * @param[in]     result_redist    Redistribution handle for final results.
 */
void yac_interpolation_add_weight_sum_mvp_at_src(
  struct yac_interpolation * interp, Xt_redist * halo_redists,
  size_t tgt_count, size_t * num_src_per_tgt, double * weights,
  size_t * src_field_idx, size_t * src_idx,
  size_t num_src_fields, Xt_redist result_redist);


/**
 * @brief Add a weighted sum operator (distributed matrix-vector product), which
 *        computes the product at the target processes.
 *
 * @param[in,out] interp           Interpolation object.
 * @param[in]     src_redists      Redistribution handles for source fields.
 * @param[in]     tgt_pos          Target positions.
 * @param[in]     tgt_count        Number of target points.
 * @param[in]     num_src_per_tgt  Array giving number of source points per target.
 * @param[in]     weights          Array of interpolation weights.
 * @param[in]     src_field_idx    Array of source field indices.
 * @param[in]     src_idx          Array of source local indices.
 * @param[in]     num_src_fields   Number of source fields.
 */
void yac_interpolation_add_weight_sum_mvp_at_tgt(
  struct yac_interpolation * interp, Xt_redist * src_redists,
  size_t * tgt_pos, size_t tgt_count, size_t * num_src_per_tgt,
  double * weights, size_t * src_field_idx, size_t * src_idx,
  size_t num_src_fields);

/**
 * @brief Create a deep copy of an interpolation object.
 *
 * @param[in] interp Interpolation object to copy.
 * @return Newly allocated copy of the interpolation object.
 */
struct yac_interpolation * yac_interpolation_copy(
  struct yac_interpolation * interp);

/**
 * @brief Execute interpolation synchronously and write results to the target field.
 *
 * @param[in]  interp     Interpolation object.
 * @param[in]  src_fields Source field data\n
 *                        dimensions: [collection_idx][field_idx][local_idx]
 * @param[out] tgt_field  Target field data\n
 *                        dimensions: [collection_idx][local_idx]
 */
void yac_interpolation_execute(
  struct yac_interpolation * interp, double *** src_fields,
  double ** tgt_field);


/**
 * @brief Execute interpolation with fractional masks and write results to the target field.
 *
 * @param[in]  interp          Interpolation object.
 * @param[in]  src_fields      Source field data\n
 *                             dimensions: [collection_idx][field_idx][local_idx]
 * @param[in]  src_frac_masks  Fractional mask values\n
 *                             dimensions: [collection_idx][field_idx][local_idx]
 * @param[out] tgt_field       Target field data\n
 *                             dimensions: [collection_idx][local_idx]
 */
void yac_interpolation_execute_frac(
  struct yac_interpolation * interp, double *** src_fields,
  double *** src_frac_masks, double ** tgt_field);

/**
 * @brief Provide source field data and start asynchronous execution of
 *        interpolation (put phase).
 *
 * @param[in] interp     Interpolation object.
 * @param[in] src_fields Source field data\n
 *                       dimensions: [collection_idx][field_idx][local_idx]
 */
void yac_interpolation_execute_put(
  struct yac_interpolation * interp, double *** src_fields);

/**
 * @brief Provide source field data with fractional masks and start asynchronous
 *        execution of interpolation (put phase).
 *
 * @param[in] interp          Interpolation object.
 * @param[in] src_fields      Source field data\n
 *                             dimensions: [collection_idx][field_idx][local_idx]
 * @param[in] src_frac_masks  Fractional mask values\n
 *                             dimensions: [collection_idx][field_idx][local_idx]
 */
void yac_interpolation_execute_put_frac(
  struct yac_interpolation * interp, double *** src_fields,
  double *** src_frac_masks);

/**
 * @brief Complete interpolation and write results to the target field (get phase).
 *
 * @param[in]  interp     Interpolation object.
 * @param[out] tgt_field  Target field data\n
 *                        dimensions: [collection_idx][local_idx]
 */
void yac_interpolation_execute_get(
  struct yac_interpolation * interp, double ** tgt_field);

/**
 * @brief Complete interpolation asynchronously and write results to the target
 *        field (get phase).
 *
 * @param[in]  interp     Interpolation object.
 * @param[out] tgt_field  Target field data\n
 *                        dimensions: [collection_idx][local_idx]
 * @remark \ref yac_interpolation_execute_wait has to be called to ensure
 *         finalisation of asynchronous execution.
 */
void yac_interpolation_execute_get_async(
  struct yac_interpolation * interp, double ** tgt_field);

/**
 * @brief Test whether the asynchronous put phase has completed.
 *
 * @param[in] interp Interpolation object.
 * @return Nonzero if the put phase has completed, 0 otherwise.
 */
int yac_interpolation_execute_put_test(struct yac_interpolation * interp);

/**
 * @brief Test whether the asynchronous get phase has completed.
 *
 * @param[in] interp Interpolation object.
 * @return Nonzero if the get phase has completed, 0 otherwise.
 */
int yac_interpolation_execute_get_test(struct yac_interpolation * interp);

/**
 * @brief Wait for completion of pending asynchronous interpolation operations.
 *
 * This routine blocks until all outstanding put/get operations
 * associated with @p interp have finished.
 *
 * @param[in] interp Interpolation object.
 */
void yac_interpolation_execute_wait(struct yac_interpolation * interp);

/**
 * @brief Free an interpolation object and release all resources.
 *
 * @param[in] interp Interpolation object to delete (NULL is safe).
 */
void yac_interpolation_delete(struct yac_interpolation * interp);

// YAC PUBLIC HEADER STOP

#endif // INTERPOLATION_H
