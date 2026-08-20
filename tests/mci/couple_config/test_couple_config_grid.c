// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>

#include "tests.h"
#include "couple_config/couple_config_grid.h"
#include "couple_config/couple_config_component.h"
#include "couple_config/couple_config_field.h"
#include "interpolation/interpolation.h"
#include "yac_mpi_common.h"

/** \file test_couple_config_grid.c
 *  \test
 * Unit tests for \ref yac_couple_config_grid and related routines.
 */

static int utest_has_grid_named(
  struct yac_couple_config_grid const * grids,
  size_t num_grids, char const * name);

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

  { // init and setters
    struct yac_couple_config_grid * grids = NULL;
    size_t num_grids = 0;
    yac_couple_config_grid_append(&grids, &num_grids, "grid_a");
    struct yac_couple_config_grid * grid = grids;

    // check initial values
    if (strcmp(grid->name, "grid_a"))
      PUT_ERR("grid_init: wrong name");
    if (grid->output_filename != NULL)
      PUT_ERR("grid_init: output_filename must be NULL");
    if (grid->metadata != NULL)
      PUT_ERR("grid_init: metadata must be NULL");

    // set output filename
    yac_couple_config_set_grid_output_filename_value(grid, "weights.nc");
    if (strcmp(grid->output_filename, "weights.nc"))
      PUT_ERR("set_output_filename_value: wrong value");

    // setting the same value again should work
    yac_couple_config_set_grid_output_filename_value(grid, "weights.nc");
    if (strcmp(grid->output_filename, "weights.nc"))
      PUT_ERR("set_output_filename_value: wrong value");

    // set metadata
    yac_couple_config_set_grid_metadata_value(grid, "meta_a");
    if (strcmp(grid->metadata, "meta_a"))
      PUT_ERR("set_metadata_value: wrong value");

    // setting the same value again should work
    yac_couple_config_set_grid_metadata_value(grid, "meta_a");
    if (strcmp(grid->metadata, "meta_a"))
      PUT_ERR("set_metadata_value: wrong value");

    // free grid
    yac_couple_config_grids_free(&grids, &num_grids);
  }

  { // append grids and deduplicate by name
    struct yac_couple_config_grid * grids = NULL;
    size_t num_grids = 0;

    size_t idx_a_0 =
      yac_couple_config_grid_append(&grids, &num_grids, "duplicate_grid");
    size_t idx_a_1 =
      yac_couple_config_grid_append(&grids, &num_grids, "duplicate_grid");

    if ((num_grids != 1) || (idx_a_0 != idx_a_1))
      PUT_ERR("grid_append: duplicate append must reuse existing entry");

    size_t idx_b =
      yac_couple_config_grid_append(&grids, &num_grids, "unique_grid");

    if (num_grids != 2)
      PUT_ERR("grid_append: unique append must increase number of grids");
    if (idx_b == idx_a_0)
      PUT_ERR("grid_append: unique append must return a new index");
    if (strcmp(grids[idx_b].name, "unique_grid"))
      PUT_ERR("grid_append: wrong grid name for unique append");

    yac_couple_config_grids_free(&grids, &num_grids);
  }

  { // merge and grid-index update in components
    size_t num_grids = 0;
    struct yac_couple_config_grid * grids = NULL;

    // initialize grids
    // rank 0: "shared", "r0"; rank 1: "shared", "r1"
    yac_couple_config_grid_append(&grids, &num_grids, "shared");
    yac_couple_config_grid_append(
      &grids, &num_grids, (comm_rank == 0) ? "r0" : "r1");

    // create two fields that reference the grids
    struct yac_couple_config_field fields[2] =
      {{.name = "f_shared",
        .grid_idx = 0,
        .timestep = "PT01H",
        .metadata = NULL,
        .frac_mask_fallback_value = YAC_FRAC_MASK_NO_VALUE,
        .collection_size = 1},
       {.name = "f_local",
        .grid_idx = 1,
        .timestep = "PT01H",
        .metadata = NULL,
        .frac_mask_fallback_value = YAC_FRAC_MASK_NO_VALUE,
        .collection_size = 1}};

    // create a component that references the fields
    struct yac_couple_config_component component =
      {.fields = fields,
       .num_fields = 2,
       .name = (comm_rank == 0) ? "comp0" : "comp1",
       .metadata = NULL};

    // merge grids and update grid indices in component fields
    yac_couple_config_grids_merge(
      &grids, &num_grids, &component, 1, MPI_COMM_WORLD);

    // after merge we should have three grids: "shared", "r0", and "r1"
    if (num_grids != 3)
      PUT_ERR("grids_merge: expected three merged grids");
    if (!utest_has_grid_named(grids, num_grids, "shared"))
      PUT_ERR("grids_merge: missing grid \"shared\"");
    if (!utest_has_grid_named(grids, num_grids, "r0"))
      PUT_ERR("grids_merge: missing grid \"r0\"");
    if (!utest_has_grid_named(grids, num_grids, "r1"))
      PUT_ERR("grids_merge: missing grid \"r1\"");

    if (strcmp(grids[component.fields[0].grid_idx].name, "shared"))
      PUT_ERR("grids_merge: wrong remap for shared field grid_idx");
    if (strcmp(
          grids[component.fields[1].grid_idx].name,
          (comm_rank == 0) ? "r0" : "r1"))
      PUT_ERR("grids_merge: wrong remap for local field grid_idx");

    // free grids
    yac_couple_config_grids_free(&grids, &num_grids);
    if ((grids != NULL) || (num_grids != 0))
      PUT_ERR("grids_free after merge: pointer/count were not reset");
  }

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

static int utest_has_grid_named(
  struct yac_couple_config_grid const * grids,
  size_t num_grids,
  char const * name) {

  for (size_t i = 0; i < num_grids; ++i)
    if (!strcmp(grids[i].name, name)) return 1;
  return 0;
}
