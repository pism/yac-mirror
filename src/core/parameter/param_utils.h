// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PARAM_UTILS_H
#define YAC_PARAM_UTILS_H

#include "yac_mpi.h"

struct yac_param;

/**
 * @brief Get the size in bytes required to pack a given parameter using
 *        MPI_Pack_size.
 *
 * @param param Pointer to parameter that will be packed.
 * @param comm MPI communicator (for MPI_Pack_size).
 * @param routine Name of the calling routine (for error messages).
 * @return Size in bytes required for packing.
 */
size_t yac_param_get_pack_size(
  struct yac_param * param, MPI_Comm comm, char const * routine);

/**
 * @brief Pack a parameter into an MPI buffer.
 * @param param Pointer to parameter that will be packed.
 * @param buffer Buffer to pack into.
 * @param buffer_size Size of buffer.
 * @param position Position in buffer (as in MPI_Pack).
 * @param comm MPI communicator.
 * @param routine Name of the calling routine (for error messages).
 * @remark Only non-default parameters are packed.
 */
void yac_param_pack(
  struct yac_param * param, void * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine);

/**
 * @brief Unpack a parameter from an MPI buffer and apply its values to the
 *        given parameter.
 * @param param Pointer to parameter that will receive the unpacked values.
 * @param buffer Buffer to unpack from.
 * @param buffer_size Size of buffer.
 * @param position Position in buffer (as in MPI_Unpack).
 * @param comm MPI communicator.
 * @param routine Name of the calling routine (for error messages).
 * @remark This routine assumes, that the provided parameter is at its default
 *         state before unpacking. Only non-default parameters are unpacked and
 *         applied.
 */
void yac_param_unpack(
  struct yac_param * param, void const * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine);

#endif // YAC_PARAM_UTILS_H