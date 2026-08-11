// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COLLECTION_SELECTION_INTERNAL_H
#define COLLECTION_SELECTION_INTERNAL_H

#include "collection_selection.h"
#include "yac_mpi_internal.h"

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

/**
 * @brief Make a deep copy of a collection selection.
 *
 * @param[in] collection_selection The selection to copy (must not be NULL).
 *
 * @retval "deep copy" of the given selection, newly allocated
 * @retval NULL if `collection_selection` is NULL or memory allocation fails
 */
struct yac_collection_selection * yac_collection_selection_copy(
  struct yac_collection_selection const * collection_selection);

/**
 * @brief Query whether a selection is contiguous.
 *
 * @param collection_selection The selection to query.
 *
 * @retval Nonzero if contiguous (indices 0..collection_size−1) or if
 *         `collection_selection` is NULL
 * @retval Zero otherwise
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
 * @retval "selection indices" if the selection is non-contiguous
 * @retval NULL if contiguous or if `collection_selection` is NULL
 */
size_t const * yac_collection_selection_get_indices(
  struct yac_collection_selection const * collection_selection);

/**
 * @brief Get the maximum index of a collection selection.
 *
 * This function returns the largest index contained in the given collection
 * selection.
 *
 * - For a **contiguous** selection, the indices are assumed to be
 *   `0 .. collection_size−1`, and the returned value is therefore
 *   `collection_size−1` (or `0` if the selection is empty).
 * - For a **non-contiguous** selection, the function scans the stored
 *   selection indices and returns the maximum value.
 *
 * If `collection_selection` is `NULL` or if it contains zero elements,
 * the function returns `0`.
 *
 * @param[in] collection_selection Pointer to a collection selection object,
 *                                 or `NULL`.
 *
 * @return The maximum index of the selection, or `0` if the selection is
 *         `NULL` or empty.
 */
size_t yac_collection_selection_get_max_index(
    struct yac_collection_selection const *collection_selection);

/**
 * @brief Compare two collection selections.
 *
 * Compares two ::yac_collection_selection objects and returns an integer
 * describing their relative order.
 *
 * Rules:
 *  - `0` if both selections are equivalent or both are NULL
 *  - `<0` if `a` is considered less than `b`
 *  - `>0` if `a` is considered greater than `b`
 *
 * The comparison follows these criteria in order:
 *  1. NULL handling: a NULL selection is less than a non-NULL one.
 *  2. Collection size: smaller size is less.
 *  3. Contiguity: contiguous selections are greater than non-contiguous ones.
 *  4. Lexicographic index comparison for non-contiguous selections.
 *
 * Contiguous selections and explicitly contiguous ones
 * (e.g., `{0,1,2,...}`) are considered equal.
 *
 * Property:
 *   compare(a, b) == -compare(b, a)
 *
 * @param[in] a  First collection selection (may be NULL)
 * @param[in] b  Second collection selection (may be NULL)
 * @retval <0 if a orders before b
 * @retval  0 if a and b are considered equal
 * @retval >0 if a orders after b
 */
int yac_collection_selection_compare(
    struct yac_collection_selection const * a,
    struct yac_collection_selection const * b);

/**
 * @brief Compute the MPI pack size of a collection selection.
 *
 * This function determines the number of bytes required to pack a
 * ::yac_collection_selection object using MPI_Pack.
 *
 * If `sel` is `NULL`, the function behaves as if an empty contiguous
 * selection was provided.
 *
 * @param[in] sel   Pointer to the collection selection, or `NULL` for
 *                  empty contiguous.
 * @param[in] comm  MPI communicator used to determine packing sizes.
 *
 * @return Number of bytes required for packing the given selection.
 */
size_t yac_collection_selection_get_pack_size(
  struct yac_collection_selection const * sel, MPI_Comm comm);

/**
 * @brief Pack a collection selection into a contiguous MPI buffer.
 *
 * This function serializes a ::yac_collection_selection object into a
 * user-provided buffer using MPI_Pack. The resulting data can be transmitted
 * (e.g., via MPI) and later reconstructed using
 * ::yac_collection_selection_unpack.
 *
 * The packed order matches that of ::yac_collection_selection_get_pack_size.
 * If `sel` is `NULL`, an empty contiguous selection is packed.
 *
 * @param[in]  sel          Pointer to the selection to pack (may be NULL).
 * @param[out] buffer       Destination buffer for the packed data.
 * @param[in]  buffer_size  Total size of the buffer in bytes.
 * @param[in,out] position  Current position within the buffer; updated after
 *                          packing.
 * @param[in]  comm         MPI communicator for the packing operation.
 */
void yac_collection_selection_pack(
  struct yac_collection_selection const * sel,
  void * buffer, int buffer_size, int * position, MPI_Comm comm);

/**
 * @brief Unpack a collection selection from a contiguous MPI buffer.
 *
 * This function reconstructs a ::yac_collection_selection object previously
 * serialized using ::yac_collection_selection_pack.
 *
 * The resulting object is heap-allocated and must be released via
 * ::yac_collection_selection_delete.
 *
 * The function safely handles empty or contiguous selections. If the packed
 * representation corresponds to a zero-sized selection, the returned pointer
 * may be `NULL`.
 *
 * @param[in] buffer       Buffer containing packed data.
 * @param[in] buffer_size  Total size of the buffer in bytes.
 * @param[in,out] position Current position within the buffer; updated after
 *                         unpacking.
 * @param[in] comm         MPI communicator for the unpacking operation.
 *
 * @retval "collection selection" newly allocated from the packed data
 * @retval NULL if unpacked selection is empty
 */
struct yac_collection_selection * yac_collection_selection_unpack(
  void const * buffer, int buffer_size, int * position, MPI_Comm comm);

/** @} */  /* end of group yac_collection_selection */

#endif // COLLECTION_SELECTION_INTERNAL_H
