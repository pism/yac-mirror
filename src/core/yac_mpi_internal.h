// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_MPI_INTERNAL_H
#define YAC_MPI_INTERNAL_H

#include <stdint.h>
#include <mpi.h>
#include "utils_core.h"
#include "yac_mpi_common.h"
#include "yac_mpi.h"

//! MPI datatype of \ref yac_key_type
#define yac_key_dt MPI_INT64_T

#if SIZE_MAX == UINT8_MAX
#define YAC_MPI_SIZE_T MPI_UINT8_T
#define YAC_MPI_SIZE_T_TYPE uint8_t
#elif SIZE_MAX == UINT16_MAX
#define YAC_MPI_SIZE_T MPI_UINT16_T
#define YAC_MPI_SIZE_T_TYPE uint16_t
#elif SIZE_MAX == UINT32_MAX
#define YAC_MPI_SIZE_T MPI_UINT32_T
#define YAC_MPI_SIZE_T_TYPE uint32_t
#elif SIZE_MAX == UINT64_MAX
#define YAC_MPI_SIZE_T MPI_UINT64_T
#define YAC_MPI_SIZE_T_TYPE uint64_t
#else
#error "YAC: unable to determine MPI data type for size_t"
#endif

/**
 * Group of consecutive ranks of a communicator
 *
 * Used by algorithms that recursively bisect the ranks of a communicator
 * (e.g. \ref yac_proc_sphere_part_new and the distributed sort
 * \ref yac_dist_sort_new). The alternative, splitting the
 * communicator into sub-communicators at each bisection and using the
 * collective MPI operations within them, turned out to be slow, because
 * of the cost of the communicator creation. A group is split without
 * communication (\ref yac_group_comm_split), and its collective
 * operations (e.g. \ref yac_allgather_group, \ref yac_bcast_group,
 * \ref yac_alltoallv_p2p_group) are implemented with point-to-point
 * communication within the original communicator.
 */
struct yac_group_comm {
  int start;     //!< rank of the first process of the group in `comm`
  int size;      //!< number of processes in the group
  MPI_Comm comm; //!< communicator containing the group (duplicate of the
                 //!< communicator passed to \ref yac_group_comm_new)
};

#define YAC_ALLTOALLV_P2P_DEC(N, T) \
void yac_alltoallv_ ## N ## _p2p( \
  T const * send_buffer, size_t const * sendcounts, size_t const * sdispls, \
  T * recv_buffer, size_t const * recvcounts, size_t const * rdispls, \
  MPI_Comm comm, char const * caller, int line); \

YAC_ALLTOALLV_P2P_DEC(int, int)
YAC_ALLTOALLV_P2P_DEC(yac_int, yac_int)
YAC_ALLTOALLV_P2P_DEC(uint64, uint64_t)
YAC_ALLTOALLV_P2P_DEC(packed, void)
YAC_ALLTOALLV_P2P_DEC(dble, double)
YAC_ALLTOALLV_P2P_DEC(size_t, size_t)

#undef YAC_ALLTOALLV_P2P_DEC

void yac_alltoallv_p2p(
  void const * send_buffer, size_t const * sendcounts, size_t const * sdispls,
  void * recv_buffer, size_t const * recvcounts, size_t const * rdispls,
  size_t dt_size, MPI_Datatype dt, MPI_Comm comm,
  char const * caller, int line);

void yac_alltoallv_p2p_group(
  void const * send_buffer, int const * sendcounts, int const * sdispls,
  void * recv_buffer, int const * recvcounts, int const * rdispls,
  size_t dt_size, MPI_Datatype dt, struct yac_group_comm group_comm);

void yac_allreduce_sum_dble(
  double * buffer, int count, struct yac_group_comm group_comm);

/**
 * Allgather within a group
 * @param[in]  sendbuf    `count` elements of the local rank
 * @param[out] recvbuf    `count` elements of each rank of the group, in
 *                        the order of the ranks
 * @param[in]  count      number of elements per rank
 * @param[in]  dt         MPI datatype of an element
 * @param[in]  dt_size    size of an element in bytes
 * @param[in]  group_comm group communicator
 */
void yac_allgather_group(
  void const * sendbuf, void * recvbuf, int count, MPI_Datatype dt,
  size_t dt_size, struct yac_group_comm group_comm);

void yac_allgather_size_t(
  const size_t * sendbuf, size_t * recvbuf, int count,
  struct yac_group_comm group_comm);

void yac_bcast_group(
  void * buffer, int count, MPI_Datatype datatype, int root,
  struct yac_group_comm group_comm);

