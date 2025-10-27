// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @file interp_operator_fixed.h
 * @brief Fixed-value interpolation operator in YAC.
 *
 * This header defines the constructor for a fixed-value interpolation
 * operator. Such an operator assigns a constant value to a given set
 * of target points, regardless of any source fields. It is typically
 * used as a fallback values for target points, for which interpolation
 * weight computation failed.
 */

#ifndef INTERP_OPERATOR_FIXED_H
#define INTERP_OPERATOR_FIXED_H

#include "interp_operator.h"
#include "collection_selection.h"

/**
 * @brief Create a fixed-value interpolation operator.
 * @ingroup yac_interpolation_operators
 *
 * This operator sets all selected target points to the constant
 * value specified by @p value.
 *
 * @param[in] collection_selection Selection of field collections to
 *                                 which this operator applies.
 * @param[in] value                Fixed value to assign.
 * @param[in] count                Number of target positions.
 * @param[in] pos                  Array of target indices of length
 *                                 @p count.
 *
 * @return Newly allocated interpolation operator of type "fixed".
 */
struct yac_interp_operator * yac_interp_operator_fixed_new(
  struct yac_collection_selection const * collection_selection,
  double value, size_t count, size_t const * pos);

#endif // INTERP_OPERATOR_FIXED_H
