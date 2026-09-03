// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include <mpi.h>

#include "tests.h"
#include "test_expect_abort.h"
#include "block_partition.h"
#include "yac_mpi_internal.h"

/** \file test_block_redist.c
 *  \test
 * Tests for the redistribution onto a block partition declared in
 * yac_mpi_internal.h:
 *
 * 1. A number of configurations, which differ in how the elements are
 *    spread over the processes and in which of them hold a block. Each one
 *    is checked argument by argument and by an actual exchange of elements
 *    that carry their global index.
 * 2. Element types that cover several values, which is how a caller
 *    redistributes an array with a constant number of entries per element.
 *    One of them ends in a hole, so that its extent, which is the distance
 *    between two elements, exceeds its size.
 * 3. The entry point for a redistribution over all ranks, which has to
 *    yield the arguments of the general one with a block per rank.
 * 4. A global array that fills the range of size_t, which the arithmetic
 *    has to survive without overflowing.
 * 5. Invalid arguments, among them datatypes whose extent is not the size
 *    of an element of the buffers.
 */

enum {NUM_PROCS = 5};

/** One distribution of elements and blocks over the processes. */
struct utest_config {
  char const * name;
  /** number of elements of every process */
  size_t counts[NUM_PROCS];
  /** process that receives each of the blocks */
  int part_ranks[NUM_PROCS];
  int num_parts;
};

static void utest_redist(
  struct utest_config const * config, MPI_Comm comm, int comm_rank,
  int comm_size);
static void utest_element_types(MPI_Comm comm, int comm_rank, int comm_size);
static void utest_all_ranks(MPI_Comm comm, int comm_rank, int comm_size);
static void utest_large_counts(MPI_Comm comm, int comm_rank, int comm_size);
static void utest_invalid_arguments(MPI_Comm comm, int comm_rank);

