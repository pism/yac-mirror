// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <string.h>
#include <mpi.h>

#include "tests.h"
#include "test_expect_abort.h"
#include "dist_sort.h"
#include "yac_mpi_internal.h"

/** \file test_dist_sort.c
 *  \test
 * This test checks the distributed sort of keys (dist_sort.h) for
 * different sets of keys, distributions of the keys, and numbers of
 * processes:
 * - the keys are sorted over all processes (the local keys are sorted and
 *   the key ranges of the non-empty processes ascend strictly with the
 *   rank, hence identical keys are on the same process),
 * - the keys are neither lost nor duplicated (each sorted key returned to
 *   its origin by \ref yac_dist_sort_return is the original key), and
 * - the order of the keys over all processes is a sorted permutation of
 *   the keys (position of each sorted key, returned as yac_int).
 *
 * In addition, it checks that
 * - \ref yac_dist_sort_get_comm returns a duplicate of the communicator
 *   passed to \ref yac_dist_sort_new,
 * - \ref yac_dist_sort_delete accepts `NULL`,
 * - \ref yac_dist_sort_new rejects a zero key length, and
 * - \ref yac_dist_sort_return rejects datatypes with a nonzero lower bound
 *   or a zero extent.
 */

static void check_sort(
  yac_key_type const * keys, size_t key_len, size_t count, int comm_rank);
static int compare_keys(
  yac_key_type const * a, yac_key_type const * b, size_t key_len);
static int get_owner(size_t idx, size_t count, int size, int variant);
static void check_invalid_arguments(int comm_rank);

/**
 * Pseudo-random number generator: linear congruential generator (LCG)
 * with the constants of Knuth (MMIX), state = a * state + c mod 2^64
 * @param[in,out] state state of the generator (initialised with a seed)
 * @return upper 31 bits of the new state (the lower bits of an LCG modulo
 *         a power of two have short periods)
 * @remark identical sequence on all platforms (unlike rand)
 */
static uint64_t lcg_next(uint64_t * state) {

  *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
  return *state >> 33;
}

