// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <limits.h>

#include "yac.h"

#include "couple_config_internal.h"
#include "couple_config_couple.h"
#include "couple_config_field_couple.h"

#include "utils_common.h"
#include "dist_merge.h"
#include "yac_mpi_common.h"

static size_t yac_couple_config_get_couple_pack_size(
  void * couple_, MPI_Comm comm) {

  UNUSED(couple_);

  int component_indices_pack_size;
  yac_mpi_call(
    MPI_Pack_size(2, MPI_INT, comm, &component_indices_pack_size), comm);

  return (size_t)component_indices_pack_size;
}

static void yac_couple_config_pack_couple(
  void * couple_, void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  struct yac_couple_config_couple * couple =
    (struct yac_couple_config_couple *)couple_;

  YAC_ASSERT(
    (couple->component_indices[0] <= INT_MAX) &&
    (couple->component_indices[1] <= INT_MAX),
    "ERROR(yac_couple_config_pack_couple): "
    "component_indices bigger than INT_MAX")

  int component_indices[2] = {(int)(couple->component_indices[0]),
                              (int)(couple->component_indices[1])};

  yac_mpi_call(
    MPI_Pack(
      component_indices, 2, MPI_INT, buffer, buffer_size, position, comm),
    comm);
}

static void yac_couple_config_unpack_couple(
  void * buffer, int buffer_size, int * position, void * couple_,
  MPI_Comm comm) {

  struct yac_couple_config_couple * couple =
    (struct yac_couple_config_couple *)couple_;

  int component_indices[2];
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, component_indices, 2, MPI_INT, comm),
    comm);

  YAC_ASSERT(
    (component_indices[0] >= 0) && (component_indices[1] >= 0),
    "ERROR(yac_couple_config_unpack_couple): invalid component indices")

  yac_couple_config_couple_init(
    couple, (size_t)(component_indices[0]), (size_t)(component_indices[1]));
}

// Compares two couple_config_couples. Two couples are considered equal if they
// have the same component indices.
static int yac_couple_config_couple_compare(
  void const * a_, void const * b_) {
  struct yac_couple_config_couple const * a = a_;
  struct yac_couple_config_couple const * b = b_;

  YAC_ASSERT(
    a->component_indices[0] <= a->component_indices[1],
    "ERROR(yac_couple_config_couple_compare): "
    "invalid component index order in couple a. Should have been normalized"
    "when calling yac_couple_config_couple_init.")

  int ret;
  ret = (a->component_indices[0] > b->component_indices[0]) -
        (a->component_indices[0] < b->component_indices[0]);
  if (ret) return ret;
  return (a->component_indices[1] > b->component_indices[1]) -
         (a->component_indices[1] < b->component_indices[1]);
}

static void merge_field_couples(
  size_t * num_field_couples,
  struct yac_couple_config_field_couple ** field_couples, MPI_Comm comm) {
  yac_couple_config_field_couples_merge(num_field_couples, field_couples, comm);
}

/**
 * Append a field couple to a couple.
 *
 * @param[in,out] couple       Couple to modify.
 * @param[in]     field_couple Field couple to append.
 *
 * @return Index of the appended field couple.
 */
static size_t yac_couple_config_couple_append_field_couple(
  struct yac_couple_config_couple * couple,
  struct yac_couple_config_field_couple const * field_couple) {

  size_t field_couple_idx = couple->num_field_couples;
  couple->field_couples =
    xrealloc(
      couple->field_couples,
      (couple->num_field_couples + 1) * sizeof(*couple->field_couples));
  couple->field_couples[field_couple_idx] = *field_couple;
  couple->num_field_couples++;

  return field_couple_idx;
}

static void yac_couple_config_couple_merge(
  void * a_, void * b_, MPI_Comm comm) {

  struct yac_couple_config_couple * a = a_;
  struct yac_couple_config_couple * b = b_;

  if (b) {
    a->num_field_couples = b->num_field_couples;
    a->field_couples = b->field_couples;
    b->num_field_couples = 0;
    b->field_couples = NULL;
  }

  // distribute and merge field couples
  merge_field_couples(&(a->num_field_couples), &(a->field_couples), comm);
}

static void yac_couple_config_couple_free(
  struct yac_couple_config_couple * couple) {
  for (size_t i = 0; i < couple->num_field_couples; ++i) {
    struct yac_couple_config_field_couple * field_couple = couple->field_couples + i;
    yac_couple_config_field_couple_free(field_couple);
  }
  free(couple->field_couples);
  couple->field_couples = NULL;
  couple->num_field_couples = 0;
}

