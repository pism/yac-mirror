// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include "utils_core.h"
#include "tests.h"

/** \file test_quicksort.c
 *  \test
 * This contains an example of how to use quicksort_index.
 */

int main (void) {

  { // descending order
#define LEN 128
    int a[LEN];
    int idx[LEN];


    for (int i = 0; i < LEN; ++i) {
      a[i]   = LEN-i-1;
      idx[i] = i;
    }

    for (int i = 0; i < LEN; ++i) {
      printf ("Unsorted list is i=%i  a[i]=%i idx[i]=%i\n ", i, a[i], idx[i]);
    }

    yac_quicksort_index ( a, (size_t)LEN, idx );

    for (int i = 0; i < LEN; ++i) {

      if ((i != a[i]) || (idx[i] != LEN-i-1)) INC_ERR;

      printf ("Sorted list is i=%i  a[i]=%i idx[i]=%i\n ", i, a[i], idx[i]);
    }
#undef LEN
  }

  { // ascending order
#define LEN 128
    int a[LEN];
    int idx[LEN];

    for (int i = 0; i < LEN; ++i) {
      a[i] = i;
      idx[i] = i;
    }

    for (int i = 0; i < LEN; ++i) {
      printf ("Unsorted list is i=%i  a[i]=%i idx[i]=%i\n ", i, a[i], idx[i]);
    }

    yac_quicksort_index ( a, (size_t)LEN, idx );

    for (int i = 0; i < LEN; ++i) {

      if ((i != a[i]) || (idx[i] != i)) INC_ERR;

      printf ("Sorted list is i=%i  a[i]=%i idx[i]=%i\n ", i, a[i], idx[i]);
    }
#undef LEN
  }

  { // unique values with index (size_t)

    size_t values[] = {5, 3, 5, 0, 3, 3, 9};
    size_t const ref_values[] = {5, 3, 5, 0, 3, 3, 9};
    size_t const ref_unique_values[] = {0, 3, 5, 9};
    enum {COUNT = sizeof(values) / sizeof(values[0]),
          REF_UNIQUE_COUNT =
            sizeof(ref_unique_values) / sizeof(ref_unique_values[0])};
    size_t * unique_values;
    size_t unique_idx[COUNT];

    size_t unique_count =
      yac_get_unique_index_size_t(values, COUNT, &unique_values, unique_idx);

    if (unique_count != REF_UNIQUE_COUNT) INC_ERR;
    else
      for (size_t i = 0; i < REF_UNIQUE_COUNT; ++i)
        if (unique_values[i] != ref_unique_values[i]) INC_ERR;
    for (size_t i = 0; i < COUNT; ++i)
      if ((unique_idx[i] >= unique_count) ||
          (unique_values[unique_idx[i]] != ref_values[i])) INC_ERR;
    free(unique_values);
  }

  { // unique values with index (yac_int, including no values)

    yac_int values[] = {-1, 7, 7, -1};
    yac_int const ref_values[] = {-1, 7, 7, -1};
    enum {COUNT = sizeof(values) / sizeof(values[0])};
    yac_int * unique_values;
    size_t unique_idx[COUNT];

    size_t unique_count =
      yac_get_unique_index_yac_int(values, COUNT, &unique_values, unique_idx);

    if ((unique_count != 2) ||
        (unique_values[0] != -1) || (unique_values[1] != 7)) INC_ERR;
    for (size_t i = 0; i < COUNT; ++i)
      if ((unique_idx[i] >= unique_count) ||
          (unique_values[unique_idx[i]] != ref_values[i])) INC_ERR;
    free(unique_values);

    unique_count =
      yac_get_unique_index_yac_int(NULL, 0, &unique_values, NULL);
    if (unique_count != 0) INC_ERR;
    free(unique_values);
  }

  return TEST_EXIT_CODE;
}
