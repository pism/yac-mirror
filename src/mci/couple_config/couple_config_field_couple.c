// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "couple_config_component.h"
#include "couple_config_field.h"
#include "couple_config_field_couple.h"
#include "couple_config_grid.h"
#include "couple_config_internal.h"

#include "yac_mpi_common.h"
#include "collection_selection_internal.h"
#include "dist_merge.h"

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

static size_t yac_couple_config_get_field_couple_pack_size(
  void * field_couple_, MPI_Comm comm) {

  struct yac_couple_config_field_couple * field_couple =
    (struct yac_couple_config_field_couple *)field_couple_;

  int ints_pack_size;
  yac_mpi_call(MPI_Pack_size(12, MPI_INT, comm, &ints_pack_size), comm);
  int doubles_pack_size;
  yac_mpi_call(MPI_Pack_size(2, MPI_DOUBLE, comm, &doubles_pack_size), comm);
  int src_mask_names_pack_size = 0;
  if (field_couple->num_src_mask_names > 0)
    for (size_t i = 0; i < field_couple->num_src_mask_names; ++i)
      src_mask_names_pack_size +=
        yac_string_get_pack_size(
          "yac_couple_config_get_field_couple_pack_size",
          field_couple->src_mask_names[i], comm, 1);

  return
    (size_t)ints_pack_size + // source.component_idx
                             // source.field_idx
                             // source.lag
                             // target.component_idx
                             // target.field_idx
                             // target.lag
                             // mapping_on_source
                             // coupling_period_operation
                             // enforce_write_weight_file
                             // weight_file_on_existing
                             // num_src_mask_names
                             // use_raw_exchange
    yac_interp_stack_config_get_pack_size(
      field_couple->interp_stack, comm) +
    yac_string_get_pack_size(
      "yac_couple_config_get_field_couple_pack_size",
      field_couple->coupling_period, comm, 1) +
    yac_string_get_pack_size(
      "yac_couple_config_get_field_couple_pack_size",
      field_couple->weight_file_name, comm, 1) +
    doubles_pack_size + // scale_factor
                        // scale_summand
    src_mask_names_pack_size +
    yac_string_get_pack_size(
      "yac_couple_config_get_field_couple_pack_size",
      field_couple->tgt_mask_name, comm, 1) +
    yac_string_get_pack_size(
      "yac_couple_config_get_field_couple_pack_size",
      field_couple->yaxt_exchanger_name, comm, 1) +
    yac_collection_selection_get_pack_size(
      field_couple->collection_selection, comm);
}

