// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause


#include "tests.h"
#include "test_common.h"

#include "collection_selection_internal.h"

/** \file test_collection_selection.c
 *  \test
 * Test \ref yac_collection_selection.
 */

static void utest_contiguous_with_indices_null(void);
static void utest_contiguous_with_explicit_contiguous_indices(void);
static void utest_single_with_explicit_zero_index(void);
static void utest_single_with_explicit_non_zero_index(void);
static void utest_noncontiguous(void);
static void utest_copy(void);
static void utest_zero_size(void);

int main(void) {

  utest_contiguous_with_indices_null();
  utest_contiguous_with_explicit_contiguous_indices();
  utest_noncontiguous();
  utest_single_with_explicit_zero_index();
  utest_single_with_explicit_non_zero_index();
  utest_copy();
  utest_zero_size();

  return TEST_EXIT_CODE;
}

static void utest_contiguous_with_indices_null(void) {
  size_t N = 5;
  struct yac_collection_selection *sel =
    yac_collection_selection_new(N, NULL);

  if (sel == NULL) PUT_ERR("selection is NULL");
  if (yac_collection_selection_get_collection_size(sel) != N)
      PUT_ERR("wrong collection_size");
  if (!yac_collection_selection_is_contiguous(sel))
    PUT_ERR("should be contiguous");
  if (yac_collection_selection_get_indices(sel) != NULL)
    PUT_ERR("indices should be NULL for contiguous");
  if (yac_collection_selection_get_max_index(sel) != (N - 1))
    PUT_ERR("wrong maximum index");

  yac_collection_selection_delete(sel);
}

static void utest_contiguous_with_explicit_contiguous_indices(void) {
  size_t idxs[] = {0, 1, 2, 3};
  enum {N = sizeof(idxs) / sizeof(idxs[0])};
  struct yac_collection_selection *sel =
    yac_collection_selection_new(N, idxs);

  if (sel == NULL) PUT_ERR("selection is NULL");
  if (yac_collection_selection_get_collection_size(sel) != N)
    PUT_ERR("wrong collection_size");
  if (!yac_collection_selection_is_contiguous(sel))
    PUT_ERR("should be contiguous");
  if (yac_collection_selection_get_indices(sel) != NULL)
    PUT_ERR("indices should be NULL for contiguous");
  if (yac_collection_selection_get_max_index(sel) != (N - 1))
    PUT_ERR("wrong maximum index");

  yac_collection_selection_delete(sel);
}

static void utest_noncontiguous(void) {
  size_t idxs[] = {0, 2, 3, 5};
  enum {N = sizeof(idxs) / sizeof(idxs[0])};
  struct yac_collection_selection *sel =
    yac_collection_selection_new(N, idxs);

  if (sel == NULL) PUT_ERR("selection is NULL");
  if (yac_collection_selection_get_collection_size(sel) != N)
    PUT_ERR("wrong collection_size");
  if (yac_collection_selection_is_contiguous(sel))
    PUT_ERR("should not be contiguous");

  size_t ref_max_index = 0;
  size_t const *got = yac_collection_selection_get_indices(sel);
  if (got == NULL) {
    PUT_ERR("indices should not be NULL for non-contiguous");
  } else {
    for (size_t i = 0; i < N; ++i) {
      if (got[i] != idxs[i]) PUT_ERR("wrong index value");
      if (ref_max_index < idxs[i]) ref_max_index = idxs[i];
    }
  }

  if (yac_collection_selection_get_max_index(sel) != ref_max_index)
    PUT_ERR("wrong maximum index");

  yac_collection_selection_delete(sel);
}

static void utest_copy(void) {

  { /* test various collection selection configurations*/
    struct {
      size_t N;
      size_t * indices;
    } test_configs[] =
      {{.N = 3, .indices = (size_t[]){0, 2, 5}},
       {.N = 4, .indices = (size_t[]){0, 1, 2, 3}},
       {.N = 0, .indices = NULL},
       {.N = 5, .indices = NULL}};
    enum {NUM_TESTS = sizeof(test_configs) / sizeof(test_configs[0])};

    for (size_t t = 0; t < NUM_TESTS; ++t) {

      struct yac_collection_selection *orig =
        yac_collection_selection_new(test_configs[t].N, test_configs[t].indices);
      struct yac_collection_selection *copy =
        yac_collection_selection_copy(orig);

      if (copy == NULL)
        PUT_ERR("copy is NULL");
      if (yac_collection_selection_get_collection_size(copy) !=
          yac_collection_selection_get_collection_size(orig))
        PUT_ERR("copy has wrong collection_size");
      if (yac_collection_selection_is_contiguous(copy) !=
          yac_collection_selection_is_contiguous(orig))
        PUT_ERR("contiguity mismatch between orig and copy");

      if (!yac_collection_selection_is_contiguous(orig)) {
        size_t const *o = yac_collection_selection_get_indices(orig);
        size_t const *c = yac_collection_selection_get_indices(copy);
        if (o == NULL || c == NULL) PUT_ERR("indices missing in copy/orig");

        for (size_t i = 0; i < test_configs[t].N; ++i) {
          if (c[i] != o[i]) PUT_ERR("index mismatch in copy");
        }
      }

      yac_collection_selection_delete(orig);
      yac_collection_selection_delete(copy);
    }
  }

  { /* NULL is a valid empty collection selection*/

    struct yac_collection_selection *orig = NULL;
    struct yac_collection_selection *copy =
      yac_collection_selection_copy(orig);

    if (copy != NULL) PUT_ERR("copy is not NULL");
  }
}

