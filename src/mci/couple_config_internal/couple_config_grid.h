// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_GRID_H
#define YAC_COUPLE_CONFIG_GRID_H

#include <stddef.h>
#include <mpi.h>

struct yac_couple_config;

/**
 * Describes a grid in the coupling configuration.
 */
struct yac_couple_config_grid {
  char const * name;
  char* metadata;
  char const * output_filename;
};

/**
 * Free all grids and their dynamic data from a coupling configuration.
 *
 * @param[in,out] couple_config Coupling configuration.
 */
void yac_couple_config_grids_free_all(
  struct yac_couple_config * couple_config);

/**
 * Synchronize and merge all grids across ranks.
 *
 * @param[in,out] couple_config Coupling configuration.
 * @param[in]     comm          MPI communicator.
 */
void yac_couple_config_merge_grids(
  struct yac_couple_config * couple_config,
  MPI_Comm comm);

#endif // YAC_COUPLE_CONFIG_GRID_H
