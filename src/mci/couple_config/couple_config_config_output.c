// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdint.h>
#include <string.h>

#include "couple_config_config_output.h"

#include "yac_mpi_common.h"
#include "yac_mpi_internal.h"
#include "dist_merge.h"
#include "utils_core.h"

void yac_couple_config_config_output_append(
  struct yac_couple_config_config_output ** config_outputs,
  size_t * num_config_outputs, char const * filename,
  enum yac_text_filetype filetype, char const * ref, int include_definitions_) {

  YAC_ASSERT(
    (filename != NULL) && (filename[0] != '\0'),
    "ERROR(yac_couple_config_config_output_append): "
    "invalid filename (NULL or empty string is not allowed)")
  YAC_ASSERT_F(
    (filetype == YAC_TEXT_FILETYPE_YAML) ||
    (filetype == YAC_TEXT_FILETYPE_JSON),
    "ERROR(yac_couple_config_config_output_append): "
    "invalid output configuration filetype (filetype = %d)",
    (int)filetype)
  YAC_ASSERT(
    (ref != NULL) && (ref[0] != '\0'),
    "ERROR(yac_couple_config_config_output_append): "
    "invalid ref (NULL or empty string is not allowed)")

  enum yac_couple_config_flag_value include_definitions =
    (include_definitions_) ?
      YAC_COUPLE_CONFIG_FLAG_TRUE : YAC_COUPLE_CONFIG_FLAG_FALSE;

  struct yac_couple_config_config_output * config_output = NULL;

  // check whether there already exists a config output with the same reference
  for (size_t i = 0; (i < *num_config_outputs) && (config_output == NULL);
       ++i) {
    if (!strcmp((*config_outputs)[i].ref, ref)) {
      config_output = (*config_outputs) + i;
    }
  }

  YAC_ASSERT_F(
    (config_output == NULL) ||
    (!strcmp(config_output->name, filename) &&
     (config_output->type == filetype) &&
     (config_output->include_definitions == include_definitions)),
    "ERROR(yac_couple_config_config_output_append): "
    "a filename has already been set for reference \"%s\""
    "(curr filename \"%s\" filetype %d include_definitions %d; "
      "new filename \"%s\" filetype %d include_definitions %d)",
    ref, config_output->name, config_output->type,
    (int)(config_output->include_definitions),
    filename, filetype, (int)include_definitions);

  if (config_output == NULL) {

    *config_outputs = xrealloc(
      *config_outputs, (*num_config_outputs + 1) * sizeof(**config_outputs));
    (*config_outputs)[*num_config_outputs].name = xstrdup(filename);
    (*config_outputs)[*num_config_outputs].type = filetype;
    (*config_outputs)[*num_config_outputs].ref = xstrdup(ref);
    (*config_outputs)[*num_config_outputs].include_definitions =
      include_definitions;
    (*num_config_outputs)++;
  }
}

void yac_couple_config_config_output_free(
  struct yac_couple_config_config_output * config_output) {

  free((void*)config_output->name);
  config_output->name = NULL;
  free((void*)config_output->ref);
  config_output->ref = NULL;
}

static size_t yac_couple_config_config_output_get_pack_size(
  void * config_output_, MPI_Comm comm) {

  struct yac_couple_config_config_output * config_output = config_output_;

  int filetype_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, MPI_INT, comm, &filetype_pack_size), comm);

  return
    filetype_pack_size +
    yac_string_get_pack_size(
      "yac_couple_config_config_output_get_pack_size",
      config_output->name, comm, 1) +
    yac_string_get_pack_size(
      "yac_couple_config_config_output_get_pack_size",
      config_output->ref, comm, 1);
}

static void yac_couple_config_config_output_pack(
  void * config_output_, void * buffer, int buffer_size, int * position,
  MPI_Comm comm) {

  struct yac_couple_config_config_output * config_output =
    (struct yac_couple_config_config_output *)config_output_;

  yac_string_pack(
    "yac_couple_config_config_output_pack",
    config_output->name, buffer, buffer_size, position, comm, 1);
  int filetype_int = (int)config_output->type;
  yac_mpi_call(
    MPI_Pack(
      &filetype_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
  yac_string_pack(
    "yac_couple_config_config_output_pack",
    config_output->ref, buffer, buffer_size, position, comm, 1);
}

static void yac_couple_config_config_output_unpack(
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

static void yac_couple_config_config_output_free_(void * config_output) {

  yac_couple_config_config_output_free(config_output);
}

static struct yac_dist_merge_vtable
  dist_merge_vtable_config_output =
    {.get_pack_size = yac_couple_config_config_output_get_pack_size,
     .pack = yac_couple_config_config_output_pack,
     .unpack = yac_couple_config_config_output_unpack,
     .compare = yac_couple_config_config_output_compare,
     .merge = yac_couple_config_config_output_merge,
     .free_data = yac_couple_config_config_output_free_};

void yac_couple_config_config_outputs_merge(
  struct yac_couple_config_config_output ** config_outputs,
  size_t * num_config_outputs, MPI_Comm comm) {

  void * p_config_outputs = *config_outputs;

  yac_dist_merge(
    num_config_outputs, &p_config_outputs,
    sizeof((*config_outputs)[0]),
    comm, &dist_merge_vtable_config_output, NULL);
  *config_outputs = p_config_outputs;
}

enum yac_couple_config_flag_value
  yac_couple_config_config_output_get_include_definitions(
  struct yac_couple_config_config_output const * config_output) {
  enum yac_couple_config_flag_value include_definitions =
    YAC_COUPLE_CONFIG_FLAG_FALSE; // default value
  if (config_output->include_definitions != YAC_COUPLE_CONFIG_FLAG_UNSET) {
    include_definitions = config_output->include_definitions;
  }
  return include_definitions;
}

void yac_couple_config_config_outputs_free(
  struct yac_couple_config_config_output ** config_outputs,
  size_t * num_config_outputs) {

  for (size_t i = 0; i < *num_config_outputs; ++i)
    yac_couple_config_config_output_free((*config_outputs) + i);

  free((void*)*config_outputs);
  *config_outputs = NULL;
  *num_config_outputs = 0;
}
