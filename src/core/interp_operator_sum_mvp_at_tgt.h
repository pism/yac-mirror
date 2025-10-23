// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause


/**
 * @file interp_operator_sum_mvp_at_tgt.h
 * @brief Weighted/unweighted sum operator at target in YAC.
 *
 * This header defines the constructor for a target-side sum operator,
 * expressed as a distributed matrix–vector product (MVP). Each target
 * point is computed as the weighted sum of a number of source points.
 * If the argument @p weights is NULL, the operator performs a simple
 * unweighted sum instead.
 */

#ifndef INTERP_OPERATOR_SUM_MVP_AT_TGT_H
#define INTERP_OPERATOR_SUM_MVP_AT_TGT_H

#include <yaxt.h>

#include "interp_operator.h"
#include "collection_selection.h"

/**
 * @brief Create a sum (weighted or unweighted) interpolation operator
 *        computed on the target processes.
 * @ingroup yac_interpolation_operators
 *
 * Source contributions are first redistributed to the target ranks,
 * where the weighted (or unweighted) sum for each target point is
 * performed locally.
 *
 * @param[in] collection_selection Selection of field collections to
 *                                 which this operator applies.
 * @param[in] src_redists          Redistribution handles for source fields.
 * @param[in] tgt_pos              Array of target indices (length =
 *                                 @p tgt_count).
 * @param[in] tgt_count            Number of target points.
 * @param[in] num_src_per_tgt      Array giving number of source points per
 *                                 target (length = @p tgt_count).
 * @param[in] weights              Interpolation weights array, or NULL for
 *                                 unweighted sum.
 * @param[in] src_field_idx        Array of source field indices for each
 *                                 source contribution.
 * @param[in] src_idx              Array of source local indices for each
 *                                 source contribution.
 * @param[in] num_src_fields       Number of source fields.
 * @param[in] with_frac_mask       Nonzero to enable fractional mask support.
 *
 * @return Newly allocated interpolation operator of type
 *         "sum_mvp_at_tgt".
 */
struct yac_interp_operator * yac_interp_operator_sum_mvp_at_tgt_new(
  struct yac_collection_selection const * collection_selection,
  Xt_redist * src_redists, size_t * tgt_pos, size_t tgt_count,
  size_t * num_src_per_tgt, double * weights, size_t * src_field_idx,
  size_t * src_idx, size_t num_src_fields, int with_frac_mask);

#endif // INTERP_OPERATOR_SUM_MVP_AT_TGT_H
