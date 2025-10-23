// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause


/**
 * @file interp_operator_direct.h
 * @brief Direct redistribution operator in YAC.
 *
 * This header defines the constructor for a direct interpolation
 * operator. Such an operator directly redistributes source field
 * values to target locations according to a yaxt redistribution
 * descriptor, without applying weights or transformations.
 */

#ifndef INTERP_OPERATOR_DIRECT_H
#define INTERP_OPERATOR_DIRECT_H

#include <yaxt.h>

#include "interp_operator.h"
#include "collection_selection.h"

/**
 * @brief Create a direct redistribution interpolation operator.
 * @ingroup yac_interpolation_operators
 *
 * The operator applies the yaxt redistribution @p redist to move data
 * from source to target points. This is the simplest form of
 * interpolation, essentially performing a reindexing or copy between
 * fields.
 *
 * @param[in] collection_selection Selection of field collections to
 *                                 which this operator applies.
 * @param[in] redist               Redistribution handle from yaxt.
 *
 * @return Newly allocated interpolation operator of type "direct".
 */
struct yac_interp_operator * yac_interp_operator_direct_new(
  struct yac_collection_selection const * collection_selection,
  Xt_redist redist);

#endif // INTERP_OPERATOR_DIRECT_H
