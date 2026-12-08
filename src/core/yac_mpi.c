// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <assert.h>
#include <inttypes.h>
#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <mpi.h>
#include <yaxt.h>
#include "yac_mpi_internal.h"
#include "block_partition.h"
#include "geometry.h"
#include "ensure_array_size.h"
#include "ppm/core.h"

static int mpi_initialised_by_yac = 0;
static int yaxt_initialised_by_yac = 0;
static int init_count = 0;
static int yaxt_init_count = 0;

static size_t * comm_buffer = NULL;
static size_t comm_buffer_array_size = 0;
static int comm_buffer_in_use = 0;

int yac_mpi_is_initialised() {

  int mpi_initialized;
  MPI_Initialized(&mpi_initialized);

  return mpi_initialized;
}

void yac_yaxt_init(MPI_Comm comm) {

  YAC_ASSERT(
    yac_mpi_is_initialised(), "MPI has not yet been initialised");

  YAC_ASSERT(
    (yaxt_init_count == 0) || !yaxt_initialised_by_yac,
    "yaxt was initialised by YAC. \n"
    "In case there are multiple instances of YAC in parallel, the user has "
    "to initialise yaxt such that it is available on all processes that "
    "use YAC.")

  if ((yaxt_init_count == 0) && (!xt_initialized() || xt_finalized())) {
    xt_initialize(comm);
    yaxt_initialised_by_yac = 1;
  }
  yaxt_init_count++;
}

void yac_yaxt_init_f2c(MPI_Fint comm) {

  yac_yaxt_init(MPI_Comm_f2c(comm));
}

static void yac_yaxt_cleanup() {

  if ((yaxt_init_count == 1) && yaxt_initialised_by_yac) {
    xt_finalize();
    yaxt_initialised_by_yac = 0;
  }
  yaxt_init_count--;
}

#define XSTR(s) STR(s)
#define STR(s) #s

void yac_mpi_init() {

  YAC_ASSERT_F(
    sizeof(size_t) == sizeof(YAC_MPI_SIZE_T_TYPE),
    "could not determine MPI data type for size_t "
    "(sizeof(size_t): %zu; sizeof(%s): %zu)",
    sizeof(size_t),  XSTR(YAC_MPI_SIZE_T_TYPE),
    sizeof(YAC_MPI_SIZE_T_TYPE))

  if ((init_count == 0) && (!yac_mpi_is_initialised())) {
    MPI_Init(NULL, NULL);
    mpi_initialised_by_yac = 1;
  }

  init_count++;
}

void yac_mpi_cleanup() {

  YAC_ASSERT(
    init_count > 0, "yac_mpi_cleanup called without matching yac_mpi_init")

  if (init_count == 1) {
    YAC_ASSERT(!comm_buffer_in_use, "comm_buffer still in use")
    free(comm_buffer);
    comm_buffer = NULL;
    comm_buffer_array_size = 0;
  }
  init_count--;
  yac_yaxt_cleanup();
}

void yac_mpi_finalize() {

  // releases the reference of the caller, if there is one left
  // (yac_cfinalize may follow yac_ccleanup, and the Python bindings register
  //  yac_mpi_finalize and yac_cfinalize as exit handlers)
  if (init_count > 0) {
    yac_mpi_cleanup();
  }

  // MPI is finalised once, with the last reference
  if ((init_count == 0) && mpi_initialised_by_yac) {
    yac_mpi_call(MPI_Finalize(), MPI_COMM_WORLD);
    mpi_initialised_by_yac = 0;
  }
}

// GCOVR_EXCL_START
//taken from http://beige.ucs.indiana.edu/I590/node85.html
void yac_mpi_error(int error_code, MPI_Comm comm) {
  int rank;
  MPI_Comm_rank(comm, &rank);

  char error_string[MPI_MAX_ERROR_STRING];
  int length_of_error_string, error_class;

  MPI_Error_class(error_code, &error_class);
  MPI_Error_string(error_class, error_string, &length_of_error_string);
  fprintf(stderr, "%3d: %s\n", rank, error_string);
  MPI_Abort(comm, error_code);
}
// GCOVR_EXCL_STOP