static struct yac_dist_merge_vtable
  dist_merge_vtable_couple =
    {.get_pack_size = yac_couple_config_get_couple_pack_size,
     .pack = yac_couple_config_pack_couple,
     .unpack = yac_couple_config_unpack_couple,
     .compare = yac_couple_config_couple_compare,
     .merge = yac_couple_config_couple_merge,
     .free_data = (void (*)(void *))yac_couple_config_couple_free};

void yac_couple_config_merge_couples(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  void * p_couples = couple_config->couples;
  yac_dist_merge(
    &couple_config->num_couples, &p_couples,
    sizeof(couple_config->couples[0]),
    comm, &dist_merge_vtable_couple, NULL);
  couple_config->couples = p_couples;
}

void yac_couple_config_couples_free_all(
  struct yac_couple_config * couple_config) {

  for (size_t i = 0; i < couple_config->num_couples; ++i)
    yac_couple_config_couple_free(couple_config->couples + i);

  free(couple_config->couples);
  couple_config->couples = NULL;
  couple_config->num_couples = 0;
}

/**
 * Normalize component index order for an existing couple.
 *
 * Ensures `component_indices[0] <= component_indices[1]` without modifying
 * `field_couples` or `num_field_couples`.
 *
 * @param[in,out] couple Couple.
 */
static void yac_couple_config_couple_normalize_component_indices(
  struct yac_couple_config_couple * couple) {

  // Invariant: component_indices are stored in ascending order.
  if (couple->component_indices[1] < couple->component_indices[0]) {
    size_t temp_component_index = couple->component_indices[0];
    couple->component_indices[0] = couple->component_indices[1];
    couple->component_indices[1] = temp_component_index;
  }
}

void yac_couple_config_couple_init(
  struct yac_couple_config_couple * couple,
  size_t component_idx_a, size_t component_idx_b) {

  // Invariant: component_indices are stored in ascending order.
  couple->component_indices[0] = component_idx_a;
  couple->component_indices[1] = component_idx_b;
  yac_couple_config_couple_normalize_component_indices(couple);
  couple->num_field_couples = 0;
  couple->field_couples = NULL;
}

void yac_couple_config_couple_update_component_indices(
  struct yac_couple_config_couple * couple,
  size_t const * old_to_new_idx) {

  couple->component_indices[0] = old_to_new_idx[couple->component_indices[0]];
  couple->component_indices[1] = old_to_new_idx[couple->component_indices[1]];
  yac_couple_config_couple_normalize_component_indices(couple);

  for (size_t field_couple_idx = 0;
       field_couple_idx < couple->num_field_couples; ++field_couple_idx) {
    yac_couple_config_field_couple_update_component_indices(
      couple->field_couples + field_couple_idx, old_to_new_idx);
  }
}

void yac_couple_config_couple_update_field_indices(
  struct yac_couple_config_couple * couples,
  size_t num_couples, size_t comp_idx, size_t const * old_to_new_idx) {

  for (size_t couple_idx = 0; couple_idx < num_couples; ++couple_idx) {
    struct yac_couple_config_couple * couple = couples + couple_idx;
    for (size_t field_couple_idx = 0;
         field_couple_idx < couple->num_field_couples; ++field_couple_idx) {
      struct yac_couple_config_field_couple * field_couple =
        couple->field_couples + field_couple_idx;
      if (field_couple->source.component_idx == comp_idx)
        field_couple->source.field_idx =
          old_to_new_idx[field_couple->source.field_idx];
      if (field_couple->target.component_idx == comp_idx)
        field_couple->target.field_idx =
          old_to_new_idx[field_couple->target.field_idx];
    }
  }
}

size_t yac_couple_config_couples_append(
  struct yac_couple_config * couple_config,
  size_t component_idx_a, size_t component_idx_b) {

  size_t couple_idx = couple_config->num_couples;
  couple_config->num_couples++;
  couple_config->couples =
    xrealloc(
      couple_config->couples,
      couple_config->num_couples * sizeof(*couple_config->couples));
  yac_couple_config_couple_init(
    couple_config->couples + couple_idx, component_idx_a, component_idx_b);
  return couple_idx;
}

struct yac_couple_config_couple * yac_couple_config_couple_find(
  size_t num_couples,
  struct yac_couple_config_couple const * couples,
  struct yac_couple_config_couple const * pattern) {

  struct yac_couple_config_couple const * found_couple = NULL;
  for (size_t i = 0; (i < num_couples) && (found_couple == NULL); ++i) {
    struct yac_couple_config_couple const * candidate = couples + i;
    if (!yac_couple_config_couple_compare(candidate, pattern)) {
      found_couple = candidate;
    }
  }

  return (struct yac_couple_config_couple *)found_couple;
}

