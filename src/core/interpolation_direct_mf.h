// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause


/**
 * @file interpolation_direct_mf.h
 * @brief Multi-field direct redistribution operator in YAC.
 *
 * This header defines the constructor for a multi-field direct
 * interpolation operator. It copies data from multiple source fields directly
 * to target fields using the provided yaxt redistribution handles,
 * without applying weights or transformations.
 */

#ifndef INTERPOLATION_DIRECT_MF_H
#define INTERPOLATION_DIRECT_MF_H

#include "interpolation_internal.h"

/**
 * @brief Create a direct redistribution operator for multiple source fields.
 * @ingroup yac_interpolation_operators
 *
 * Each source field in @p redists is redistributed to the corresponding
 * target field. This is equivalent to multiple single-field direct
 * redistributions applied in sequence.
 *
 * @param[in] collection_size Number of field collections handled.
 * @param[in] redists         Array of redistribution handles, one per
 *                            source field.
 * @param[in] num_src_fields  Number of source fields (length of @p redists).
 *
 * @return Newly allocated interpolation operator of type "direct_mf".
 */
struct yac_interpolation_type * yac_interpolation_direct_mf_new(
  size_t collection_size, Xt_redist * redists, size_t num_src_fields);

#endif // INTERPOLATION_DIRECT_MF_H
