// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "couple_config_config_output.h"

#include "yac_mpi_common.h"
#include "collection_selection_internal.h"
#include "dist_merge.h"

#include <stdint.h>
#include <string.h>
#include "utils_core.h"

static size_t yac_couple_config_get_config_output_pack_size(
  void * config_output_, MPI_Comm comm) {

  struct yac_couple_config_config_output * config_output = config_output_;

  int filetype_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, MPI_INT, comm, &filetype_pack_size), comm);

  return
    filetype_pack_size +
    yac_string_get_pack_size(
      "yac_couple_config_get_config_output_pack_size",
      config_output->name, comm, 1) +
    yac_string_get_pack_size(
      "yac_couple_config_get_config_output_pack_size",
      config_output->ref, comm, 1);
}

static void yac_couple_config_pack_config_output(
  void * config_output_, void * buffer, int buffer_size, int * position,
  MPI_Comm comm) {

  struct yac_couple_config_config_output * config_output =
    (struct yac_couple_config_config_output *)config_output_;

  yac_string_pack(
    "yac_couple_config_pack_config_output",
    config_output->name, buffer, buffer_size, position, comm, 1);
  int filetype_int = (int)config_output->type;
  yac_mpi_call(
    MPI_Pack(
      &filetype_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
  yac_string_pack(
    "yac_couple_config_pack_config_output",
    config_output->ref, buffer, buffer_size, position, comm, 1);
}

static void yac_couple_config_unpack_config_output(
  void * buffer, int buffer_size, int * position, void * config_output_,
  MPI_Comm comm) {

  struct yac_couple_config_config_output * config_output =
    (struct yac_couple_config_config_output *)config_output_;

  config_output->name =
    yac_string_unpack(buffer, buffer_size, position, comm);
  int filetype_int;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &filetype_int, 1, MPI_INT, comm),
    comm);
  config_output->type = (enum yac_text_filetype)filetype_int;
  config_output->ref =
    yac_string_unpack(buffer, buffer_size, position, comm);
  config_output->include_definitions = YAC_COUPLE_CONFIG_FLAG_UNSET;
}

static int yac_couple_config_config_output_compare(
  void const * a, void const * b) {
  YAC_ASSERT(
    ((struct yac_couple_config_config_output const *)a)->ref != NULL &&
    ((struct yac_couple_config_config_output const *)b)->ref != NULL,
    "ERROR(yac_couple_config_config_output_compare): "
    "invalid ref (NULL is not allowed)");
  return strcmp(((struct yac_couple_config_config_output const *)a)->ref,
                ((struct yac_couple_config_config_output const *)b)->ref);
}

static void yac_couple_config_config_output_merge(
  void * a_, void * b_, MPI_Comm comm) {

  struct yac_couple_config_config_output * a = a_;
  struct yac_couple_config_config_output * b = b_;

  if (b) {

    YAC_ASSERT_F(
      !strcmp(a->name, b->name),
      "ERROR(yac_couple_config_config_output_merge): "
      "inconsistent file names for ref \"%s\" (\"%s\" != \"%s\")",
      a->ref, a->name, b->name)
    YAC_ASSERT_F(
      a->type == b->type,
      "ERROR(yac_couple_config_config_output_merge): "
      "inconsistent file types for ref \"%s\" (%d != %d)",
      a->ref, a->type, b->type)

    a->include_definitions = b->include_definitions;
  }

  yac_couple_config_sync_flag_value(
    "include definitions", &(a->include_definitions), comm);
}

static void yac_couple_config_config_output_free(
  struct yac_couple_config_config_output * config_output) {

  free((void*)config_output->name);
  config_output->name = NULL;
  free((void*)config_output->ref);
  config_output->ref = NULL;
}

static struct yac_dist_merge_vtable
  dist_merge_vtable_config_output =
    {.get_pack_size = yac_couple_config_get_config_output_pack_size,
     .pack = yac_couple_config_pack_config_output,
     .unpack = yac_couple_config_unpack_config_output,
     .compare = yac_couple_config_config_output_compare,
     .merge = yac_couple_config_config_output_merge,
     .free_data = (void (*)(void *))yac_couple_config_config_output_free};

enum yac_couple_config_flag_value yac_couple_config_config_output_get_include_definitions(
  struct yac_couple_config_config_output const * config_output) {
  enum yac_couple_config_flag_value include_definitions =
    YAC_COUPLE_CONFIG_FLAG_FALSE; // default value
  if (config_output->include_definitions != YAC_COUPLE_CONFIG_FLAG_UNSET) {
    include_definitions = config_output->include_definitions;
  }
  return include_definitions;
}

void yac_couple_config_merge_config_output(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  void * p_config_outputs = couple_config->config_outputs;

  yac_dist_merge(
    &couple_config->num_config_outputs, &p_config_outputs,
    sizeof(couple_config->config_outputs[0]),
    comm, &dist_merge_vtable_config_output, NULL);
  couple_config->config_outputs = p_config_outputs;
}

void yac_couple_config_config_outputs_free_all(
  struct yac_couple_config * couple_config) {

  for (size_t i = 0; i < couple_config->num_config_outputs; ++i)
    yac_couple_config_config_output_free(couple_config->config_outputs + i);

  free((void*)couple_config->config_outputs);
  couple_config->config_outputs = NULL;
  couple_config->num_config_outputs = 0;
}
