// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "grids/basic_grid.h"

// YAC PUBLIC HEADER START

/**
 * Reads in a integer variable from a netcdf file and interprets it as a
 * cell mask
 * @param[in]     filename    name of the netCDF file
 * @param[in]     var_name    name of the variable
 * @param[in]     valid_value mask[:] = (valid_value == variable[:])
 * @param[in]     comm        MPI communicator containing all process that
 *                            require the mask
 * @param[in,out] basic_grid  basic grid in which the mask is to be registered
 * @return mask index of basic grid at which the mask is registered
 */
size_t yac_read_netcdf_1d_int_mask_parallel(
  char const * filename, char const * var_name, int valid_value, MPI_Comm comm,
  struct yac_basic_grid * basic_grid);

// YAC PUBLIC HEADER STOP
