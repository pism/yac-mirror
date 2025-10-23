// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @file interp_operator_sum_mvp_at_src.h
 * @brief Weighted/unweighted sum operator at source in YAC.
 *
 * This header defines the constructor for a source-side sum operator,
 * expressed as a distributed matrix–vector product (MVP). Each target
 * point is computed as the weighted sum of a number of source points.
 * If the argument @p weights is NULL, the operator performs a simple
 * unweighted sum instead.
 */

#ifndef INTERP_OPERATOR_SUM_MVP_AT_SRC_H
#define INTERP_OPERATOR_SUM_MVP_AT_SRC_H

#include <yaxt.h>

#include "interp_operator.h"
#include "collection_selection.h"

/**
 * @brief Create a sum (weighted or unweighted) interpolation operator
 *        computed on the source processes.
 * @ingroup yac_interpolation_operators
 *
 * Source contributions are accumulated locally on the source ranks.
 * Halo exchanges are applied where necessary, and results are then
 * redistributed to the target ranks.
 *
 * @param[in] collection_selection Selection of field collections to
 *                                 which this operator applies.
 * @param[in] halo_redists         Redistribution handles for halo exchanges.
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
 * @param[in] result_redist        Redistribution handle for the accumulated
 *                                 results.
 * @param[in] with_frac_mask       Nonzero to enable fractional mask support.
 *
 * @return Newly allocated interpolation operator of type
 *         "sum_mvp_at_src".
 */
struct yac_interp_operator * yac_interp_operator_sum_mvp_at_src_new(
  struct yac_collection_selection const * collection_selection,
  Xt_redist * halo_redists, size_t tgt_count, size_t * num_src_per_tgt,
  double * weights, size_t * src_field_idx, size_t * src_idx,
  size_t num_src_fields, Xt_redist result_redist, int with_frac_mask);

#endif // INTERP_OPERATOR_SUM_MVP_AT_SRC_H
