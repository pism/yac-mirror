// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * Determines the unique values of an array and, for each entry of the
 * array, the index of its value in the list of unique values.
 *
 * @param[in,out] values        values (sorted in ascending order on return)
 * @param[in]     count         number of values
 * @param[out]    unique_values unique values in ascending order
 * @param[out]    unique_idx    for each original entry of values the index
 *                              of its value in unique_values
 * @return number of unique values
 */
size_t YAC_UNIQUE_INDEX_NAME(
  YAC_UNIQUE_INDEX_TYPE * values, size_t count,
  YAC_UNIQUE_INDEX_TYPE ** unique_values, size_t * unique_idx) {

  size_t * reorder_idx = xmalloc(count * sizeof(*reorder_idx));
  for (size_t i = 0; i < count; ++i) reorder_idx[i] = i;
  YAC_UNIQUE_INDEX_SORT(values, count, reorder_idx);

  size_t unique_count = count > 0;
  for (size_t i = 1; i < count; ++i)
    if (values[i-1] != values[i]) ++unique_count;

  *unique_values = xmalloc(unique_count * sizeof(**unique_values));
  for (size_t i = 0, j = 0; i < count; ++i) {
    if ((i == 0) || (values[i-1] != values[i])) {
      (*unique_values)[j] = values[i];
      ++j;
    }
    unique_idx[reorder_idx[i]] = j - 1;
  }
  free(reorder_idx);

  return unique_count;
}
