// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef BLOCK_PARTITION_H
#define BLOCK_PARTITION_H

#include <stddef.h>

/** \file block_partition.h
 *  \brief Distribution of a global element count over contiguous blocks.
 *
 * A block partition cuts the global range <tt>[0,global_count)</tt> into
 * \c num_parts contiguous blocks. The block with the index \c i covers the
 * range <tt>[start(i),start(i+1))</tt> with
 *
 * \code
 * start(i) = (i * global_count) / num_parts   // rounded down
 * \endcode
 *
 * so no block is more than one element larger than any other one, and
 * <tt>start(0)</tt> and <tt>start(num_parts)</tt> are the bounds of the
 * global range. An empty global range yields \c num_parts empty blocks, and
 * more blocks than elements leave the surplus blocks empty.
 *
 * This is the distribution that YAC uses whenever a global range is spread
 * over a number of processes without further constraints, for example the
 * slices of a file that the io processes read or write.
 */

/**
 * \brief Global index of the first element of a block.
 *
 * \param[in] global_count Number of elements of the global range
 * \param[in] num_parts    Number of blocks (has to be > 0)
 * \param[in] part_idx     Index of the block. The number of blocks itself is
 *                         a valid index; it yields \p global_count, which is
 *                         the end of the last block.
 *
 * \return Index of the first element of the block within the global range
 */
size_t yac_block_partition_start(
  size_t global_count, int num_parts, int part_idx);

/**
 * \brief Number of elements of a block.
 *
 * \param[in] global_count Number of elements of the global range
 * \param[in] num_parts    Number of blocks (has to be > 0)
 * \param[in] part_idx     Index of the block (has to be < \p num_parts)
 *
 * \return Number of elements of the block
 */
size_t yac_block_partition_size(
  size_t global_count, int num_parts, int part_idx);

/**
 * \brief Position and size of a block.
 *
 * Convenience routine for the many callers that need both; it is equivalent
 * to \ref yac_block_partition_start and \ref yac_block_partition_size.
 *
 * \param[in]  global_count Number of elements of the global range
 * \param[in]  num_parts    Number of blocks (has to be > 0)
 * \param[in]  part_idx     Index of the block (has to be < \p num_parts)
 * \param[out] start        Index of the first element of the block within
 *                          the global range
 * \param[out] count        Number of elements of the block
 */
void yac_block_partition_range(
  size_t global_count, int num_parts, int part_idx,
  size_t * start, size_t * count);

/**
 * \brief Index of the block that contains a global element.
 *
 * The inverse of \ref yac_block_partition_start: the returned block \c i is
 * the one whose range <tt>[start(i),start(i+1))</tt> contains
 * \p global_idx. Empty blocks are never returned.
 *
 * \param[in] global_count Number of elements of the global range. The
 *                         product with \p num_parts has to fit into a
 *                         \c size_t.
 * \param[in] num_parts    Number of blocks (has to be > 0)
 * \param[in] global_idx   Index of an element within the global range
 *                         (has to be < \p global_count)
 *
 * \return Index of the block that contains the element
 */
int yac_block_partition_owner(
  size_t global_count, int num_parts, size_t global_idx);

#endif // BLOCK_PARTITION_H