int main(void) {

  MPI_Init(NULL, NULL);

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

  if (comm_size != NUM_PROCS) {
    PUT_ERR("ERROR: wrong number of processes");
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  static struct utest_config const configs[] =
    {{.name = "every process holds a block",
      .counts = {0, 1, 2, 3, 4}, .part_ranks = {0, 1, 2, 3, 4},
      .num_parts = 5},
     {.name = "a single block",
      .counts = {0, 1, 2, 3, 4}, .part_ranks = {2}, .num_parts = 1},
     {.name = "two blocks",
      .counts = {0, 1, 2, 3, 4}, .part_ranks = {1, 3}, .num_parts = 2},
     {.name = "blocks in reverse order of the processes",
      .counts = {0, 1, 2, 3, 4}, .part_ranks = {4, 3, 2, 1, 0},
      .num_parts = 5},
     {.name = "the same number of elements everywhere",
      .counts = {3, 3, 3, 3, 3}, .part_ranks = {1, 2}, .num_parts = 2},
     {.name = "all elements on a single process",
      .counts = {0, 0, 7, 0, 0}, .part_ranks = {0, 1, 2, 3, 4},
      .num_parts = 5},
     {.name = "more blocks than elements",
      .counts = {0, 0, 2, 0, 0}, .part_ranks = {0, 1, 2, 3, 4},
      .num_parts = 5},
     {.name = "an empty global array",
      .counts = {0, 0, 0, 0, 0}, .part_ranks = {0, 2}, .num_parts = 2}};

  for (size_t i = 0; i < sizeof(configs) / sizeof(configs[0]); ++i)
    utest_redist(configs + i, MPI_COMM_WORLD, comm_rank, comm_size);

  utest_element_types(MPI_COMM_WORLD, comm_rank, comm_size);
  utest_all_ranks(MPI_COMM_WORLD, comm_rank, comm_size);
  utest_large_counts(MPI_COMM_WORLD, comm_rank, comm_size);
  utest_invalid_arguments(MPI_COMM_WORLD, comm_rank);

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

/**
 * Index of the local process in the list of block processes, or -1 if it
 * holds no block.
 */
static int get_part_idx(struct utest_config const * config, int comm_rank) {

  for (int i = 0; i < config->num_parts; ++i)
    if (config->part_ranks[i] == comm_rank) return i;

  return -1;
}

/** Does \p rank hold a block? */
static int is_part_rank(struct utest_config const * config, int rank) {

  for (int i = 0; i < config->num_parts; ++i)
    if (config->part_ranks[i] == rank) return 1;

  return 0;
}

/**
 * Check the arguments that \p config yields, and the elements that they
 * exchange.
 */
static void utest_redist(
  struct utest_config const * config, MPI_Comm comm, int comm_rank,
  int comm_size) {

  char const * name = config->name;
  int const num_parts = config->num_parts;
  int const part_idx = get_part_idx(config, comm_rank);
  size_t const count = config->counts[comm_rank];

  // the reference values are computed without the routine under test; the
  // global counts are small enough for the plain formula of the partition
  size_t global_count_ref = 0, global_offset_ref = 0;
  for (int i = 0; i < comm_size; ++i) {
    if (i == comm_rank) global_offset_ref = global_count_ref;
    global_count_ref += config->counts[i];
  }
  size_t const block_begin_ref =
    (part_idx >= 0)?
      ((size_t)part_idx * global_count_ref) / (size_t)num_parts:0;
  size_t const block_count_ref =
    (part_idx >= 0)?
      ((size_t)(part_idx + 1) * global_count_ref) / (size_t)num_parts -
      block_begin_ref:0;

  size_t sendcounts[NUM_PROCS], sdispls[NUM_PROCS];
  size_t recvcounts[NUM_PROCS], rdispls[NUM_PROCS];

  // all arguments are supposed to be written, hence none of the sentinels
  // may survive the call
  for (int i = 0; i < NUM_PROCS; ++i)
    sendcounts[i] = sdispls[i] = recvcounts[i] = rdispls[i] = SIZE_MAX;

  size_t global_count = SIZE_MAX;
  yac_generate_block_redist_args(
    comm, config->part_ranks, num_parts, part_idx, count,
    sendcounts, sdispls, recvcounts, rdispls, &global_count);

  if (global_count != global_count_ref)
    PUT_ERR_F(
      "ERROR(%s): global count %zu instead of %zu",
      name, global_count, global_count_ref);

  for (int i = 0; i < comm_size; ++i)
    if ((sendcounts[i] == SIZE_MAX) || (sdispls[i] == SIZE_MAX) ||
        (recvcounts[i] == SIZE_MAX) || (rdispls[i] == SIZE_MAX))
      PUT_ERR_F(
        "ERROR(%s): arguments for rank %d were not written", name, i);

  { // the elements sent to the blocks are consecutive ranges of the local
    // array, in the order of the blocks

    size_t accu = 0;
    for (int i = 0; i < num_parts; ++i) {

      int const part_rank = config->part_ranks[i];

      if (sendcounts[part_rank] == 0) continue;

      if (sdispls[part_rank] != accu)
        PUT_ERR_F(
          "ERROR(%s): block %d starts at element %zu instead of %zu",
          name, i, sdispls[part_rank], accu);

      accu += sendcounts[part_rank];
    }

    if (accu != count)
      PUT_ERR_F(
        "ERROR(%s): %zu of %zu local element(s) are sent", name, accu, count);
  }

  // a process that holds no block receives nothing
  for (int i = 0; i < comm_size; ++i)
    if (!is_part_rank(config, i) && (sendcounts[i] != 0))
      PUT_ERR_F(
        "ERROR(%s): %zu element(s) are sent to rank %d, which holds no block",
        name, sendcounts[i], i);

  { // the elements of the local block are consecutive ranges of the receive
    // buffer, in the order of the sending processes

    size_t accu = 0;
    for (int i = 0; i < comm_size; ++i) {

      if (recvcounts[i] == 0) continue;

      if (rdispls[i] != accu)
        PUT_ERR_F(
          "ERROR(%s): the elements of rank %d start at %zu instead of %zu",
          name, i, rdispls[i], accu);

      accu += recvcounts[i];
    }

    if (accu != block_count_ref)
      PUT_ERR_F(
        "ERROR(%s): %zu received element(s) instead of %zu",
        name, accu, block_count_ref);
  }

  { // what a process sends has to be what its counterpart receives

    size_t sendcounts_transposed[NUM_PROCS];
    MPI_Alltoall(
      sendcounts, 1, YAC_MPI_SIZE_T,
      sendcounts_transposed, 1, YAC_MPI_SIZE_T, comm);

    for (int i = 0; i < comm_size; ++i)
      if (sendcounts_transposed[i] != recvcounts[i])
        PUT_ERR_F(
          "ERROR(%s): rank %d sends %zu element(s), but %zu are expected",
          name, i, sendcounts_transposed[i], recvcounts[i]);
  }

  { // an exchange of the global indices themselves has to yield the block

    size_t * send_buffer =
      (count > 0)?malloc(count * sizeof(*send_buffer)):NULL;
    for (size_t i = 0; i < count; ++i)
      send_buffer[i] = global_offset_ref + i;

    size_t * recv_buffer = NULL;
    size_t recv_count = SIZE_MAX, redist_global_count = SIZE_MAX;
    yac_block_redist(
      comm, config->part_ranks, num_parts, part_idx, send_buffer, count,
      YAC_MPI_SIZE_T,
      (void**)&recv_buffer, &recv_count, &redist_global_count);

    if (redist_global_count != global_count_ref)
      PUT_ERR_F(
        "ERROR(%s): global count %zu instead of %zu",
        name, redist_global_count, global_count_ref);

    if (recv_count != block_count_ref)
      PUT_ERR_F(
        "ERROR(%s): received %zu element(s) instead of %zu",
        name, recv_count, block_count_ref);

    if ((recv_count == 0) != (recv_buffer == NULL))
      PUT_ERR_F(
        "ERROR(%s): a buffer of %zu element(s) is %s",
        name, recv_count, (recv_buffer == NULL)?"NULL":"not NULL");

    for (size_t i = 0; i < recv_count; ++i)
      if (recv_buffer[i] != block_begin_ref + i)
        PUT_ERR_F(
          "ERROR(%s): element %zu of the block is %zu instead of %zu",
          name, i, recv_buffer[i], block_begin_ref + i);

    free(recv_buffer);
    free(send_buffer);
  }
}

/**
 * Check an element type that covers several values, which is how a caller
 * redistributes an array with a constant number of entries per element.
 *
 * \param[in] name             Name of the element type, for the messages
 * \param[in] dt               Datatype of an element. Its extent has to be
 *                             \p num_values values of the buffer.
 * \param[in] num_values       Number of values that an element covers
 * \param[in] num_values_sent  Number of values at the beginning of an
 *                             element that \p dt transfers
 * \param[in] comm             Communicator
 * \param[in] comm_rank        Rank of the local process
 * \param[in] comm_size        Size of the communicator
 */
static void utest_element_type(
  char const * name, MPI_Datatype dt, size_t num_values,
  size_t num_values_sent, MPI_Comm comm, int comm_rank, int comm_size) {

  // the process count is checked in main, hence the ranks are known
  int const part_ranks[NUM_PROCS] = {0, 1, 2, 3, 4};

  // the number of elements grows with the rank, so their distribution does
  // not match the blocks
  size_t const count = (size_t)comm_rank;
  size_t global_count_ref = 0, global_offset_ref = 0;
  for (int i = 0; i < comm_size; ++i) {
    if (i == comm_rank) global_offset_ref = global_count_ref;
    global_count_ref += (size_t)i;
  }
  size_t const block_begin_ref =
    ((size_t)comm_rank * global_count_ref) / (size_t)comm_size;
  size_t const block_count_ref =
    ((size_t)(comm_rank + 1) * global_count_ref) / (size_t)comm_size -
    block_begin_ref;

  size_t * send_buffer =
    (count > 0)?malloc(num_values * count * sizeof(*send_buffer)):NULL;
  for (size_t i = 0; i < count; ++i)
    for (size_t j = 0; j < num_values; ++j)
      send_buffer[i * num_values + j] =
        (global_offset_ref + i) * num_values + j;

  size_t * recv_buffer;
  size_t recv_count, global_count;
  yac_block_redist(
    comm, part_ranks, comm_size, comm_rank, send_buffer, count, dt,
    (void**)&recv_buffer, &recv_count, &global_count);

  if (recv_count != block_count_ref)
    PUT_ERR_F(
      "ERROR(%s): received %zu element(s) instead of %zu",
      name, recv_count, block_count_ref);

  // only the values that the datatype transfers are defined; the rest of an
  // element is whatever the allocation of the receive buffer left there
  for (size_t i = 0; i < recv_count; ++i)
    for (size_t j = 0; j < num_values_sent; ++j) {

      size_t const value = recv_buffer[i * num_values + j];
      size_t const value_ref = (block_begin_ref + i) * num_values + j;

      if (value != value_ref)
        PUT_ERR_F(
          "ERROR(%s): value %zu of element %zu is %zu instead of %zu",
          name, j, i, value, value_ref);
    }

  free(recv_buffer);
  free(send_buffer);
}

/**
 * Check the element types that cover several values: one that transfers all
 * of them, and one that leaves a hole at the end of an element, which is
 * where the extent of a datatype differs from its size.
 */
static void utest_element_types(
  MPI_Comm comm, int comm_rank, int comm_size) {

  enum {NUM_VALUES = 3, NUM_VALUES_SENT = 2};

  { // an element is a number of consecutive values

    MPI_Datatype dt;
    MPI_Type_contiguous((int)NUM_VALUES, YAC_MPI_SIZE_T, &dt);
    MPI_Type_commit(&dt);

    utest_element_type(
      "contiguous element", dt, (size_t)NUM_VALUES, (size_t)NUM_VALUES,
      comm, comm_rank, comm_size);

    MPI_Type_free(&dt);
  }

  { // an element ends in a hole, so its extent exceeds its size and only
    // the former is the distance between two elements of the buffer

    MPI_Datatype base_dt, dt;
    MPI_Type_contiguous((int)NUM_VALUES_SENT, YAC_MPI_SIZE_T, &base_dt);
    MPI_Type_create_resized(
      base_dt, 0, (MPI_Aint)((size_t)NUM_VALUES * sizeof(size_t)), &dt);
    MPI_Type_commit(&dt);
    MPI_Type_free(&base_dt);

    utest_element_type(
      "element with a hole", dt, (size_t)NUM_VALUES, (size_t)NUM_VALUES_SENT,
      comm, comm_rank, comm_size);

    MPI_Type_free(&dt);
  }
}

/**
 * Check the entry point for a redistribution over all ranks. It has to
 * yield the arguments of the general one with a block per rank, which the
 * tests above cover, hence the two are compared rather than checked again.
 */
static void utest_all_ranks(MPI_Comm comm, int comm_rank, int comm_size) {

  // the process count is checked in main, hence the ranks are known
  int const part_ranks[NUM_PROCS] = {0, 1, 2, 3, 4};

  // distributions that do not line up with the blocks, among them an empty
  // global array and one that leaves the local process without elements
  static size_t const counts[][NUM_PROCS] =
    {{0, 1, 2, 3, 4}, {3, 3, 3, 3, 3}, {0, 0, 7, 0, 0}, {0, 0, 0, 0, 0}};

  for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); ++i) {

    size_t const count = counts[i][comm_rank];

    size_t sendcounts_ref[NUM_PROCS], sdispls_ref[NUM_PROCS];
    size_t recvcounts_ref[NUM_PROCS], rdispls_ref[NUM_PROCS];
    size_t global_count_ref;
    yac_generate_block_redist_args(
      comm, part_ranks, comm_size, comm_rank, count,
      sendcounts_ref, sdispls_ref, recvcounts_ref, rdispls_ref,
      &global_count_ref);

    size_t sendcounts[NUM_PROCS], sdispls[NUM_PROCS];
    size_t recvcounts[NUM_PROCS], rdispls[NUM_PROCS];
    size_t global_count;
    yac_generate_block_redist_args_all(
      comm, count, sendcounts, sdispls, recvcounts, rdispls, &global_count);

    if (global_count != global_count_ref)
      PUT_ERR_F(
        "ERROR(all ranks): global count %zu instead of %zu",
        global_count, global_count_ref);

    for (int j = 0; j < comm_size; ++j) {
      if (sendcounts[j] != sendcounts_ref[j])
        PUT_ERR_F(
          "ERROR(all ranks): sendcount %zu for rank %d instead of %zu",
          sendcounts[j], j, sendcounts_ref[j]);
      if (sdispls[j] != sdispls_ref[j])
        PUT_ERR_F(
          "ERROR(all ranks): sdispl %zu for rank %d instead of %zu",
          sdispls[j], j, sdispls_ref[j]);
      if (recvcounts[j] != recvcounts_ref[j])
        PUT_ERR_F(
          "ERROR(all ranks): recvcount %zu for rank %d instead of %zu",
          recvcounts[j], j, recvcounts_ref[j]);
      if (rdispls[j] != rdispls_ref[j])
        PUT_ERR_F(
          "ERROR(all ranks): rdispl %zu for rank %d instead of %zu",
          rdispls[j], j, rdispls_ref[j]);
    }
  }
}