static void yac_couple_config_pack_field_couple(
  void * field_couple_, void * buffer, int buffer_size, int * position,
  MPI_Comm comm) {

  struct yac_couple_config_field_couple * field_couple =
    (struct yac_couple_config_field_couple *)field_couple_;

  YAC_ASSERT(
    field_couple->source.component_idx <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "source.component_idx bigger than INT_MAX")
  YAC_ASSERT(
    field_couple->source.field_idx <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "source.field_idx bigger than INT_MAX")
  YAC_ASSERT(
    field_couple->target.component_idx <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "target.component_idx bigger than INT_MAX")
  YAC_ASSERT(
    field_couple->target.field_idx <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "target.field_idx bigger than INT_MAX")
  YAC_ASSERT(
    field_couple->mapping_on_source <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "mapping_on_source bigger than INT_MAX")
  YAC_ASSERT(
    field_couple->coupling_period_operation <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "coupling_period_operation bigger than INT_MAX")
  YAC_ASSERT(
    field_couple->enforce_write_weight_file <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "enforce_write_weight_file bigger than INT_MAX")
  YAC_ASSERT(
    field_couple->weight_file_on_existing <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "weight_file_on_existing bigger than INT_MAX")
  YAC_ASSERT(
    field_couple->num_src_mask_names <= INT_MAX,
    "ERROR(yac_couple_config_pack_field_couple): "
    "num_src_mask_names bigger than INT_MAX")

  int ints[] = {
    field_couple->source.component_idx,
    field_couple->source.field_idx,
    field_couple->source.lag,
    field_couple->target.component_idx,
    field_couple->target.field_idx,
    field_couple->target.lag,
    field_couple->mapping_on_source,
    (int)(field_couple->coupling_period_operation),
    field_couple->enforce_write_weight_file,
    (int)(field_couple->weight_file_on_existing),
    field_couple->num_src_mask_names,
    field_couple->use_raw_exchange};
  enum {NUM_INTS = sizeof(ints) / sizeof(ints[0])};

  yac_mpi_call(
    MPI_Pack(
      ints, NUM_INTS, MPI_INT, buffer, buffer_size, position, comm), comm);

  yac_string_pack(
    "yac_couple_config_pack_field_couple",
    field_couple->coupling_period, buffer, buffer_size, position, comm, 1);

  yac_string_pack(
    "yac_couple_config_pack_field_couple",
    field_couple->weight_file_name, buffer, buffer_size, position, comm, 1);

  double doubles[2] = {
    field_couple->scale_factor,
    field_couple->scale_summand};

  yac_mpi_call(
    MPI_Pack(doubles, 2, MPI_DOUBLE, buffer, buffer_size, position, comm),
    comm);

  yac_interp_stack_config_pack(
    field_couple->interp_stack, buffer, buffer_size, position, comm);

  if (field_couple->num_src_mask_names > 0)
    for (size_t i = 0; i < field_couple->num_src_mask_names; ++i)
      yac_string_pack(
        "yac_couple_config_pack_field_couple", field_couple->src_mask_names[i],
        buffer, buffer_size, position, comm, 1);

  yac_string_pack(
    "yac_couple_config_pack_field_couple",
    field_couple->tgt_mask_name, buffer, buffer_size, position, comm, 1);

  yac_string_pack(
    "yac_couple_config_pack_field_couple",
    field_couple->yaxt_exchanger_name, buffer, buffer_size, position, comm, 1);

  yac_collection_selection_pack(
    field_couple->collection_selection, buffer, buffer_size, position, comm);
}

void yac_couple_config_field_couple_free(
  struct yac_couple_config_field_couple * field_couple) {
  yac_interp_stack_config_delete(field_couple->interp_stack);
  field_couple->interp_stack = NULL;
  free((void*)field_couple->coupling_period);
  field_couple->coupling_period = NULL;
  free((void*)field_couple->weight_file_name);
  field_couple->weight_file_name = NULL;
  for (size_t i = 0; i < field_couple->num_src_mask_names; ++i) {
    free((void*)field_couple->src_mask_names[i]);
    field_couple->src_mask_names[i] = NULL;
  }
  free(field_couple->src_mask_names);
  field_couple->src_mask_names = NULL;
  field_couple->num_src_mask_names = 0;
  free(field_couple->tgt_mask_name);
  field_couple->tgt_mask_name = NULL;
  free(field_couple->yaxt_exchanger_name);
  field_couple->yaxt_exchanger_name = NULL;
  yac_collection_selection_delete(field_couple->collection_selection);
  field_couple->collection_selection = NULL;
}

