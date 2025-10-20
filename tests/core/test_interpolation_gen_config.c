// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "tests.h"
#include "test_common.h"

#include "interpolation_gen_config_internal.h"
#include "collection_selection_internal.h"

/** \file test_interpolation_gen_config.c
 *  \test
 * Test \ref yac_interpolation_gen_config.
 */

static void utest_default_values(void);
static void utest_setters_and_getters(void);
static void utest_copy(void);
static void utest_delete_null(void);
int utest_compare_collection_selection(
    struct yac_collection_selection const * a,
    struct yac_collection_selection const * b);

int main(void) {

  utest_default_values();
  utest_setters_and_getters();
  utest_copy();
  utest_delete_null();

  return TEST_EXIT_CODE;
}

static void utest_default_values(void) {

  struct yac_interpolation_gen_config *gen_config =
    yac_interpolation_gen_config_new();

  if (gen_config == NULL) PUT_ERR("config is NULL after construction");

  if (yac_interpolation_gen_config_get_reorder(gen_config) != YAC_MAPPING_ON_SRC)
    PUT_ERR("default reorder should be YAC_MAPPING_ON_SRC");

  /* collection_selection has to be explicitly set -> no default value*/

  if (yac_interpolation_gen_config_get_frac_mask_fallback_value(gen_config) !=
      YAC_FRAC_MASK_NO_VALUE)
    PUT_ERR("wrong default frac_mask_fallback_value");

  if (yac_interpolation_gen_config_get_scaling_factor(gen_config) != 1.0)
    PUT_ERR("wrong default scaling_factor");

  if (yac_interpolation_gen_config_get_scaling_summand(gen_config) != 0.0)
    PUT_ERR("wrong default scaling_summand");

  if (yac_interpolation_gen_config_get_yaxt_exchanger_name(gen_config) != NULL)
    PUT_ERR("default exchanger name should be NULL");

  yac_interpolation_gen_config_delete(gen_config);
}

static void utest_setters_and_getters(void) {

  struct yac_interpolation_gen_config *gen_config =
    yac_interpolation_gen_config_new();

  /* reorder */
  yac_interpolation_gen_config_set_reorder(gen_config, YAC_MAPPING_ON_TGT);
  if (yac_interpolation_gen_config_get_reorder(gen_config) != YAC_MAPPING_ON_TGT)
    PUT_ERR("set/get reorder failed");

  /* contiguous collection selection*/
  struct yac_collection_selection * cont_coll_sel =
    yac_collection_selection_new(5, NULL);
  yac_interpolation_gen_config_set_collection_size(gen_config, 5);
  if (utest_compare_collection_selection(
        yac_interpolation_gen_config_get_collection_selection(gen_config),
        cont_coll_sel))
    PUT_ERR("set collection_size failed");
  yac_collection_selection_delete(cont_coll_sel);

  /* non-contiguous collection selection*/
  struct yac_collection_selection * non_cont_coll_sel =
    yac_collection_selection_new(3, (size_t[]){2, 3, 1});
  yac_interpolation_gen_config_set_collection_selection(
    gen_config, non_cont_coll_sel);
  if (utest_compare_collection_selection(
        yac_interpolation_gen_config_get_collection_selection(gen_config),
        non_cont_coll_sel))
    PUT_ERR("set/get collection_selection failed");
  yac_collection_selection_delete(non_cont_coll_sel);


  /* frac_mask_fallback_value */
  yac_interpolation_gen_config_set_frac_mask_fallback_value(gen_config, 0.75);
  if (yac_interpolation_gen_config_get_frac_mask_fallback_value(gen_config) != 0.75)
    PUT_ERR("set/get frac_mask_fallback_value failed");

  /* scaling_factor */
  yac_interpolation_gen_config_set_scaling_factor(gen_config, 2.0);
  if (yac_interpolation_gen_config_get_scaling_factor(gen_config) != 2.0)
    PUT_ERR("set/get scaling_factor failed");

  /* scaling_summand */
  yac_interpolation_gen_config_set_scaling_summand(gen_config, -0.5);
  if (yac_interpolation_gen_config_get_scaling_summand(gen_config) != -0.5)
    PUT_ERR("set/get scaling_summand failed");

  /* exchanger name */
  const char *name = "custom_exchanger";
  yac_interpolation_gen_config_set_yaxt_exchanger_name(gen_config, name);
  if (yac_interpolation_gen_config_get_yaxt_exchanger_name(gen_config) != name)
    PUT_ERR("set/get yaxt_exchanger_name failed");

  yac_interpolation_gen_config_delete(gen_config);
}