/**
 * Check a global array that fills the range of size_t. Only the arguments
 * are checked, because there is no memory for such an exchange; the
 * elements of a process are the ones that it would send, and the sum of the
 * counts is the biggest global array that is still representable.
 */
static void utest_large_counts(MPI_Comm comm, int comm_rank, int comm_size) {

  // SIZE_MAX is odd, so the two halves and a single element add up to it
  // exactly, and they do not line up with the blocks
  size_t counts[NUM_PROCS] = {0, 0, 0, 0, 0};
  counts[0] = SIZE_MAX / 2;
  counts[1] = SIZE_MAX / 2;
  counts[2] = 1;

  // the process count is checked in main, hence the ranks are known
  int const part_ranks[NUM_PROCS] = {0, 1, 2, 3, 4};

  size_t const count = counts[comm_rank];

  size_t sendcounts[NUM_PROCS], sdispls[NUM_PROCS];
  size_t recvcounts[NUM_PROCS], rdispls[NUM_PROCS];
  size_t global_count;

  yac_generate_block_redist_args(
    comm, part_ranks, comm_size, comm_rank, count,
    sendcounts, sdispls, recvcounts, rdispls, &global_count);

  if (global_count != SIZE_MAX)
    PUT_ERR_F(
      "ERROR(large counts): global count %zu instead of %zu",
      global_count, (size_t)SIZE_MAX);

  { // every local element is sent exactly once

    size_t accu = 0;
    for (int i = 0; i < comm_size; ++i) {
      if (sendcounts[i] == 0) continue;
      if (sdispls[i] != accu)
        PUT_ERR_F(
          "ERROR(large counts): the elements for rank %d start at %zu "
          "instead of %zu", i, sdispls[i], accu);
      accu += sendcounts[i];
    }

    if (accu != count)
      PUT_ERR_F(
        "ERROR(large counts): %zu of %zu local element(s) are sent",
        accu, count);
  }

  { // the local block is received exactly once

    size_t const block_count_ref =
      yac_block_partition_size(global_count, comm_size, comm_rank);

    size_t accu = 0;
    for (int i = 0; i < comm_size; ++i) {
      if (recvcounts[i] == 0) continue;
      if (rdispls[i] != accu)
        PUT_ERR_F(
          "ERROR(large counts): the elements of rank %d start at %zu "
          "instead of %zu", i, rdispls[i], accu);
      accu += recvcounts[i];
    }

    if (accu != block_count_ref)
      PUT_ERR_F(
        "ERROR(large counts): %zu received element(s) instead of %zu",
        accu, block_count_ref);
  }

  { // what a process sends has to be what its counterpart receives

    size_t sendcounts_transposed[NUM_PROCS];
    MPI_Alltoall(
      sendcounts, 1, YAC_MPI_SIZE_T,
      sendcounts_transposed, 1, YAC_MPI_SIZE_T, comm);

    for (int i = 0; i < comm_size; ++i)
      if (sendcounts_transposed[i] != recvcounts[i])
        PUT_ERR_F(
          "ERROR(large counts): rank %d sends %zu element(s), but %zu are "
          "expected", i, sendcounts_transposed[i], recvcounts[i]);
  }
}

