// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COLLECTION_SELECTION_H
#define COLLECTION_SELECTION_H

#include <stddef.h>

/**
 * @defgroup yac_collection_selection Collection Selection
 * @brief Routines for selecting a subset of indices from a collection.
 *
 * These functions manage selections of indices, allowing for either
 * *contiguous* selections (i.e. the indices 0..N−1) or explicit non-contiguous
 * selections.  Clients can create, copy, delete, and query these.
 *
 * @{
 */

/**
 * @brief Selection of indices from a collection.
 *
 * This struct describes a subset of indices from a collection of a given size.
 * The selection can either be:
 *   - contiguous: indices `0 .. collection_size-1`
 *   - explicit: stored in `selection_indices`
 */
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
 * @brief Make a deep copy of a collection selection.
 *
 * @param[in] collection_selection The selection to copy (must not be NULL).
 *
 * @return Newly allocated copy, or NULL if `collection_selection` is NULL
 *         or memory allocation fails.
 */
struct yac_collection_selection * yac_collection_selection_copy(
  struct yac_collection_selection const * collection_selection);

/**
 * @brief Delete a collection selection object.
 *
 * @param collection_selection The object to free.  If NULL, does nothing.
 */
void yac_collection_selection_delete(
  struct yac_collection_selection * collection_selection);

/**
 * @brief Query whether a selection is contiguous.
 *
 * @param collection_selection The selection to query.
 *
 * @return 1 if contiguous (indices 0..collection_size−1), 0 otherwise (or if
 *         `collection_selection` is NULL).
 */
int yac_collection_selection_is_contiguous(
  struct yac_collection_selection const * collection_selection);

/**
 * @brief Get the size of the collection selection.
 *
 * This function returns the number of elements in the collection
 * described by the given selection object.
 *
 * @param[in] collection_selection pointer to a collection selection object
 *
 * @return size of the collection (number of elements)
 */
size_t yac_collection_selection_get_collection_size(
  struct yac_collection_selection const * collection_selection);

/**
 * @brief Get explicit selection indices if non-contiguous.
 *
 * @param collection_selection The selection to query.
 *
 * @return Pointer to stored indices if non-contiguous; returns NULL if
 *         contiguous or `collection_selection` is NULL.
 */
size_t const * yac_collection_selection_get_indices(
  struct yac_collection_selection const * collection_selection);

/** @} */  /* end of group yac_collection_selection */

#endif // COLLECTION_SELECTION_H
