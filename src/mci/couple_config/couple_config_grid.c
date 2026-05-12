// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "couple_config_grid.h"
#include "couple_config_component.h"
#include "couple_config_internal.h"

#include "yac_mpi_common.h"
#include "yac_mpi_internal.h"
#include "dist_merge.h"
#include "utils_common.h"

/**
 * Initialize a yac_couple_config_grid.
 *
 * @param[in,out] grid Grid.
 * @param[in]     name Grid name.
 */
static void yac_couple_config_grid_init(
  struct yac_couple_config_grid * grid, char const * name) {

  YAC_ASSERT(
    (name != NULL) && (name[0] != '\0'),
    "ERROR(yac_couple_config_grid_init): "
    "invalid name (NULL or empty string is not allowed)")

  grid->name = yac_string_dup(name);
  grid->output_filename = NULL;
  grid->metadata = NULL;
}

size_t yac_couple_config_grid_append(
  struct yac_couple_config_grid ** grids, size_t * num_grids,
  char const * name) {

  YAC_ASSERT(
    (grids != NULL) && (num_grids != NULL),
    "ERROR(yac_couple_config_grid_append): invalid argument")

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_grid_append): invalid name (NULL is not allowed)")

  for (size_t i = 0; i < *num_grids; ++i)
    if (!strcmp((*grids)[i].name, name)) return i;

  size_t grid_idx = *num_grids;
  (*num_grids)++;
  *grids = xrealloc(*grids, (*num_grids) * sizeof(**grids));
  yac_couple_config_grid_init((*grids) + grid_idx, name);

  return grid_idx;
}

void yac_couple_config_grid_set_output_filename_value(
  struct yac_couple_config_grid * grid,
  char const * output_filename) {

  YAC_ASSERT_F(
    output_filename != NULL,
    "ERROR(yac_couple_config_grid_set_output_filename_value): "
    "invalid output filename for grid \"%s\" (NULL is not allowed)",
    grid->name);
  YAC_ASSERT_F(
    (grid->output_filename == NULL) ||
    (!strcmp(grid->output_filename, output_filename)),
    "ERROR(yac_couple_config_grid_set_output_filename_value): "
    "output file name for grid \"%s\" has already been set "
    "(\"%s\" != \"%s\")",
    grid->name, grid->output_filename, output_filename);

  if (grid->output_filename == NULL)
    grid->output_filename = xstrdup(output_filename);
}

void yac_couple_config_grid_set_metadata_value(
  struct yac_couple_config_grid * grid,
  char const * metadata) {

  YAC_ASSERT_F(
    metadata != NULL,
    "ERROR(yac_couple_config_grid_set_metadata_value): "
    "invalid metadata for grid \"%s\" (NULL is not allowed)",
    grid->name);
  YAC_ASSERT_F(
    (grid->metadata == NULL) || (!strcmp(grid->metadata, metadata)),
    "ERROR(yac_couple_config_grid_set_metadata_value): "
    "metadata for grid \"%s\" has already been set "
    "(\"%s\" != \"%s\")",
    grid->name, grid->metadata, metadata);

  if (grid->metadata == NULL)
    grid->metadata = xstrdup(metadata);
}

static size_t yac_couple_config_get_grid_pack_size(
  void * grid_, MPI_Comm comm) {

  struct yac_couple_config_grid * grid = grid_;

  return
    yac_string_get_pack_size(
      "yac_couple_config_get_grid_pack_size", grid->name, comm, 1);
}

static void yac_couple_config_pack_grid(
  void * grid_, void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  struct yac_couple_config_grid * grid =
    (struct yac_couple_config_grid *)grid_;
  yac_string_pack(
    "yac_couple_config_pack_grid", grid->name, buffer, buffer_size,
    position, comm, 1);
}

static void yac_couple_config_unpack_grid(
  void * buffer, int buffer_size, int * position, void * grid_,
  MPI_Comm comm) {

  struct yac_couple_config_grid * grid =
    (struct yac_couple_config_grid *)grid_;

  yac_couple_config_grid_init(
    grid, yac_string_unpack(buffer, buffer_size, position, comm));
}

static int yac_couple_config_grid_compare(void const * a, void const * b) {
  YAC_ASSERT(((struct yac_couple_config_grid const *)a)->name != NULL &&
             ((struct yac_couple_config_grid const *)b)->name != NULL,
    "ERROR(yac_couple_config_grid_compare): "
    "invalid name (NULL is not allowed)");
  return strcmp(((struct yac_couple_config_grid const *)a)->name,
                ((struct yac_couple_config_grid const *)b)->name);
}

static void yac_couple_config_grid_merge(
  void * a_, void * b_, MPI_Comm comm) {

  struct yac_couple_config_grid * a = a_;
  struct yac_couple_config_grid * b = b_;

  if (b!= NULL) {
    a->output_filename = b->output_filename;
    b->output_filename = NULL;
    a->metadata = b->metadata;
    b->metadata = NULL;
  }

  yac_couple_config_sync_string(
    "grid output_filename", (char **)&(a->output_filename), comm);
  yac_couple_config_sync_string("grid metadata", (char **)&(a->metadata), comm);
}

void yac_couple_config_grid_free(struct yac_couple_config_grid * grid) {
  free((void*)grid->name);
  grid->name = NULL;
  free((void*)grid->output_filename);
  grid->output_filename = NULL;
  free(grid->metadata);
  grid->metadata = NULL;
}

static struct yac_dist_merge_vtable
  dist_merge_vtable_grid =
    {.get_pack_size = yac_couple_config_get_grid_pack_size,
     .pack = yac_couple_config_pack_grid,
     .unpack = yac_couple_config_unpack_grid,
     .compare = yac_couple_config_grid_compare,
     .merge = yac_couple_config_grid_merge,
     .free_data = (void (*)(void *))yac_couple_config_grid_free};

void yac_couple_config_grids_merge(
  struct yac_couple_config_grid ** grids,
  size_t * num_grids,
  struct yac_couple_config_component * components,
  size_t num_components,
  MPI_Comm comm) {

  YAC_ASSERT(
    (grids != NULL) && (num_grids != NULL),
    "ERROR(yac_couple_config_grids_merge): invalid argument")

  size_t * old_to_new_idx;
  void * p_grids = *grids;
  yac_dist_merge(
    num_grids, &p_grids, sizeof((*grids)[0]),
    comm, &dist_merge_vtable_grid, &old_to_new_idx);
  *grids = p_grids;

  for (size_t comp_idx = 0; comp_idx < num_components; ++comp_idx) {
    yac_couple_config_component_update_all_grid_idx(
      components + comp_idx, old_to_new_idx);
  }

  free(old_to_new_idx);
}

void yac_couple_config_grids_free(
  struct yac_couple_config_grid ** grids, size_t * num_grids) {

  YAC_ASSERT(
    (grids != NULL) && (num_grids != NULL),
    "ERROR(yac_couple_config_grids_free): invalid argument")

  for (size_t i = 0; i < *num_grids; ++i)
    yac_couple_config_grid_free((*grids) + i);

  free(*grids);
  *grids = NULL;
  *num_grids = 0;
}