static void yac_couple_config_unpack_field_couple(
  void * buffer, int buffer_size, int * position, void * field_couple_,
  MPI_Comm comm) {

  struct yac_couple_config_field_couple * field_couple =
    (struct yac_couple_config_field_couple *)field_couple_;

  int ints[12];
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, ints, 12, MPI_INT, comm), comm);

  YAC_ASSERT(
    ints[0] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid source.component_idx")
  YAC_ASSERT(
    ints[1] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid source.field_idx")
  YAC_ASSERT(
    ints[3] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "target.component_idx bigger than INT_MAX")
  YAC_ASSERT(
    ints[4] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid target.field_idx")
  YAC_ASSERT(
    ints[6] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid mapping_on_source")
  YAC_ASSERT(
    ints[7] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid coupling_period_operation")
  YAC_ASSERT(
    ints[8] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid enforce_write_weight_file")
  YAC_ASSERT(
    ints[9] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid weight_file_on_existing")
  YAC_ASSERT(
    ints[10] >= 0,
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid num_src_mask_names")
  YAC_ASSERT(
    (ints[11] == 0) || (ints[11] == 1),
    "ERROR(yac_couple_config_unpack_field_couple): "
    "invalid use_raw_exchange")

  field_couple->source.component_idx = (size_t)(ints[0]);
  field_couple->source.field_idx = (size_t)(ints[1]);
  field_couple->source.lag = ints[2];
  field_couple->target.component_idx = (size_t)(ints[3]);
  field_couple->target.field_idx = (size_t)(ints[4]);
  field_couple->target.lag = ints[5];
  field_couple->mapping_on_source = ints[6];
  field_couple->coupling_period_operation =
    (enum yac_reduction_type)(ints[7]);
  field_couple->enforce_write_weight_file = ints[8];
  field_couple->weight_file_on_existing =
    (enum yac_weight_file_on_existing)ints[9];
  field_couple->num_src_mask_names = (size_t)(ints[10]);
  field_couple->use_raw_exchange = (size_t)(ints[11]);

  field_couple->coupling_period =
    yac_string_unpack(buffer, buffer_size, position, comm);
  field_couple->weight_file_name =
    yac_string_unpack(buffer, buffer_size, position, comm);

  double doubles[2];
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, doubles, 2, MPI_DOUBLE, comm), comm);

  field_couple->scale_factor = doubles[0];
  field_couple->scale_summand = doubles[1];

  field_couple->interp_stack =
    yac_interp_stack_config_unpack(buffer, buffer_size, position, comm);

  if (field_couple->num_src_mask_names > 0) {
    field_couple->src_mask_names =
      xmalloc(
        field_couple->num_src_mask_names *
        sizeof(*(field_couple->src_mask_names)));
    for (size_t i = 0; i < field_couple->num_src_mask_names; ++i)
      field_couple->src_mask_names[i] =
        yac_string_unpack(buffer, buffer_size, position, comm);
  } else {
    field_couple->src_mask_names = NULL;
  }

  field_couple->tgt_mask_name =
    yac_string_unpack(buffer, buffer_size, position, comm);

  field_couple->yaxt_exchanger_name =
    yac_string_unpack(buffer, buffer_size, position, comm);

  field_couple->collection_selection =
    yac_collection_selection_unpack(
      buffer, buffer_size, position, comm);
}

int yac_couple_config_field_couple_compare(void const * a_, void const * b_) {
  struct yac_couple_config_field_couple const * a = a_;
  struct yac_couple_config_field_couple const * b = b_;
  int ret;
  ret = (a->source.component_idx > b->source.component_idx) -
        (a->source.component_idx < b->source.component_idx);
  if (ret) return ret;
  ret = (a->target.component_idx > b->target.component_idx) -
        (a->target.component_idx < b->target.component_idx);
  if (ret) return ret;
  ret = (a->source.field_idx > b->source.field_idx) -
        (a->source.field_idx < b->source.field_idx);
  if (ret) return ret;
  return (a->target.field_idx > b->target.field_idx) -
         (a->target.field_idx < b->target.field_idx);
}

static void yac_couple_config_field_couple_merge(void * a_, void * b_, MPI_Comm comm) {

  UNUSED(comm);

  if (b_ == NULL) return;

  struct yac_couple_config_field_couple * a = a_;
  struct yac_couple_config_field_couple * b = b_;

  YAC_ASSERT_F(
    (a->source.lag == b->source.lag),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent source lag (%d != %d)", a->source.lag, b->source.lag)
  YAC_ASSERT_F(
    (a->target.lag == b->target.lag),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent target lag (%d != %d)", a->target.lag, b->target.lag)
  YAC_ASSERT_F(
    (a->mapping_on_source == b->mapping_on_source),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent mapping side (%d != %d)",
    a->mapping_on_source, b->mapping_on_source)
  YAC_ASSERT(
    !yac_interp_stack_config_compare(a->interp_stack, b->interp_stack),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent interpolation stack")
  YAC_ASSERT_F(
    a->coupling_period_operation == b->coupling_period_operation,
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent coupling period operation (%d != %d)",
    (int)(a->coupling_period_operation), (int)(b->coupling_period_operation))
  YAC_ASSERT_F(
    !strcmp(a->coupling_period, b->coupling_period),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent coupling period (%s != %s)",
    a->coupling_period, b->coupling_period)
  YAC_ASSERT_F(
    a->enforce_write_weight_file == b->enforce_write_weight_file,
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent definition of enforce_write_weight_file (%d != %d)",
    a->enforce_write_weight_file, b->enforce_write_weight_file)
  YAC_ASSERT_F(
    !a->enforce_write_weight_file ||
    !strcmp(a->weight_file_name, b->weight_file_name),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent weight_file_name (%s != %s)",
    a->weight_file_name, b->weight_file_name)
  YAC_ASSERT_F(
    !a->enforce_write_weight_file ||
    (a->weight_file_on_existing == b->weight_file_on_existing),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent weight_file_on_existing (%d != %d)",
    (int)(a->weight_file_on_existing), (int)(b->weight_file_on_existing))
  YAC_ASSERT_F(
    a->scale_factor == b->scale_factor,
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent scale factor (%lf != %lf)",
    a->scale_factor, b->scale_factor)
  YAC_ASSERT_F(
    a->scale_summand == b->scale_summand,
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent scale summand (%lf != %lf)",
    a->scale_summand, b->scale_summand)
  YAC_ASSERT_F(
    a->num_src_mask_names == b->num_src_mask_names,
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent number of source mask names (%zu != %zu)",
    a->num_src_mask_names, b->num_src_mask_names)
  YAC_ASSERT_F(
    (a->src_mask_names != NULL) == (b->src_mask_names != NULL),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent availability of source mask names (%s != %s)",
    (a->src_mask_names != NULL)?"TRUE":"FALSE",
    (b->src_mask_names != NULL)?"TRUE":"FALSE")
  for (size_t i = 0; i < a->num_src_mask_names; ++i)
    YAC_ASSERT_F(
      !strcmp(a->src_mask_names[i], b->src_mask_names[i]),
      "ERROR(yac_couple_config_field_couple_merge): "
      "inconsistent source mask names at index %zu (\"%s\" != \"%s\")",
      i, a->src_mask_names[i], b->src_mask_names[i])
  YAC_ASSERT_F(
    (a->tgt_mask_name != NULL) == (b->tgt_mask_name != NULL),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent availability of target mask name (%s != %s)",
    (a->tgt_mask_name != NULL)?"TRUE":"FALSE",
    (b->tgt_mask_name != NULL)?"TRUE":"FALSE")
  YAC_ASSERT_F(
    (a->tgt_mask_name == NULL) ||
    !strcmp(a->tgt_mask_name, b->tgt_mask_name),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent target mask name (\"%s\" != \"%s\")",
    a->tgt_mask_name, b->tgt_mask_name)
  YAC_ASSERT_F(
    (a->yaxt_exchanger_name != NULL) == (b->yaxt_exchanger_name != NULL),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent availability of yaxt exchanger name (%s != %s)",
    (a->yaxt_exchanger_name != NULL)?"TRUE":"FALSE",
    (b->yaxt_exchanger_name != NULL)?"TRUE":"FALSE")
  YAC_ASSERT_F(
    (a->yaxt_exchanger_name == NULL) ||
    !strcmp(a->yaxt_exchanger_name, b->yaxt_exchanger_name),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent yaxt exchanger name (\"%s\" != \"%s\")",
    a->yaxt_exchanger_name, b->yaxt_exchanger_name)
  YAC_ASSERT(
    !yac_collection_selection_compare(
      a->collection_selection, b->collection_selection),
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent collection selection definition")
  YAC_ASSERT_F(
    a->use_raw_exchange == b->use_raw_exchange,
    "ERROR(yac_couple_config_field_couple_merge): "
    "inconsistent definition of use_raw_exchange (%d != %d)",
    a->use_raw_exchange, b->use_raw_exchange)
}

struct yac_dist_merge_vtable
  dist_merge_vtable_field_couple =
    {.get_pack_size = yac_couple_config_get_field_couple_pack_size,
     .pack = yac_couple_config_pack_field_couple,
     .unpack = yac_couple_config_unpack_field_couple,
     .compare = yac_couple_config_field_couple_compare,
     .merge = yac_couple_config_field_couple_merge,
     .free_data = (void (*)(void *))yac_couple_config_field_couple_free};

void yac_couple_config_field_couples_merge(
  size_t * num_field_couples,
  struct yac_couple_config_field_couple ** field_couples,
  MPI_Comm comm) {

  void * p_field_couples = *field_couples;
  yac_dist_merge(
    num_field_couples, &p_field_couples, sizeof(**field_couples),
    comm, &dist_merge_vtable_field_couple, NULL);
  *field_couples = p_field_couples;
}

struct yac_couple_config_field_couple * yac_couple_config_field_couple_find(
  size_t num_field_couples,
  struct yac_couple_config_field_couple * field_couples,
  struct yac_couple_config_field_couple const * field_couple) {

  struct yac_couple_config_field_couple * found_field_couple = NULL;
  for (size_t i = 0; (i < num_field_couples) && (found_field_couple == NULL);
       ++i) {
    if (!yac_couple_config_field_couple_compare(
          field_couples + i, field_couple)) {
      found_field_couple = field_couples + i;
    }
  }
  return found_field_couple;
}

void yac_couple_config_field_couples_append_or_merge(
  size_t * num_field_couples,
  struct yac_couple_config_field_couple ** field_couples,
  struct yac_couple_config_field_couple * field_couple,
  MPI_Comm comm) {

  struct yac_couple_config_field_couple * found_field_couple =
    yac_couple_config_field_couple_find(
      *num_field_couples, *field_couples, field_couple);

  if (found_field_couple != NULL) {
    yac_couple_config_field_couple_merge(
      found_field_couple, field_couple, comm);
    yac_couple_config_field_couple_free(field_couple);
  } else {
    *field_couples =
      xrealloc(
        *field_couples, (*num_field_couples + 1) * sizeof(**field_couples));
    (*field_couples)[*num_field_couples] = *field_couple;
    (*num_field_couples)++;
  }
}

void yac_couple_config_field_couple_init(
  struct yac_couple_config_field_couple * field_couple,
  size_t src_comp_idx, size_t src_field_idx, int src_lag,
  size_t tgt_comp_idx, size_t tgt_field_idx, int tgt_lag,
  const char * coupling_period, enum yac_reduction_type time_reduction,
  struct yac_interp_stack_config * interp_stack,
  int mapping_on_source, const char * weight_file_name, double scale_factor,
  double scale_summand,
  enum yac_weight_file_on_existing weight_file_on_existing,
  size_t num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name, const char * yaxt_exchanger_name,
  struct yac_collection_selection const * collection_selection,
  int use_raw_exchange)
{
  field_couple->source.component_idx = src_comp_idx;
  field_couple->source.field_idx = src_field_idx;
  field_couple->source.lag = src_lag;
  field_couple->target.component_idx = tgt_comp_idx;
  field_couple->target.field_idx = tgt_field_idx;
  field_couple->target.lag = tgt_lag;
  field_couple->coupling_period = xstrdup(coupling_period);
  field_couple->coupling_period_operation =
    (enum yac_reduction_type)time_reduction;
  field_couple->interp_stack = yac_interp_stack_config_copy(interp_stack);
  field_couple->mapping_on_source = mapping_on_source;
  field_couple->weight_file_name =
    weight_file_name?xstrdup(weight_file_name):NULL;
  field_couple->scale_factor = scale_factor;
  field_couple->scale_summand = scale_summand;
  field_couple->enforce_write_weight_file = weight_file_name != NULL;
  field_couple->weight_file_on_existing =
    (enum yac_weight_file_on_existing)weight_file_on_existing;
  field_couple->num_src_mask_names = num_src_mask_names;
  if (num_src_mask_names > 0) {
    field_couple->src_mask_names =
      xmalloc(num_src_mask_names * sizeof(*src_mask_names));
    for (size_t i = 0; i < num_src_mask_names; ++i)
      field_couple->src_mask_names[i] = xstrdup(src_mask_names[i]);
  } else {
    field_couple->src_mask_names = NULL;
  }
  field_couple->tgt_mask_name = string_dup(tgt_mask_name);
  field_couple->yaxt_exchanger_name = string_dup(yaxt_exchanger_name);
  field_couple->collection_selection =
    yac_collection_selection_copy(collection_selection);
  field_couple->use_raw_exchange = use_raw_exchange != 0;
}

struct yac_couple_config_component *
  yac_couple_config_field_couple_get_source_component(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple) {

  size_t src_component_idx = field_couple->source.component_idx;
  return couple_config->components + src_component_idx;
}

struct yac_couple_config_field *
  yac_couple_config_field_couple_get_source_field(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple) {

  struct yac_couple_config_component * src_component =
    yac_couple_config_field_couple_get_source_component(
      couple_config, field_couple);

  size_t src_field_idx = field_couple->source.field_idx;
  return src_component->fields + src_field_idx;
}

int yac_couple_config_field_couple_has_source(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name,
  char const * component_name) {

  struct yac_couple_config_component * src_component =
    yac_couple_config_field_couple_get_source_component(
      couple_config, field_couple);

  struct yac_couple_config_field * src_field =
    yac_couple_config_field_couple_get_source_field(
      couple_config, field_couple);

  struct yac_couple_config_grid * src_grid =
    couple_config->grids + src_field->grid_idx;

  return !strcmp(src_component->name, component_name) &&
    !strcmp(src_grid->name, grid_name) &&
    !strcmp(src_field->name, field_name);
}

struct yac_couple_config_component *
  yac_couple_config_field_couple_get_target_component(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple) {

  size_t tgt_component_idx = field_couple->target.component_idx;
  return couple_config->components + tgt_component_idx;
}

struct yac_couple_config_field *
  yac_couple_config_field_couple_get_target_field(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple) {

  struct yac_couple_config_component * tgt_component =
    yac_couple_config_field_couple_get_target_component(
      couple_config, field_couple);

  size_t tgt_field_idx = field_couple->target.field_idx;
  return tgt_component->fields + tgt_field_idx;
}

int yac_couple_config_field_couple_has_target(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name) {

  struct yac_couple_config_component * tgt_component =
    yac_couple_config_field_couple_get_target_component(
      couple_config, field_couple);

  struct yac_couple_config_field * tgt_field =
    yac_couple_config_field_couple_get_target_field(
      couple_config, field_couple);

  struct yac_couple_config_grid * tgt_grid =
    couple_config->grids + tgt_field->grid_idx;

  return !strcmp(tgt_component->name, component_name) &&
    !strcmp(tgt_grid->name, grid_name) &&
    !strcmp(tgt_field->name, field_name);
}

int yac_couple_config_field_couple_get_field_role(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const *  grid_name, char const * component_name) {

  int field_role = YAC_EXCHANGE_TYPE_NONE;

  const int role_is_source = yac_couple_config_field_couple_has_source(
    couple_config, field_couple, field_name, grid_name, component_name);
  const int role_is_target = yac_couple_config_field_couple_has_target(
    couple_config, field_couple, field_name, grid_name, component_name);

  YAC_ASSERT_F(
    !(role_is_source && role_is_target),
    "ERROR(yac_couple_config_field_couple_get_field_role): "
    "field cannot be source and target at the same time "
    "(component: \"%s\" field: \"%s\")",
    component_name, field_name);

  if (role_is_source) {
    // found match, field_role != YAC_EXCHANGE_TYPE_NONE ends search
    field_role = YAC_EXCHANGE_TYPE_SOURCE;
  } else if (role_is_target) {
    // found match, field_role != YAC_EXCHANGE_TYPE_NONE ends search
    field_role = YAC_EXCHANGE_TYPE_TARGET;
  }

  return field_role;
}

void yac_couple_config_field_couple_update_component_indices(
  struct yac_couple_config_field_couple * field_couple,
  size_t const * old_to_new_idx) {

  field_couple->source.component_idx =
    old_to_new_idx[field_couple->source.component_idx];
  field_couple->target.component_idx =
    old_to_new_idx[field_couple->target.component_idx];
}
