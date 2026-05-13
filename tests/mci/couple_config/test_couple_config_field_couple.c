// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>

#include "tests.h"
#include "yac.h"
#include "couple_config/couple_config_field_couple.h"
#include "couple_config/couple_config_grid.h"
#include "couple_config/couple_config_internal.h"
#include "collection_selection_internal.h"

/** \file test_couple_config_field_couple.c
 *  \test
 * Unit tests for \ref yac_couple_config_field_couple and related routines.
 */

/* -----------------------------------------------------------------------
 * helpers
 * --------------------------------------------------------------------- */

static struct yac_interp_stack_config * utest_make_avg_stack(void);

static void utest_check_field_couple_contents(
  struct yac_couple_config_field_couple const * field_couple,
  struct yac_interp_stack_config const * interp_stack,
  size_t src_comp_idx, size_t src_field_idx, int src_lag,
  size_t tgt_comp_idx, size_t tgt_field_idx, int tgt_lag,
  char const * coupling_period,
  enum yac_reduction_type time_reduction,
  int mapping_on_source,
  char const * weight_file_name,
  double scale_factor, double scale_summand,
  enum yac_weight_file_on_existing weight_file_on_existing,
  size_t num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name,
  char const * yaxt_exchanger_name,
  int use_raw_exchange);

/* -----------------------------------------------------------------------
 * main
 * --------------------------------------------------------------------- */

