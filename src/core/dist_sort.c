// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <mpi.h>
#include "dist_sort.h"
#include "yac_mpi_internal.h"
#include "utils_core.h"

//! number of values per key compared by \ref compare_keys
//! (file-scope, since qsort passes no context to the comparison)
static size_t key_cmp_len = 0;

//! key record: key values and origin of a key
struct key_record {
  size_t orig_pos;    //!< index of the key on its origin process
  int orig_rank;      //!< rank of the origin process
  yac_key_type key[]; //!< key values
};

//! candidate for the splitting key of \ref sort_key_records
struct key_cand {
  size_t weight;      //!< number of records of the process
  yac_key_type key[]; //!< median key of the process
};

struct yac_dist_sort {
  struct key_record * records; //!< sorted local records
  size_t num_records;          //!< number of local records
  size_t rec_size;             //!< size of a record in bytes
  size_t count;                //!< number of keys from this process
  struct yac_group_comm group_comm; //!< group of all processes
};

// size of a struct with a flexible array of num_values key values
#define FLEX_SIZE(type, num_values) \
  (sizeof(struct type) + (num_values) * sizeof(yac_key_type))

// MPI datatype of a struct of size `size`, whose last member is a flexible
// array of `num_values` key values
static MPI_Datatype create_flex_dt(
  int num_members, int * blocklengths, MPI_Aint const * displs,
  MPI_Datatype const * types, size_t num_values, size_t size,
  MPI_Comm comm) {

  YAC_ASSERT(num_values <= INT_MAX, "key length exceeds INT_MAX")
  blocklengths[num_members - 1] = (int)num_values;
  MPI_Datatype dt;
  yac_mpi_call(
    MPI_Type_create_struct(num_members, blocklengths, displs, types, &dt),
    comm);
  return yac_create_resized(dt, size, comm);
}

static MPI_Datatype create_key_record_dt(size_t num_values, MPI_Comm comm) {

  int blocklengths[] = {1, 1, 0};
  MPI_Aint const displs[] =
    {(MPI_Aint)offsetof(struct key_record, orig_pos),
     (MPI_Aint)offsetof(struct key_record, orig_rank),
     (MPI_Aint)offsetof(struct key_record, key)};
  MPI_Datatype const types[] = {YAC_MPI_SIZE_T, MPI_INT, yac_key_dt};
  return
    create_flex_dt(
      3, blocklengths, displs, types, num_values,
      FLEX_SIZE(key_record, num_values), comm);
}

static MPI_Datatype create_key_cand_dt(size_t num_values, MPI_Comm comm) {

  int blocklengths[] = {1, 0};
  MPI_Aint const displs[] =
    {(MPI_Aint)offsetof(struct key_cand, weight),
     (MPI_Aint)offsetof(struct key_cand, key)};
  MPI_Datatype const types[] = {YAC_MPI_SIZE_T, yac_key_dt};
  return
    create_flex_dt(
      2, blocklengths, displs, types, num_values,
      FLEX_SIZE(key_cand, num_values), comm);
}

// element i of an array with elements of `stride` bytes
static inline void * get_strided_elem(void * array, size_t stride, size_t i) {
  return (unsigned char *)array + i * stride;
}

// key of record i
static inline yac_key_type * get_record_key(
  struct key_record * records, size_t rec_size, size_t i) {
  return ((struct key_record *)get_strided_elem(records, rec_size, i))->key;
}

// compares two keys of key_cmp_len values
static int compare_keys(yac_key_type const * a, yac_key_type const * b) {

  int ret = 0;
  for (size_t i = 0; (ret == 0) && (i < key_cmp_len); ++i) {
    ret = (a[i] > b[i]) - (a[i] < b[i]);
  }
  return ret;
}

static int compare_key_records(void const * a, void const * b) {

  return
    compare_keys(
      ((struct key_record const *)a)->key,
      ((struct key_record const *)b)->key);
}

static int compare_key_cands(void const * a, void const * b) {

  return
    compare_keys(
      ((struct key_cand const *)a)->key, ((struct key_cand const *)b)->key);
}

// number of records ordering before `key` (or not after it, if `upper`)
static size_t key_records_bound(
  struct key_record * records, size_t num_records, size_t rec_size,
  yac_key_type const * key, int upper) {

  size_t lo = 0, hi = num_records;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    struct key_record * rec = get_strided_elem(records, rec_size, mid);
    int cmp = compare_keys(rec->key, key);
    if ((cmp < 0) || (upper && (cmp == 0))) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  return lo;
}

