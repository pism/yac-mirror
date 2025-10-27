// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @file interp_operator_direct_mf.h
 * @brief Multi-field direct redistribution operator in YAC.
 *
 * This header defines the constructor for a multi-field direct
 * interpolation operator. It copies data from multiple source fields directly
 * to target fields using the provided yaxt redistribution handles,
 * without applying weights or transformations.
 */

#ifndef INTERP_OPERATOR_DIRECT_MF_H
#define INTERP_OPERATOR_DIRECT_MF_H

#include <yaxt.h>

#include "interp_operator.h"
#include "collection_selection.h"

/**
 * @brief Create a direct redistribution operator for multiple source fields.
 * @ingroup yac_interpolation_operators
 *
 * Each source field in @p redists is redistributed to the corresponding
 * target field. This is equivalent to multiple single-field direct
 * redistributions applied in sequence.
 *
 * @param[in] collection_selection Selection of field collections to
 *                                 which this operator applies.
 * @param[in] redists              Array of redistribution handles, one per
 *                                 source field.
 * @param[in] num_src_fields       Number of source fields (length of @p redists).
 *
 * @return Newly allocated interpolation operator of type "direct_mf".
 */
struct yac_interp_operator * yac_interp_operator_direct_mf_new(
  struct yac_collection_selection const * collection_selection,
  Xt_redist * redists, size_t num_src_fields);

#endif // INTERP_OPERATOR_DIRECT_MF_H