void yac_alltoallv_p2p(
  void const * send_buffer, size_t const * sendcounts, size_t const * sdispls,
  void * recv_buffer, size_t const * recvcounts, size_t const * rdispls,
  size_t dt_size, MPI_Datatype dt, MPI_Comm comm, char const * caller, int line) {

#define USE_P2P_ALLTOALLV
#ifdef USE_P2P_ALLTOALLV
  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  int req_count = 0;
  for (int i = 0; i < comm_size; ++i)
    req_count += (sendcounts[i] > 0) + (recvcounts[i] > 0);
  MPI_Request * req = xmalloc((size_t)req_count * sizeof(*req));

  req_count = 0;
  for (int j = 0, lb = comm_rank, ub = comm_size; j < 2;
       ++j, lb = 0, ub = comm_rank) {
    for (int i = lb; i < ub; ++i) {
      if (sendcounts[i] > 0) {
        YAC_ASSERT_F(
          sendcounts[i] <= INT_MAX,
          "(called from %s:%d) sendcounts[%d] = %zu exceeds INT_MAX (%d)",
          caller,  line,  i,  sendcounts[i],  (int)INT_MAX)
        yac_mpi_call(
          MPI_Isend(
            (void const *)((unsigned char *)send_buffer +
                           dt_size * sdispls[i]),
            (int)(sendcounts[i]), dt, i, 0,
            comm, req + req_count), comm);
        ++req_count;
      }
      if (recvcounts[i] > 0) {
        YAC_ASSERT_F(
          recvcounts[i] <= INT_MAX,
          "(called from %s:%d) recvcounts[%d] = %zu exceeds INT_MAX (%d)",
          caller,  line,  i,  recvcounts[i],  (int)INT_MAX)
        yac_mpi_call(
          MPI_Irecv(
            (void *)((unsigned char *)recv_buffer +
                     dt_size * rdispls[i]),
            (int)(recvcounts[i]), dt, i, 0,
            comm, req + req_count), comm);
        ++req_count;
      }
    }
  }
  yac_mpi_call(MPI_Waitall(req_count, req, MPI_STATUSES_IGNORE), comm);
  free(req);
#else // USE_P2P_ALLTOALLV
  int comm_size;
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);
  int * int_buffer = xmalloc(4 * comm_size * sizeof(*int_buffer));
  int * int_sendcounts = int_buffer + 0 * comm_size;
  int * int_sdispls    = int_buffer + 1 * comm_size;
  int * int_recvcounts = int_buffer + 2 * comm_size;
  int * int_rdispls    = int_buffer + 3 * comm_size;
  for (int i = 0; i < comm_size; ++i) {
    YAC_ASSERT_F(
      sendcounts[i] <= INT_MAX,
      "(called from %s:%d) sendcounts[%d] = %zu exceeds INT_MAX (%d)",
      caller,  line,  i,  sendcounts[i],  (int)INT_MAX)
    YAC_ASSERT_F(
      sdispls[i] <= INT_MAX,
      "(called from %s:%d) sdispls[%d] = %zu exceeds INT_MAX (%d)",
      caller,  line,  i,  sdispls[i],  (int)INT_MAX)
    YAC_ASSERT_F(
      recvcounts[i] <= INT_MAX,
      "(called from %s:%d) recvcounts[%d] = %zu exceeds INT_MAX (%d)",
      caller,  line,  i,  recvcounts[i],  (int)INT_MAX)
    YAC_ASSERT_F(
      rdispls[i] <= INT_MAX,
      "(called from %s:%d) rdispls[%d] = %zu exceeds INT_MAX (%d)",
      caller,  line,  i,  rdispls[i],  (int)INT_MAX)
    int_sendcounts[i] = (int)(sendcounts[i]);
    int_sdispls[i] = (int)(sdispls[i]);
    int_recvcounts[i] = (int)(recvcounts[i]);
    int_rdispls[i] = (int)(rdispls[i]);
  }
  /* some MPI implementations reject a NULL buffer, even one that they never
   * touch because no element is exchanged through it. The two addresses are
   * distinct, because a collective must not alias its buffers.
   * (the p2p branch above needs no such substitution, as it skips the
   * messages of size zero altogether) */
  char dummy[2];
  if (send_buffer == NULL) send_buffer = dummy + 0;
  if (recv_buffer == NULL) recv_buffer = dummy + 1;

  yac_mpi_call(
    MPI_Alltoallv(send_buffer, int_sendcounts, int_sdispls, dt,
                  recv_buffer, int_recvcounts, int_rdispls, dt, comm), comm);
  free(int_buffer);
#endif // USE_P2P_ALLTOALLV
}

#define YAC_ALLTOALL_P2P_TYPE(NAME, TYPE, TYPE_SIZE, MPI_TYPE) \
  void yac_alltoallv_ ## NAME ## _p2p( \
    TYPE const * send_buffer, size_t const * sendcounts, size_t const * sdispls, \
    TYPE * recv_buffer, size_t const * recvcounts, size_t const * rdispls, \
    MPI_Comm comm, char const * caller, int line) { \
    yac_alltoallv_p2p( \
      (void const *)send_buffer, sendcounts, sdispls, \
      (void *)recv_buffer, recvcounts, rdispls, \
      TYPE_SIZE, MPI_TYPE, comm, caller, line); \
  }

YAC_ALLTOALL_P2P_TYPE(int, int, sizeof(int), MPI_INT)
YAC_ALLTOALL_P2P_TYPE(yac_int, yac_int, sizeof(yac_int), yac_int_dt)
YAC_ALLTOALL_P2P_TYPE(uint64, uint64_t, sizeof(uint64_t), MPI_UINT64_T)
YAC_ALLTOALL_P2P_TYPE(packed, void, 1, MPI_PACKED)
YAC_ALLTOALL_P2P_TYPE(dble, double, sizeof(double), MPI_DOUBLE)
YAC_ALLTOALL_P2P_TYPE(size_t, size_t, sizeof(size_t), YAC_MPI_SIZE_T)

void yac_alltoallv_p2p_group(
  void const * send_buffer, int const * sendcounts, int const * sdispls,
  void * recv_buffer, int const * recvcounts, int const * rdispls,
  size_t dt_size, MPI_Datatype dt, struct yac_group_comm group_comm) {

  MPI_Comm comm = group_comm.comm;
  int comm_rank;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);
  int rank = comm_rank - group_comm.start;

  int req_count = 0;
  for (int i = 0; i < group_comm.size; ++i)
    req_count += (sendcounts[i] > 0) + (recvcounts[i] > 0);
  MPI_Request * req = xmalloc((size_t)req_count * sizeof(*req));

  req_count = 0;
  for (int j = 0, lb = rank, ub = group_comm.size; j < 2;
       ++j, lb = 0, ub = rank) {
    for (int i = lb; i < ub; ++i) {
      if (sendcounts[i] > 0) {

        yac_mpi_call(
          MPI_Isend(
            (void const *)((unsigned char *)send_buffer +
                           dt_size * (size_t)(sdispls[i])),
            sendcounts[i], dt, i + group_comm.start, 0,
            comm, req + req_count), comm);
        ++req_count;
      }
      if (recvcounts[i] > 0) {
        yac_mpi_call(
          MPI_Irecv(
            (void *)((unsigned char *)recv_buffer +
                     dt_size * (size_t)(rdispls[i])),
            recvcounts[i], dt, i + group_comm.start, 0,
            comm, req + req_count), comm);
        ++req_count;
      }
    }
  }
  yac_mpi_call(MPI_Waitall(req_count, req, MPI_STATUSES_IGNORE), comm);
  free(req);
}