struct yac_group_comm yac_group_comm_new(MPI_Comm comm);
void yac_group_comm_delete(struct yac_group_comm group_comm);
int yac_group_comm_get_rank(struct yac_group_comm group_comm);
int yac_group_comm_get_size(struct yac_group_comm group_comm);
int yac_group_comm_get_global_rank(struct yac_group_comm group_comm);
int yac_group_comm_get_global_size(struct yac_group_comm group_comm);

void yac_group_comm_split(
  struct yac_group_comm group_comm, int split_rank,
  struct yac_group_comm * local_group_comm,
  struct yac_group_comm * remote_group_comm);

/**
 * \brief Send arguments of the redistribution that goes with
 *        \ref yac_group_comm_split.
 *
 * \param[in]  comm_rank        Rank within the group
 * \param[in]  split_rank       Split rank as passed to
 *                              \ref yac_group_comm_split
 * \param[in]  comm_size        Size of the group
 * \param[in]  global_sizes     Number of elements of the lower and upper
 *                              part over all ranks of the group
 * \param[in]  all_bucket_sizes Number of elements of the lower and upper
 *                              part on each rank of the group
 * \param[out] counts           Number of elements sent to each rank
 * \param[out] displs           Index of the first element sent to each rank
 *
 * \remark The local elements are ordered: lower part first, upper part
 *         second.
 * \remark The elements of each part are spread evenly over the ranks of
 *         that part of the group, in the order of the ranks.
 */
void yac_group_comm_split_sendcounts(
  int comm_rank, int split_rank, int comm_size,
  size_t global_sizes[2], size_t (*all_bucket_sizes)[2],
  int * counts, int * displs);

/**
 * \brief Receive arguments of the redistribution that goes with
 *        \ref yac_group_comm_split.
 *
 * Counterpart of \ref yac_group_comm_split_sendcounts.
 *
 * \param[in]  comm_rank        Rank within the group
 * \param[in]  split_rank       Split rank as passed to
 *                              \ref yac_group_comm_split
 * \param[in]  comm_size        Size of the group
 * \param[in]  global_sizes     Number of elements of the lower and upper
 *                              part over all ranks of the group
 * \param[in]  all_bucket_sizes Number of elements of the lower and upper
 *                              part on each rank of the group
 * \param[out] counts           Number of elements received from each rank
 * \param[out] displs           Index of the first element received from
 *                              each rank
 * \param[out] recv_count       Number of elements received in total
 */
void yac_group_comm_split_recvcounts(
  int comm_rank, int split_rank, int comm_size,
  size_t global_sizes[2], size_t (*all_bucket_sizes)[2],
  int * counts, int * displs, size_t * recv_count);

MPI_Datatype yac_get_bounding_circle_mpi_datatype(MPI_Comm comm);
MPI_Datatype yac_create_resized(
  MPI_Datatype dt, size_t new_size, MPI_Comm comm);

void yac_generate_alltoallv_args(
  int count, size_t const * sendcounts, size_t * recvcounts,
  size_t * sdispls, size_t * rdispls, MPI_Comm comm);

void yac_get_comm_buffers(
  int count, size_t ** sendcounts, size_t ** recvcounts,
  size_t ** sdispls, size_t ** rdispls, MPI_Comm comm);
void yac_free_comm_buffers(
  size_t * sendcounts, size_t * recvcounts,
  size_t * sdispls, size_t * rdispls);

/**
 * \brief Arguments of an alltoallv that redistributes a distributed array
 *        onto a block partition.
 *
 * The elements of all ranks form one global array, which is their
 * concatenation in the order of the ranks. It is cut into `num_parts`
 * blocks (see \ref yac_block_partition_start), and the block with the index
 * `i` is received by `part_ranks[i]`. Every one of those ranks
 * therefore receives about the same number of elements, no matter how
 * unevenly they are spread over the ranks, while a rank that holds no block
 * receives nothing.
 *
 * The elements of a rank are already ordered by their destination, because
 * the index of the receiving block grows with the global element index. A
 * message is therefore a range of the local elements and needs no packing,
 * hence `sdispls` are plain displacements into the local array. This is
 * unlike \ref yac_generate_alltoallv_args, whose `sdispls` are offset by
 * one position in order to serve as packing cursors.
 *
 * The number of elements that the local rank receives is the sum of
 * `recvcounts`, which is the size of its block, see
 * \ref yac_block_partition_size.
 *
 * \param[in]  comm         Communicator
 * \param[in]  part_ranks   Rank that receives each of the blocks. The ranks
 *                          have to be distinct, but they need not be sorted.
 * \param[in]  num_parts    Number of entries in `part_ranks`
 *                          (has to be > 0)
 * \param[in]  part_idx     Index of the block of the local rank, or -1 if
 *                          the local rank holds none
 *                          (has to be >= -1 and < `num_parts`)
 * \param[in]  count        Number of elements of the local rank
 * \param[out] sendcounts   Number of elements sent to every rank
 * \param[out] sdispls      Index of the first element sent to a rank
 * \param[out] recvcounts   Number of elements received from every rank
 * \param[out] rdispls      Index of the first element received from a rank
 * \param[out] global_count Number of elements of all ranks
 *
 * \remark The four argument arrays have to hold one entry per rank of
 *         `comm`. All of them are written completely, so the caller does
 *         not have to initialise them.
 * \remark The global array has to be representable, that is the number of
 *         elements of all ranks must not exceed the range of `size_t`.
 * \remark Collective on `comm`.
 */
