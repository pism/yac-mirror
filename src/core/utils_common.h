// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef UTILS_COMMON_H
#define UTILS_COMMON_H

#include "yac_config.h"

#ifdef YAC_OPENMP_ENABLED
#include <omp.h>
#endif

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
 * Pair of string name and integer type, for mapping between names and type
 * values.
 *
 * Example usage:
 *   ```
 *     static const struct yac_name_type_pair bool_table[] = {
 *       {"false", 0}, {"true", 1}, {"no", 0}, {"yes", 1}
 *     };
 *     enum {BOOL_TABLE_SIZE = sizeof(bool_table) / sizeof(bool_table[0])};
 *     int t =
 *       yac_name_type_pair_get_type(
 *         bool_table, BOOL_TABLE_SIZE, "yes"); // t == 1
 *     const char *n =
 *       yac_name_type_pair_get_name(
 *         bool_table, BOOL_TABLE_SIZE, 0); // n == "false"
 *   ```
 */
struct yac_name_type_pair {
  const char * name; //!< String name (e.g., "true")
  int type;          //!< Integer type value (e.g., 1)
};

/**
 * Get the name for a given type from a yac_name_type_pair array.
 * @param[in] pairs  Array of name/type pairs
 * @param[in] count  Number of elements in pairs
 * @param[in] type   Type to look up
 * @return           Name string if found, NULL otherwise
 */
char const * yac_name_type_pair_get_name(
  struct yac_name_type_pair const * pairs, size_t count, int type);

/**
 * Get the type for a given name from a yac_name_type_pair array.
 * @param[in] pairs  Array of name/type pairs
 * @param[in] count  Number of elements in pairs
 * @param[in] name   Name string to look up
 * @return           Type value if found, INT_MAX otherwise
 */
int yac_name_type_pair_get_type(
  struct yac_name_type_pair const * pairs, size_t count, char const * name);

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

#endif // UTILS_H