int main (void) {

  MPI_Init(NULL, NULL);

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

  if (comm_size != 9) {
    PUT_ERR("ERROR: wrong number of processes\n");
    return TEST_EXIT_CODE;
  }

  uint64_t state = 12345;

  { // random keys of length 3 with identical keys and identical leading
    // values
    enum {COUNT = 600, KEY_LEN = 3};
    yac_key_type keys[COUNT][KEY_LEN];
    for (size_t i = 0; i < COUNT; ++i) {
      keys[i][0] = (yac_key_type)(lcg_next(&state) % 10);
      keys[i][1] = (yac_key_type)(lcg_next(&state) % 10) - 5;
      keys[i][2] = (yac_key_type)(lcg_next(&state) % 4);
    }
    check_sort(&(keys[0][0]), KEY_LEN, COUNT, comm_rank);
  }

  { // random keys of length 1, including extreme values
    enum {COUNT = 500};
    yac_key_type keys[COUNT];
    for (size_t i = 0; i < COUNT; ++i) {
      keys[i] = (yac_key_type)(lcg_next(&state) % 100) - 50;
    }
    keys[0] = YAC_KEY_TYPE_MAX;
    keys[1] = YAC_KEY_TYPE_MIN;
    keys[2] = YAC_KEY_TYPE_UNSET;
    check_sort(keys, 1, COUNT, comm_rank);
  }

  { // all keys identical (no split at the splitting key possible)
    enum {COUNT = 100, KEY_LEN = 2};
    yac_key_type keys[COUNT][KEY_LEN];
    for (size_t i = 0; i < COUNT; ++i) {
      keys[i][0] = 7;
      keys[i][1] = -3;
    }
    check_sort(&(keys[0][0]), KEY_LEN, COUNT, comm_rank);
  }

  { // many copies of the splitting key (median) and few other keys
    enum {NUM_COPIES = 200, NUM_OTHER = 20, COUNT = NUM_COPIES + NUM_OTHER};
    yac_key_type keys[COUNT];
    for (size_t i = 0; i < NUM_COPIES; ++i) {
      keys[i] = 5;
    }
    for (size_t i = 0; i < NUM_OTHER; ++i) {
      keys[NUM_COPIES + i] = (yac_key_type)i - 5;
    }
    check_sort(keys, 1, COUNT, comm_rank);
  }

  { // fewer keys than processes
    enum {COUNT = 4, KEY_LEN = 2};
    yac_key_type keys[COUNT][KEY_LEN] = {{3, 1}, {0, 2}, {3, 1}, {-1, 9}};
    check_sort(&(keys[0][0]), KEY_LEN, COUNT, comm_rank);
  }

  { // no keys at all
    check_sort(NULL, 3, 0, comm_rank);
  }

  check_invalid_arguments(comm_rank);

  // deleting NULL is a no-op
  yac_dist_sort_delete(NULL);

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

static void check_sort(
  yac_key_type const * keys, size_t key_len, size_t count, int comm_rank) {

  yac_key_type * local_keys =
    malloc((2 * count + 2) * key_len * sizeof(*local_keys));
  yac_key_type * returned_keys = local_keys + count * key_len;
  yac_key_type * bounds = returned_keys + count * key_len;
  yac_key_type * all_bounds = malloc(9 * 2 * key_len * sizeof(*all_bounds));
  size_t * local_idx = malloc(count * sizeof(*local_idx));
  yac_int * positions = malloc(count * sizeof(*positions));
  long * global_pos = malloc(2 * count * sizeof(*global_pos));
  long * all_global_pos = global_pos + count;

  MPI_Datatype key_dt;
  MPI_Type_contiguous((int)key_len, yac_key_dt, &key_dt);
  MPI_Type_commit(&key_dt);

  // for different numbers of processes and distributions of the keys
  int const sizes[] = {1, 2, 3, 4, 9};
  enum {NUM_SIZES = sizeof(sizes) / sizeof(sizes[0]), NUM_VARIANTS = 4};
  for (int size_idx = 0; size_idx < NUM_SIZES; ++size_idx) {

    int size = sizes[size_idx];
    int is_active = comm_rank < size;
    MPI_Comm comm;
    MPI_Comm_split(
      MPI_COMM_WORLD, is_active?0:MPI_UNDEFINED, comm_rank, &comm);
    if (!is_active) {
      continue;
    }

    for (int variant = 0; variant < NUM_VARIANTS; ++variant) {

      size_t local_count = 0;
      for (size_t i = 0; i < count; ++i) {
        if (get_owner(i, count, size, variant) == comm_rank) {
          memcpy(
            local_keys + local_count * key_len, keys + i * key_len,
            key_len * sizeof(*keys));
          local_idx[local_count] = i;
          ++local_count;
        }
      }

      // (processes without keys pass NULL)
      struct yac_dist_sort * sort =
        yac_dist_sort_new(
          (local_count > 0)?local_keys:NULL, key_len, local_count, comm);
      size_t num_sorted = yac_dist_sort_get_count(sort);

      // the communicator of the sort is a duplicate of comm
      int comm_cmp;
      MPI_Comm_compare(yac_dist_sort_get_comm(sort), comm, &comm_cmp);
      if (comm_cmp != MPI_CONGRUENT) {
        PUT_ERR(
          "ERROR in yac_dist_sort_get_comm (no duplicate of the "
          "communicator)");
      }

      // the local keys are sorted
      for (size_t i = 1; i < num_sorted; ++i) {
        if (compare_keys(
              yac_dist_sort_get_key(sort, i - 1),
              yac_dist_sort_get_key(sort, i), key_len) > 0) {
          PUT_ERR("ERROR in yac_dist_sort_new (local keys not sorted)");
        }
      }

      // the key ranges of the non-empty processes ascend strictly with the
      // rank (hence identical keys are on the same process)
      int has_keys = num_sorted > 0;
      int * all_has_keys = malloc((size_t)size * sizeof(*all_has_keys));
      MPI_Allgather(&has_keys, 1, MPI_INT, all_has_keys, 1, MPI_INT, comm);
      if (has_keys) {
        memcpy(
          bounds, yac_dist_sort_get_key(sort, 0),
          key_len * sizeof(*bounds));
        memcpy(
          bounds + key_len, yac_dist_sort_get_key(sort, num_sorted - 1),
          key_len * sizeof(*bounds));
      } else {
        memset(bounds, 0, 2 * key_len * sizeof(*bounds));
      }
      MPI_Allgather(
        bounds, 2, key_dt, all_bounds, 2, key_dt, comm);
      yac_key_type const * prev_last = NULL;
      for (int i = 0; i < size; ++i) {
        if (!all_has_keys[i]) {
          continue;
        }
        yac_key_type const * first = all_bounds + (size_t)(2 * i) * key_len;
        if ((prev_last != NULL) &&
            (compare_keys(prev_last, first, key_len) >= 0)) {
          PUT_ERR(
            "ERROR in yac_dist_sort_new (key ranges of the processes "
            "overlap or do not ascend)");
        }
        prev_last = first + key_len;
      }
      free(all_has_keys);

      // the number of keys is preserved
      unsigned long local_num = (unsigned long)num_sorted, total_num;
      MPI_Allreduce(
        &local_num, &total_num, 1, MPI_UNSIGNED_LONG, MPI_SUM, comm);
      if (total_num != (unsigned long)count) {
        PUT_ERR("ERROR in yac_dist_sort_new (wrong number of keys)");
      }

      // each sorted key returned to its origin is the original key
      yac_key_type * sorted_keys =
        malloc(num_sorted * key_len * sizeof(*sorted_keys));
      for (size_t i = 0; i < num_sorted; ++i) {
        memcpy(
          sorted_keys + i * key_len, yac_dist_sort_get_key(sort, i),
          key_len * sizeof(*sorted_keys));
      }
      yac_dist_sort_return(
        sort, sorted_keys, key_dt, (local_count > 0)?returned_keys:NULL);
      free(sorted_keys);
      if (memcmp(
            returned_keys, local_keys,
            local_count * key_len * sizeof(*local_keys))) {
        PUT_ERR("ERROR in yac_dist_sort_return (wrong key returned)");
      }

      // positions of the sorted keys over all processes, returned to the
      // origins of the keys, are a sorted permutation of the keys
      unsigned long pos_offset = 0;
      MPI_Exscan(
        &local_num, &pos_offset, 1, MPI_UNSIGNED_LONG, MPI_SUM, comm);
      if (comm_rank == 0) {
        pos_offset = 0;
      }
      yac_int * sorted_pos = malloc(num_sorted * sizeof(*sorted_pos));
      for (size_t i = 0; i < num_sorted; ++i) {
        sorted_pos[i] = (yac_int)(pos_offset + i);
      }
      yac_dist_sort_return(
        sort, sorted_pos, yac_int_dt, (local_count > 0)?positions:NULL);
      free(sorted_pos);
      for (size_t i = 0; i < count; ++i) {
        global_pos[i] = -1;
      }
      for (size_t i = 0; i < local_count; ++i) {
        global_pos[local_idx[i]] = (long)(positions[i]);
      }
      MPI_Allreduce(
        global_pos, all_global_pos, (int)count, MPI_LONG, MPI_MAX, comm);
      size_t * key_at_pos = malloc(count * sizeof(*key_at_pos));
      int is_permutation = 1;
      for (size_t i = 0; i < count; ++i) {
        key_at_pos[i] = count;
      }
      for (size_t i = 0; i < count; ++i) {
        long pos = all_global_pos[i];
        if ((pos < 0) || ((size_t)pos >= count) ||
            (key_at_pos[pos] != count)) {
          is_permutation = 0;
        } else {
          key_at_pos[pos] = i;
        }
      }
      if (!is_permutation) {
        PUT_ERR(
          "ERROR in yac_dist_sort_return (positions are no permutation)");
      } else {
        for (size_t i = 1; i < count; ++i) {
          if (compare_keys(
                keys + key_at_pos[i - 1] * key_len,
                keys + key_at_pos[i] * key_len, key_len) > 0) {
            PUT_ERR(
              "ERROR in yac_dist_sort_new (keys not sorted over all "
              "processes)");
          }
        }
      }
      free(key_at_pos);

      yac_dist_sort_delete(sort);
    }

    MPI_Comm_free(&comm);
  }

  MPI_Type_free(&key_dt);
  free(global_pos);
  free(positions);
  free(local_idx);
  free(all_bounds);
  free(local_keys);
}

/**
 * Checks that a zero key length is rejected by \ref yac_dist_sort_new and
 * an invalid datatype of the data elements by \ref yac_dist_sort_return on
 * every process.
 */
#define UTEST_EXPECT_ABORT(substr, comm, ...) \
  do { \
    int utest_failed_; \
    YAC_TEST_EXPECT_ABORT_PAR_ALL( \
      utest_failed_, YAC_TEST_ABORT_EXPECTED, (substr), (comm), \
      __VA_ARGS__); \
    if (utest_failed_) { \
      INC_ERR; \
    } \
  } while (0)

/* data and results of the sort are stored at file scope, because a local
 * variable that is written between setjmp and longjmp would have to be
 * volatile */
enum {INVALID_DT_COUNT = 2};
static yac_key_type utest_data[9 * INVALID_DT_COUNT];
static yac_key_type utest_results[INVALID_DT_COUNT];

static void check_invalid_arguments(int comm_rank) {

  // zero key length (the abort is raised before any allocation or
  // communication)
  UTEST_EXPECT_ABORT(
    "invalid key length", MPI_COMM_WORLD,
    yac_dist_sort_new(NULL, 0, 0, MPI_COMM_WORLD));

  // (the abort is raised before any communication of yac_dist_sort_return
  //  and does not modify the sort, which is deleted afterwards)
  yac_key_type keys[INVALID_DT_COUNT] =
    {(yac_key_type)comm_rank, (yac_key_type)(-comm_rank)};
  struct yac_dist_sort * sort =
    yac_dist_sort_new(keys, 1, INVALID_DT_COUNT, MPI_COMM_WORLD);

  { // nonzero lower bound
    MPI_Datatype dt;
    MPI_Type_create_resized(
      yac_key_dt, (MPI_Aint)sizeof(yac_key_type),
      (MPI_Aint)sizeof(yac_key_type), &dt);
    MPI_Type_commit(&dt);
    UTEST_EXPECT_ABORT(
      "invalid datatype of the data elements", MPI_COMM_WORLD,
      yac_dist_sort_return(sort, utest_data, dt, utest_results));
    MPI_Type_free(&dt);
  }

  { // zero extent
    MPI_Datatype dt;
    MPI_Type_create_resized(yac_key_dt, 0, 0, &dt);
    MPI_Type_commit(&dt);
    UTEST_EXPECT_ABORT(
      "invalid datatype of the data elements", MPI_COMM_WORLD,
      yac_dist_sort_return(sort, utest_data, dt, utest_results));
    MPI_Type_free(&dt);
  }

  // a valid datatype still works afterwards
  yac_key_type * sorted_keys =
    malloc(yac_dist_sort_get_count(sort) * sizeof(*sorted_keys));
  for (size_t i = 0; i < yac_dist_sort_get_count(sort); ++i) {
    sorted_keys[i] = *yac_dist_sort_get_key(sort, i);
  }
  yac_dist_sort_return(sort, sorted_keys, yac_key_dt, utest_results);
  free(sorted_keys);
  if ((utest_results[0] != keys[0]) || (utest_results[1] != keys[1])) {
    PUT_ERR("ERROR in yac_dist_sort_return (after invalid datatype)");
  }

  yac_dist_sort_delete(sort);
}

static int compare_keys(
  yac_key_type const * a, yac_key_type const * b, size_t key_len) {

  int ret = 0;
  for (size_t i = 0; (ret == 0) && (i < key_len); ++i) {
    ret = (a[i] > b[i]) - (a[i] < b[i]);
  }
  return ret;
}

// owner of key idx: 0 - round robin, 1 - blocks, 2 - reversed blocks,
// 3 - all on the last process
static int get_owner(size_t idx, size_t count, int size, int variant) {

  int owner;
  switch (variant) {
    case (0):
      owner = (int)(idx % (size_t)size);
      break;
    case (1):
      owner = (int)((idx * (size_t)size) / count);
      break;
    case (2):
      owner = size - 1 - (int)((idx * (size_t)size) / count);
      break;
    default:
      owner = size - 1;
      break;
  }
  return owner;
}
