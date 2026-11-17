// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* See icon_reader.h: this file is scaffolding, neither model nor coupling
 * layer. Outside the coupling layer files, the files in common/ are the only
 * places in the example where a yac_ symbol appears. */

#include <stdlib.h>
#include <stdio.h>

#include "yac_utils.h"

#include "icon_reader.h"

static int * alloc_flags(int n) {

  int * flags = malloc((size_t)n * sizeof(*flags));
  if ((flags == NULL) && (n > 0)) {
    fprintf(stderr, "ERROR(icon_reader): out of memory\n");
    exit(EXIT_FAILURE);
  }
  return flags;
}

void read_icon_grid(
  struct icon_grid * grid, char const * grid_name,
  char const * grid_filename, MPI_Comm comm) {

  int * num_vertices_per_cell;
  int * cell_owner;
  int * vertex_owner;

  yac_read_icon_grid_information_parallel(
    grid_filename, comm, &grid->num_vertices, &grid->num_cells,
    &num_vertices_per_cell, &grid->cell_to_vertex, &grid->global_cell_id,
    &cell_owner, &grid->global_vertex_id, &vertex_owner,
    &grid->x_vertices, &grid->y_vertices, &grid->x_cells, &grid->y_cells,
    &grid->sea_land_mask);

  grid->name = grid_name;

  // the reader marks locally owned cells with -1 and halo cells with the
  // rank that owns them
  grid->cell_is_owned = alloc_flags(grid->num_cells);
  for (int i = 0; i < grid->num_cells; ++i)
    grid->cell_is_owned[i] = cell_owner[i] == -1;

  free(num_vertices_per_cell);
  free(cell_owner);
  free(vertex_owner);
}

static int * classify(struct icon_grid const * grid, int lower, int upper) {

  int * flags = alloc_flags(grid->num_cells);
  for (int i = 0; i < grid->num_cells; ++i)
    flags[i] =
      (grid->sea_land_mask[i] >= lower) && (grid->sea_land_mask[i] <= upper);
  return flags;
}

int * cell_is_land(struct icon_grid const * grid) {
  return classify(grid, 1, 2);
}

int * cell_is_sea(struct icon_grid const * grid) {
  return classify(grid, -2, -1);
}

int * cell_is_coast(struct icon_grid const * grid) {
  return classify(grid, 1, 1);
}

void icon_grid_cleanup(struct icon_grid * grid) {

  free(grid->x_vertices);
  free(grid->y_vertices);
  free(grid->x_cells);
  free(grid->y_cells);
  free(grid->cell_to_vertex);
  free(grid->global_cell_id);
  free(grid->global_vertex_id);
  free(grid->cell_is_owned);
  free(grid->sea_land_mask);

  *grid = (struct icon_grid){.name = NULL, .num_cells = 0, .num_vertices = 0};
}
