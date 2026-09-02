// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stddef.h>
#include <stdint.h>

#include "tests.h"
#include "test_expect_abort.h"
#include "block_partition.h"

/** \file test_block_partition.c
 *  \test
 * Tests for the block partitioning declared in block_partition.h:
 *
 * 1. General properties of the partition for a range of global counts and
 *    numbers of blocks: the blocks tile the global range, their sizes are
 *    balanced, and every element is owned by the block that contains it.
 * 2. Hard-coded expectations for a couple of small partitions, which pin
 *    down the rounding convention.
 * 3. Global counts close to the limit of size_t, which the arithmetic has
 *    to survive without overflowing.
 * 4. Invalid arguments.
 */

static void utest_partition(size_t global_count, int num_parts);
static void utest_owner_exhaustive(size_t global_count, int num_parts);
static void utest_known_values(void);
static void utest_large_counts(void);
static void utest_invalid_arguments(void);

// exhaustive checks of the owner are restricted to small global counts
enum {UTEST_MAX_EXHAUSTIVE_COUNT = 4096};

int main(void) {

  static size_t const global_counts[] =
    {0, 1, 2, 3, 4, 5, 7, 8, 15, 16, 17, 31, 64, 100, 101, 1000, 4096, 123457};
  static int const nums_parts[] =
    {1, 2, 3, 4, 5, 6, 7, 8, 12, 13, 16, 17, 64, 128, 1000};

  for (size_t i = 0; i < sizeof(global_counts) / sizeof(global_counts[0]); ++i)
    for (size_t j = 0; j < sizeof(nums_parts) / sizeof(nums_parts[0]); ++j) {

      utest_partition(global_counts[i], nums_parts[j]);

      if (global_counts[i] <= (size_t)UTEST_MAX_EXHAUSTIVE_COUNT)
        utest_owner_exhaustive(global_counts[i], nums_parts[j]);
    }

  utest_known_values();
  utest_large_counts();
  utest_invalid_arguments();

  return TEST_EXIT_CODE;
}

/**
 * Check the defining properties of the partition of \p global_count elements
 * into \p num_parts blocks.
 */
static void utest_partition(size_t global_count, int num_parts) {

  size_t const num_parts_ = (size_t)num_parts;

  // the size of a block is either the rounded down average or one element
  // more, and the number of the bigger blocks is the remainder
  size_t const min_size = global_count / num_parts_;
  size_t const num_big_parts = global_count % num_parts_;

  // the owner is only defined as long as the product of the global count and
  // the number of blocks fits into a size_t
  int const owner_defined = global_count <= SIZE_MAX / num_parts_;

  size_t prev_end = 0;
  size_t total_size = 0;
  size_t num_big_parts_found = 0;

  for (int i = 0; i < num_parts; ++i) {

    size_t const start =
      yac_block_partition_start(global_count, num_parts, i);
    size_t const size =
      yac_block_partition_size(global_count, num_parts, i);

    size_t range_start = SIZE_MAX, range_count = SIZE_MAX;
    yac_block_partition_range(
      global_count, num_parts, i, &range_start, &range_count);

    if ((range_start != start) || (range_count != size))
      PUT_ERR_F(
        "ERROR(%zu elements, %d blocks, block %d): range (%zu, %zu) does not "
        "match start %zu and size %zu",
        global_count, num_parts, i, range_start, range_count, start, size);

    // the blocks tile the global range without gaps or overlaps
    if (start != prev_end)
      PUT_ERR_F(
        "ERROR(%zu elements, %d blocks, block %d): starts at %zu instead of "
        "%zu", global_count, num_parts, i, start, prev_end);

    // no block is more than one element bigger than any other one
    if ((size != min_size) && (size != min_size + 1))
      PUT_ERR_F(
        "ERROR(%zu elements, %d blocks, block %d): size %zu is not %zu or "
        "%zu", global_count, num_parts, i, size, min_size, min_size + 1);
    if (size != min_size) ++num_big_parts_found;

    // cross-check against the plain formula, which is only valid as long as
    // the product does not overflow
    if (owner_defined) {
      size_t const ref = ((size_t)i * global_count) / num_parts_;
      if (start != ref)
        PUT_ERR_F(
          "ERROR(%zu elements, %d blocks, block %d): start %zu instead of "
          "%zu", global_count, num_parts, i, start, ref);
    }

    // the first and the last element of a block are owned by it
    if ((size > 0) && owner_defined) {

      int const first_owner =
        yac_block_partition_owner(global_count, num_parts, start);
      int const last_owner =
        yac_block_partition_owner(global_count, num_parts, start + size - 1);

      if ((first_owner != i) || (last_owner != i))
        PUT_ERR_F(
          "ERROR(%zu elements, %d blocks, block %d): bounds are owned by the "
          "blocks %d and %d", global_count, num_parts, i,
          first_owner, last_owner);
    }

    prev_end = start + size;
    total_size += size;
  }

  // the blocks cover the global range completely
  if (total_size != global_count)
    PUT_ERR_F(
      "ERROR(%zu elements, %d blocks): the blocks hold %zu elements",
      global_count, num_parts, total_size);

  // the number of blocks is a valid index and yields the end of the range
  size_t const end =
    yac_block_partition_start(global_count, num_parts, num_parts);
  if (end != global_count)
    PUT_ERR_F(
      "ERROR(%zu elements, %d blocks): the partition ends at %zu",
      global_count, num_parts, end);

  // the elements that do not fit into blocks of equal size are spread over
  // as many blocks
  if (num_big_parts_found != num_big_parts)
    PUT_ERR_F(
      "ERROR(%zu elements, %d blocks): %zu bigger blocks instead of %zu",
      global_count, num_parts, num_big_parts_found, num_big_parts);
}

