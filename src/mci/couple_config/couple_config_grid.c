// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "couple_config_grid.h"
#include "couple_config_component.h"
#include "couple_config_field.h"
#include "couple_config_internal.h"

#include "yac_mpi_common.h"
#include "yac_mpi_internal.h"
#include "dist_merge.h"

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

  grid->name =
    yac_string_unpack(buffer, buffer_size, position, comm);
  grid->output_filename = NULL;
  grid->metadata = NULL;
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

static void yac_couple_config_grid_free(struct yac_couple_config_grid * grid) {
  free((void*)grid->name);
  grid->name = NULL;
  free((void*)grid->output_filename);
  grid->output_filename = NULL;
  free(grid->metadata);
  grid->metadata = NULL;
}

struct yac_dist_merge_vtable
  dist_merge_vtable_grid =
    {.get_pack_size = yac_couple_config_get_grid_pack_size,
     .pack = yac_couple_config_pack_grid,
     .unpack = yac_couple_config_unpack_grid,
     .compare = yac_couple_config_grid_compare,
     .merge = yac_couple_config_grid_merge,
     .free_data = (void (*)(void *))yac_couple_config_grid_free};

void yac_couple_config_merge_grids(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  size_t * old_to_new_idx;
  void * p_grids = couple_config->grids;
  yac_dist_merge(
    &couple_config->num_grids, &p_grids,
      sizeof(couple_config->grids[0]),
      comm, &dist_merge_vtable_grid, &old_to_new_idx);
  couple_config->grids = p_grids;

  for (size_t comp_idx = 0; comp_idx < couple_config->num_components;
       ++comp_idx) {
    struct yac_couple_config_component * component =
      couple_config->components + comp_idx;
    for (size_t field_idx = 0; field_idx < component->num_fields; ++field_idx)
      component->fields[field_idx].grid_idx =
        old_to_new_idx[component->fields[field_idx].grid_idx];
  }

  free(old_to_new_idx);
}

void yac_couple_config_grids_free_all(
  struct yac_couple_config * couple_config) {

  for (size_t i = 0; i < couple_config->num_grids; ++i)
    yac_couple_config_grid_free(couple_config->grids + i);

  free(couple_config->grids);
  couple_config->grids = NULL;
  couple_config->num_grids = 0;
}