/**
 * Weighted median of the candidates
 * @param[in,out] cands        candidates (sorted by key on return)
 * @param[in]     num_cands    number of candidates (at least one)
 * @param[in]     cand_size    size of a candidate in bytes
 * @param[in]     total_weight sum of the weights of all candidates
 * @return first candidate, in key order, at which the accumulated weight
 *         reaches half of `total_weight`
 * @remark candidates: median keys of the processes, weighted by their
 *         numbers of records; result: approximation of the median key of
 *         all records
 */
static struct key_cand const * weighted_median_key(
  struct key_cand * cands, size_t num_cands, size_t cand_size,
  size_t total_weight) {

  qsort(cands, num_cands, cand_size, compare_key_cands);

  struct key_cand const * last =
    get_strided_elem(cands, cand_size, num_cands - 1);
  struct key_cand const * median = last;
  size_t accu = 0;
  // (stops at the first candidate reaching half of the total weight)
  for (size_t i = 0; (median == last) && (i < num_cands); ++i) {
    struct key_cand const * cand = get_strided_elem(cands, cand_size, i);
    accu += cand->weight;
    if (2 * accu >= total_weight) {
      median = cand;
    }
  }
  return median;
}

/**
 * Splitting key of a bisection step of \ref sort_key_records
 * @param[in]  records     sorted local records
 * @param[in]  num_records number of local records
 * @param[in]  rec_size    size of a record in bytes
 * @param[in]  key_len     number of values per key
 * @param[out] cands       buffer for (size of `group_comm`) + 1 candidates
 * @param[in]  cand_size   size of a candidate in bytes
 * @param[in]  cand_dt     MPI datatype of a candidate
 * @param[in]  group_comm  group communicator
 * @param[out] total_count number of records of all processes of the group
 * @return weighted median of the local median keys of the processes of the
 *         group (see \ref weighted_median_key; `NULL`, if the group has no
 *         records); points into `cands`
 * @remark collective on `group_comm`
 */
static struct key_cand const * get_splitting_key(
  struct key_record * records, size_t num_records, size_t rec_size,
  size_t key_len, struct key_cand * cands, size_t cand_size,
  MPI_Datatype cand_dt, struct yac_group_comm group_comm,
  size_t * total_count) {

  int group_size = yac_group_comm_get_size(group_comm);

  // local candidate: median key of the local records
  struct key_cand * local_cand =
    get_strided_elem(cands, cand_size, (size_t)group_size);
  if (num_records > 0) {
    struct key_record const * median_rec =
      get_strided_elem(records, rec_size, num_records / 2);
    memcpy(local_cand->key, median_rec->key, key_len * sizeof(yac_key_type));
  } else {
    memset(local_cand->key, 0, key_len * sizeof(yac_key_type));
  }
  local_cand->weight = num_records;

  // candidates of all processes of the group (without empty processes)
  yac_allgather_group(local_cand, cands, 1, cand_dt, cand_size, group_comm);
  *total_count = 0;
  size_t num_cands = 0;
  for (int i = 0; i < group_size; ++i) {
    struct key_cand * cand = get_strided_elem(cands, cand_size, (size_t)i);
    if (cand->weight > 0) {
      *total_count += cand->weight;
      if (num_cands != (size_t)i) {
        memmove(
          get_strided_elem(cands, cand_size, num_cands), cand, cand_size);
      }
      ++num_cands;
    }
  }

  return
    (*total_count > 0)?
      weighted_median_key(cands, num_cands, cand_size, *total_count):NULL;
}

/**
 * Split of the records and of the group in a bisection step of
 * \ref sort_key_records
 * @param[in]  records             sorted local records
 * @param[in]  num_records         number of local records
 * @param[in]  rec_size            size of a record in bytes
 * @param[in]  split_key           splitting key (\ref get_splitting_key)
 * @param[in]  total_count         number of records of all processes of the
 *                                 group
 * @param[in]  group_comm          group communicator
 * @param[out] all_bounds          buffer for (size of `group_comm`) * 3
 *                                 values
 * @param[out] all_bucket_sizes    number of local records below and not
 *                                 below the split of each process
 * @param[out] global_bucket_sizes number of records below and not below the
 *                                 split of all processes
 * @return split rank: the processes below it receive the records below the
 *         split, the others the remaining records
 * @remark the records are split either before or after the splitting key,
 *         whichever is closer to the median (the ranks are divided in
 *         proportion to the records, hence any split is correct; close to
 *         the median: small rounding error of the split rank; both bounds:
 *         no empty part, if the splitting key has many copies)
 * @remark if all keys are identical, all records go to the first process
 * @remark collective on `group_comm`
 */