static int nearest_power_of_two(int x) {
  int power = 1;

  while(power < x) power *= 2;

  return power / 2;
}

// based on https://doi.org/10.1016/j.parco.2017.08.004
void yac_allreduce_sum_dble(
  double * buffer, int count, struct yac_group_comm group_comm) {

  int comm_rank;
  yac_mpi_call(MPI_Comm_rank(group_comm.comm, &comm_rank), group_comm.comm);

  int rank = comm_rank - group_comm.start;
  int pof2 = nearest_power_of_two(group_comm.size);
  int rem = group_comm.size - pof2;
  int my_rank;
  double * recv_buffer = xmalloc((size_t)count * sizeof(*recv_buffer));

  if (rank < 2 * rem) {

    if (rank & 1) {
      yac_mpi_call(
        MPI_Recv(
          (void*)recv_buffer, count, MPI_DOUBLE, rank - 1 + group_comm.start, 0,
          group_comm.comm, MPI_STATUS_IGNORE), group_comm.comm);
      for (int i = 0; i < count; ++i) buffer[i] += recv_buffer[i];
      my_rank = rank / 2;
    } else {
      yac_mpi_call(
        MPI_Send(
          (void const *)buffer, count, MPI_DOUBLE, rank + 1 + group_comm.start,
          0, group_comm.comm), group_comm.comm);
      my_rank = -1;
    }
  } else {
    my_rank = rank - rem;
  }
  if (my_rank != -1) {
    int mask = 1;
    while (mask < pof2) {
      int newdst = my_rank ^ mask;
      int dst;
      if (newdst < rem) dst = newdst * 2 + 1;
      else              dst = newdst + rem;
      yac_mpi_call(
        MPI_Sendrecv(
          (void const*)buffer, count, MPI_DOUBLE, dst + group_comm.start, 0,
          (void*)recv_buffer, count, MPI_DOUBLE, dst + group_comm.start, 0,
          group_comm.comm, MPI_STATUS_IGNORE),
        group_comm.comm);
      for (int i = 0; i < count; ++i) buffer[i] += recv_buffer[i];
      mask <<= 1;
    }
  }
  free(recv_buffer);
  if (rank < 2 * rem) {
    if (rank & 1) {
      yac_mpi_call(
        MPI_Send(
          (void const*)buffer, count, MPI_DOUBLE, rank - 1 + group_comm.start,
          0, group_comm.comm), group_comm.comm);
    } else {
      yac_mpi_call(
        MPI_Recv(
          (void*)buffer, count, MPI_DOUBLE, rank + 1 + group_comm.start, 0,
          group_comm.comm, MPI_STATUS_IGNORE), group_comm.comm);
    }
  }
}

static int log2_(int x) {
  if (x <= 1) return 0;
  int l2 = 0;
  while (x >>= 1) ++l2;
  return l2;
}

// based on https://doi.org/10.1109/71.642949
void yac_allgather_group(
  void const * sendbuf, void * recvbuf, int count, MPI_Datatype dt,
  size_t dt_size, struct yac_group_comm group_comm) {

  int comm_rank;
  yac_mpi_call(MPI_Comm_rank(group_comm.comm, &comm_rank), group_comm.comm);
  int rank = comm_rank - group_comm.start;

  unsigned char * temp =
    xmalloc((size_t)group_comm.size * (size_t)count * dt_size);
  size_t blk_size = (size_t)count * dt_size;

  int lg2 = log2_(group_comm.size);
  memcpy(temp, sendbuf, blk_size);
  int nblk = 1;
  int curr_len = count;

  for (int r = 0; r < lg2; ++r) {
    int dst = (rank - nblk + group_comm.size) % group_comm.size;
    int src = (rank + nblk) % group_comm.size;
    yac_mpi_call(
      MPI_Sendrecv(
        (void const*)temp, curr_len, dt, dst + group_comm.start, 0,
        (void *)(temp + (size_t)curr_len * dt_size), curr_len, dt,
        src + group_comm.start, 0, group_comm.comm, MPI_STATUS_IGNORE),
      group_comm.comm);
    nblk *= 2;
    curr_len *= 2;
  }
  int rest = count * group_comm.size - curr_len;
  int dst = (rank - nblk + group_comm.size) % group_comm.size;
  int src = (rank + nblk) % group_comm.size;
  yac_mpi_call(
    MPI_Sendrecv(
      (void const*)temp, rest, dt, dst + group_comm.start, 0,
      (void*)(temp + (size_t)curr_len * dt_size), rest, dt,
      src + group_comm.start, 0, group_comm.comm, MPI_STATUS_IGNORE),
    group_comm.comm);
  memcpy((unsigned char *)recvbuf + blk_size * (size_t)rank,
         temp, blk_size * (size_t)(group_comm.size - rank));
  memcpy(recvbuf, temp + blk_size * (size_t)(group_comm.size - rank),
         blk_size * (size_t)rank);

  free(temp);
}