/** Check that every element is owned by the block that contains it. */
static void utest_owner_exhaustive(size_t global_count, int num_parts) {

  for (size_t i = 0; i < global_count; ++i) {

    int const owner = yac_block_partition_owner(global_count, num_parts, i);

    if ((owner < 0) || (owner >= num_parts)) {
      PUT_ERR_F(
        "ERROR(%zu elements, %d blocks, element %zu): invalid owner %d",
        global_count, num_parts, i, owner);
      continue;
    }

    size_t start, count;
    yac_block_partition_range(
      global_count, num_parts, owner, &start, &count);

    if ((i < start) || (i >= start + count))
      PUT_ERR_F(
        "ERROR(%zu elements, %d blocks, element %zu): owner %d covers "
        "[%zu,%zu)", global_count, num_parts, i, owner, start, start + count);
  }
}

/**
 * Compare a partition to hard-coded expectations.
 *
 * \param[in] global_count Number of elements of the global range
 * \param[in] num_parts    Number of blocks
 * \param[in] starts       Expected start of every block, followed by the end
 *                         of the last one (\p num_parts + 1 entries)
 * \param[in] owners       Expected owner of every element
 *                         (\p global_count entries, may be NULL if the
 *                         global range is empty)
 */
static void utest_expect(
  size_t global_count, int num_parts, size_t const * starts,
  int const * owners) {

  for (int i = 0; i <= num_parts; ++i) {

    size_t const start =
      yac_block_partition_start(global_count, num_parts, i);

    if (start != starts[i])
      PUT_ERR_F(
        "ERROR(%zu elements, %d blocks, block %d): start %zu instead of %zu",
        global_count, num_parts, i, start, starts[i]);
  }

  for (size_t i = 0; i < global_count; ++i) {

    int const owner = yac_block_partition_owner(global_count, num_parts, i);

    if (owner != owners[i])
      PUT_ERR_F(
        "ERROR(%zu elements, %d blocks, element %zu): owner %d instead of %d",
        global_count, num_parts, i, owner, owners[i]);
  }
}

static void utest_known_values(void) {

  { // an empty global range yields empty blocks
    static size_t const starts[] = {0, 0, 0, 0};
    utest_expect(0, 3, starts, NULL);
  }

  { // blocks of equal size: [0,2) [2,4)
    static size_t const starts[] = {0, 2, 4};
    static int const owners[] = {0, 0, 1, 1};
    utest_expect(4, 2, starts, owners);
  }

  { // a remainder goes to the blocks at the end: [0,2) [2,5)
    static size_t const starts[] = {0, 2, 5};
    static int const owners[] = {0, 0, 1, 1, 1};
    utest_expect(5, 2, starts, owners);
  }

  { // [0,1) [1,3) [3,5) [5,7)
    static size_t const starts[] = {0, 1, 3, 5, 7};
    static int const owners[] = {0, 1, 1, 2, 2, 3, 3};
    utest_expect(7, 4, starts, owners);
  }

  { // more blocks than elements leaves blocks empty:
    // [0,0) [0,1) [1,1) [1,2) [2,3)
    static size_t const starts[] = {0, 0, 1, 1, 2, 3};
    static int const owners[] = {1, 3, 4};
    utest_expect(3, 5, starts, owners);
  }

  { // a single block holds everything
    static size_t const starts[] = {0, 3};
    static int const owners[] = {0, 0, 0};
    utest_expect(3, 1, starts, owners);
  }
}