static int determine_split(
  struct key_record * records, size_t num_records, size_t rec_size,
  yac_key_type const * split_key, size_t total_count,
  struct yac_group_comm group_comm, size_t (*all_bounds)[3],
  size_t (*all_bucket_sizes)[2], size_t global_bucket_sizes[2]) {

  int group_size = yac_group_comm_get_size(group_comm);

  // numbers of local records before and not after the splitting key
  size_t bounds[3] =
    {key_records_bound(records, num_records, rec_size, split_key, 0),
     key_records_bound(records, num_records, rec_size, split_key, 1),
     num_records};
  yac_allgather_size_t(bounds, &(all_bounds[0][0]), 3, group_comm);
  size_t global_bounds[2] = {0, 0};
  for (int i = 0; i < group_size; ++i) {
    global_bounds[0] += all_bounds[i][0];
    global_bounds[1] += all_bounds[i][1];
  }

  // bound closer to the median
  size_t dist_lower =
    (2 * global_bounds[0] > total_count)?
      (2 * global_bounds[0] - total_count):
      (total_count - 2 * global_bounds[0]);
  size_t dist_upper =
    (2 * global_bounds[1] > total_count)?
      (2 * global_bounds[1] - total_count):
      (total_count - 2 * global_bounds[1]);
  int bound_idx = dist_upper < dist_lower;
  size_t global_low_count = global_bounds[bound_idx];

  int split_rank;
  if ((global_low_count == 0) || (global_low_count == total_count)) {
    // all keys are identical
    split_rank = 1;
    for (int i = 0; i < group_size; ++i) {
      all_bucket_sizes[i][0] = all_bounds[i][2];
      all_bucket_sizes[i][1] = 0;
    }
    global_low_count = total_count;
  } else {
    split_rank =
      (int)((global_low_count * (size_t)group_size + total_count / 2) /
            total_count);
    split_rank = MIN(MAX(split_rank, 1), group_size - 1);
    for (int i = 0; i < group_size; ++i) {
      all_bucket_sizes[i][0] = all_bounds[i][bound_idx];
      all_bucket_sizes[i][1] = all_bounds[i][2] - all_bounds[i][bound_idx];
    }
  }
  global_bucket_sizes[0] = global_low_count;
  global_bucket_sizes[1] = total_count - global_low_count;

  return split_rank;
}

/**
 * Redistribution of the records in a bisection step of
 * \ref sort_key_records
 * @param[in,out] records             sorted local records
 * @param[in,out] num_records         number of local records
 * @param[in]     rec_size            size of a record in bytes
 * @param[in]     rec_dt              MPI datatype of a record
 * @param[in]     split_rank          split rank (\ref determine_split)
 * @param[in]     global_bucket_sizes see \ref determine_split
 * @param[in]     all_bucket_sizes    see \ref determine_split
 * @param[out]    int_buffer          buffer for (size of `group_comm`) * 4
 *                                    values
 * @param[in]     group_comm          group communicator
 * @remark the records below the split move to the processes below
 *         `split_rank`, the others to the remaining processes; afterwards,
 *         the local records are sorted
 * @remark collective on `group_comm`
 */
static void redistribute_records(
  struct key_record ** records, size_t * num_records, size_t rec_size,
  MPI_Datatype rec_dt, int split_rank, size_t global_bucket_sizes[2],
  size_t (*all_bucket_sizes)[2], int * int_buffer,
  struct yac_group_comm group_comm) {

  int group_rank = yac_group_comm_get_rank(group_comm);
  int group_size = yac_group_comm_get_size(group_comm);

  int * sendcounts = int_buffer + 0 * group_size;
  int * sdispls =    int_buffer + 1 * group_size;
  int * recvcounts = int_buffer + 2 * group_size;
  int * rdispls =    int_buffer + 3 * group_size;

  yac_group_comm_split_sendcounts(
    group_rank, split_rank, group_size, global_bucket_sizes,
    all_bucket_sizes, sendcounts, sdispls);
  size_t new_num_records;
  yac_group_comm_split_recvcounts(
    group_rank, split_rank, group_size, global_bucket_sizes,
    all_bucket_sizes, recvcounts, rdispls, &new_num_records);
  struct key_record * new_records = xmalloc(new_num_records * rec_size);
  yac_alltoallv_p2p_group(
    *records, sendcounts, sdispls, new_records, recvcounts, rdispls,
    rec_size, rec_dt, group_comm);
  free(*records);

  // (one sorted block per sender: natural merge sort, O(n log(blocks)))
  yac_mergesort(new_records, new_num_records, rec_size, compare_key_records);

  *records = new_records;
  *num_records = new_num_records;
}