void yac_allgather_size_t(
  const size_t * sendbuf, size_t * recvbuf, int count,
  struct yac_group_comm group_comm) {

  yac_allgather_group(
    sendbuf, recvbuf, count, YAC_MPI_SIZE_T, sizeof(*sendbuf), group_comm);
}

void yac_bcast_group(
  void * buffer, int count, MPI_Datatype datatype, int root,
  struct yac_group_comm group_comm) {

  int comm_rank;
  yac_mpi_call(MPI_Comm_rank(group_comm.comm, &comm_rank), group_comm.comm);
  int rank = comm_rank - group_comm.start;

  // if root is not part of the group
  if ((root < group_comm.start) ||
      (root >= group_comm.start + group_comm.size)) {

    if (comm_rank == root) {
      yac_mpi_call(
        MPI_Send(
          (void const*)buffer, count, datatype, group_comm.start, 0,
          group_comm.comm), group_comm.comm);
      return;
    } else if (comm_rank == group_comm.start) {
      yac_mpi_call(
        MPI_Recv(
          buffer, count, datatype, root, 0, group_comm.comm,
          MPI_STATUS_IGNORE), group_comm.comm);
    }
    root = 0;
  } else {
    root -= group_comm.start;
  }

  // if not root, receive data
  if (rank != root) {

    int temp_rank = (group_comm.size + rank - root) % group_comm.size;
    int bit = 1;

    while (bit <= temp_rank) bit <<= 1;
    bit >>= 1;

    int src_rank =
      (((temp_rank ^ bit) + root) % group_comm.size) + group_comm.start;

    yac_mpi_call(
      MPI_Recv(buffer, count, datatype, src_rank, 0, group_comm.comm,
               MPI_STATUS_IGNORE), group_comm.comm);
  }

  // relative rank in respect to root
  int temp_rank = (group_comm.size + rank - root) % group_comm.size;
  int bit = 1, send_rank;

  while(bit <= temp_rank) bit <<= 1;

  while ((send_rank = temp_rank | bit) < group_comm.size) {

    bit <<= 1;

    send_rank = ((send_rank + root) % group_comm.size) + group_comm.start;

    yac_mpi_call(
      MPI_Send(
        (void const*)buffer, count, datatype, send_rank, 0, group_comm.comm),
      group_comm.comm);
  }
}

struct yac_group_comm yac_group_comm_new(MPI_Comm comm) {

  struct yac_group_comm group_comm;
  group_comm.start = 0;
  yac_mpi_call(MPI_Comm_size(comm, &(group_comm.size)), comm);
  yac_mpi_call(MPI_Comm_dup(comm, &(group_comm.comm)), comm);

  return group_comm;
}

void yac_group_comm_delete(struct yac_group_comm group_comm) {

  yac_mpi_call(MPI_Comm_free(&(group_comm.comm)), group_comm.comm);
}

int yac_group_comm_get_rank(struct yac_group_comm group_comm) {
  return yac_group_comm_get_global_rank(group_comm) - group_comm.start;
}

int yac_group_comm_get_size(struct yac_group_comm group_comm) {
  return group_comm.size;
}

int yac_group_comm_get_global_rank(struct yac_group_comm group_comm) {
  int comm_rank;
  yac_mpi_call(MPI_Comm_rank(group_comm.comm, &comm_rank), group_comm.comm);
  return comm_rank;
}

int yac_group_comm_get_global_size(struct yac_group_comm group_comm) {
  int comm_size;
  yac_mpi_call(MPI_Comm_size(group_comm.comm, &comm_size), group_comm.comm);
  return comm_size;
}

void yac_group_comm_split(
  struct yac_group_comm group_comm, int split_rank,
  struct yac_group_comm * local_group_comm,
  struct yac_group_comm * remote_group_comm) {

  int comm_rank;
  MPI_Comm comm = group_comm.comm;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);

  YAC_ASSERT(
    (split_rank >= 0) && (split_rank < group_comm.size), "invalid split rank")

  int start[2] = {group_comm.start, group_comm.start + split_rank};
  int size[2] = {split_rank, group_comm.size - split_rank};
  int local_idx = (comm_rank - group_comm.start) >= split_rank;

  local_group_comm->start = start[local_idx];
  local_group_comm->size = size[local_idx];
  local_group_comm->comm = comm;
  remote_group_comm->start = start[local_idx^1];
  remote_group_comm->size = size[local_idx^1];
  remote_group_comm->comm = comm;
}

void yac_group_comm_split_recvcounts(
  int comm_rank, int split_rank, int comm_size,
  size_t global_sizes[2], size_t (*all_bucket_sizes)[2],
  int * counts, int * displs, size_t * recv_count) {

  int color = comm_rank >= split_rank;

  int split_comm_size = split_rank;
  int split_comm_rank = comm_rank;
  if (color) {
    split_comm_rank -= split_comm_size;
    split_comm_size = comm_size - split_comm_size;
  }

  size_t global_size = global_sizes[color];
  size_t local_interval_start =
    (size_t)
      (((long long)global_size * (long long)split_comm_rank +
        (long long)(split_comm_size - 1)) /
       (long long)split_comm_size);
  size_t local_interval_end =
    (size_t)
      (((long long)global_size * (long long)(split_comm_rank+1) +
        (long long)(split_comm_size - 1)) /
      (long long)split_comm_size);

  *recv_count = (size_t)(local_interval_end - local_interval_start);

  size_t start_idx = 0;
  for (int i = 0; i < comm_size; ++i) {

    size_t next_start_idx = start_idx + all_bucket_sizes[i][color];
    size_t interval_start = MAX(start_idx, local_interval_start);
    size_t interval_end = MIN(next_start_idx, local_interval_end);

    if (interval_start < interval_end) {

      size_t count = interval_end - interval_start;
      size_t disp = interval_start - local_interval_start;

      YAC_ASSERT(
        (count <= INT_MAX) && (disp <= INT_MAX), "invalid interval")

      counts[i] = (int)count;
      displs[i] = (int)disp;
    } else {
      counts[i] = 0;
      displs[i] = 0;
    }

    start_idx = next_start_idx;
  }
}

