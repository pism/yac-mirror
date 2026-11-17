// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/*
 * Grid data structure and ICON reader for the coupling_layer example.
 *
 * THIS FILE IS NEITHER PART OF A MODEL NOR PART OF A COUPLING LAYER. It is
 * scaffolding. The components of this example have no grid infrastructure of
 * their own, so something has to produce the grid they describe to YAC, and
 * that is all this file does. It is the C counterpart of
 * common/icon_reader_mod.F90.
 *
 * In a real component none of this exists as a separate piece. The model
 * itself produces the grid, its decomposition across the component's
 * processes, the global index of every cell and vertex, and the land-sea
 * distribution, and hands them to the coupling layer. That is why struct
 * icon_grid holds plain arrays: everything downstream consumes model-shaped
 * data, and nothing downstream knows that the grid came from a file.
 *
 * Outside the coupling layer files, the files in common/ are the only places
 * in the example where a yac_ symbol appears. These symbols are from
 * yac_utils, a grid reading utility, and never from the Model Coupling
 * Interface.
 */

#ifndef ICON_READER_H
#define ICON_READER_H

#include <mpi.h>

/* number of vertices of an ICON cell */
#define NBR_VERTICES_PER_CELL (3)

/* The part of an ICON grid held by one process.
 *
 * Coordinates are in radians. cell_to_vertex is zero-based and has
 * NBR_VERTICES_PER_CELL entries per cell, the layout yac_cdef_grid_unstruct
 * expects. */
struct icon_grid {
  char const * name;
  int num_cells;
  int num_vertices;
  double * x_vertices;
  double * y_vertices;
  double * x_cells;
  double * y_cells;
  int * cell_to_vertex;
  int * global_cell_id;
  int * global_vertex_id;
  /* cell is owned by this process rather than being a halo copy of it */
  int * cell_is_owned;
  /* cell_sea_land_mask of the ICON file, per local cell */
  int * sea_land_mask;
};

/* Read one ICON grid file and distribute it over comm. Each process receives
 * a contiguous block of cells plus one layer of halo cells around it, which
 * cell_is_owned distinguishes. */
void read_icon_grid(
  struct icon_grid * grid, char const * grid_name,
  char const * grid_filename, MPI_Comm comm);

/* Release the grid. */
void icon_grid_cleanup(struct icon_grid * grid);

/* ICON stores the land-sea distribution in cell_sea_land_mask: negative
 * values are sea and positive values are land, with a magnitude of 1 for a
 * cell that touches the coastline and 2 for one that does not. Every mask in
 * this example is derived from that convention rather than invented.
 *
 * Each of the following allocates and returns an array of grid->num_cells
 * entries, 1 where the cell belongs to the set and 0 elsewhere. The caller
 * owns the result. */
int * cell_is_land(struct icon_grid const * grid);
int * cell_is_sea(struct icon_grid const * grid);
/* land cells that touch the coastline, which is where a river may reach the
 * sea */
int * cell_is_coast(struct icon_grid const * grid);

#endif // ICON_READER_H
