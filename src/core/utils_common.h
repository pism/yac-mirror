// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef UTILS_COMMON_H
#define UTILS_COMMON_H

#include "yac_config.h"

#ifdef YAC_OPENMP_ENABLED
#include <omp.h>
#endif

#include <mpi.h>
#include <stdlib.h>
#include "ppm/ppm_xfuncs.h"
#include "ppm/core.h"
#include "yac_types.h"
#include "yac_assert.h"

/**
 * remove duplicated entries from a list of integers
 * @param[in,out] array array containing a sorted (ascending) list of integers
 * @param[in,out] n     number of entries in array
 */
static inline void yac_remove_duplicates_int(int * array, size_t * n) {

   size_t const N = *n;
   size_t pos = 0;

   if (N == 0) return;

   int prev = array[0];

   for (size_t i = 1; i < N; ++i) {

      if (array[i] == prev) continue;

      prev = array[i];
      ++pos;

      if (pos != i) array[pos] = array[i];
   }

   *n = pos + 1;
}

/**
 * Get the value of an environment variable as a boolean.
 * If the environment variable is not set, the provided default value will be
 * returned.
 * The environment variable is only queried on rank 0 of the provided
 * communicator, and the result is broadcast to all ranks.
 * @param[in] name          Name of the environment variable
 * @param[in] default_value Default value to return if the environment variable
 *                          is not set
 *                          (has to be either `0`(false) or `1`(true))
 * @param[in] comm          Communicator used for rank-0 evaluation and
 *                          broadcasting
 * @return                  default_value if the environment variable is not
 *                          set or empty, otherwise `1`(true) or `0`(false)
 *                          depending on the value of the environment variable.
 * @remark Various string values are interpreted as boolean values, e.g., "1",
 *         "true", "yes", "on" are interpreted as `1`,
 *         while "0", "false", "no", "off" are interpreted as `0`.
 *         The comparison is case-insensitive.
 * @remark If the environment variable is set to a value that cannot be
 *         interpreted as a boolean, an error will be raised.
 */
int yac_getenv_bool(const char * name, int default_value, MPI_Comm comm);

/**
 * Get the value of an environment variable as an integer.
 * If the environment variable is not set, or if its value is below the
 * provided threshold, the provided default value will be returned.
 * The environment variable is only queried on rank 0 of the provided
 * communicator, and the result is broadcast to all ranks.
 * @param[in] name          Name of the environment variable
 * @param[in] default_value Default value to return if the environment variable
 *                          is not set or below threshold
 * @param[in] threshold     Minimum accepted value for the environment variable
 * @param[in] comm          Communicator used for rank-0 evaluation and
 *                          broadcasting
 * @return                  default_value if the environment variable is not
 *                          set, empty or below threshold, otherwise the parsed
 *                          integer value
 * @remark If the environment variable is set to a value that cannot be
 *         interpreted as an integer, an error will be raised.
 */
int yac_getenv_int(
  const char * name, int default_value, int threshold, MPI_Comm comm);

/**
 * Get the value of an environment variable as a string.
 * If the environment variable is not set or is an empty string, the provided
 * default value will be returned.
 * The environment variable is only queried on rank 0 of the provided
 * communicator, and the result is broadcast to all ranks.
 * @param[in] name          Name of the environment variable
 * @param[in] default_value Default value to return if the environment
 *                          variable is not set or empty (may be NULL)
 * @param[in] comm          Communicator used for rank-0 evaluation and
 *                          broadcasting
 * @return                  Newly allocated string with the value of the
 *                          environment variable, or a duplicate of
 *                          default_value if the variable is not set or
 *                          empty. The caller is responsible for freeing
 *                          the returned string.
 */
char * yac_getenv_str(
  const char * name, const char * default_value, MPI_Comm comm);

/**
 * @defgroup yac_name_type_pair_utils Name-Type pair utilities
 * Utilities for working with #yac_name_type_pair tables.
 *
 * This group provides:
 * - the #yac_name_type_pair type definition
 * - lookup functions for name/type conversion
 * - helper macros for table definition and counting
 *
 * Example usage:
 * @code
 * DEF_NAME_TYPE_PAIRS(
 *   bool_table,
 *   DEF_NAME_TYPE_PAIR(false, 0),
 *   DEF_NAME_TYPE_PAIR(true, 1),
 *   DEF_NAME_TYPE_PAIR(no, 0),
 *   DEF_NAME_TYPE_PAIR(yes, 1));
 *
 *   int t =
 *     yac_name_type_pair_get_type(
 *       bool_table, bool_table_size, "yes"); // t == 1
 *   const char *n =
 *     yac_name_type_pair_get_name(
 *       bool_table, bool_table_size, 0); // n == "false"
 * @endcode
 *
 * @{
 */

/** @name Type */
/** @{ */

/**
 * Pair of string name and integer type, for mapping between names and type
 * values.
 */
struct yac_name_type_pair {
  const char * name; //!< String name (e.g., "true")
  int type;          //!< Integer type value (e.g., 1)
};

/** @} */

/** @name Functions */
/** @{ */

/**
 * Get the name for a given type from a yac_name_type_pair array.
 * @param[in] pairs  Array of name/type pairs
 * @param[in] count  Number of elements in pairs
 * @param[in] type   Type to look up
 * @retval           Name string if found
 * @retval           NULL otherwise
 */
char const * yac_name_type_pair_get_name(
  struct yac_name_type_pair const * pairs, size_t count, int type);

/**
 * Get the type for a given name from a yac_name_type_pair array.
 * @param[in] pairs  Array of name/type pairs
 * @param[in] count  Number of elements in pairs
 * @param[in] name   Name string to look up
 * @retval           Type value if found
 * @retval           INT_MAX otherwise
 */
int yac_name_type_pair_get_type(
  struct yac_name_type_pair const * pairs, size_t count, char const * name);

/** @} */

/** @name Macros */
/** @{ */

#define DEF_NAME_TYPE_PAIR(NAME, TYPE) {.name = #NAME, .type = (int)(TYPE)}
#define DEF_NAME_TYPE_PAIRS(NAME, ...) \
  static const struct yac_name_type_pair NAME [] = {__VA_ARGS__}; \
  enum { NAME ## _size = sizeof(NAME) / sizeof(NAME[0]) };

/** @} */

/** @} */

void yac_qsort_index(
  void * a, size_t count, size_t size,
  int (*compare)(void const *, void const *), size_t * idx);

/* =======================================================================
   Macros
   ======================================================================= */

#ifndef MAX
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#endif

#ifndef MIN
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#endif

#ifdef YAC_OPENMP_ENABLED
#define YAC_OMP_PARALLEL _Pragma("omp parallel")
#define YAC_OMP_FOR _Pragma("omp for")
#else
#define YAC_OMP_PARALLEL
#define YAC_OMP_FOR
#endif

#endif // UTILS_COMMON_H