void yac_group_comm_split_sendcounts(
  int comm_rank, int split_rank, int comm_size,
  size_t global_sizes[2], size_t (*all_bucket_sizes)[2],
  int * counts, int * displs) {

  size_t U_size = all_bucket_sizes[comm_rank][0];

  size_t local_interval_start[2] = {0, 0};
  size_t local_interval_end[2];
  for (int i = 0; i < comm_rank; ++i)
    for (int j = 0; j < 2; ++j)
      local_interval_start[j] += all_bucket_sizes[i][j];
  for (int j = 0; j < 2; ++j)
    local_interval_end[j] =
      local_interval_start[j] + all_bucket_sizes[comm_rank][j];

  int comm_sizes[2] = {split_rank, comm_size - split_rank};

  size_t start_idx[2] = {0,0};
  for (int i = 0; i < comm_size; ++i) {

    int color = i >= split_rank;
    size_t global_size = global_sizes[color];
    int split_comm_rank = i - (color?(split_rank):0);
    int split_comm_size = comm_sizes[color];
    size_t next_start_idx =
      (size_t)(
        ((long long)global_size * (long long)(split_comm_rank + 1) +
         (long long)(split_comm_size - 1)) /
        (long long)split_comm_size);
    size_t interval_start = MAX(start_idx[color], local_interval_start[color]);
    size_t interval_end = MIN(next_start_idx, local_interval_end[color]);

    if (interval_start < interval_end) {

      size_t count = interval_end - interval_start;
      size_t disp = interval_start - local_interval_start[color] +
                      ((color)?(U_size):(0));

      YAC_ASSERT(
        (count <= INT_MAX) && (disp <= INT_MAX), "invalid interval")

      counts[i] = (int)count;
      displs[i] = (int)disp;
    } else {
      counts[i] = 0;
      displs[i] = 0;
    }

    start_idx[color] = next_start_idx;
  }
}

MPI_Datatype yac_get_bounding_circle_mpi_datatype(MPI_Comm comm) {

  struct bounding_circle dummy = {0};
  MPI_Datatype bnd_circle_dt;
  enum {NUM_MEMBERS = 3};
  int array_of_blocklengths[NUM_MEMBERS] = {3, 1, 1};
  MPI_Aint array_of_displacements[NUM_MEMBERS];
  {
    MPI_Aint base_addr;
    yac_mpi_call(MPI_Get_address(&dummy, &base_addr), comm);
    yac_mpi_call(
      MPI_Get_address(
        &(dummy.base_vector[0]),
        &array_of_displacements[0]), comm);
    array_of_displacements[0] -= base_addr;
    yac_mpi_call(
      MPI_Get_address(
        &(dummy.inc_angle.sin),
        &array_of_displacements[1]), comm);
    array_of_displacements[1] -= base_addr;
    yac_mpi_call(
      MPI_Get_address(
        &(dummy.inc_angle.cos),
        &array_of_displacements[2]), comm);
    array_of_displacements[2] -= base_addr;
  }
  const MPI_Datatype array_of_types[NUM_MEMBERS] =
    {MPI_DOUBLE, MPI_DOUBLE, MPI_DOUBLE};
  yac_mpi_call(
    MPI_Type_create_struct(
      NUM_MEMBERS, array_of_blocklengths, array_of_displacements,
      array_of_types, &bnd_circle_dt), comm);
  return yac_create_resized(bnd_circle_dt, sizeof(dummy), comm);
}

MPI_Datatype yac_create_resized(
  MPI_Datatype dt, size_t new_size, MPI_Comm comm) {

  MPI_Datatype resized_dt;

#define OPENMPI_WORKAROUND
#ifdef OPENMPI_WORKAROUND
  MPI_Aint lb, extent;
  MPI_Type_get_extent(dt, &lb, &extent);
  yac_mpi_call(
    MPI_Type_create_resized(dt, lb, (MPI_Aint)new_size, &resized_dt), comm);
#else
  yac_mpi_call(
    MPI_Type_create_resized(dt, 0, (MPI_Aint)new_size, &resized_dt), comm);
#endif
#undef OPENMPI_WORKAROUND
  yac_mpi_call(MPI_Type_free(&dt), comm);
  yac_mpi_call(MPI_Type_commit(&resized_dt), comm);
  return resized_dt;
}

void yac_generate_alltoallv_args(
  int count, size_t const * sendcounts, size_t * recvcounts,
  size_t * sdispls, size_t * rdispls, MPI_Comm comm) {

  int comm_size;
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  // exchange the number of requested points
  yac_mpi_call(
    MPI_Alltoall(
      (void const*)sendcounts, count, YAC_MPI_SIZE_T,
      (void*)recvcounts, count, YAC_MPI_SIZE_T, comm), comm);

  // sdispls are offset by one position, this is intentional because this is
  // usefull for packing of data
  sdispls[0] = 0;
  size_t iter_count = (size_t)(count * comm_size);
  for (size_t i = 0, saccu = 0, raccu = 0; i < iter_count; ++i) {
    sdispls[i+1] = saccu;
    rdispls[i] = raccu;
    saccu += sendcounts[i];
    raccu += recvcounts[i];
  }
}