/**
 * Distributed sort of key records
 * @param[in,out] records_     records
 * @param[in,out] num_records_ number of local records
 * @param[in]     rec_size     size of a record in bytes
 * @param[in]     key_len      number of values per key
 * @param[in]     rec_dt       MPI datatype of a record
 * @param[in]     group_comm   group communicator
 * @remark recursive bisection of the key range over `group_comm`
 * @remark afterwards, the records are sorted over all processes (the
 *         concatenation of the local records in the order of the ranks is
 *         sorted), and records with identical keys are on the same process
 */
static void sort_key_records(
  struct key_record ** records_, size_t * num_records_, size_t rec_size,
  size_t key_len, MPI_Datatype rec_dt,
  struct yac_group_comm group_comm) {

  struct key_record * records = *records_;
  size_t num_records = *num_records_;
  int comm_size = yac_group_comm_get_size(group_comm);

  key_cmp_len = key_len;

  size_t cand_size = FLEX_SIZE(key_cand, key_len);
  MPI_Datatype cand_dt = create_key_cand_dt(key_len, group_comm.comm);
  struct key_cand * cands = xmalloc(((size_t)comm_size + 1) * cand_size);
  size_t (*all_bounds)[3] = xmalloc((size_t)comm_size * sizeof(*all_bounds));
  size_t (*all_bucket_sizes)[2] =
    xmalloc((size_t)comm_size * sizeof(*all_bucket_sizes));
  int * int_buffer = xmalloc(4 * (size_t)comm_size * sizeof(*int_buffer));

  // sort the local records (initial state of the loop below)
  qsort(records, num_records, rec_size, compare_key_records);

  // recursive bisection of the key range over the group
  // (the local records are sorted at the start of each iteration)
  while (yac_group_comm_get_size(group_comm) > 1) {

    // splitting key (none, if the group has no records)
    size_t total_count;
    struct key_cand const * split_cand =
      get_splitting_key(
        records, num_records, rec_size, key_len, cands, cand_size, cand_dt,
        group_comm, &total_count);
    if (split_cand == NULL) {
      break;
    }

    // split of the records and of the group
    size_t global_bucket_sizes[2];
    int split_rank =
      determine_split(
        records, num_records, rec_size, split_cand->key, total_count,
        group_comm, all_bounds, all_bucket_sizes, global_bucket_sizes);

    // move the records below the split to the lower part of the group and
    // the others to the upper part
    redistribute_records(
      &records, &num_records, rec_size, rec_dt, split_rank,
      global_bucket_sizes, all_bucket_sizes, int_buffer, group_comm);

    // continue with the part of the group that contains this process
    // (lower part: ranks below split_rank, upper part: the others)
    struct yac_group_comm local_group_comm, remote_group_comm;
    yac_group_comm_split(
      group_comm, split_rank, &local_group_comm, &remote_group_comm);
    group_comm = local_group_comm;
  }

  free(int_buffer);
  free(all_bucket_sizes);
  free(all_bounds);
  free(cands);
  yac_mpi_call(MPI_Type_free(&cand_dt), group_comm.comm);

  *records_ = records;
  *num_records_ = num_records;
}

struct yac_dist_sort * yac_dist_sort_new(
  yac_key_type const * keys, size_t key_len, size_t count, MPI_Comm comm) {

  YAC_ASSERT(key_len > 0, "invalid key length (has to be > 0)")

  struct yac_dist_sort * sort = xmalloc(1 * sizeof(*sort));
  sort->group_comm = yac_group_comm_new(comm);
  sort->rec_size = FLEX_SIZE(key_record, key_len);
  sort->count = count;

  int comm_rank = yac_group_comm_get_global_rank(sort->group_comm);
  MPI_Comm sort_comm = sort->group_comm.comm;

  // records of the local keys
  struct key_record * records = xmalloc(count * sort->rec_size);
  for (size_t i = 0; i < count; ++i) {
    struct key_record * rec = get_strided_elem(records, sort->rec_size, i);
    rec->orig_pos = i;
    rec->orig_rank = comm_rank;
    memcpy(rec->key, keys + i * key_len, key_len * sizeof(*keys));
  }

  MPI_Datatype rec_dt = create_key_record_dt(key_len, sort_comm);
  size_t num_records = count;
  sort_key_records(
    &records, &num_records, sort->rec_size, key_len, rec_dt,
    sort->group_comm);
  yac_mpi_call(MPI_Type_free(&rec_dt), sort_comm);

  sort->records = records;
  sort->num_records = num_records;

  return sort;
}

