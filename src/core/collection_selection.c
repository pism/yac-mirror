// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <string.h>

#include "utils_core.h"
#include "collection_selection_internal.h"

struct yac_collection_selection {
  size_t collection_size;     //< Number of elements selected
  int is_contiguous;          //< 1 if indices are exactly 0..collection_size−1,
                              //< 0 otherwise
  size_t selection_indices[]; //< Explicit indices if non-contiguous
};

struct yac_collection_selection * yac_collection_selection_new(
  size_t collection_size,  size_t const * selection_indices) {

  int is_contiguous = 1;

  // if the user provided selection indices
  if (selection_indices != NULL) {

    // check if the provided selection indices are actually contiguous
    for (size_t i = 0; (i < collection_size) && is_contiguous; ++i) {
      is_contiguous = selection_indices[i] == i;
    }
  }

  struct yac_collection_selection * collection_selection =
    xmalloc(
      sizeof(*collection_selection) +
      (is_contiguous?0:(collection_size * sizeof(*selection_indices))));

  collection_selection->collection_size = collection_size;
  collection_selection->is_contiguous = is_contiguous;
  if (!is_contiguous) {
    memcpy(
      collection_selection->selection_indices, selection_indices,
      collection_size * sizeof(*selection_indices));
  }

  return collection_selection;
}

struct yac_collection_selection * yac_collection_selection_copy(
  const struct yac_collection_selection * collection_selection) {

  if (!collection_selection) return NULL;

  size_t mem_size =
    sizeof(*collection_selection) +
      (collection_selection->is_contiguous ? 0 :
         (collection_selection->collection_size *
          sizeof(*collection_selection->selection_indices)));

  struct yac_collection_selection * copy = xmalloc(mem_size);

  memcpy(copy, collection_selection, mem_size);

  return copy;
}

void yac_collection_selection_delete(
  struct yac_collection_selection * collection_selection) {

  free(collection_selection);
}

int yac_collection_selection_is_contiguous(
  struct yac_collection_selection const * collection_selection) {

  return (collection_selection == NULL)?1:collection_selection->is_contiguous;
}

size_t yac_collection_selection_get_collection_size(
  struct yac_collection_selection const *collection_selection) {

  return (collection_selection == NULL)?0:collection_selection->collection_size;
}

size_t const * yac_collection_selection_get_indices(
  struct yac_collection_selection const * collection_selection) {

  if (!collection_selection) return NULL;
  return
    collection_selection->is_contiguous ?
      NULL : collection_selection->selection_indices;
}


size_t yac_collection_selection_get_max_index(
  struct yac_collection_selection const * selection) {

  size_t collection_size =
    yac_collection_selection_get_collection_size(selection);

  size_t max_index;

  // if the collection size is empty
  if (collection_size == 0) {

    // dummy value
    max_index = SIZE_MAX;

  // if non-empty contiguous indices
  } else if (yac_collection_selection_is_contiguous(selection)) {

    // contiguous indices: 0 .. n-1
    return collection_size - 1;

  // if non-empty non-contiguous indices
  } else {

    size_t const * indices = yac_collection_selection_get_indices(selection);

    YAC_ASSERT(
      indices != NULL, "ERROR(yac_collection_selection_get_max_index): "
      "internal error");

    max_index = indices[0];
    for (size_t i = 1; i < collection_size; ++i) {
      if (indices[i] > max_index) {
          max_index = indices[i];
      }
    }
  }

  return max_index;
}

int yac_collection_selection_compare(
  struct yac_collection_selection const * a,
  struct yac_collection_selection const * b) {

  // Same pointer or both NULL
  int ret = (a == b);
  if (ret) return 0;

  // One is NULL, the other is not
  ret = (a == NULL) - (b == NULL);
  if (ret) return ret;

  size_t size_a = yac_collection_selection_get_collection_size(a);
  size_t size_b = yac_collection_selection_get_collection_size(b);

  // Different collection sizes
  ret = (size_a > size_b) - (size_a < size_b);
  if (ret) return ret;

  int contig_a = yac_collection_selection_is_contiguous(a);
  int contig_b = yac_collection_selection_is_contiguous(b);

  // Both are contiguous and same size
  if (contig_a && contig_b) return 0;

  // One is contiguous, the other is not
  ret = contig_a - contig_b;
  if (ret) return ret;

  // Both are non-contiguous, compare indices
  size_t const * indices_a = yac_collection_selection_get_indices(a);
  size_t const * indices_b = yac_collection_selection_get_indices(b);

  for (size_t i = 0; i < size_a; ++i) {
    ret = (indices_a[i] > indices_b[i]) - (indices_a[i] < indices_b[i]);
    if (ret) return ret;
  }

  return 0; // Equal
}