void yac_generate_block_redist_args(
  MPI_Comm comm, int const * part_ranks, int num_parts, int part_idx,
  size_t count, size_t * sendcounts, size_t * sdispls, size_t * recvcounts,
  size_t * rdispls, size_t * global_count);

/**
 * \brief Arguments of an alltoallv that redistributes a distributed array
 *        evenly over all ranks.
 *
 * Special case of \ref yac_generate_block_redist_args in which the blocks
 * are the ranks of `comm`: rank `i` receives the block with the index `i`,
 * which is \ref yac_block_partition_range of `global_count` over the size
 * of the communicator. Every rank therefore ends up with about the same
 * number of elements, no matter how unevenly they were spread over the
 * ranks before.
 *
 * \param[in]  comm         Communicator
 * \param[in]  count        Number of elements of the local rank
 * \param[out] sendcounts   Number of elements sent to every rank
 * \param[out] sdispls      Index of the first element sent to a rank
 * \param[out] recvcounts   Number of elements received from every rank
 * \param[out] rdispls      Index of the first element received from a rank
 * \param[out] global_count Number of elements of all ranks
 *
 * \remark The four argument arrays have to hold one entry per rank of
 *         `comm`. All of them are written completely, so the caller does
 *         not have to initialise them.
 * \remark Collective on `comm`.
 */
void yac_generate_block_redist_args_all(
  MPI_Comm comm, size_t count, size_t * sendcounts, size_t * sdispls,
  size_t * recvcounts, size_t * rdispls, size_t * global_count);

/**
 * \brief Redistribute a distributed array onto a block partition.
 *
 * Exchanges the elements as described by
 * \ref yac_generate_block_redist_args and returns the block of the local
 * rank.
 *
 * \param[in]  comm         Communicator
 * \param[in]  part_ranks   Rank that receives each of the blocks. The ranks
 *                          have to be distinct, but they need not be sorted.
 * \param[in]  num_parts    Number of entries in `part_ranks`
 *                          (has to be > 0)
 * \param[in]  part_idx     Index of the block of the local rank, or -1 if
 *                          the local rank holds none
 * \param[in]  send_buffer  Elements of the local rank
 *                          (may be NULL if `count` is zero)
 * \param[in]  count        Number of elements of the local rank
 * \param[in]  dt           MPI datatype of an element. Its extent is the
 *                          size of an element of the buffers, so a datatype
 *                          that describes a struct has to be resized to the
 *                          size of that struct, see \ref yac_create_resized.
 * \param[out] recv_buffer  Received elements, ordered by sending rank.
 *                          Caller owns the returned memory and must free it.
 * \param[out] recv_count   Number of received elements
 * \param[out] global_count Number of elements of all ranks
 *
 * \remark Collective on `comm`.
 * \remark `recv_buffer` is set to NULL if nothing was received.
 */
void yac_block_redist(
  MPI_Comm comm, int const * part_ranks, int num_parts, int part_idx,
  void const * send_buffer, size_t count, MPI_Datatype dt,
  void ** recv_buffer, size_t * recv_count, size_t * global_count);

/**
 * @brief Compute number of bytes required to pack a string for MPI transport.
 *
 * This function returns the number of bytes that will be required to pack
 * the given C string using MPI_Pack semantics on the provided communicator.
 * If `allow_null` is non-zero, a NULL `string` is permitted and the
 * returned size accounts for the representation of a NULL string.
 *
 * @param[in] caller     Name of the calling function (used for diagnostics).
 * @param[in] string     NULL-terminated C string to measure, or NULL if
 *                       allowed.
 * @param[in] comm       MPI communicator whose datatype sizing semantics are
 *                       used.
 * @param[in] allow_null Non-zero if NULL strings are permitted.
 * @return Number of bytes required to pack `string` (may be zero).
 */
size_t yac_string_get_pack_size(
  char const * caller, char const * string, MPI_Comm comm, int allow_null);