static void utest_zero_size(void) {
  struct yac_collection_selection *sel =
    yac_collection_selection_new(0, NULL);

  if (sel == NULL) PUT_ERR("selection is NULL");
  if (yac_collection_selection_get_collection_size(sel) != 0)
    PUT_ERR("wrong collection_size");
  if (!yac_collection_selection_is_contiguous(sel))
    PUT_ERR("zero-size should be contiguous");
  if (yac_collection_selection_get_indices(sel) != NULL)
    PUT_ERR("indices should be NULL for zero-size contiguous");
  if (yac_collection_selection_get_max_index(sel) != SIZE_MAX)
    PUT_ERR("wrong maximum index");

  yac_collection_selection_delete(sel);

  /* zero-size with explicit array also results in contiguous */
  size_t *empty = NULL;
  sel = yac_collection_selection_new(0, empty);

  if (sel == NULL) PUT_ERR("selection is NULL");
  if (yac_collection_selection_get_collection_size(sel) != 0)
    PUT_ERR("wrong collection_size");
  if (!yac_collection_selection_is_contiguous(sel))
    PUT_ERR("zero-size should be contiguous");
  if (yac_collection_selection_get_indices(sel) != NULL)
    PUT_ERR("indices should be NULL for zero-size contiguous");
  if (yac_collection_selection_get_max_index(sel) != SIZE_MAX)
    PUT_ERR("wrong maximum index");

  yac_collection_selection_delete(sel);

  /* NULL is also a valid zero-sized collection_selection */
  sel = NULL;
  if (sel != NULL) PUT_ERR("selection is not NULL");
  if (yac_collection_selection_get_collection_size(sel) != 0)
    PUT_ERR("wrong collection_size");
  if (!yac_collection_selection_is_contiguous(sel))
    PUT_ERR("zero-size should be contiguous");
  if (yac_collection_selection_get_indices(sel) != NULL)
    PUT_ERR("indices should be NULL for zero-size contiguous");
  if (yac_collection_selection_get_max_index(sel) != SIZE_MAX)
    PUT_ERR("wrong maximum index");

  yac_collection_selection_delete(sel);
}

static void utest_single_with_explicit_zero_index(void) {
  size_t idxs[] = {0};
  enum {N = sizeof(idxs) / sizeof(idxs[0])};
  struct yac_collection_selection *sel =
    yac_collection_selection_new(N, idxs);

  if (sel == NULL) PUT_ERR("selection is NULL");
  if (yac_collection_selection_get_collection_size(sel) != N)
    PUT_ERR("wrong collection_size");
  if (!yac_collection_selection_is_contiguous(sel))
    PUT_ERR("index {0} should be treated as contiguous");
  if (yac_collection_selection_get_indices(sel) != NULL)
    PUT_ERR("indices should be NULL for contiguous");
  if (yac_collection_selection_get_max_index(sel) != idxs[0])
    PUT_ERR("wrong maximum index");

  yac_collection_selection_delete(sel);
}

static void utest_single_with_explicit_non_zero_index(void) {
  size_t idxs[] = {7};
  enum {N = sizeof(idxs) / sizeof(idxs[0])};
  struct yac_collection_selection *sel =
    yac_collection_selection_new(N, idxs);

  if (sel == NULL) PUT_ERR("selection is NULL");
  if (yac_collection_selection_get_collection_size(sel) != N)
    PUT_ERR("wrong collection_size");
  if (yac_collection_selection_is_contiguous(sel))
    PUT_ERR("index {7} should not be contiguous");

  size_t const *indices = yac_collection_selection_get_indices(sel);
  if (indices == NULL) {
    PUT_ERR("indices should not be NULL for non-contiguous");
  } else if (indices[0] != 7) {
    PUT_ERR("wrong stored index value");
  }
  if (yac_collection_selection_get_max_index(sel) != idxs[0])
    PUT_ERR("wrong maximum index");

  yac_collection_selection_delete(sel);
}