/**
 * Check that an invalid argument is rejected on every process. The message
 * of the abort has to contain \p substr.
 */
#define UTEST_EXPECT_ABORT(substr, comm, ...) \
  do { \
    int utest_failed_; \
    YAC_TEST_EXPECT_ABORT_PAR_ALL( \
      utest_failed_, YAC_TEST_ABORT_EXPECTED, (substr), (comm), \
      __VA_ARGS__); \
    if (utest_failed_) INC_ERR; \
  } while (0)

/* the results are stored at file scope, because a local variable that is
 * written between setjmp and longjmp would have to be volatile */
static size_t utest_args[4][NUM_PROCS];
static size_t utest_global_count;
static void * utest_recv_buffer;
static size_t utest_recv_count;

static void utest_invalid_arguments(MPI_Comm comm, int comm_rank) {

  int const part_ranks[NUM_PROCS] = {0, 1, 2, 3, 4};

  size_t * const sendcounts = utest_args[0];
  size_t * const sdispls    = utest_args[1];
  size_t * const recvcounts = utest_args[2];
  size_t * const rdispls    = utest_args[3];

  { // the number of blocks has to be positive

    UTEST_EXPECT_ABORT(
      "invalid number of blocks", comm,
      yac_generate_block_redist_args(
        comm, part_ranks, 0, -1, 0, sendcounts, sdispls, recvcounts, rdispls,
        &utest_global_count));
  }

  { // the index of the local block has to be within the partition, with -1
    // as the only value that stands for a process without a block

    UTEST_EXPECT_ABORT(
      "invalid block index", comm,
      yac_generate_block_redist_args(
        comm, part_ranks, NUM_PROCS, NUM_PROCS, 0, sendcounts, sdispls,
        recvcounts, rdispls, &utest_global_count));
    UTEST_EXPECT_ABORT(
      "invalid block index", comm,
      yac_generate_block_redist_args(
        comm, part_ranks, NUM_PROCS, -2, 0, sendcounts, sdispls,
        recvcounts, rdispls, &utest_global_count));
  }

  { // the arguments have to be storable

    UTEST_EXPECT_ABORT(
      "no block ranks provided", comm,
      yac_generate_block_redist_args(
        comm, NULL, NUM_PROCS, -1, 0, sendcounts, sdispls, recvcounts,
        rdispls, &utest_global_count));
    UTEST_EXPECT_ABORT(
      "no global count provided", comm,
      yac_generate_block_redist_args(
        comm, part_ranks, NUM_PROCS, -1, 0, sendcounts, sdispls, recvcounts,
        rdispls, NULL));
  }

  { // the index of the local block has to belong to the local process

    int const other_part_ranks[1] = {(comm_rank + 1) % NUM_PROCS};

    UTEST_EXPECT_ABORT(
      "not to the local rank", comm,
      yac_generate_block_redist_args(
        comm, other_part_ranks, 1, 0, 0, sendcounts, sdispls, recvcounts,
        rdispls, &utest_global_count));
  }

  { // the elements of all processes have to form a global array that is
    // still representable

    UTEST_EXPECT_ABORT(
      "exceed the range of size_t", comm,
      yac_generate_block_redist_args(
        comm, part_ranks, NUM_PROCS, comm_rank, SIZE_MAX / 2, sendcounts,
        sdispls, recvcounts, rdispls, &utest_global_count));
  }

  { // a block cannot be received by a rank outside of the communicator
    // (every process contributes an element, hence all of them determine
    // the destination of an element and abort)

    int const invalid_part_ranks[1] = {NUM_PROCS};

    UTEST_EXPECT_ABORT(
      "invalid rank", comm,
      yac_generate_block_redist_args(
        comm, invalid_part_ranks, 1, -1, 1, sendcounts, sdispls, recvcounts,
        rdispls, &utest_global_count));
  }

  { // an element of the exchange has to cover at least one byte, because
    // the extent of the datatype is the size of an element of the buffers

    MPI_Datatype empty_dt;
    MPI_Type_contiguous(0, MPI_INT, &empty_dt);
    MPI_Type_commit(&empty_dt);

    UTEST_EXPECT_ABORT(
      "invalid extent of the datatype", comm,
      yac_block_redist(
        comm, part_ranks, NUM_PROCS, comm_rank, NULL, 0, empty_dt,
        &utest_recv_buffer, &utest_recv_count, &utest_global_count));

    MPI_Type_free(&empty_dt);
  }

  { // the elements have to start at the beginning of the receive buffer,
    // which the exchange allocates itself

    MPI_Datatype shifted_dt;
    MPI_Type_create_resized(
      MPI_INT, (MPI_Aint)sizeof(int), (MPI_Aint)(2 * sizeof(int)),
      &shifted_dt);
    MPI_Type_commit(&shifted_dt);

    UTEST_EXPECT_ABORT(
      "invalid lower bound of the datatype", comm,
      yac_block_redist(
        comm, part_ranks, NUM_PROCS, comm_rank, NULL, 0, shifted_dt,
        &utest_recv_buffer, &utest_recv_count, &utest_global_count));

    MPI_Type_free(&shifted_dt);
  }
}
