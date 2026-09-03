// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef IO_UTILS_H
#define IO_UTILS_H

#include "yac_config.h"

#include <mpi.h>

#include "yac_assert.h"

// YAC PUBLIC HEADER START

/**
 * @brief Check whether a file exists.
 *
 * @param[in] filename Path to the file
 *            (must not be NULL or empty).
 * @retval Nonzero if the file exists
 * @retval Zero otherwise.
 */
int yac_file_exists(const char * filename);

/**
 * @brief Check whether a file contains a specific string.
 *
 * @param[in] path   Path to the file
 *                   (must not be NULL or empty and must exist).
 * @param[in] needle String to search for in the file
 *                   (must not be NULL or empty).
 * @retval Nonzero if the string is found in the file
 * @retval Zero otherwise.
 * @remark Aborts on any error (e.g., file not found, read error, etc.).
 */
int yac_file_contains(char const *path, char const *needle);

/**
 * @brief Join two path components with a '/' and optional extension.
 *
 * @param[in] path_prefix First path component
 *                        (must not be NULL or empty).
 * @param[in] path_suffix Second path component
 *                        (must not be NULL or empty).
 * @param[in] extension Optional extension appended to path_suffix
 *                      (NULL or empty string means no extension).
 * @return Newly allocated string containing
 *         "path_prefix/path_suffix[extension]".
 *         Caller owns the returned memory and must free it.
 */
char * yac_file_path_join(
  char const *path_prefix, char const *path_suffix, char const *extension);

/**
 * @brief Remove a directory and its contents recursively.
 *
 * @param[in] path Path to the directory to be removed
 *            (must not be NULL or empty and must exist).
 * @remark Aborts on any error
 *         (e.g., directory not found, permission denied, etc.).
 */
void yac_remove_directory(char const *path);

/**
 * @brief Determine the processes that do the file io.
 *
 * The io processes are configured through the environment (see
 * \ref io_config_detail); by default all processes of `comm` do io.
 *
 * @param[in]  comm         Communicator
 * @param[out] io_rank_idx  Position of the local rank in `io_ranks`, or -1
 *                          if the local rank is not an io rank
 * @param[out] io_ranks     Ranks that do io, in ascending order.
 *                          Caller owns the returned memory and must free it.
 * @param[out] num_io_ranks Number of entries in `io_ranks` (is always > 0)
 *
 * @remark Collective on `comm`; all processes get the same `io_ranks`.
 */
void yac_get_io_ranks(
  MPI_Comm comm, int * io_rank_idx, int ** io_ranks, int * num_io_ranks);

/**
 * @brief Check whether a rank does the file io.
 *
 * @param[in] io_rank_idx Position of a rank in the `io_ranks` returned by
 *                        \ref yac_get_io_ranks
 * @retval Nonzero if the rank does io
 * @retval Zero otherwise.
 */
#define YAC_IS_IO_RANK(io_rank_idx) ((io_rank_idx) >= 0)

void yac_nc_open(const char * path, int omode, int * ncidp);
void yac_nc_create(const char * path, int cmode, int * ncidp);
void yac_nc_inq_dimid(int ncid, char const * name, int * dimidp);
void yac_nc_inq_varid(int ncid, char const * name, int * varidp);

#define YAC_HANDLE_ERROR(exp) \
  do { \
    int handle_error_status = (exp); \
    YAC_ASSERT_F( \
      (handle_error_status) == NC_NOERR, \
      "%s", nc_strerror(handle_error_status)) \
  } while(0)

// YAC PUBLIC HEADER STOP

#endif // IO_UTILS_H
