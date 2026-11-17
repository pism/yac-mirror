// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/*
 * The river component's basic coupling module.
 *
 * Defines the component, grid and definition phase; names no field and no
 * partner. Exchange routines live in the partner-specific headers.
 */

#ifndef RIVER_COUPLING_H
#define RIVER_COUPLING_H

#include <mpi.h>

#include "icon_reader.h"

#define RIVER_GRID_NAME "river_grid"

/* Bring the coupling up, before the model has a grid. Returns a component
 * communicator; the caller owns and frees it. */
MPI_Comm river_coupling_init(
  char const * comp_name, char const * config_filename);

/* Describe the grid, then let each partner declare what it needs. Returns
 * the time step in seconds, taken from the atmosphere's runoff. */
double river_coupling_setup(struct icon_grid const * grid);

/* Shut the coupling down. */
void river_coupling_finalise(void);

#endif // RIVER_COUPLING_H
