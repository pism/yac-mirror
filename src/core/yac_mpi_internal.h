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

struct yac_group_comm {
  int start;
  int size;
  MPI_Comm comm;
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
 * @brief Unpack a string of known maximum length from an MPI buffer.
 *
 * Unpacks a string from @p buffer at *@p position using MPI_Unpack semantics.
 * The string is written into @p string, which must have space for at least
 * @p max_string_len characters (including the null terminator). The function
 * will assert if the unpacked string is too long or invalid.
 *
 * @param[in]  caller         Name of the calling function (for diagnostics)
 * @param[in]  buffer         Source buffer containing packed data.
 * @param[in]  buffer_size    Size of @p buffer in bytes.
 * @param[in,out] position    Pointer to current unpack position; updated on return.
 * @param[out] string         Output buffer for unpacked string (NUL-terminated).
 * @param[in]  max_string_len Maximum allowed string length (including NUL).
 * @param[in]  comm           MPI communicator used for unpacking.
 */
void yac_string_n_unpack(
  const char *caller,
  void * buffer, int buffer_size, int * position,
  char * string, int max_string_len, MPI_Comm comm);

/**
 * @brief Compute number of bytes required to pack a string for MPI transport.
 *
 * This function returns the number of bytes that will be required to pack
 * the given C string using MPI_Pack semantics on the provided communicator.
 * If @p allow_null is non-zero, a NULL @p string is permitted and the
 * returned size accounts for the representation of a NULL string.
 *
 * @param[in] caller     Name of the calling function (used for diagnostics).
 * @param[in] string     NULL-terminated C string to measure, or NULL if
 *                       allowed.
 * @param[in] comm       MPI communicator whose datatype sizing semantics are
 *                       used.
 * @param[in] allow_null Non-zero if NULL strings are permitted.
 * @return Number of bytes required to pack @p string (may be zero).
 */
size_t yac_string_get_pack_size(
  char const * caller, char const * string, MPI_Comm comm, int allow_null);

/**
 * @brief Pack a C string into a provided buffer using MPI_Pack semantics.
 *
 * Packs the given NULL-terminated @p string (or the representation of NULL if
 * @p allow_null is non-zero) into @p buffer starting at *@p position. The
 * @p position is updated to point immediately after the packed data.
 *
 * The function will use @p buffer_size to ensure no overflow is performed;
 * if there is insufficient space, behavior depends on the MPI implementation
 * (typically MPI_Pack will return an error).
 *
 * @param[in]     caller      Name of the calling function
 *                            (used for diagnostics).
 * @param[in]     string      NULL-terminated C string to pack, or NULL if
 *                            allowed.
 * @param[out]    buffer      Destination buffer for packed data.
 * @param[in]     buffer_size Size of @p buffer in bytes.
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
 * Unpacks a string from @p buffer at *@p position using MPI_Unpack semantics.
 * The returned pointer is a newly allocated NULL-terminated C string which the
 * caller is responsible for freeing with free(). If a NULL-string sentinel
 * was packed (when allow_null was used during packing), this function returns
 * NULL.
 *
 * @param[in]  buffer       Source buffer containing packed data.
 * @param[in]  buffer_size  Size of @p buffer in bytes.
 * @param[in,out] position  Pointer to current unpack position; updated on return.
 * @param[in]  comm         MPI communicator used for unpacking.
 * @return Pointer to freshly allocated NUL-terminated string, or NULL if a
 *         NULL sentinel was unpacked. Caller must free the returned pointer.
 */
char * yac_string_unpack(
  void const * buffer, int buffer_size, int * position, MPI_Comm comm);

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
