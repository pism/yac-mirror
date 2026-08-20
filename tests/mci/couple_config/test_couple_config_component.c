// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <string.h>

#include <mpi.h>

#include "tests.h"
#include "couple_config/couple_config_component.h"
#include "couple_config/couple_config_couple.h"
#include "couple_config/couple_config_field.h"
#include "couple_config/couple_config_internal.h"
#include "yac.h"

/** \file test_couple_config_component.c
 *  \test
 * Unit tests for \ref yac_couple_config_component and related routines.
 */

static struct yac_couple_config_component * utest_find_component_by_name(
  struct yac_couple_config_component * components,
  size_t num_components, char const * name);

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
  { // init, update/find field, getters, and free helpers
    struct yac_couple_config_component * components = NULL;
    size_t num_components = 0;
    yac_couple_config_component_append(&components, &num_components, "comp_a");

    if (strcmp(components->name, "comp_a"))
      PUT_ERR("component_append: wrong name");
    if (strcmp(yac_couple_config_component_get_name(components), "comp_a"))
      PUT_ERR("component_get_name: wrong name");
    if (components->metadata != NULL)
      PUT_ERR("component_append: metadata must be NULL");
    if (components->fields != NULL)
      PUT_ERR("component_append: fields must be NULL");
    if (components->num_fields != 0)
      PUT_ERR("component_append: num_fields must be zero");

    yac_couple_config_set_component_metadata_value(components, "meta_comp_a");
    yac_couple_config_set_component_metadata_value(components, "meta_comp_a");
    if (strcmp(components->metadata, "meta_comp_a"))
      PUT_ERR("set_metadata_value: wrong metadata value");

    size_t field_idx =
      yac_couple_config_component_update_or_append_field(
        components, "temp", 2, "PT01H", 1);
    if (field_idx != 0)
      PUT_ERR("update_or_append_field: wrong index for first append");
    if (components->num_fields != 1)
      PUT_ERR("update_or_append_field: wrong num_fields after append");

    // update existing field; index and count must remain unchanged
    field_idx = yac_couple_config_component_update_or_append_field(
      components, "temp", 2, "PT01H", 1);
    if (field_idx != 0)
      PUT_ERR("update_or_append_field: wrong index for field update");
    if (components->num_fields != 1)
      PUT_ERR("update_or_append_field: update must not append a field");

    struct yac_couple_config_field * field =
      yac_couple_config_component_find_field(components, 2, "temp");
    if (field == NULL)
      PUT_ERR("find_field: expected to find appended field");
    if (yac_couple_config_component_find_field(components, 2, "salt") != NULL)
      PUT_ERR("find_field: unexpected hit for unknown field");

    if (strcmp(yac_couple_config_component_get_field_name(components, 0), "temp"))
      PUT_ERR("get_field_name: wrong value");
    if (yac_couple_config_component_get_field_grid_idx(components, 0) != 2)
      PUT_ERR("get_field_grid_idx: wrong value");
    if (strcmp(
          yac_couple_config_component_get_field_timestep(components, 2, "temp"),
          "PT01H"))
      PUT_ERR("get_field_timestep: wrong value");
    if (strcmp(
          yac_couple_config_component_get_field_timestep_by_idx(components, 0),
          "PT01H"))
      PUT_ERR("get_field_timestep_by_idx: wrong value");
    if (!yac_couple_config_component_field_is_valid(components, 0))
      PUT_ERR("field_is_valid: expected valid field");

    yac_couple_config_component_set_field_metadata(components, 2, "temp", "meta_t");
    if (strcmp(
          yac_couple_config_component_get_field_metadata(components, 2, "temp"),
          "meta_t"))
      PUT_ERR("field metadata set/get mismatch");

    yac_couple_config_component_set_field_frac_mask_fallback_value(
      components, 2, "temp", 0.25);
    if (yac_couple_config_component_get_field_frac_mask_fallback_value(
          components, 2, "temp") != 0.25)
      PUT_ERR("get_field_frac_mask_fallback_value: wrong value");
    if (yac_couple_config_component_get_field_frac_mask_fallback_value_by_idx(
          components, 0) != 0.25)
      PUT_ERR("get_field_frac_mask_fallback_value_by_idx: wrong value");
    if (yac_couple_config_component_get_field_collection_size(
          components, 2, "temp") != 1)
      PUT_ERR("get_field_collection_size: wrong value");
    if (yac_couple_config_component_get_field_collection_size_by_idx(
          components, 0) != 1)
      PUT_ERR("get_field_collection_size_by_idx: wrong value");

    size_t const old_to_new_idx[] = {7, 8, 3};
    yac_couple_config_component_update_all_grid_idx(components, old_to_new_idx);
    if (yac_couple_config_component_get_field_grid_idx(components, 0) != 3)
      PUT_ERR("update_all_grid_idx: field grid index not remapped");

    yac_couple_config_component_append(&components, &num_components, "comp_b");
    yac_couple_config_set_component_metadata_value(components + 1, "meta_comp_b");

    yac_couple_config_components_free(&components, &num_components);
    if ((components != NULL) || (num_components != 0))
      PUT_ERR("components_free must reset pointer and count");
  }

  /* --------------------------------------------------------------------- */
  { // distributed merge over MPI_COMM_WORLD
    size_t num_components = 0;
    struct yac_couple_config_component * components = NULL;

    yac_couple_config_component_append(&components, &num_components, "shared");
    yac_couple_config_component_append(
      &components, &num_components,
      (comm_rank == 0) ? "comp_r0" : "comp_r1");

    if (comm_rank == 0)
      yac_couple_config_set_component_metadata_value(
        components + 0, "shared_component_metadata");

    yac_couple_config_component_update_or_append_field(
      components + 0, "f_shared", 0, "PT01H", 1);
    if (comm_rank == 0) {
      yac_couple_config_component_set_field_metadata(
        components + 0, 0, "f_shared", "shared_field_metadata");
      yac_couple_config_component_set_field_frac_mask_fallback_value(
        components + 0, 0, "f_shared", 0.5);
    }

    yac_couple_config_component_update_or_append_field(
      components + 1,
      (comm_rank == 0) ? "f_r0" : "f_r1",
      1, "PT03H", 2);

    // Include one couple to cover component-index remapping during merge.
    struct yac_couple_config_couple couple;
    yac_couple_config_couple_init(&couple, 0, 1);

    yac_couple_config_components_merge(
      &components, &num_components, &couple, 1, MPI_COMM_WORLD);

    if (num_components != 3)
      PUT_ERR("components_merge: expected exactly three components");

    struct yac_couple_config_component * shared =
      utest_find_component_by_name(components, num_components, "shared");
    struct yac_couple_config_component * comp_r0 =
      utest_find_component_by_name(components, num_components, "comp_r0");
    struct yac_couple_config_component * comp_r1 =
      utest_find_component_by_name(components, num_components, "comp_r1");

    if (shared == NULL)
      PUT_ERR("components_merge: missing shared component");
    if (comp_r0 == NULL)
      PUT_ERR("components_merge: missing comp_r0 component");
    if (comp_r1 == NULL)
      PUT_ERR("components_merge: missing comp_r1 component");

    if ((shared != NULL) && (comp_r0 != NULL) && (comp_r1 != NULL)) {
      size_t shared_idx = (size_t)(shared - components);
      size_t local_idx =
        (size_t)(((comm_rank == 0) ? comp_r0 : comp_r1) - components);
      size_t expected_a =
        (shared_idx < local_idx) ? shared_idx : local_idx;
      size_t expected_b =
        (shared_idx < local_idx) ? local_idx : shared_idx;

      if ((couple.component_indices[0] != expected_a) ||
          (couple.component_indices[1] != expected_b))
        PUT_ERR("components_merge: couple component indices not remapped");
    }

    if (shared != NULL) {
      if (shared->metadata == NULL ||
          strcmp(shared->metadata, "shared_component_metadata"))
        PUT_ERR("components_merge: component metadata not synchronized");

      struct yac_couple_config_field * shared_field =
        yac_couple_config_component_find_field(shared, 0, "f_shared");
      if (shared_field == NULL)
        PUT_ERR("components_merge: missing shared field");

      if (shared_field != NULL) {
        if (shared_field->metadata == NULL ||
            strcmp(shared_field->metadata, "shared_field_metadata"))
          PUT_ERR("components_merge: shared field metadata mismatch");
        if (shared_field->frac_mask_fallback_value != 0.5)
          PUT_ERR("components_merge: shared field frac mask mismatch");
        if (shared_field->collection_size != 1)
          PUT_ERR("components_merge: shared field collection size mismatch");
      }
    }

    if ((comp_r0 != NULL) &&
        (yac_couple_config_component_find_field(comp_r0, 1, "f_r0") == NULL))
      PUT_ERR("components_merge: missing field f_r0 in comp_r0");
    if ((comp_r1 != NULL) &&
        (yac_couple_config_component_find_field(comp_r1, 1, "f_r1") == NULL))
      PUT_ERR("components_merge: missing field f_r1 in comp_r1");

    yac_couple_config_components_free(&components, &num_components);
    if ((components != NULL) || (num_components != 0))
      PUT_ERR("components_free after merge must reset pointer and count");
  }

  /* --------------------------------------------------------------------- */
  { // append/deduplicate
    struct yac_couple_config_component * components = NULL;
    size_t num_components = 0;

    size_t idx_a =
      yac_couple_config_component_append(&components, &num_components, "comp_a");
    if (idx_a != 0)
      PUT_ERR("component_append: wrong index for first component");
    if (num_components != 1)
      PUT_ERR("component_append: num_components must be 1 after first append");

    size_t idx_b =
      yac_couple_config_component_append(&components, &num_components, "comp_b");
    if (idx_b != 1)
      PUT_ERR("component_append: wrong index for second component");
    if (num_components != 2)
      PUT_ERR("component_append: num_components must be 2 after second append");

    // duplicate insert must return existing index without growing the array
    size_t idx_a_again =
      yac_couple_config_component_append(&components, &num_components, "comp_a");
    if (idx_a_again != idx_a)
      PUT_ERR("component_append: duplicate must return original index");
    if (num_components != 2)
      PUT_ERR("component_append: duplicate must not grow the array");

    if (strcmp(components[idx_a].name, "comp_a"))
      PUT_ERR("component_append: wrong name for comp_a");
    if (strcmp(components[idx_b].name, "comp_b"))
      PUT_ERR("component_append: wrong name for comp_b");
    if (strcmp(yac_couple_config_component_get_name(components + idx_a), "comp_a"))
      PUT_ERR("component_get_name: wrong name for comp_a");
    if (strcmp(yac_couple_config_component_get_name(components + idx_b), "comp_b"))
      PUT_ERR("component_get_name: wrong name for comp_b");

    yac_couple_config_components_free(&components, &num_components);
    if ((components != NULL) || (num_components != 0))
      PUT_ERR("components_free must reset pointer and count after append test");
  }

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

static struct yac_couple_config_component * utest_find_component_by_name(
  struct yac_couple_config_component * components,
  size_t num_components, char const * name) {

  for (size_t i = 0; i < num_components; ++i)
    if (!strcmp(components[i].name, name)) return components + i;
  return NULL;
}
