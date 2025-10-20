// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COLLECTION_SELECTION_H
#define COLLECTION_SELECTION_H

#include <stddef.h>

/** \addtogroup yac_collection_selection
 *  @{
 */

// YAC PUBLIC HEADER START

struct yac_collection_selection;

/**
 * @brief Create a new collection selection.
 *
 * If `selection_indices` is non-NULL, the routine checks whether the array
 * equals `[0,1,2,…,collection_size−1]`. If so, the selection is treated as
 * contiguous (no copying of indices). Otherwise the `selection_indices` are
 * copied into the new object, and `is_contiguous` is set to 0.
 *
 * @param[in] collection_size   Number of elements in the selection.
 * @param[in] selection_indices Array of indices describing the selection, or
 *                              NULL to indicate contiguous indices
 *                              `0..collection_size-1`.
 *
 * @return Pointer to newly allocated selection object.
 */
struct yac_collection_selection * yac_collection_selection_new(
  size_t collection_size, const size_t * selection_indices);

/**
 * @brief Delete a collection selection object.
 *
 * @param collection_selection The object to free.  If NULL, does nothing.
 */
void yac_collection_selection_delete(
  struct yac_collection_selection * collection_selection);

// YAC PUBLIC HEADER STOP

/** @}*/

#endif // COLLECTION_SELECTION_H