int yac_couple_config_couple_has_component(
  struct yac_couple_config_couple const * couple,
  size_t component_idx) {

  return (couple->component_indices[0] == component_idx) ||
         (couple->component_indices[1] == component_idx);
}

int yac_couple_config_couple_get_field_role_from_field_idx(
  struct yac_couple_config_couple const * couple,
  size_t component_idx, size_t field_idx) {

  int field_role = YAC_EXCHANGE_TYPE_NONE;

  for (size_t field_couple_idx = 0;
       (field_couple_idx < couple->num_field_couples) &&
       (field_role == YAC_EXCHANGE_TYPE_NONE);
       ++field_couple_idx) {
    struct yac_couple_config_field_couple const * field_couple =
      couple->field_couples + field_couple_idx;
    int const field_role_temp =
      yac_couple_config_field_couple_get_field_role_from_field_idx(
        field_couple, component_idx, field_idx);
    field_role = field_role_temp;
  }

  /**
   * TODO: Add lower level assertion here.
   *       Until https://gitlab.dkrz.de/YAC/YAC-dev/-/issues/187 is resolved
   *       this would shadow higher-level error in couple_config.c calling this
   *       function.
   */
  // YAC_ASSERT_F(
  //   field_role_temp != YAC_EXCHANGE_TYPE_INVALID,
  //   "ERROR(yac_couple_config_couple_get_field_role_from_field_idx): "
  //   "field cannot be source and target at the same time "
  //   "(component_idx: %zu, field_idx: %zu)", component_idx, field_idx)

  return field_role;
}

int yac_couple_config_couple_has_field_couple(
  struct yac_couple_config_couple const * couple,
  size_t src_component_idx, size_t src_field_idx,
  size_t tgt_component_idx, size_t tgt_field_idx) {

  struct yac_couple_config_field_couple * mask =
     &(struct yac_couple_config_field_couple){
      .source = {
        .component_idx = src_component_idx,
        .field_idx = src_field_idx
      },
      .target = {
        .component_idx = tgt_component_idx,
        .field_idx = tgt_field_idx
      }
    };

  struct yac_couple_config_field_couple * found_field_couple =
    yac_couple_config_field_couple_find(
      couple->num_field_couples, couple->field_couples, mask);

  return found_field_couple != NULL;
}

void yac_couple_config_couple_append_or_merge_field_couple(
  struct yac_couple_config_couple * couple,
  struct yac_couple_config_field_couple * field_couple) {

  struct yac_couple_config_field_couple * found_field_couple =
    yac_couple_config_field_couple_find(
      couple->num_field_couples, couple->field_couples, field_couple);

  if (found_field_couple != NULL) {
    yac_couple_config_field_couple_merge(
      found_field_couple, field_couple, MPI_COMM_SELF);
    yac_couple_config_field_couple_free(field_couple);
  } else {
    yac_couple_config_couple_append_field_couple(couple, field_couple);
  }
}

void yac_couple_config_couple_append_or_merge_field_couple_from_definition(
  struct yac_couple_config_couple * couple,
  size_t src_comp_idx, size_t src_field_idx, int src_lag,
  size_t tgt_comp_idx, size_t tgt_field_idx, int tgt_lag,
  char const * coupling_period, int time_reduction,
  struct yac_interp_stack_config * interp_stack,
  int mapping_on_source, const char * weight_file_name,
  double scale_factor, double scale_summand,
  int weight_file_on_existing,
  size_t num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name, char const * yaxt_exchanger_name,
  struct yac_collection_selection const * collection_selection,
  int use_raw_exchange) {

  struct yac_couple_config_field_couple field_couple;
  yac_couple_config_field_couple_init(
    &field_couple,
    src_comp_idx, src_field_idx, src_lag,
    tgt_comp_idx, tgt_field_idx, tgt_lag,
    coupling_period, (enum yac_reduction_type)time_reduction,
    interp_stack, mapping_on_source, weight_file_name,
    scale_factor, scale_summand,
    (enum yac_weight_file_on_existing)weight_file_on_existing,
    num_src_mask_names, src_mask_names,
    tgt_mask_name, yaxt_exchanger_name,
    collection_selection, use_raw_exchange);

  yac_couple_config_couple_append_or_merge_field_couple(couple, &field_couple);
}