int main(void) {

  MPI_Init(NULL, NULL);

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank), MPI_COMM_WORLD);
  yac_mpi_call(MPI_Comm_size(MPI_COMM_WORLD, &comm_size), MPI_COMM_WORLD);

  if (comm_size != 2) {
    PUT_ERR("This test must be run with 2 ranks");
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  /* --------------------------------------------------------------------- */
  { // Basic init / free — no masks, no weight file
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    struct yac_couple_config_field_couple field_couple;
    yac_couple_config_field_couple_init(
      &field_couple,
      /* src */ 0, 1, -1,
      /* tgt */ 2, 3,  0,
      "PT06H", TIME_NONE, stack,
      /* mapping_on_source */ 1,
      /* weight_file */ NULL,
      /* scale */ 1.0, 0.0,
      YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      /* src masks */ 0, NULL,
      /* tgt mask */ NULL,
      /* exchanger */ NULL,
      /* collection_selection */ NULL,
      /* use_raw_exchange */ 0);

    utest_check_field_couple_contents(
      &field_couple, stack, 0, 1, -1, 2, 3, 0,
      "PT06H", TIME_NONE, 1, NULL, 1.0, 0.0,
      YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, 0);

    if (field_couple.interp_stack == NULL)
      PUT_ERR("interp_stack should not be NULL after init");

    yac_couple_config_field_couple_free(&field_couple);
    yac_interp_stack_config_delete(stack);
  }

  /* --------------------------------------------------------------------- */
  { // Init with weight file, masks, exchanger name, raw exchange
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    char const * src_masks[] = {"land_mask", "sea_mask"};
    struct yac_couple_config_field_couple field_couple;
    yac_couple_config_field_couple_init(
      &field_couple,
      /* src */ 1, 0, 2,
      /* tgt */ 0, 1, 0,
      "PT01H", TIME_AVERAGE, stack,
      /* mapping_on_source */ 0,
      /* weight_file */ "weights.nc",
      /* scale */ 9.0/5.0, 32.0,
      YAC_WEIGHT_FILE_OVERWRITE,
      /* src masks */ 2, src_masks,
      /* tgt mask */ "tgt_mask",
      /* exchanger */ "irecv_isend",
      /* collection_selection */ NULL,
      /* use_raw_exchange */ 1);

    utest_check_field_couple_contents(
      &field_couple, stack, 1, 0, 2, 0, 1, 0,
      "PT01H", TIME_AVERAGE, 0,
      "weights.nc", 9.0/5.0, 32.0,
      YAC_WEIGHT_FILE_OVERWRITE,
      2, src_masks,
      "tgt_mask", "irecv_isend", 1);

    yac_couple_config_field_couple_free(&field_couple);
    yac_interp_stack_config_delete(stack);
  }

  /* --------------------------------------------------------------------- */
  { // compare — identical copies must compare equal
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    struct yac_couple_config_field_couple a, b;
    yac_couple_config_field_couple_init(
      &a, 0, 0, 0, 1, 1, 0, "PT06H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);
    yac_couple_config_field_couple_init(
      &b, 0, 0, 0, 1, 1, 0, "PT06H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);

    if (yac_couple_config_field_couple_compare(&a, &b) != 0)
      PUT_ERR("compare: identical couples should be equal");

    // modify source — must differ
    b.source.component_idx = 99;
    if (yac_couple_config_field_couple_compare(&a, &b) == 0)
      PUT_ERR("compare: different source.component_idx should not be equal");
    b.source.component_idx = a.source.component_idx;

    // modify target field — must differ
    b.target.field_idx = 99;
    if (yac_couple_config_field_couple_compare(&a, &b) == 0)
      PUT_ERR("compare: different target.field_idx should not be equal");

    yac_couple_config_field_couple_free(&a);
    yac_couple_config_field_couple_free(&b);
    yac_interp_stack_config_delete(stack);
  }

  /* --------------------------------------------------------------------- */
  { // find — present and absent
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    struct yac_couple_config_field_couple arr[3];
    yac_couple_config_field_couple_init(
      &arr[0], 0, 0, 0, 1, 0, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);
    yac_couple_config_field_couple_init(
      &arr[1], 0, 1, 0, 1, 1, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);
    yac_couple_config_field_couple_init(
      &arr[2], 2, 0, 0, 3, 0, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);

    // search for arr[1]
    struct yac_couple_config_field_couple needle;
    yac_couple_config_field_couple_init(
      &needle, 0, 1, 0, 1, 1, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);

    struct yac_couple_config_field_couple * found =
      yac_couple_config_field_couple_find(3, arr, &needle);
    if (found != &arr[1])
      PUT_ERR("find: should locate arr[1]");

    // search for non-existent entry
    needle.source.component_idx = 99;
    found = yac_couple_config_field_couple_find(3, arr, &needle);
    if (found != NULL)
      PUT_ERR("find: non-existent entry should return NULL");

    yac_couple_config_field_couple_free(&needle);
    for (int i = 0; i < 3; ++i)
      yac_couple_config_field_couple_free(&arr[i]);
    yac_interp_stack_config_delete(stack);
  }

  /* --------------------------------------------------------------------- */
  { // get_field_role_from_field_idx
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    struct yac_couple_config_field_couple field_couple;
    yac_couple_config_field_couple_init(
      &field_couple, 0, 5, 0, 1, 7, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);

    // source match
    if (yac_couple_config_field_couple_get_field_role_from_field_idx(
          &field_couple, 0, 5) != YAC_EXCHANGE_TYPE_SOURCE)
      PUT_ERR("role: source not detected");

    // target match
    if (yac_couple_config_field_couple_get_field_role_from_field_idx(
          &field_couple, 1, 7) != YAC_EXCHANGE_TYPE_TARGET)
      PUT_ERR("role: target not detected");

    // neither
    if (yac_couple_config_field_couple_get_field_role_from_field_idx(
          &field_couple, 9, 9) != YAC_EXCHANGE_TYPE_NONE)
      PUT_ERR("role: unrelated field should return NONE");

    // same component/field for both source and target → INVALID
    struct yac_couple_config_field_couple field_couple_self;
    yac_couple_config_field_couple_init(
      &field_couple_self, 0, 5, 0, 0, 5, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);
    if (yac_couple_config_field_couple_get_field_role_from_field_idx(
          &field_couple_self, 0, 5) != YAC_EXCHANGE_TYPE_INVALID)
      PUT_ERR("role: source==target should be INVALID");

    // another source==target setup with different indices should also be INVALID
    struct yac_couple_config_field_couple field_couple_self_2;
    yac_couple_config_field_couple_init(
      &field_couple_self_2, 3, 9, 2, 3, 9, -2, "PT30M", TIME_AVERAGE, stack,
      0, NULL, 2.0, -1.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 1);
    if (yac_couple_config_field_couple_get_field_role_from_field_idx(
          &field_couple_self_2, 3, 9) != YAC_EXCHANGE_TYPE_INVALID)
      PUT_ERR("role: source==target should be INVALID (second case)");

    yac_couple_config_field_couple_free(&field_couple_self_2);
    yac_couple_config_field_couple_free(&field_couple_self);
    yac_couple_config_field_couple_free(&field_couple);
    yac_interp_stack_config_delete(stack);
  }

  /* --------------------------------------------------------------------- */
  { // update_component_indices
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    struct yac_couple_config_field_couple field_couple;
    yac_couple_config_field_couple_init(
      &field_couple, 2, 0, 0, 4, 0, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);

    // remap: old 2→0, old 4→1
    size_t const remap[] = {99, 99, 0, 99, 1};
    yac_couple_config_field_couple_update_component_indices(
      &field_couple, remap);

    if (field_couple.source.component_idx != 0)
      PUT_ERR("update_component_indices: source.component_idx wrong");
    if (field_couple.target.component_idx != 1)
      PUT_ERR("update_component_indices: target.component_idx wrong");

    yac_couple_config_field_couple_free(&field_couple);
    yac_interp_stack_config_delete(stack);
  }

  /* --------------------------------------------------------------------- */
  { // has_target
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    struct yac_couple_config_field_couple field_couple;
    yac_couple_config_field_couple_init(
      &field_couple, 0, 0, 0, 1, 0, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);

    struct yac_couple_config_grid * grids = NULL;
    size_t num_grids = 0;
    yac_couple_config_grid_append(&grids, &num_grids, "grid_src");
    yac_couple_config_grid_append(&grids, &num_grids, "grid_tgt");

    struct yac_couple_config_field tgt_fields[1];
    tgt_fields[0].name = "temp";
    tgt_fields[0].grid_idx = 1;
    tgt_fields[0].timestep = "PT01H";
    tgt_fields[0].metadata = NULL;
    tgt_fields[0].frac_mask_fallback_value = YAC_FRAC_MASK_NO_VALUE;
    tgt_fields[0].collection_size = 1;

    struct yac_couple_config_component components[2];
    components[0].fields = NULL;
    components[0].num_fields = 0;
    components[0].name = "comp_src";
    components[0].metadata = NULL;
    components[1].fields = tgt_fields;
    components[1].num_fields = 1;
    components[1].name = "comp_tgt";
    components[1].metadata = NULL;

    struct yac_couple_config couple_config;
    couple_config.start_datetime = NULL;
    couple_config.end_datetime = NULL;
    couple_config.config_outputs = NULL;
    couple_config.num_config_outputs = 0;
    couple_config.grids = grids;
    couple_config.num_grids = num_grids;
    couple_config.components = components;
    couple_config.num_components = 2;
    couple_config.couples = NULL;
    couple_config.num_couples = 0;
    couple_config.missing_definition_is_fatal = YAC_COUPLE_CONFIG_FLAG_FALSE;

    if (!yac_couple_config_field_couple_has_target(
          &couple_config, &field_couple, "temp", "grid_tgt", "comp_tgt"))
      PUT_ERR("has_target should match correct component/grid/field");

    if (yac_couple_config_field_couple_has_target(
          &couple_config, &field_couple, "temp", "grid_src", "comp_tgt"))
      PUT_ERR("has_target should reject wrong grid");

    if (yac_couple_config_field_couple_has_target(
          &couple_config, &field_couple, "salt", "grid_tgt", "comp_tgt"))
      PUT_ERR("has_target should reject wrong field");

    if (yac_couple_config_field_couple_has_target(
          &couple_config, &field_couple, "temp", "grid_tgt", "comp_src"))
      PUT_ERR("has_target should reject wrong component");

    yac_couple_config_field_couple_free(&field_couple);
    yac_interp_stack_config_delete(stack);
    yac_couple_config_grids_free(&grids, &num_grids);
  }

  /* --------------------------------------------------------------------- */
  { // merge — consistent pair must succeed without error
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    char const * src_masks[] = {"land"};
    struct yac_couple_config_field_couple a, b;
    yac_couple_config_field_couple_init(
      &a, 0, 0, 1, 1, 1, -1, "PT03H", TIME_AVERAGE, stack,
      0, "w.nc", 2.0, 1.0,
      YAC_WEIGHT_FILE_OVERWRITE,
      1, src_masks, "tgt", "irecv_isend", NULL, 0);
    yac_couple_config_field_couple_init(
      &b, 0, 0, 1, 1, 1, -1, "PT03H", TIME_AVERAGE, stack,
      0, "w.nc", 2.0, 1.0,
      YAC_WEIGHT_FILE_OVERWRITE,
      1, src_masks, "tgt", "irecv_isend", NULL, 0);

    // must not assert/abort
    yac_couple_config_field_couple_merge(&a, &b, MPI_COMM_SELF);

    yac_couple_config_field_couple_free(&a);
    yac_couple_config_field_couple_free(&b);
    yac_interp_stack_config_delete(stack);
  }

  /* --------------------------------------------------------------------- */
  { // merge with NULL second argument is a no-op
    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    struct yac_couple_config_field_couple a;
    yac_couple_config_field_couple_init(
      &a, 0, 0, 0, 1, 0, 0, "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);

    yac_couple_config_field_couple_merge(&a, NULL, MPI_COMM_SELF);

    if (a.source.component_idx != 0)
      PUT_ERR("merge(a, NULL): a must be unchanged");

    yac_couple_config_field_couple_free(&a);
    yac_interp_stack_config_delete(stack);
  }

  /* --------------------------------------------------------------------- */
  { // field_couples_merge on MPI_COMM_WORLD:
    // Each rank starts with 2 field_couples: one shared, one rank-unique.
    // After merge every rank must hold all 3 distinct field_couples.

    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    char const * shared_src_masks[] = {"shared_mask_a", "shared_mask_b"};
    char const * rank1_src_masks[] = {"r1_mask"};

    // shared by both ranks: src_comp=0, tgt_comp=1
    // rank-unique: src_comp=(rank+2), tgt_comp=(rank+3)

    size_t num_field_couples = 2;
    struct yac_couple_config_field_couple * field_couples =
      xmalloc(num_field_couples * sizeof(*field_couples));

    yac_couple_config_field_couple_init(
      field_couples + 0,
      0, 0, 0, 1, 0, 0,
      "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0,
      YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      2, shared_src_masks, NULL, NULL, NULL, 0);
    yac_couple_config_field_couple_init(
      field_couples + 1,
      (size_t)(comm_rank + 2), 0, 0,
      (size_t)(comm_rank + 3), 0, 0,
      "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0,
      YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      (comm_rank == 0)?0:1,
      (comm_rank == 0)?NULL:rank1_src_masks,
      NULL, NULL, NULL, 0);

    yac_couple_config_field_couples_merge(
      &num_field_couples, &field_couples, MPI_COMM_WORLD);

    if (num_field_couples != 3)
      PUT_ERR("field_couples_merge: expected exactly three merged entries");

    // shared entry (present on both ranks before merge)
    struct yac_couple_config_field_couple probe_shared;
    yac_couple_config_field_couple_init(
      &probe_shared,
      0, 0, 0, 1, 0, 0,
      "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0,
      YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      2, shared_src_masks, NULL, NULL, NULL, 0);

    // rank-0-unique entry (no src masks -> covers unpack NULL branch)
    struct yac_couple_config_field_couple probe_rank0;
    yac_couple_config_field_couple_init(
      &probe_rank0,
      2, 0, 0, 3, 0, 0,
      "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0,
      YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      0, NULL, NULL, NULL, NULL, 0);

    // rank-1-unique entry
    struct yac_couple_config_field_couple probe_rank1;
    yac_couple_config_field_couple_init(
      &probe_rank1,
      3, 0, 0, 4, 0, 0,
      "PT01H", TIME_NONE, stack,
      1, NULL, 1.0, 0.0,
      YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
      1, rank1_src_masks, NULL, NULL, NULL, 0);

    struct yac_couple_config_field_couple * found_shared =
      yac_couple_config_field_couple_find(
        num_field_couples, field_couples, &probe_shared);
    if (found_shared == NULL)
      PUT_ERR("field_couples_merge: missing shared entry");

    struct yac_couple_config_field_couple * found_rank0 =
      yac_couple_config_field_couple_find(
        num_field_couples, field_couples, &probe_rank0);
    if (found_rank0 == NULL)
      PUT_ERR("field_couples_merge: missing rank-0-unique entry");

    struct yac_couple_config_field_couple * found_rank1 =
      yac_couple_config_field_couple_find(
        num_field_couples, field_couples, &probe_rank1);
    if (found_rank1 == NULL)
      PUT_ERR("field_couples_merge: missing rank-1-unique entry");

    if (found_shared != NULL)
      utest_check_field_couple_contents(
        found_shared, stack, 0, 0, 0, 1, 0, 0,
        "PT01H", TIME_NONE, 1, NULL, 1.0, 0.0,
        YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
        2, shared_src_masks, NULL, NULL, 0);
    if (found_rank0 != NULL)
      utest_check_field_couple_contents(
        found_rank0, stack, 2, 0, 0, 3, 0, 0,
        "PT01H", TIME_NONE, 1, NULL, 1.0, 0.0,
        YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
        0, NULL, NULL, NULL, 0);
    if (found_rank1 != NULL)
      utest_check_field_couple_contents(
        found_rank1, stack, 3, 0, 0, 4, 0, 0,
        "PT01H", TIME_NONE, 1, NULL, 1.0, 0.0,
        YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
        1, rank1_src_masks, NULL, NULL, 0);

    yac_couple_config_field_couple_free(&probe_shared);
    yac_couple_config_field_couple_free(&probe_rank0);
    yac_couple_config_field_couple_free(&probe_rank1);
    for (size_t i = 0; i < num_field_couples; ++i)
      yac_couple_config_field_couple_free(field_couples + i);
    free(field_couples);
    yac_interp_stack_config_delete(stack);
  }

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

/* -----------------------------------------------------------------------
 * helpers
 * --------------------------------------------------------------------- */

static struct yac_interp_stack_config * utest_make_avg_stack(void) {
  struct yac_interp_stack_config * s = yac_interp_stack_config_new();
  yac_interp_stack_config_add_average(s, YAC_INTERP_AVG_ARITHMETIC, 0);
  return s;
}

static void utest_check_field_couple_contents(
  struct yac_couple_config_field_couple const * field_couple,
  struct yac_interp_stack_config const * interp_stack,
  size_t src_comp_idx, size_t src_field_idx, int src_lag,
  size_t tgt_comp_idx, size_t tgt_field_idx, int tgt_lag,
  char const * coupling_period,
  enum yac_reduction_type time_reduction,
  int mapping_on_source,
  char const * weight_file_name,
  double scale_factor, double scale_summand,
  enum yac_weight_file_on_existing weight_file_on_existing,
  size_t num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name,
  char const * yaxt_exchanger_name,
  int use_raw_exchange) {

  if (field_couple->source.component_idx != src_comp_idx)
    PUT_ERR("source.component_idx mismatch");
  if (field_couple->source.field_idx != src_field_idx)
    PUT_ERR("source.field_idx mismatch");
  if (field_couple->source.lag != src_lag)
    PUT_ERR("source.lag mismatch");
  if (field_couple->target.component_idx != tgt_comp_idx)
    PUT_ERR("target.component_idx mismatch");
  if (field_couple->target.field_idx != tgt_field_idx)
    PUT_ERR("target.field_idx mismatch");
  if (field_couple->target.lag != tgt_lag)
    PUT_ERR("target.lag mismatch");
  if (((field_couple->interp_stack == NULL) != (interp_stack == NULL)) ||
      ((field_couple->interp_stack != NULL) &&
       yac_interp_stack_config_compare(
         field_couple->interp_stack, interp_stack)))
    PUT_ERR("interp_stack mismatch");
  if (strcmp(field_couple->coupling_period, coupling_period))
    PUT_ERR("coupling_period mismatch");
  if (field_couple->coupling_period_operation != time_reduction)
    PUT_ERR("coupling_period_operation mismatch");
  if (field_couple->mapping_on_source != mapping_on_source)
    PUT_ERR("mapping_on_source mismatch");
  if (field_couple->enforce_write_weight_file != (weight_file_name != NULL))
    PUT_ERR("enforce_write_weight_file mismatch");
  if (weight_file_name != NULL) {
    if (field_couple->weight_file_name == NULL ||
        strcmp(field_couple->weight_file_name, weight_file_name))
      PUT_ERR("weight_file_name mismatch");
    if (field_couple->weight_file_on_existing != weight_file_on_existing)
      PUT_ERR("weight_file_on_existing mismatch");
  } else {
    if (field_couple->weight_file_name != NULL)
      PUT_ERR("weight_file_name should be NULL");
  }
  if (field_couple->scale_factor != scale_factor)
    PUT_ERR("scale_factor mismatch");
  if (field_couple->scale_summand != scale_summand)
    PUT_ERR("scale_summand mismatch");
  if (field_couple->num_src_mask_names != num_src_mask_names)
    PUT_ERR("num_src_mask_names mismatch");
  for (size_t i = 0; i < num_src_mask_names; ++i)
    if (strcmp(field_couple->src_mask_names[i], src_mask_names[i]))
      PUT_ERR("src_mask_names entry mismatch");
  if ((tgt_mask_name == NULL) != (field_couple->tgt_mask_name == NULL))
    PUT_ERR("tgt_mask_name NULL mismatch");
  if (tgt_mask_name != NULL &&
      strcmp(field_couple->tgt_mask_name, tgt_mask_name))
    PUT_ERR("tgt_mask_name value mismatch");
  if ((yaxt_exchanger_name == NULL)
      != (field_couple->yaxt_exchanger_name == NULL))
    PUT_ERR("yaxt_exchanger_name NULL mismatch");
  if (yaxt_exchanger_name != NULL &&
      strcmp(field_couple->yaxt_exchanger_name, yaxt_exchanger_name))
    PUT_ERR("yaxt_exchanger_name value mismatch");
  if (field_couple->use_raw_exchange != (use_raw_exchange != 0))
    PUT_ERR("use_raw_exchange mismatch");
}