/**
 * @brief Pack a C string into a provided buffer using MPI_Pack semantics.
 *
 * Packs the given NULL-terminated `string` (or the representation of NULL if
 * `allow_null` is non-zero) into `buffer` starting at `*position`. The
 * `position` is updated to point immediately after the packed data.
 *
 * The function will use `buffer_size` to ensure no overflow is performed;
 * if there is insufficient space, behavior depends on the MPI implementation
 * (typically MPI_Pack will return an error).
 *
 * @param[in]     caller      Name of the calling function
 *                            (used for diagnostics).
 * @param[in]     string      NULL-terminated C string to pack, or NULL if
 *                            allowed.
 * @param[out]    buffer      Destination buffer for packed data.
 * @param[in]     buffer_size Size of `buffer` in bytes.
 * @param[in,out] position    Pointer to current pack position; updated on
 *                            return.
 * @param[in]     comm        MPI communicator used for packing.
 * @param[in]     allow_null  Non-zero if NULL strings are permitted.
 */
void yac_string_pack(
  char const * caller, char const * string, void * buffer, int buffer_size,
  int * position, MPI_Comm comm, int allow_null);

/**
 * @brief Unpack a C string from a buffer packed with yac_string_pack.
 *
 * Unpacks a string from `buffer` at `*position` using MPI_Unpack semantics.
 * The returned pointer is a newly allocated NULL-terminated C string which the
 * caller is responsible for freeing with free(). If a NULL-string sentinel
 * was packed (when `allow_null` was used during packing), this function returns
 * NULL.
 *
 * @param[in]  buffer       Source buffer containing packed data.
 * @param[in]  buffer_size  Size of `buffer` in bytes.
 * @param[in,out] position  Pointer to current unpack position; updated on return.
 * @param[in]  comm         MPI communicator used for unpacking.
 * @retval `string` freshly allocated and NUL-terminated; caller must free
 *         the returned pointer.
 * @retval `NULL` if a NULL sentinel was unpacked.
 */
char * yac_string_unpack(
  void const * buffer, int buffer_size, int * position, MPI_Comm comm);

/**
 * @brief MPI_Pack_size
 *
 * @param[in] incount  number of elements
 * @param[in] datatype datatype of the elements
 * @param[in] comm     communicator
 * @return upper bound of the pack size in bytes
 */
int yac_mpi_pack_size(int incount, MPI_Datatype datatype, MPI_Comm comm);

/**
 * @brief Buffer holding a sequence of MPI packing units.
 *
 * All pack or unpack calls between two calls to yac_mpi_buffer_next_unit
 * form one related sequence of MPI_Pack or MPI_Unpack calls, operating on
 * `unit`, `unit_size` and `position`. Functions with the
 * `(buffer, buffer_size, position)` interface take these three members.
 * The total size of the buffer may exceed INT_MAX.
 */
struct yac_mpi_buffer {
  unsigned char * unit; //!< start of the current packing unit
  size_t remaining;     //!< bytes from `unit` to the end of the buffer
  int unit_size;        //!< `remaining`, limited to INT_MAX
  int position;         //!< position within the current packing unit
};

/**
 * @brief Buffer with its first packing unit at the start of `buffer`.
 *
 * @param[in] buffer      packed data
 * @param[in] buffer_size size of `buffer` in bytes
 */
struct yac_mpi_buffer yac_mpi_buffer_init(void * buffer, size_t buffer_size);

/**
 * @brief MPI_Pack into the current packing unit.
 *
 * @param[in,out] buf      buffer
 * @param[in]     inbuf    data to be packed
 * @param[in]     incount  number of elements in `inbuf`
 * @param[in]     datatype datatype of the elements in `inbuf`
 * @param[in]     comm     communicator
 */
void yac_mpi_buffer_pack(
  struct yac_mpi_buffer * buf, void const * inbuf, int incount,
  MPI_Datatype datatype, MPI_Comm comm);

/**
 * @brief MPI_Unpack from the current packing unit.
 *
 * @param[in,out] buf      buffer
 * @param[out]    outbuf   unpacked data
 * @param[in]     outcount number of elements in `outbuf`
 * @param[in]     datatype datatype of the elements in `outbuf`
 * @param[in]     comm     communicator
 */
void yac_mpi_buffer_unpack(
  struct yac_mpi_buffer * buf, void * outbuf, int outcount,
  MPI_Datatype datatype, MPI_Comm comm);

/**
 * @brief Ends the current packing unit and starts the next one at its end.
 *
 * @param[in,out] buf buffer
 */
void yac_mpi_buffer_next_unit(struct yac_mpi_buffer * buf);

#endif // YAC_MPI_INTERNAL_H

/*
 * Local Variables:
 * c-basic-offset: 2
 * coding: utf-8
 * indent-tabs-mode: nil
 * show-trailing-whitespace: t
 * require-trailing-newline: t
 * End:
 */