void yac_get_comm_buffers(
  int count, size_t ** sendcounts, size_t ** recvcounts,
  size_t ** sdispls, size_t ** rdispls, MPI_Comm comm) {

  int comm_size;
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  size_t * comm_buffer_;
  if (!comm_buffer_in_use) {
    ENSURE_ARRAY_SIZE(
      comm_buffer, comm_buffer_array_size,
      4 * (size_t)count * (size_t)comm_size + 1);
    comm_buffer_ = comm_buffer;
    comm_buffer_in_use = 1;
  } else {
    comm_buffer_ =
      xmalloc(
        (4 * (size_t)count * (size_t)comm_size + 1) * sizeof(*comm_buffer_));
  }

  size_t offset = (size_t)count * (size_t)comm_size;
  *sendcounts = comm_buffer_ + 0 * offset;
  *recvcounts = comm_buffer_ + 1 * offset;
  *rdispls =    comm_buffer_ + 2 * offset;
  *sdispls =    comm_buffer_ + 3 * offset; // sdispls is bigger by one element,
                                       // which is usefull when packing data
                                       // for alltoallv operation
  memset(
    comm_buffer_, 0, (size_t)count * (size_t)comm_size * sizeof(*comm_buffer_));
}

void yac_free_comm_buffers(
  size_t * sendcounts, size_t * recvcounts,
  size_t * sdispls, size_t * rdispls) {

  UNUSED(recvcounts);
  UNUSED(sdispls);
  UNUSED(rdispls);

  if (sendcounts != comm_buffer) free(sendcounts);
  else comm_buffer_in_use = 0;
}

/**
 * Determine which block rank receives which of the local elements.
 *
 * The local elements are the global range `[global_offset,local_end)`,
 * which is intersected with every block of the partition.
 *
 * \param[in]  comm_size     Size of the communicator
 * \param[in]  part_ranks    Rank that receives each of the blocks, or NULL
 *                           if the blocks are the ranks of the communicator
 * \param[in]  num_parts     Number of entries in `part_ranks`
 * \param[in]  global_offset Index of the first local element in the global
 *                           array
 * \param[in]  count         Number of local elements (has to be > 0)
 * \param[in]  global_count  Number of elements of all ranks
 * \param[out] sendcounts    Number of elements sent to every rank
 * \param[out] sdispls       Index of the first element sent to a rank
 */
static void compute_block_send_args(
  int comm_size, int const * part_ranks, int num_parts, size_t global_offset,
  size_t count, size_t global_count, size_t * sendcounts, size_t * sdispls) {

  size_t const local_end = global_offset + count;
  size_t block_end = 0;

  for (int i = 0; i < num_parts; ++i) {

    size_t const block_begin = block_end;
    block_end = yac_block_partition_start(global_count, num_parts, i + 1);

    // the blocks are ordered, hence none of the remaining ones can overlap
    if (block_begin >= local_end) break;

    size_t const overlap_begin = MAX(block_begin, global_offset);
    size_t const overlap_end = MIN(block_end, local_end);

    if (overlap_begin >= overlap_end) continue;

    int const part_rank = (part_ranks != NULL)?part_ranks[i]:i;

    /* the rank is what the caller claims about the partition; it is checked
     * because it is the index of the write below (a block of every rank is
     * in range by construction, since there is one per rank) */
    YAC_ASSERT_F(
      (part_ranks == NULL) ||
      ((part_rank >= 0) && (part_rank < comm_size)),
      "invalid rank %d for block %d of %d block(s)",
      part_rank, i, num_parts);

    sendcounts[part_rank] = overlap_end - overlap_begin;
    sdispls[part_rank] = overlap_begin - global_offset;
  }
}

/**
 * Determine how much of the block of the local rank comes from which rank.
 *
 * The block is the global range `[block_begin,block_end)`, which is
 * intersected with the range that each rank contributes to the global array.
 * Its bounds come from the same partition that
 * \ref compute_block_send_args assigns the elements with, hence the two
 * sides agree by construction.
 *
 * \param[in]  comm_size    Size of the communicator
 * \param[in]  num_parts    Number of blocks
 * \param[in]  part_idx     Index of the block of the local rank
 * \param[in]  all_counts   Number of elements of every rank
 * \param[in]  global_count Number of elements of all ranks
 * \param[out] recvcounts   Number of elements received from every rank
 * \param[out] rdispls      Index of the first element received from a rank
 */
static void compute_block_recv_args(
  int comm_size, int num_parts, int part_idx, size_t const * all_counts,
  size_t global_count, size_t * recvcounts, size_t * rdispls) {

  size_t block_begin, block_count;
  yac_block_partition_range(
    global_count, num_parts, part_idx, &block_begin, &block_count);
  size_t const block_end = block_begin + block_count;

  // rank_end is an index into the global array, which may well exceed
  // INT_MAX, so it must not be an int
  size_t rank_end = 0;

  for (int i = 0; i < comm_size; ++i) {

    size_t const rank_begin = rank_end;
    rank_end = rank_begin + all_counts[i];

    // the ranks are ordered, hence none of the remaining ones can overlap
    if (rank_begin >= block_end) break;

    size_t const overlap_begin = MAX(block_begin, rank_begin);
    size_t const overlap_end = MIN(block_end, rank_end);

    if (overlap_begin >= overlap_end) continue;

    recvcounts[i] = overlap_end - overlap_begin;
    rdispls[i] = overlap_begin - block_begin;
  }
}

