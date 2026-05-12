// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <mpi.h>

#include "tests.h"
#include "couple_config/couple_config_field.h"
#include "yac.h"

/** \file test_couple_config_field.c
 *  \test
 * Unit tests for \ref yac_couple_config_field and related routines.
 */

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
  { // init, setters, getters, has_valid_definition, find, free
    struct yac_couple_config_field field;
    yac_couple_config_field_init(&field, "temp", 3, NULL, SIZE_MAX);

    if (strcmp(field.name, "temp"))
      PUT_ERR("field_init: wrong name");
    if (field.grid_idx != 3)
      PUT_ERR("field_init: wrong grid_idx");
    if (field.timestep != NULL)
      PUT_ERR("field_init: timestep must be NULL");
    if (field.metadata != NULL)
      PUT_ERR("field_init: metadata must be NULL");
    if (field.collection_size != SIZE_MAX)
      PUT_ERR("field_init: collection_size must be SIZE_MAX");
    if (yac_couple_config_field_has_valid_definition(&field))
      PUT_ERR("has_valid_definition: field with unset timestep/collection_size "
              "must not be valid");

    yac_couple_config_field_set_timestep(&field, "PT06H");
    if (strcmp(yac_couple_config_field_get_timestep(&field), "PT06H"))
      PUT_ERR("set/get_timestep: wrong value");
    // idempotent re-set must not change value
    yac_couple_config_field_set_timestep(&field, "PT06H");
    if (strcmp(yac_couple_config_field_get_timestep(&field), "PT06H"))
      PUT_ERR("set_timestep (duplicate): wrong value");

    yac_couple_config_field_set_collection_size(&field, 4);
    if (yac_couple_config_field_get_collection_size(&field) != 4)
      PUT_ERR("set/get_collection_size: wrong value");
    // idempotent re-set must not change value
    yac_couple_config_field_set_collection_size(&field, 4);
    if (yac_couple_config_field_get_collection_size(&field) != 4)
      PUT_ERR("set_collection_size (duplicate): wrong value");

    // Now both timestep and collection_size are set → valid
    if (!yac_couple_config_field_has_valid_definition(&field))
      PUT_ERR("has_valid_definition: field with timestep and collection_size "
              "must be valid");

    yac_couple_config_set_field_metadata_value(&field, "meta_temp");
    if (strcmp(yac_couple_config_field_get_metadata(&field), "meta_temp"))
      PUT_ERR("set/get_metadata: wrong value");
    // idempotent re-set
    yac_couple_config_set_field_metadata_value(&field, "meta_temp");
    if (strcmp(yac_couple_config_field_get_metadata(&field), "meta_temp"))
      PUT_ERR("set_metadata (duplicate): wrong value");

    yac_couple_config_field_set_frac_mask_fallback_value(&field, 0.75);
    if (yac_couple_config_field_get_frac_mask_fallback_value(&field) != 0.75)
      PUT_ERR("set/get_frac_mask_fallback_value: wrong value");
    // idempotent re-set
    yac_couple_config_field_set_frac_mask_fallback_value(&field, 0.75);
    if (yac_couple_config_field_get_frac_mask_fallback_value(&field) != 0.75)
      PUT_ERR("set_frac_mask_fallback_value (duplicate): wrong value");

    // yac_couple_config_field_find ---
    struct yac_couple_config_field fields[2];
    yac_couple_config_field_init(&fields[0], "temp",  3, "PT06H", 4);
    yac_couple_config_field_init(&fields[1], "salt",  5, "PT12H", 2);

    struct yac_couple_config_field key_temp = {.name = "temp",  .grid_idx = 3};
    struct yac_couple_config_field key_salt = {.name = "salt",  .grid_idx = 5};
    struct yac_couple_config_field key_miss = {.name = "wind",  .grid_idx = 3};
    struct yac_couple_config_field key_gi   = {.name = "temp",  .grid_idx = 9};

    if (yac_couple_config_field_find(2, fields, &key_temp) != &fields[0])
      PUT_ERR("field_find: expected to find 'temp' at grid_idx 3");
    if (yac_couple_config_field_find(2, fields, &key_salt) != &fields[1])
      PUT_ERR("field_find: expected to find 'salt' at grid_idx 5");
    if (yac_couple_config_field_find(2, fields, &key_miss) != NULL)
      PUT_ERR("field_find: unexpected hit for unknown name");
    if (yac_couple_config_field_find(2, fields, &key_gi) != NULL)
      PUT_ERR("field_find: unexpected hit for wrong grid_idx");

    yac_couple_config_field_free(&fields[0]);
    yac_couple_config_field_free(&fields[1]);
    if (fields[0].name != NULL || fields[0].timestep != NULL ||
        fields[0].metadata != NULL)
      PUT_ERR("field_free: fields[0] pointers must be NULL after free");
    if (fields[1].name != NULL || fields[1].timestep != NULL ||
        fields[1].metadata != NULL)
      PUT_ERR("field_free: fields[1] pointers must be NULL after free");

    yac_couple_config_field_free(&field);
    if (field.name != NULL || field.timestep != NULL || field.metadata != NULL)
      PUT_ERR("field_free: pointers must be NULL after free");
  }

  /* --------------------------------------------------------------------- */
  { // distributed merge over MPI_COMM_WORLD
    //
    // Both ranks register "shared" at grid_idx=0.
    // Rank 0 registers "r0_only" at grid_idx=1.
    // Rank 1 registers "r1_only" at grid_idx=2.
    //
    // Rank 0 sets all optional attributes on "shared";
    // rank 1 leaves them unset.  The merge must propagate them to all ranks.
    //
    // After merge the global array is sorted by (grid_idx, name):
    //   index 0 -> "shared"  @ grid_idx=0
    //   index 1 -> "r0_only" @ grid_idx=1
    //   index 2 -> "r1_only" @ grid_idx=2
    // Each rank had two local fields, so old_to_new_idx has length 2.

    size_t num_fields = 2;
    struct yac_couple_config_field * fields =
      malloc(num_fields * sizeof(*fields));
    if (fields == NULL)
      PUT_ERR("malloc failed for fields array");

    yac_couple_config_field_init(&fields[0], "shared", 0, "PT01H", 1);
    yac_couple_config_field_init(
      &fields[1],
      (comm_rank == 0) ? "r0_only" : "r1_only",
      (comm_rank == 0) ? 1 : 2,
      "PT03H", 2);

    if (comm_rank == 0) {
      yac_couple_config_set_field_metadata_value(&fields[0], "shared_meta");
      yac_couple_config_field_set_frac_mask_fallback_value(&fields[0], 0.5);
    }

    size_t * old_to_new_idx = NULL;
    yac_couple_config_fields_merge(
      &num_fields, &fields, MPI_COMM_WORLD, &old_to_new_idx);

    if (num_fields != 3)
      PUT_ERR("fields_merge: expected 3 fields after merge");

    // Locate merged fields by (grid_idx, name)
    struct yac_couple_config_field * shared_merged = NULL;
    struct yac_couple_config_field * r0_merged     = NULL;
    struct yac_couple_config_field * r1_merged     = NULL;
    for (size_t i = 0; i < num_fields; ++i) {
      if ((fields[i].grid_idx == 0) && !strcmp(fields[i].name, "shared"))
        shared_merged = &fields[i];
      else if ((fields[i].grid_idx == 1) && !strcmp(fields[i].name, "r0_only"))
        r0_merged = &fields[i];
      else if ((fields[i].grid_idx == 2) && !strcmp(fields[i].name, "r1_only"))
        r1_merged = &fields[i];
    }

    if (shared_merged == NULL)
      PUT_ERR("fields_merge: 'shared' not found after merge");
    if (r0_merged == NULL)
      PUT_ERR("fields_merge: 'r0_only' not found after merge");
    if (r1_merged == NULL)
      PUT_ERR("fields_merge: 'r1_only' not found after merge");

    if (shared_merged != NULL) {
      if ((shared_merged->timestep == NULL) ||
          strcmp(shared_merged->timestep, "PT01H"))
        PUT_ERR("fields_merge: 'shared' has wrong timestep");
      if ((shared_merged->metadata == NULL) ||
          strcmp(shared_merged->metadata, "shared_meta"))
        PUT_ERR("fields_merge: 'shared' metadata not propagated");
      if (shared_merged->frac_mask_fallback_value != 0.5)
        PUT_ERR("fields_merge: 'shared' frac_mask not propagated");
      if (shared_merged->collection_size != 1)
        PUT_ERR("fields_merge: 'shared' collection_size mismatch");
    }

    // old_to_new_idx correctness:
    //   old[0] was "shared" → new index of "shared" == (shared_merged - fields)
    //   old[1] was rank-specific ("r0_only" on rank-0, "r1_only" on rank-1)
    if (old_to_new_idx != NULL && shared_merged != NULL) {
      size_t shared_new_idx = (size_t)(shared_merged - fields);
      if (old_to_new_idx[0] != shared_new_idx)
        PUT_ERR("fields_merge: old_to_new_idx[0] ('shared') wrong");

      struct yac_couple_config_field * local_merged =
        (comm_rank == 0) ? r0_merged : r1_merged;
      if (local_merged != NULL) {
        size_t local_new_idx = (size_t)(local_merged - fields);
        if (old_to_new_idx[1] != local_new_idx)
          PUT_ERR("fields_merge: old_to_new_idx[1] (rank-local) wrong");
      }
    }

    free(old_to_new_idx);
    for (size_t i = 0; i < num_fields; ++i)
      yac_couple_config_field_free(&fields[i]);
    free(fields);
  }

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
