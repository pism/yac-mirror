// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef GRID_FILE_COMMON_H
#define GRID_FILE_COMMON_H

/**
 * checks whether data in a scrip formated grid file is identical to a
 * reference data provided
 * @param[in] filename                 name of the grid file to be checked
 * @param[in] grid_name                name of the grid
 * @param[in] ref_num_cells            reference number of cells
 * @param[in] ref_num_corners_per_cell reference number of corners per cell
 * @param[in] ref_cla                  reference latitude coordinates in degree
 * @param[in] ref_clo                  reference longitude coordinates in degree
 * @param[in] ref_lat                  reference latitude cell center coordinates in degree
 * @param[in] ref_lon                  reference longitude cell center coordinates in degree
 * @param[in] ref_cell_global_ids      reference global cell ids
 * @param[in] ref_core_cell_mask       reference core cell mask
 * @param[in] ref_vertex_global_ids    reference global vertex ids
 * @param[in] ref_core_vertex_mask     reference core vertex mask
 * @param[in] ref_edge_global_ids      reference global edge ids
 * @param[in] ref_core_edge_mask       reference core edge mask
 * @remark arguments ref_lat, ref_lon, ref_global_ids, ref_core_cell_mask can be NULL
 */
void utest_check_grid_file(
  char const * filename, char const * grid_name,
  size_t ref_num_cells, size_t ref_num_corners_per_cell,
  double * ref_cla, double * ref_clo, double * ref_lat, double * ref_lon,
  int * ref_cell_global_ids, int * ref_core_cell_mask,
  int * ref_vertex_global_ids, int * ref_core_vertex_mask,
  int * ref_edge_global_ids, int * ref_core_edge_mask);

void utest_write_dummy_exodus_grid_file(
  char const * grid_filename, size_t num_lon, size_t num_lat,
  double lon_range[2], double lat_range[2]);

void utest_write_dummy_scrip_grid_file(
  char * grid_name, char * grid_filename, char * mask_filename,
  int with_corners, size_t num_lon, size_t num_lat,
  double lon_range[2], double lat_range[2]);

/**
 * Writes a dummy SCRIP grid file and an associated mask file.
 *
 * @param[in] grid_name            name of the grid
 * @param[in] grid_filename        name of the grid file to be written
 * @param[in] mask_filename        name of the mask file to be written
 * @param[in] num_corners          number of corners per cell (0 writes a
 *                                 grid without corners); corners beyond the
 *                                 four lon-lat corners are placed on the
 *                                 edge that closes the cell
 * @param[in] num_lon              number of longitude points
 * @param[in] num_lat              number of latitude points
 * @param[in] lon_range            longitude range (min, max) in degree
 * @param[in] lat_range            latitude range (min, max) in degree
 * @param[in] invalid_cell_stride  every invalid_cell_stride-th cell is
 *                                 masked out (0 masks out no cell)
 */
void write_dummy_scrip_grid_file_ext(
  char * grid_name, char * grid_filename, char * mask_filename,
  size_t num_corners, size_t num_lon, size_t num_lat,
  double lon_range[2], double lat_range[2], size_t invalid_cell_stride);

/**
 * Writes a dummy MPIOM grid file.
 *
 * @param[in] grid_filename name of the grid file to be written
 * @param[in] num_x         number of grid points in x-direction
 * @param[in] num_y         number of grid points in y-direction
 * @param[in] lon_range     longitude range (min, max) in degree
 * @param[in] lat_range     latitude range (min, max) in degree
 * @param[in] mask_ndims    number of dimensions of the mask variable (3 or 4)
 */
void write_dummy_mpiom_grid_file(
  char * grid_filename, size_t num_x, size_t num_y,
  double lon_range[2], double lat_range[2], int mask_ndims);

#endif // GRID_FILE_COMMON_H