/**
 * Determine the arguments of a redistribution onto a block partition.
 *
 * \param[in]  comm         Communicator
 * \param[in]  part_ranks   Rank that receives each of the blocks, or NULL
 *                          if the blocks are the ranks of `comm`
 * \param[in]  num_parts    Number of blocks (has to be > 0)
 * \param[in]  part_idx     Index of the block of the local rank, or -1 if
 *                          the local rank holds none
 * \param[in]  count        Number of elements of the local rank
 * \param[out] sendcounts   Number of elements sent to every rank
 * \param[out] sdispls      Index of the first element sent to a rank
 * \param[out] recvcounts   Number of elements received from every rank
 * \param[out] rdispls      Index of the first element received from a rank
 * \param[out] global_count Number of elements of all ranks
 */
static void generate_block_redist_args(
  MPI_Comm comm, int const * part_ranks, int num_parts, int part_idx,
  size_t count, size_t * sendcounts, size_t * sdispls, size_t * recvcounts,
  size_t * rdispls, size_t * global_count) {

  YAC_ASSERT(sendcounts != NULL, "no sendcounts provided");
  YAC_ASSERT(sdispls != NULL, "no sdispls provided");
  YAC_ASSERT(recvcounts != NULL, "no recvcounts provided");
  YAC_ASSERT(rdispls != NULL, "no rdispls provided");
  YAC_ASSERT(global_count != NULL, "no global count provided");
  YAC_ASSERT_F(num_parts > 0, "invalid number of blocks (%d)", num_parts);
  YAC_ASSERT_F(
    (part_idx >= -1) && (part_idx < num_parts),
    "invalid block index (%d of %d block(s))", part_idx, num_parts);

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  /* the index is what the caller claims about the local rank; checking it
   * costs one comparison, while a wrong one would silently misroute the data
   * (the block of a rank is its own by construction, if there is one per
   * rank) */
  YAC_ASSERT_F(
    (part_ranks == NULL) || (part_idx < 0) ||
    (part_ranks[part_idx] == comm_rank),
    "block %d belongs to rank %d, not to the local rank %d",
    part_idx, (part_ranks != NULL)?part_ranks[part_idx]:part_idx, comm_rank);

  // number of elements of every rank; the global array is their
  // concatenation in the order of the ranks
  size_t * all_counts = xmalloc((size_t)comm_size * sizeof(*all_counts));
  yac_mpi_call(
    MPI_Allgather(
      &count, 1, YAC_MPI_SIZE_T, all_counts, 1, YAC_MPI_SIZE_T, comm), comm);

  size_t global_offset = 0, global_count_ = 0;
  for (int i = 0; i < comm_size; ++i) {

    if (i == comm_rank) global_offset = global_count_;

    /* an unrepresentable global array would wrap around silently, which
     * leaves both directions of the exchange with a partition of a global
     * range that is not the one the elements form */
    YAC_ASSERT_F(
      all_counts[i] <= SIZE_MAX - global_count_,
      "the elements of all ranks exceed the range of size_t "
      "(%zu element(s) on rank %d, %zu on the ranks before it)",
      all_counts[i], i, global_count_);

    global_count_ += all_counts[i];
  }

  memset(sendcounts, 0, (size_t)comm_size * sizeof(*sendcounts));
  memset(sdispls, 0, (size_t)comm_size * sizeof(*sdispls));
  memset(recvcounts, 0, (size_t)comm_size * sizeof(*recvcounts));
  memset(rdispls, 0, (size_t)comm_size * sizeof(*rdispls));

  // an empty global array leaves all counts at zero
  if (global_count_ > 0) {

    // if the local rank has data
    if (count > 0) {
      compute_block_send_args(
        comm_size, part_ranks, num_parts, global_offset, count, global_count_,
        sendcounts, sdispls);
    }

    // if the local rank has a block
    if (part_idx >= 0) {
      compute_block_recv_args(
        comm_size, num_parts, part_idx, all_counts, global_count_,
        recvcounts, rdispls);
    }
  }

  free(all_counts);

  *global_count = global_count_;
}

void yac_generate_block_redist_args(
  MPI_Comm comm, int const * part_ranks, int num_parts, int part_idx,
  size_t count, size_t * sendcounts, size_t * sdispls, size_t * recvcounts,
  size_t * rdispls, size_t * global_count) {

  YAC_ASSERT(part_ranks != NULL, "no block ranks provided");

  generate_block_redist_args(
    comm, part_ranks, num_parts, part_idx, count,
    sendcounts, sdispls, recvcounts, rdispls, global_count);
}

void yac_generate_block_redist_args_all(
  MPI_Comm comm, size_t count, size_t * sendcounts, size_t * sdispls,
  size_t * recvcounts, size_t * rdispls, size_t * global_count) {

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  /* the blocks are the ranks of the communicator, hence NULL instead of the
   * identity permutation that the caller would have to build */
  generate_block_redist_args(
    comm, NULL, comm_size, comm_rank, count,
    sendcounts, sdispls, recvcounts, rdispls, global_count);
}