size_t yac_dist_sort_get_count(struct yac_dist_sort const * sort) {

  return sort->num_records;
}

yac_key_type const * yac_dist_sort_get_key(
  struct yac_dist_sort const * sort, size_t i) {

  return get_record_key(sort->records, sort->rec_size, i);
}

MPI_Comm yac_dist_sort_get_comm(struct yac_dist_sort const * sort) {

  return sort->group_comm.comm;
}

void yac_dist_sort_return(
  struct yac_dist_sort const * sort, void const * data,
  MPI_Datatype data_dt, void * results) {

  MPI_Comm comm = sort->group_comm.comm;
  int comm_size = yac_group_comm_get_global_size(sort->group_comm);
  size_t num_records = sort->num_records;
  size_t count = sort->count;

  // size of a data element: extent of its datatype
  MPI_Aint data_lb, data_extent;
  yac_mpi_call(MPI_Type_get_extent(data_dt, &data_lb, &data_extent), comm);
  YAC_ASSERT(
    (data_lb == 0) && (data_extent > 0),
    "ERROR(yac_dist_sort_return): invalid datatype of the data elements "
    "(lower bound has to be zero and extent positive)")
  size_t data_size = (size_t)data_extent;

  // message: position of the key on its origin process and data element
  size_t data_offset = sizeof(size_t);
  size_t msg_size =
    ((data_offset + data_size + sizeof(size_t) - 1) / sizeof(size_t)) *
    sizeof(size_t);
  MPI_Datatype msg_dt;
  {
    int const blocklengths[] = {1, 1};
    MPI_Aint const displs[] = {0, (MPI_Aint)data_offset};
    MPI_Datatype const types[] = {YAC_MPI_SIZE_T, data_dt};
    MPI_Datatype dt;
    yac_mpi_call(
      MPI_Type_create_struct(2, blocklengths, displs, types, &dt), comm);
    msg_dt = yac_create_resized(dt, msg_size, comm);
  }

  size_t * sendcounts, * recvcounts, * sdispls, * rdispls;
  yac_get_comm_buffers(1, &sendcounts, &recvcounts, &sdispls, &rdispls, comm);
  memset(sendcounts, 0, (size_t)comm_size * sizeof(*sendcounts));
  for (size_t i = 0; i < num_records; ++i) {
    struct key_record const * rec =
      get_strided_elem(sort->records, sort->rec_size, i);
    sendcounts[rec->orig_rank]++;
  }
  yac_generate_alltoallv_args(
    1, sendcounts, recvcounts, sdispls, rdispls, comm);
  unsigned char * send_buffer = xmalloc((num_records + count) * msg_size);
  unsigned char * recv_buffer = send_buffer + num_records * msg_size;
  for (size_t i = 0; i < num_records; ++i) {
    struct key_record const * rec =
      get_strided_elem(sort->records, sort->rec_size, i);
    unsigned char * msg =
      send_buffer + sdispls[rec->orig_rank + 1]++ * msg_size;
    memcpy(msg, &(rec->orig_pos), sizeof(rec->orig_pos));
    memcpy(
      msg + data_offset, (unsigned char const *)data + i * data_size,
      data_size);
  }
  yac_alltoallv_p2p(
    send_buffer, sendcounts, sdispls, recv_buffer, recvcounts, rdispls,
    msg_size, msg_dt, comm, "yac_dist_sort_return", __LINE__);
  for (size_t i = 0; i < count; ++i) {
    unsigned char const * msg = recv_buffer + i * msg_size;
    size_t orig_pos;
    memcpy(&orig_pos, msg, sizeof(orig_pos));
    memcpy(
      (unsigned char *)results + orig_pos * data_size, msg + data_offset,
      data_size);
  }
  free(send_buffer);
  yac_free_comm_buffers(sendcounts, recvcounts, sdispls, rdispls);
  yac_mpi_call(MPI_Type_free(&msg_dt), comm);
}

void yac_dist_sort_delete(struct yac_dist_sort * sort) {

  if (sort != NULL) {
    free(sort->records);
    yac_group_comm_delete(sort->group_comm);
    free(sort);
  }
}
