// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stddef.h>
#include <stdint.h>

#include "block_partition.h"
#include "yac_assert.h"

size_t yac_block_partition_start(
  size_t global_count, int num_parts, int part_idx) {

  YAC_ASSERT_F(num_parts > 0, "invalid number of blocks (%d)", num_parts);
  YAC_ASSERT_F(
    (part_idx >= 0) && (part_idx <= num_parts),
    "invalid block index (%d of %d block(s))", part_idx, num_parts);

  size_t const num_parts_ = (size_t)num_parts;
  size_t const part_idx_ = (size_t)part_idx;

  /* this is (part_idx * global_count) / num_parts, evaluated in a form that
   * cannot overflow: the first term is at most global_count, while the
   * remainder of the second one is smaller than num_parts, which bounds that
   * product by the square of the number of blocks */
  return
    (global_count / num_parts_) * part_idx_ +
    ((global_count % num_parts_) * part_idx_) / num_parts_;
}

size_t yac_block_partition_size(
  size_t global_count, int num_parts, int part_idx) {

  YAC_ASSERT_F(num_parts > 0, "invalid number of blocks (%d)", num_parts);
  YAC_ASSERT_F(
    (part_idx >= 0) && (part_idx < num_parts),
    "invalid block index (%d of %d block(s))", part_idx, num_parts);

  return
    yac_block_partition_start(global_count, num_parts, part_idx + 1) -
    yac_block_partition_start(global_count, num_parts, part_idx);
}

void yac_block_partition_range(
  size_t global_count, int num_parts, int part_idx,
  size_t * start, size_t * count) {

  YAC_ASSERT(start != NULL, "no start provided");
  YAC_ASSERT(count != NULL, "no count provided");
  YAC_ASSERT_F(num_parts > 0, "invalid number of blocks (%d)", num_parts);
  YAC_ASSERT_F(
    (part_idx >= 0) && (part_idx < num_parts),
    "invalid block index (%d of %d block(s))", part_idx, num_parts);

  size_t const start_ =
    yac_block_partition_start(global_count, num_parts, part_idx);

  *start = start_;
  *count =
    yac_block_partition_start(global_count, num_parts, part_idx + 1) - start_;
}

int yac_block_partition_owner(
  size_t global_count, int num_parts, size_t global_idx) {

  YAC_ASSERT_F(num_parts > 0, "invalid number of blocks (%d)", num_parts);
  YAC_ASSERT_F(
    global_idx < global_count,
    "global index %zu is not in the global range [0,%zu)",
    global_idx, global_count);

  size_t const num_parts_ = (size_t)num_parts;

  // unlike the start of a block, the owner of an element has no form that
  // avoids the product of the global count and the number of blocks
  YAC_ASSERT_F(
    global_count <= SIZE_MAX / num_parts_,
    "%zu elements in %d blocks exceed the range of size_t",
    global_count, num_parts);

  /* the index of the block grows with the global index, hence the owner of
   * an element is the last block that starts at or before it:
   *   max{i : (i * global_count) / num_parts <= global_idx}
   * since the start of a block is rounded down, its condition is equivalent
   * to
   *   i * global_count < (global_idx + 1) * num_parts =: m
   * and the largest i that satisfies i * global_count < m is
   * (m - 1) / global_count */
  return (int)(((global_idx + 1) * num_parts_ - 1) / global_count);
}