void yac_block_redist(
  MPI_Comm comm, int const * part_ranks, int num_parts, int part_idx,
  void const * send_buffer, size_t count, MPI_Datatype dt,
  void ** recv_buffer, size_t * recv_count, size_t * global_count) {

  YAC_ASSERT_F(
    (count == 0) || (send_buffer != NULL),
    "no send buffer provided for %zu element(s)", count);
  YAC_ASSERT(recv_buffer != NULL, "no recv buffer provided");
  YAC_ASSERT(recv_count != NULL, "no recv count provided");
  YAC_ASSERT(global_count != NULL, "no global count provided");

  /* the extent of the datatype is the distance between two elements in the
   * buffer, which is what an element costs here: it is the stride of the
   * displacements of the exchange and of the receive buffer below. YAC
   * resizes every datatype it builds for a struct to the size of that
   * struct, see yac_create_resized, so the extent is the size of an element
   * of the buffer of the caller */
  MPI_Aint lb, extent;
  yac_mpi_call(MPI_Type_get_extent(dt, &lb, &extent), comm);
  YAC_ASSERT_F(
    extent > 0, "invalid extent of the datatype (%lld byte(s))",
    (long long)extent);
  // the receive buffer is allocated here, hence the elements have to start
  // at its beginning
  YAC_ASSERT_F(
    lb == 0, "invalid lower bound of the datatype (%lld byte(s))",
    (long long)lb);

  size_t const dt_size = (size_t)extent;

  size_t * sendcounts, * recvcounts, * sdispls, * rdispls;
  yac_get_comm_buffers(1, &sendcounts, &recvcounts, &sdispls, &rdispls, comm);

  size_t global_count_;
  yac_generate_block_redist_args(
    comm, part_ranks, num_parts, part_idx, count,
    sendcounts, sdispls, recvcounts, rdispls, &global_count_);

  /* the block of the local rank, which is empty if it holds none. It is
   * taken from the arguments that the exchange below is given, rather than
   * from the partition again, so that the buffer holds whatever the
   * exchange writes into it */
  int comm_size;
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);
  size_t recv_count_ = 0;
  for (int i = 0; i < comm_size; ++i) recv_count_ += recvcounts[i];

  void * buffer = (recv_count_ > 0)?xmalloc(recv_count_ * dt_size):NULL;

  yac_alltoallv_p2p(
    send_buffer, sendcounts, sdispls, buffer, recvcounts, rdispls,
    dt_size, dt, comm, __func__, __LINE__);

  yac_free_comm_buffers(sendcounts, recvcounts, sdispls, rdispls);

  *recv_buffer = buffer;
  *recv_count = recv_count_;
  *global_count = global_count_;
}

size_t yac_string_get_pack_size(
  char const * caller, char const * string, MPI_Comm comm, int allow_null) {

  YAC_ASSERT_F(
  (string != NULL) || allow_null,
    "(called from %s) NULL string not allowed when allow_null is false",
    caller);

  size_t len = (string == NULL)?0:strlen(string);
  YAC_ASSERT_F(
    len <= INT_MAX, "(called from %s) string too long",  caller);

  int strlen_pack_size, string_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &strlen_pack_size), comm);
  yac_mpi_call(
    MPI_Pack_size((int)len, MPI_CHAR, comm, &string_pack_size), comm);

  return (size_t)strlen_pack_size + (size_t)string_pack_size;
}

void yac_string_pack(
  char const * caller, char const * string, void * buffer, int buffer_size,
  int * position, MPI_Comm comm, int allow_null) {

  YAC_ASSERT_F(
    (string != NULL) || allow_null,
    "(called from %s) NULL string not allowed when allow_null is false",
    caller)

  int len_int;

  if (string == NULL) {
    len_int = allow_null ? -1 : 0;
  } else {
    size_t len = strlen(string);
    YAC_ASSERT_F(
      len <= INT_MAX, "(called from %s) string too long",  caller)
    len_int = (int)len;
  }

  yac_mpi_call(
    MPI_Pack(&len_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  if (len_int > 0) {
    yac_mpi_call(
      MPI_Pack(string, len_int, MPI_CHAR, buffer, buffer_size, position, comm),
      comm);
  }
}

char * yac_string_unpack(
  void const * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int string_len;
  yac_mpi_call(
   MPI_Unpack(buffer, buffer_size, position, &string_len, 1, MPI_INT, comm),
   comm);

  char * string = NULL;

  if (string_len > -1) {

    string = xmalloc((size_t)string_len + 1);
    if (string_len > 0) {
    yac_mpi_call(
      MPI_Unpack(
        buffer, buffer_size, position, string, string_len, MPI_CHAR, comm),
      comm);
    }
    string[string_len] = '\0';
  }

  return string;
}

int yac_mpi_pack_size(int incount, MPI_Datatype datatype, MPI_Comm comm) {

  int pack_size;
  yac_mpi_call(MPI_Pack_size(incount, datatype, comm, &pack_size), comm);
  return pack_size;
}

struct yac_mpi_buffer yac_mpi_buffer_init(void * buffer, size_t buffer_size) {

  return (struct yac_mpi_buffer){
    .unit = buffer,
    .remaining = buffer_size,
    .unit_size = (int)MIN(buffer_size, INT_MAX),
    .position = 0};
}

void yac_mpi_buffer_pack(
  struct yac_mpi_buffer * buf, void const * inbuf, int incount,
  MPI_Datatype datatype, MPI_Comm comm) {

  yac_mpi_call(
    MPI_Pack(
      inbuf, incount, datatype, buf->unit, buf->unit_size, &(buf->position),
      comm), comm);
}

void yac_mpi_buffer_unpack(
  struct yac_mpi_buffer * buf, void * outbuf, int outcount,
  MPI_Datatype datatype, MPI_Comm comm) {

  yac_mpi_call(
    MPI_Unpack(
      buf->unit, buf->unit_size, &(buf->position), outbuf, outcount, datatype,
      comm), comm);
}

void yac_mpi_buffer_next_unit(struct yac_mpi_buffer * buf) {

  buf->unit += (size_t)(buf->position);
  buf->remaining -= (size_t)(buf->position);
  buf->unit_size = (int)MIN(buf->remaining, INT_MAX);
  buf->position = 0;
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * coding: utf-8
 * indent-tabs-mode: nil
 * show-trailing-whitespace: t
 * require-trailing-newline: t
 * End:
 */