static void utest_copy(void) {

  struct yac_interpolation_gen_config *orig =
    yac_interpolation_gen_config_new();

  yac_interpolation_gen_config_set_reorder(orig, YAC_MAPPING_ON_TGT);
  yac_interpolation_gen_config_set_collection_size(orig, 42);
  yac_interpolation_gen_config_set_frac_mask_fallback_value(orig, 0.5);
  yac_interpolation_gen_config_set_scaling_factor(orig, 3.14);
  yac_interpolation_gen_config_set_scaling_summand(orig, -7.5);
  const char *name = "copy_exchanger";
  yac_interpolation_gen_config_set_yaxt_exchanger_name(orig, name);

  struct yac_interpolation_gen_config *copy =
    yac_interpolation_gen_config_copy(orig);

  if (copy == NULL)
    PUT_ERR("copy is NULL");

  if (yac_interpolation_gen_config_get_reorder(copy) !=
      yac_interpolation_gen_config_get_reorder(orig))
    PUT_ERR("reorder mismatch in copy");

  if (utest_compare_collection_selection(
        yac_interpolation_gen_config_get_collection_selection(copy),
        yac_interpolation_gen_config_get_collection_selection(orig)))
    PUT_ERR("collection_selection mismatch in copy");

  if (yac_interpolation_gen_config_get_frac_mask_fallback_value(copy) !=
      yac_interpolation_gen_config_get_frac_mask_fallback_value(orig))
    PUT_ERR("frac_mask_fallback_value mismatch in copy");

  if (yac_interpolation_gen_config_get_scaling_factor(copy) !=
      yac_interpolation_gen_config_get_scaling_factor(orig))
    PUT_ERR("scaling_factor mismatch in copy");

  if (yac_interpolation_gen_config_get_scaling_summand(copy) !=
      yac_interpolation_gen_config_get_scaling_summand(orig))
    PUT_ERR("scaling_summand mismatch in copy");

  if (yac_interpolation_gen_config_get_yaxt_exchanger_name(copy) !=
      yac_interpolation_gen_config_get_yaxt_exchanger_name(orig))
    PUT_ERR("yaxt_exchanger_name pointer mismatch in copy");

  yac_interpolation_gen_config_delete(orig);
  yac_interpolation_gen_config_delete(copy);

  /* NULL is a valid input */
  struct yac_interpolation_gen_config *null_copy =
    yac_interpolation_gen_config_copy(NULL);

  if (null_copy != NULL)
    PUT_ERR("copy of NULL config should be NULL");
}

static void utest_delete_null(void) {
  /* should not crash */
  yac_interpolation_gen_config_delete(NULL);
}

int utest_compare_collection_selection(
  struct yac_collection_selection const * a,
  struct yac_collection_selection const * b) {

  if (a == b) {
    // Same pointer or both NULL
    return 0;
  }
  if (a == NULL || b == NULL) {
    // One is NULL, the other is not
    return 1;
  }

  size_t size_a = yac_collection_selection_get_collection_size(a);
  size_t size_b = yac_collection_selection_get_collection_size(b);

  if (size_a != size_b) {
    return 1;
  }

  int contig_a = yac_collection_selection_is_contiguous(a);
  int contig_b = yac_collection_selection_is_contiguous(b);

  if (contig_a && contig_b) {
    // Both are contiguous and same size
    return 0;
  }

  if (contig_a != contig_b) {
    // One is contiguous, the other is not
    return 1;
  }

  // Both are non-contiguous, compare indices
  size_t const * indices_a = yac_collection_selection_get_indices(a);
  size_t const * indices_b = yac_collection_selection_get_indices(b);

  if (indices_a == NULL || indices_b == NULL) {
    // Defensive: should not happen
    return 1;
  }

  for (size_t i = 0; i < size_a; ++i) {
    if (indices_a[i] != indices_b[i]) {
      return 1;
    }
  }

  return 0; // Equal
}
