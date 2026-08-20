// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <string.h>

#include <mpi.h>

#include "tests.h"
#include "couple_config/couple_config_config_output.h"
#include "yac.h"

/** \file test_couple_config_config_output.c
 *  \test
 * Unit tests for \ref yac_couple_config_config_output.
 */

static struct yac_couple_config_config_output * utest_find_output_by_ref(
  struct yac_couple_config_config_output * config_outputs,
  size_t num_config_outputs, char const * ref) {

  for (size_t i = 0; i < num_config_outputs; ++i) {
    if (!strcmp(config_outputs[i].ref, ref)) return config_outputs + i;
  }
  return NULL;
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
  { // append, getter, and free
    struct yac_couple_config_config_output * config_outputs = NULL;
    size_t num_config_outputs = 0;

    yac_couple_config_config_output_append(
      &config_outputs, &num_config_outputs,
      "debug_sync.yaml", YAC_TEXT_FILETYPE_YAML,
      "sync", 1);

    if (num_config_outputs != 1)
      PUT_ERR("config_output_append: expected one output after first append");

    struct yac_couple_config_config_output * sync_output =
      utest_find_output_by_ref(config_outputs, num_config_outputs, "sync");
    if (sync_output == NULL)
      PUT_ERR("config_output_append: missing ref 'sync'");
    if ((sync_output != NULL) && strcmp(sync_output->name, "debug_sync.yaml"))
      PUT_ERR("config_output_append: wrong filename for ref 'sync'");
    if ((sync_output != NULL) &&
        (sync_output->type != YAC_TEXT_FILETYPE_YAML))
      PUT_ERR("config_output_append: wrong filetype for ref 'sync'");
    if ((sync_output != NULL) &&
        (yac_couple_config_config_output_get_include_definitions(
           sync_output) != YAC_COUPLE_CONFIG_FLAG_TRUE))
      PUT_ERR("config_output_get_include_definitions: expected TRUE");

    // Same ref with same configuration must not append a duplicate entry.
    yac_couple_config_config_output_append(
      &config_outputs, &num_config_outputs,
      "debug_sync.yaml", YAC_TEXT_FILETYPE_YAML,
      "sync", 1);

    if (num_config_outputs != 1)
      PUT_ERR("config_output_append: duplicate append changed list size");

    yac_couple_config_config_output_append(
      &config_outputs, &num_config_outputs,
      "debug_enddef.json", YAC_TEXT_FILETYPE_JSON,
      "enddef", 0);

    if (num_config_outputs != 2)
      PUT_ERR("config_output_append: expected two outputs after second ref");

    struct yac_couple_config_config_output * enddef_output =
      utest_find_output_by_ref(config_outputs, num_config_outputs, "enddef");
    if (enddef_output == NULL)
      PUT_ERR("config_output_append: missing ref 'enddef'");
    if ((enddef_output != NULL) &&
        (yac_couple_config_config_output_get_include_definitions(
           enddef_output) != YAC_COUPLE_CONFIG_FLAG_FALSE))
      PUT_ERR("config_output_get_include_definitions: expected FALSE");

    // Getter default: UNSET maps to FALSE.
    if (enddef_output != NULL) {
      enddef_output->include_definitions = YAC_COUPLE_CONFIG_FLAG_UNSET;
      if (yac_couple_config_config_output_get_include_definitions(
            enddef_output) != YAC_COUPLE_CONFIG_FLAG_FALSE)
        PUT_ERR("config_output_get_include_definitions: UNSET must map FALSE");
    }

    yac_couple_config_config_outputs_free(&config_outputs, &num_config_outputs);
    if ((config_outputs != NULL) || (num_config_outputs != 0))
      PUT_ERR("config_outputs_free must reset pointer and count");
  }

  /* --------------------------------------------------------------------- */
  { // distributed merge over MPI_COMM_WORLD
    struct yac_couple_config_config_output * config_outputs = NULL;
    size_t num_config_outputs = 0;

    if (comm_rank == 0) {
      yac_couple_config_config_output_append(
        &config_outputs, &num_config_outputs,
        "debug_sync.json", YAC_TEXT_FILETYPE_JSON,
        "sync", 1);
      yac_couple_config_config_output_append(
        &config_outputs, &num_config_outputs,
        "rank0.yaml", YAC_TEXT_FILETYPE_YAML,
        "r0_ref", 0);
    } else {
      yac_couple_config_config_output_append(
        &config_outputs, &num_config_outputs,
        "rank1.yaml", YAC_TEXT_FILETYPE_YAML,
        "r1_ref", 0);
    }

    yac_couple_config_config_outputs_merge(
      &config_outputs, &num_config_outputs, MPI_COMM_WORLD);

    if (num_config_outputs != 3)
      PUT_ERR("config_outputs_merge: expected 3 outputs after merge");

    struct yac_couple_config_config_output * sync_output =
      utest_find_output_by_ref(config_outputs, num_config_outputs, "sync");
    struct yac_couple_config_config_output * r0_output =
      utest_find_output_by_ref(config_outputs, num_config_outputs, "r0_ref");
    struct yac_couple_config_config_output * r1_output =
      utest_find_output_by_ref(config_outputs, num_config_outputs, "r1_ref");

    if (sync_output == NULL)
      PUT_ERR("config_outputs_merge: missing 'sync' output");
    if (r0_output == NULL)
      PUT_ERR("config_outputs_merge: missing 'r0_ref' output");
    if (r1_output == NULL)
      PUT_ERR("config_outputs_merge: missing 'r1_ref' output");

    if (sync_output != NULL) {
      if (strcmp(sync_output->name, "debug_sync.json"))
        PUT_ERR("config_outputs_merge: wrong 'sync' filename");
      if (sync_output->type != YAC_TEXT_FILETYPE_JSON)
        PUT_ERR("config_outputs_merge: wrong 'sync' filetype");
      if (yac_couple_config_config_output_get_include_definitions(
            sync_output) != YAC_COUPLE_CONFIG_FLAG_TRUE)
        PUT_ERR("config_outputs_merge: 'sync' include_definitions mismatch");
    }

    yac_couple_config_config_outputs_free(&config_outputs, &num_config_outputs);
    if ((config_outputs != NULL) || (num_config_outputs != 0))
      PUT_ERR("config_outputs_free after merge must reset pointer and count");
  }

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
