// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_GRID_H
#define YAC_COUPLE_CONFIG_GRID_H

#include <stddef.h>

#include "yac_mpi_common.h"

struct yac_couple_config_component;

/**
 * Describes a grid in the coupling configuration.
 */
struct yac_couple_config_grid {
  char const * name;
  char* metadata;
  char const * output_filename;
};

/**
 * Append a grid by name if missing and return its index.
 *
 * If a grid with the same name already exists, its existing index is
 * returned and no new grid is allocated.
 *
 * @param[in,out] grids     Grid array pointer.
 * @param[in,out] num_grids Number of grids.
 * @param[in]     name      Grid name.
 *
 * @return Grid index.
 */
size_t yac_couple_config_grid_append(
  struct yac_couple_config_grid ** grids, size_t * num_grids,
  char const * name);

/**
 * Set the output filename of a grid.
 *
 * The filename must not be NULL. If a filename is already set, it must match
 * the provided value.
 *
 * @param[in,out] grid            Grid.
 * @param[in]     output_filename Output filename.
 */
void yac_couple_config_set_grid_output_filename_value(
  struct yac_couple_config_grid * grid, char const * output_filename);

/**
 * Set the metadata of a grid.
 *
 * Metadata must not be NULL. If metadata is already set, it must match
 * the provided value.
 *
 * @param[in,out] grid     Grid.
 * @param[in]     metadata Metadata.
 */
void yac_couple_config_set_grid_metadata_value(
  struct yac_couple_config_grid * grid, char const * metadata);

/**
 * Free a grid and its dynamic data.
 *
 * @param[in,out] grid Grid.
 */
void yac_couple_config_grid_free(struct yac_couple_config_grid * grid);

/**
 * Free all grids and their dynamic data.
 *
 * @param[in,out] grids     Grid array pointer.
 * @param[in,out] num_grids Number of grids.
 */
void yac_couple_config_grids_free(
  struct yac_couple_config_grid ** grids, size_t * num_grids);

/**
 * Synchronize and merge all grids across ranks and updates grid
 * indices in components accordingly.
 *
 * @param[in,out] grids          Grid array pointer.
 * @param[in,out] num_grids      Number of grids.
 * @param[in,out] components     Component array.
 * @param[in]     num_components Number of components.
 * @param[in]     comm           MPI communicator.
 */
void yac_couple_config_grids_merge(
  struct yac_couple_config_grid ** grids, size_t * num_grids,
  struct yac_couple_config_component * components, size_t num_components,
  MPI_Comm comm);

#endif // YAC_COUPLE_CONFIG_GRID_H
