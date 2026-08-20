// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <mpi.h>

#include "tests.h"
#include "yac.h"
#include "collection_selection_internal.h"
#include "couple_config/couple_config_component.h"
#include "couple_config/couple_config_couple.h"
#include "couple_config/couple_config_field_couple.h"
#include "couple_config/couple_config_grid.h"
#include "couple_config/couple_config_internal.h"

/** \file test_couple_config_couple.c
 *  \test
 * Unit tests for \ref yac_couple_config_couple and related routines.
 */

static struct yac_interp_stack_config * utest_make_avg_stack(void) {
  struct yac_interp_stack_config * s = yac_interp_stack_config_new();
  yac_interp_stack_config_add_average(s, YAC_INTERP_AVG_ARITHMETIC, 0);
  return s;
}

static struct yac_couple_config_couple * utest_find_couple_by_components(
  struct yac_couple_config_couple * couples, size_t num_couples,
  size_t comp_idx_a, size_t comp_idx_b) {

  struct yac_couple_config_couple pattern;
  yac_couple_config_couple_init(&pattern, comp_idx_a, comp_idx_b);
  return yac_couple_config_couple_find(num_couples, couples, &pattern);
}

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
  { // init/find/append-merge/getters/update indices/free
    struct yac_couple_config_couple couple;
    yac_couple_config_couple_init(&couple, 5, 2);

    if (couple.component_indices[0] != 2 || couple.component_indices[1] != 5)
      PUT_ERR("couple_init: component indices must be normalized");
    if (couple.field_couples != NULL)
      PUT_ERR("couple_init: field_couples must be NULL");
    if (couple.num_field_couples != 0)
      PUT_ERR("couple_init: num_field_couples must be zero");

    if (!yac_couple_config_couple_has_component(&couple, 2))
      PUT_ERR("couple_has_component: expected true for component 2");
    if (!yac_couple_config_couple_has_component(&couple, 5))
      PUT_ERR("couple_has_component: expected true for component 5");
    if (yac_couple_config_couple_has_component(&couple, 3))
      PUT_ERR("couple_has_component: expected false for component 3");

    struct yac_couple_config_couple couples[2];
    yac_couple_config_couple_init(couples + 0, 3, 1);
    yac_couple_config_couple_init(couples + 1, 7, 4);

    struct yac_couple_config_couple pattern;
    yac_couple_config_couple_init(&pattern, 1, 3);
    if (yac_couple_config_couple_find(2, couples, &pattern) != couples + 0)
      PUT_ERR("couple_find: expected to find pair (1,3)");

    yac_couple_config_couple_init(&pattern, 4, 8);
    if (yac_couple_config_couple_find(2, couples, &pattern) != NULL)
      PUT_ERR("couple_find: unexpected hit for non-existing pair");

    { // couples_append + from_definition + get_interp_stack
      struct yac_couple_config cfg = {0};
      size_t couple_idx = yac_couple_config_couples_append(&cfg, 1, 0);

      if (couple_idx != 0)
        PUT_ERR("couples_append: wrong first index");
      if (cfg.num_couples != 1)
        PUT_ERR("couples_append: wrong couple count");
      if (cfg.couples == NULL)
        PUT_ERR("couples_append: couples pointer must not be NULL");
      if ((cfg.couples != NULL) &&
          ((cfg.couples[0].component_indices[0] != 0) ||
           (cfg.couples[0].component_indices[1] != 1)))
        PUT_ERR("couples_append: component indices not normalized");

      cfg.num_grids = 0;
      cfg.grids = NULL;
      yac_couple_config_grid_append(
        &(cfg.grids), &(cfg.num_grids), "tgt_grid");

      cfg.num_components = 0;
      cfg.components = NULL;
      yac_couple_config_component_append(
        &cfg.components, &cfg.num_components, "src_comp");
      yac_couple_config_component_append(
        &cfg.components, &cfg.num_components, "tgt_comp");
      if (cfg.components != NULL) {
        yac_couple_config_component_update_or_append_field(
          cfg.components + 1, "tgt_field", 0, "PT10M", 1);
      }

      struct yac_interp_stack_config * def_stack = utest_make_avg_stack();
      char const * def_src_masks[] = {"def_src_mask"};
      size_t selection_indices[] = {0, 2, 4};
      struct yac_collection_selection * selection =
        yac_collection_selection_new(3, selection_indices);
      yac_couple_config_couple_append_or_merge_field_couple_from_definition(
        cfg.couples + 0,
        0, 10, -1,
        1, 0,  2,
        "PT10M", TIME_ACCUMULATE,
        def_stack,
        0, "weights_def.nc",
        3.0, -2.0,
        YAC_WEIGHT_FILE_KEEP,
        1, def_src_masks,
        "def_tgt_mask", "def_exchanger",
        selection,
        0);
      yac_interp_stack_config_delete(def_stack);
      yac_collection_selection_delete(selection);

      if (cfg.couples[0].num_field_couples != 1)
        PUT_ERR("from_definition: expected one field couple");
      if (yac_couple_config_couple_get_interp_stack(cfg.couples + 0, 0) == NULL)
        PUT_ERR("get_interp_stack: returned NULL");

      struct yac_collection_selection const * got_selection =
        yac_couple_config_couple_get_collection_selection(cfg.couples + 0, 0);
      if (got_selection == NULL)
        PUT_ERR("get_collection_selection: returned NULL");
      struct yac_collection_selection const * expected_selection =
        yac_collection_selection_new(3, selection_indices);
      if (yac_collection_selection_compare(got_selection, expected_selection))
        PUT_ERR("get_collection_selection: returned wrong selection");
      yac_collection_selection_delete(
        (struct yac_collection_selection *)expected_selection);

      if (yac_couple_config_couple_find_field_couple_with_target(
            cfg.couples + 0, &cfg,
            "tgt_field", "tgt_grid", "tgt_comp") != 0)
        PUT_ERR("find_field_couple_with_target: expected match at index 0");

      if (yac_couple_config_couple_find_field_couple_with_target(
            cfg.couples + 0, &cfg,
            "missing_field", "tgt_grid", "tgt_comp") != SIZE_MAX)
        PUT_ERR("find_field_couple_with_target: expected SIZE_MAX for miss");

      yac_couple_config_couples_free(&(cfg.couples), &(cfg.num_couples));
      if ((cfg.couples != NULL) || (cfg.num_couples != 0))
        PUT_ERR("couples_free: expected reset after append/from_definition");
      yac_couple_config_components_free(&(cfg.components), &(cfg.num_components));
      if ((cfg.components != NULL) || (cfg.num_components != 0))
        PUT_ERR("components_free: expected reset");
      yac_couple_config_grids_free(&(cfg.grids), &(cfg.num_grids));
      if ((cfg.grids != NULL) || (cfg.num_grids != 0))
        PUT_ERR("grids_free: expected reset");
    }

    struct yac_interp_stack_config * stack = utest_make_avg_stack();
    char const * src_masks[] = {"src_mask"};
    struct yac_couple_config_field_couple field_couple;
    yac_couple_config_field_couple_init(
      &field_couple,
      2, 4, 1,
      5, 7, 0,
      "PT01H", TIME_AVERAGE,
      stack,
      1, "weights.nc",
      2.0, 1.0,
      YAC_WEIGHT_FILE_OVERWRITE,
      1, src_masks,
      "tgt_mask", "irecv_isend",
      NULL,
      1);
    yac_interp_stack_config_delete(stack);

    yac_couple_config_couple_append_or_merge_field_couple(&couple, &field_couple);

    if (couple.num_field_couples != 1)
      PUT_ERR("append_or_merge_field_couple: expected one field couple");

    if (!yac_couple_config_couple_has_field_couple(&couple, 2, 4, 5, 7))
      PUT_ERR("couple_has_field_couple: expected matching field couple");
    if (yac_couple_config_couple_has_field_couple(&couple, 2, 5, 5, 7))
      PUT_ERR("couple_has_field_couple: unexpected hit for wrong source field");

    if (yac_couple_config_couple_get_mapping_on_source(&couple, 0) != 1)
      PUT_ERR("get_mapping_on_source: wrong value");
    if (yac_couple_config_couple_get_source_lag(&couple, 0) != 1)
      PUT_ERR("get_source_lag: wrong value");
    if (yac_couple_config_couple_get_target_lag(&couple, 0) != 0)
      PUT_ERR("get_target_lag: wrong value");
    if (strcmp(yac_couple_config_couple_get_coupling_period(&couple, 0), "PT01H"))
      PUT_ERR("get_coupling_period: wrong value");
    if (yac_couple_config_couple_get_coupling_period_operation(&couple, 0) !=
        TIME_AVERAGE)
      PUT_ERR("get_coupling_period_operation: wrong value");
    if (!yac_couple_config_couple_get_enforce_write_weight_file(&couple, 0))
      PUT_ERR("get_enforce_write_weight_file: expected true");
    if (strcmp(yac_couple_config_couple_get_weight_file_name(&couple, 0),
               "weights.nc"))
      PUT_ERR("get_weight_file_name: wrong value");
    if (yac_couple_config_couple_get_weight_file_on_existing(&couple, 0) !=
        YAC_WEIGHT_FILE_OVERWRITE)
      PUT_ERR("get_weight_file_on_existing: wrong value");
    if (yac_couple_config_couple_get_scale_factor(&couple, 0) != 2.0)
      PUT_ERR("get_scale_factor: wrong value");
    if (yac_couple_config_couple_get_scale_summand(&couple, 0) != 1.0)
      PUT_ERR("get_scale_summand: wrong value");

    char const * const * mask_names = NULL;
    size_t num_mask_names = 0;
    yac_couple_config_couple_get_src_mask_names(
      &couple, 0, &mask_names, &num_mask_names);
    if (num_mask_names != 1)
      PUT_ERR("get_src_mask_names: wrong mask count");
    if ((mask_names == NULL) || strcmp(mask_names[0], "src_mask"))
      PUT_ERR("get_src_mask_names: wrong mask name");

    if (strcmp(yac_couple_config_couple_get_tgt_mask_name(&couple, 0),
               "tgt_mask"))
      PUT_ERR("get_tgt_mask_name: wrong value");
    if (strcmp(yac_couple_config_couple_get_yaxt_exchanger_name(&couple, 0),
               "irecv_isend"))
      PUT_ERR("get_yaxt_exchanger_name: wrong value");
    if (!yac_couple_config_couple_get_use_raw_exchange(&couple, 0))
      PUT_ERR("get_use_raw_exchange: expected true");

    if (yac_couple_config_couple_get_source_component_idx(&couple, 0) != 2)
      PUT_ERR("get_source_component_idx: wrong value");
    if (yac_couple_config_couple_get_source_field_idx(&couple, 0) != 4)
      PUT_ERR("get_source_field_idx: wrong value");
    if (yac_couple_config_couple_get_target_component_idx(&couple, 0) != 5)
      PUT_ERR("get_target_component_idx: wrong value");
    if (yac_couple_config_couple_get_target_field_idx(&couple, 0) != 7)
      PUT_ERR("get_target_field_idx: wrong value");

    if (yac_couple_config_couple_get_field_role_from_field_idx(&couple, 2, 4) !=
        YAC_EXCHANGE_TYPE_SOURCE)
      PUT_ERR("get_field_role_from_field_idx: expected SOURCE");
    if (yac_couple_config_couple_get_field_role_from_field_idx(&couple, 5, 7) !=
        YAC_EXCHANGE_TYPE_TARGET)
      PUT_ERR("get_field_role_from_field_idx: expected TARGET");
    if (yac_couple_config_couple_get_field_role_from_field_idx(&couple, 2, 99) !=
        YAC_EXCHANGE_TYPE_NONE)
      PUT_ERR("get_field_role_from_field_idx: expected NONE");

    // INVALID: a field couple whose source and target are the same
    // (component_idx, field_idx) pair causes the inner
    // yac_couple_config_field_couple_get_field_role_from_field_idx to set
    // both role_is_source and role_is_target, which falls through the switch
    // default, returning YAC_EXCHANGE_TYPE_INVALID.
    {
      struct yac_interp_stack_config * stack_inv = utest_make_avg_stack();
      struct yac_couple_config_field_couple fc_self;
      yac_couple_config_field_couple_init(
        &fc_self,
        /* src */ 3, 6, 0,
        /* tgt */ 3, 6, 0,
        "PT01H", TIME_NONE, stack_inv,
        1, NULL, 1.0, 0.0,
        YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
        0, NULL, NULL, NULL, NULL, 0);
      yac_interp_stack_config_delete(stack_inv);

      struct yac_couple_config_couple couple_inv;
      yac_couple_config_couple_init(&couple_inv, 3, 3);
      yac_couple_config_couple_append_or_merge_field_couple(
        &couple_inv, &fc_self);

      if (yac_couple_config_couple_get_field_role_from_field_idx(
            &couple_inv, 3, 6) != YAC_EXCHANGE_TYPE_INVALID)
        PUT_ERR("get_field_role_from_field_idx: source==target should be INVALID");

      yac_couple_config_couple_free(&couple_inv);
    }

    // Merging a duplicate definition must keep exactly one field couple.
    stack = utest_make_avg_stack();
    yac_couple_config_field_couple_init(
      &field_couple,
      2, 4, 1,
      5, 7, 0,
      "PT01H", TIME_AVERAGE,
      stack,
      1, "weights.nc",
      2.0, 1.0,
      YAC_WEIGHT_FILE_OVERWRITE,
      1, src_masks,
      "tgt_mask", "irecv_isend",
      NULL,
      1);
    yac_interp_stack_config_delete(stack);
    yac_couple_config_couple_append_or_merge_field_couple(&couple, &field_couple);
    if (couple.num_field_couples != 1)
      PUT_ERR("append_or_merge_field_couple: duplicate changed count");

    size_t const old_to_new_comp_idx[] = {0, 8, 9, 3, 4, 1, 6, 7, 2, 5};
    yac_couple_config_couple_update_component_indices(
      &couple, old_to_new_comp_idx);

    if (couple.component_indices[0] != 1 || couple.component_indices[1] != 9)
      PUT_ERR("update_component_indices: pair not remapped/normalized");

    size_t const old_to_new_field_idx[] = {0, 1, 2, 3, 40, 5, 6, 70};
    yac_couple_config_couple_update_field_indices(
      &couple, 1, 9, old_to_new_field_idx);
    yac_couple_config_couple_update_field_indices(
      &couple, 1, 1, old_to_new_field_idx);

    if (yac_couple_config_couple_get_source_field_idx(&couple, 0) != 40)
      PUT_ERR("update_field_indices: source field not remapped");
    if (yac_couple_config_couple_get_target_field_idx(&couple, 0) != 70)
      PUT_ERR("update_field_indices: target field not remapped");

    yac_couple_config_couple_free(&couple);
    if (couple.field_couples != NULL || couple.num_field_couples != 0)
      PUT_ERR("couple_free must reset pointers/count");

    yac_couple_config_couple_free(couples + 0);
    yac_couple_config_couple_free(couples + 1);
  }

  /* --------------------------------------------------------------------- */
  { // distributed merge over MPI_COMM_WORLD
    struct yac_couple_config couple_config = {0};

    couple_config.num_couples = 1;
    couple_config.couples = malloc(sizeof(*(couple_config.couples)));
    if (couple_config.couples == NULL)
      PUT_ERR("malloc failed for couples array");

    if (comm_rank == 0) {
      yac_couple_config_couple_init(couple_config.couples + 0, 0, 1);
      struct yac_interp_stack_config * stack = utest_make_avg_stack();
      struct yac_couple_config_field_couple field_couple;
      yac_couple_config_field_couple_init(
        &field_couple,
        0, 0, 0,
        1, 1, 0,
        "PT03H", TIME_NONE,
        stack,
        1, NULL,
        1.0, 0.0,
        YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
        0, NULL,
        NULL, NULL,
        NULL,
        0);
      yac_interp_stack_config_delete(stack);
      yac_couple_config_couple_append_or_merge_field_couple(
        couple_config.couples + 0, &field_couple);
    } else {
      yac_couple_config_couple_init(couple_config.couples + 0, 0, 2);
      struct yac_interp_stack_config * stack = utest_make_avg_stack();
      struct yac_couple_config_field_couple field_couple;
      yac_couple_config_field_couple_init(
        &field_couple,
        0, 2, 0,
        2, 3, 0,
        "PT03H", TIME_NONE,
        stack,
        1, NULL,
        1.0, 0.0,
        YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
        0, NULL,
        NULL, NULL,
        NULL,
        0);
      yac_interp_stack_config_delete(stack);
      yac_couple_config_couple_append_or_merge_field_couple(
        couple_config.couples + 0, &field_couple);
    }

    yac_couple_config_couples_merge(&couple_config, MPI_COMM_WORLD);

    if (couple_config.num_couples != 2)
      PUT_ERR("couples_merge: expected exactly two couples");

    struct yac_couple_config_couple * c01 = utest_find_couple_by_components(
      couple_config.couples, couple_config.num_couples, 0, 1);
    struct yac_couple_config_couple * c02 = utest_find_couple_by_components(
      couple_config.couples, couple_config.num_couples, 0, 2);

    if (c01 == NULL)
      PUT_ERR("couples_merge: missing couple (0,1)");
    if (c02 == NULL)
      PUT_ERR("couples_merge: missing couple (0,2)");
    if ((c01 != NULL) && (c01->num_field_couples != 1))
      PUT_ERR("couples_merge: wrong field_couple count in (0,1)");
    if ((c02 != NULL) && (c02->num_field_couples != 1))
      PUT_ERR("couples_merge: wrong field_couple count in (0,2)");

    for (size_t i = 0; i < couple_config.num_couples; ++i)
      yac_couple_config_couple_free(couple_config.couples + i);
    free(couple_config.couples);
    couple_config.couples = NULL;
    couple_config.num_couples = 0;

    // One-entry path for couples_free to verify reset behavior.
    couple_config.num_couples = 1;
    couple_config.couples = malloc(sizeof(*(couple_config.couples)));
    if (couple_config.couples == NULL)
      PUT_ERR("malloc failed for couples_free check");
    yac_couple_config_couple_init(couple_config.couples + 0, 3, 4);
    yac_couple_config_couples_free(
      &(couple_config.couples), &(couple_config.num_couples));
    if ((couple_config.couples != NULL) || (couple_config.num_couples != 0))
      PUT_ERR("couples_free must reset pointer and count");
  }

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