static void utest_large_counts(void) {

  static int const nums_parts[] = {1, 2, 3, 7, 1024};

  for (size_t i = 0; i < sizeof(nums_parts) / sizeof(nums_parts[0]); ++i) {

    int const num_parts = nums_parts[i];

    // the biggest global range there is; the owner is not defined for it
    // (except for a single block), but the blocks still have to add up
    utest_partition(SIZE_MAX, num_parts);

    // the biggest global range for which the owner is still defined
    utest_partition(SIZE_MAX / (size_t)num_parts, num_parts);

    // a range whose size is not a multiple of the number of blocks
    utest_partition(SIZE_MAX / (size_t)num_parts - 1, num_parts);
  }
}

/**
 * Check that an invalid argument is rejected. The message of the abort has
 * to contain \p substr.
 */
#define UTEST_EXPECT_ABORT(substr, ...) \
  do { \
    int utest_failed_; \
    YAC_TEST_EXPECT_ABORT_SERIAL( \
      utest_failed_, YAC_TEST_ABORT_EXPECTED, (substr), __VA_ARGS__); \
    if (utest_failed_) INC_ERR; \
  } while (0)

/* the results are stored at file scope, because a local variable that is
 * written between setjmp and longjmp would have to be volatile */
static size_t utest_size_result;
static int utest_int_result;

static void utest_invalid_arguments(void) {

  char const * invalid_num_parts = "invalid number of blocks";
  char const * invalid_block_idx = "invalid block index";

  { // the number of blocks has to be positive

    UTEST_EXPECT_ABORT(
      invalid_num_parts,
      utest_size_result = yac_block_partition_start(10, 0, 0));
    UTEST_EXPECT_ABORT(
      invalid_num_parts,
      utest_size_result = yac_block_partition_start(10, -1, 0));
    UTEST_EXPECT_ABORT(
      invalid_num_parts,
      utest_size_result = yac_block_partition_size(10, 0, 0));
    UTEST_EXPECT_ABORT(
      invalid_num_parts,
      yac_block_partition_range(
        10, 0, 0, &utest_size_result, &utest_size_result));
    UTEST_EXPECT_ABORT(
      invalid_num_parts,
      utest_int_result = yac_block_partition_owner(10, 0, 0));
  }

  { // the index of a block has to be within the partition

    UTEST_EXPECT_ABORT(
      invalid_block_idx,
      utest_size_result = yac_block_partition_start(10, 4, -1));
    // the number of blocks is a valid index for the start of a block, but
    // anything beyond it is not
    UTEST_EXPECT_ABORT(
      invalid_block_idx,
      utest_size_result = yac_block_partition_start(10, 4, 5));
    UTEST_EXPECT_ABORT(
      invalid_block_idx,
      utest_size_result = yac_block_partition_size(10, 4, 4));
    UTEST_EXPECT_ABORT(
      invalid_block_idx,
      yac_block_partition_range(
        10, 4, 4, &utest_size_result, &utest_size_result));
  }

  { // the results of a range have to be storable

    UTEST_EXPECT_ABORT(
      "no start provided",
      yac_block_partition_range(10, 4, 0, NULL, &utest_size_result));
    UTEST_EXPECT_ABORT(
      "no count provided",
      yac_block_partition_range(10, 4, 0, &utest_size_result, NULL));
  }

  { // the element has to be within the global range

    UTEST_EXPECT_ABORT(
      "global index",
      utest_int_result = yac_block_partition_owner(10, 4, 10));
    UTEST_EXPECT_ABORT(
      "global index",
      utest_int_result = yac_block_partition_owner(0, 4, 0));
  }

  { // the owner is not defined if the arithmetic would overflow

    UTEST_EXPECT_ABORT(
      "exceed the range of size_t",
      utest_int_result = yac_block_partition_owner(SIZE_MAX, 2, 0));
  }

  // none of the calls above was supposed to return a result
  (void)utest_size_result;
  (void)utest_int_result;
}