#define CHECK_FIELD_COUPLE_IDX(COUPLE, FIELD_COUPLE_IDX, ROUTINE) \
  YAC_ASSERT_F( \
    (FIELD_COUPLE_IDX) < (COUPLE)->num_field_couples, \
    "ERROR(%s:%d:%s): invalid field_couple_idx", \
    __FILE__, __LINE__, (ROUTINE))

struct yac_interp_stack_config * yac_couple_config_couple_get_interp_stack(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_interp_stack");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->interp_stack;
}

int yac_couple_config_couple_mapping_on_source(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_mapping_on_source");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->mapping_on_source;
}

int yac_couple_config_couple_get_source_lag(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_source_lag");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->source.lag;
}

int yac_couple_config_couple_get_target_lag(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_target_lag");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->target.lag;
}

char const * yac_couple_config_couple_get_coupling_period(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_coupling_period");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->coupling_period;
}

enum yac_reduction_type yac_couple_config_couple_get_coupling_period_operation(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx,
    "yac_couple_config_get_coupling_period_operation");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->coupling_period_operation;
}

int yac_couple_config_couple_enforce_write_weight_file(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_enforce_write_weight_file");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->enforce_write_weight_file;
}

char const * yac_couple_config_couple_get_weight_file_name(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_weight_file_name");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  static char dummy[] = "\0";
  char const * weight_file_name =
    field_couple->weight_file_name;

  return (weight_file_name != NULL)?weight_file_name:dummy;
}

enum yac_weight_file_on_existing yac_couple_config_couple_get_weight_file_on_existing(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_weight_file_on_existing");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->weight_file_on_existing;
}

double yac_couple_config_couple_get_scale_factor(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_scale_factor");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->scale_factor;
}

double yac_couple_config_couple_get_scale_summand(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_scale_summand");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->scale_summand;
}

void yac_couple_config_couple_get_src_mask_names(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx,
  char const * const ** mask_names, size_t * num_mask_names) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_src_mask_names");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  *mask_names = (char const * const *)(field_couple->src_mask_names);
  *num_mask_names = field_couple->num_src_mask_names;
}

char const * yac_couple_config_couple_get_tgt_mask_name(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_tgt_mask_name");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->tgt_mask_name;
}

char const * yac_couple_config_couple_get_yaxt_exchanger_name(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_yaxt_exchanger_name");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->yaxt_exchanger_name;
}

struct yac_collection_selection const *
  yac_couple_config_couple_get_collection_selection(
    struct yac_couple_config_couple const * couple,
    size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_collection_selection");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->collection_selection;
}

int yac_couple_config_couple_get_use_raw_exchange(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx, "yac_couple_config_get_use_raw_exchange");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->use_raw_exchange;
}

size_t yac_couple_config_couple_get_source_component_idx(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx,
    "yac_couple_config_couple_get_source_component_idx");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->source.component_idx;
}

size_t yac_couple_config_couple_get_source_field_idx(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx,
    "yac_couple_config_couple_get_source_field_idx");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->source.field_idx;
}

size_t yac_couple_config_couple_get_target_component_idx(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx,
    "yac_couple_config_couple_get_target_component_idx");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->target.component_idx;
}

size_t yac_couple_config_couple_get_target_field_idx(
  struct yac_couple_config_couple const * couple,
  size_t field_couple_idx) {

  CHECK_FIELD_COUPLE_IDX(
    couple, field_couple_idx,
    "yac_couple_config_couple_get_target_field_idx");

  struct yac_couple_config_field_couple const * field_couple =
    couple->field_couples + field_couple_idx;

  return field_couple->target.field_idx;
}

size_t yac_couple_config_couple_find_field_couple_with_target(
  struct yac_couple_config_couple const * couple,
  struct yac_couple_config const * couple_config,
  char const * tgt_field_name, char const * tgt_grid_name,
  char const * tgt_comp_name) {

  size_t result = SIZE_MAX;
  for (size_t i = 0; i < couple->num_field_couples; ++i) {
    struct yac_couple_config_field_couple const * field_couple =
      couple->field_couples + i;
    if (yac_couple_config_field_couple_has_target(
          couple_config, field_couple,
          tgt_field_name, tgt_grid_name, tgt_comp_name)) {
      YAC_ASSERT_F(
        result == SIZE_MAX,
        "ERROR(yac_couple_config_couple_"
        "find_field_couple_with_target): "
        "multiple field couples with the same target "
        "(component: \"%s\" grid: \"%s\" "
        "field: \"%s\")",
        tgt_comp_name, tgt_grid_name, tgt_field_name);
      result = i;
    }
  }
  return result;
}
