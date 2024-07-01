// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>

#include "tests.h"
#include "test_common.h"
#include "basic_grid.h"
#include "io_utils.h"
#include "geometry.h"

#include <mpi.h>
#include <netcdf.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

static void check_grid_file(
  char const * filename, char const * grid_name,
  size_t ref_num_cells, size_t ref_num_crn,
  double * ref_cla, double * ref_clo, double * ref_lat, double * ref_lon,
  int * ref_global_ids, int * ref_core_cell_mask);
static void delete_file(char const * filename);

int main(void) {

  MPI_Init(NULL, NULL);

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);
  MPI_Barrier(MPI_COMM_WORLD);

  enum {NUM_PROCS = 3};
  if (comm_size != NUM_PROCS) {
    PUT_ERR("ERROR: wrong number of processes");
    xt_finalize();
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  {
    struct {
      size_t nbr_vertices[NUM_PROCS][2];
      double lon_vertices[NUM_PROCS][6];
      double lat_vertices[NUM_PROCS][6];
      yac_int global_ids[NUM_PROCS][25];
      int core_cell_mask[NUM_PROCS][25];
    } decomp[] =
      {{.nbr_vertices = {{2,5},{5,5},{6,2}},
        .lon_vertices = {{0,1},{1,2,3,4,5},{0,1,2,3,4,5}},
        .lat_vertices = {{0,1,2,3,4},{0,1,2,3,4},{4,5}},
        .global_ids = {{0,5,10,15},
                       {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19},
                       {20,21,22,23,24}},
        .core_cell_mask = {{1,0,1,0},
                           {0,1,0,1, 1,0,1,0, 0,1,0,1, 1,0,1,0},
                           {1,0,1,0,1}}},
       {.nbr_vertices = {{6,6},{0,0},{0,0}},
        .lon_vertices = {{0,1,2,3,4,5},{-1},{-1}},
        .lat_vertices = {{0,1,2,3,4,5},{-1},{-1}},
        .global_ids = {{0,1,2,3,4,
                        5,6,7,8,9,
                        10,11,12,13,14,
                        15,16,17,18,19,
                        20,21,22,23,24}, {-1}, {-1}},
        .core_cell_mask = {{1,0,1,0,1,
                            0,1,0,1,0,
                            1,0,1,0,1,
                            0,1,0,1,0,
                            1,0,1,0,1}, {-1}, {-1}}},
       {.nbr_vertices = {{3,3},{6,6},{0,0}},
        .lon_vertices = {{0,1,2},{0,1,2,3,4,5},{-1}},
        .lat_vertices = {{0,1,2},{0,1,2,3,4,5},{-1}},
        .global_ids = {{0,1,
                        5,6},
                       {0,1,2,3,4,
                        5,6,7,8,9,
                        10,11,12,13,14,
                        15,16,17,18,19,
                        20,21,22,23,24}, {-1}},
        .core_cell_mask = {{1,0,
                            0,1},
                           {1,0,1,0,1,
                            0,1,0,1,0,
                            1,0,1,0,1,
                            0,1,0,1,0,
                            1,0,1,0,1}, {-1}}}};
    enum {NUM_DECOMP = sizeof(decomp) / sizeof(decomp[0])};
    char const * grid_filename = "test_basic_grid_parallel.nc";

    if (yac_file_exists(grid_filename)) delete_file(grid_filename);

    // for all grid decompositions
    for (size_t decomp_idx = 0; decomp_idx < NUM_DECOMP; ++decomp_idx) {

      for (int with_core_cell_mask = 0; with_core_cell_mask <= 1; ++with_core_cell_mask) {

        for (int with_cell_centers = 0; with_cell_centers <= 1; ++with_cell_centers) {

          for (int with_global_ids = 0; with_global_ids <= 1; ++with_global_ids) {


            // set up distributed grid
            int cyclic[2] = {0,0};

            struct yac_basic_grid * grid;
            char const * grid_name = "test_grid";
            if (decomp[decomp_idx].nbr_vertices[comm_rank][0] *
                decomp[decomp_idx].nbr_vertices[comm_rank][1] > 0) {
              struct yac_basic_grid_data grid_data =
                yac_generate_basic_grid_data_reg_2d_deg(
                  decomp[decomp_idx].nbr_vertices[comm_rank], cyclic,
                  decomp[decomp_idx].lon_vertices[comm_rank],
                  decomp[decomp_idx].lat_vertices[comm_rank]);
              grid = yac_basic_grid_new(grid_name, grid_data);
            } else {
              grid = yac_basic_grid_empty_new(grid_name);
            }

            // compute cell centers
            struct yac_basic_grid_data * basic_grid_data =
              yac_basic_grid_get_data(grid);
            yac_coordinate_pointer cell_center_coords =
              malloc(basic_grid_data->num_cells * sizeof(*cell_center_coords));
            for (size_t i = 0; i < basic_grid_data->num_cells; ++i) {
              cell_center_coords[i][0] = 0.0;
              cell_center_coords[i][1] = 0.0;
              cell_center_coords[i][2] = 0.0;
              for (int j = 0; j < basic_grid_data->num_vertices_per_cell[i]; ++j)
                for (size_t k = 0; k < 3; ++k)
                  cell_center_coords[i][k] +=
                    basic_grid_data->vertex_coordinates[
                      basic_grid_data->cell_to_vertex[
                        basic_grid_data->cell_to_vertex_offsets[i] + j]][k];
              normalise_vector(cell_center_coords[i]);
            }
            if (with_cell_centers && (basic_grid_data->num_cells > 0))
              yac_basic_grid_add_coordinates(
                grid, YAC_LOC_CELL, cell_center_coords, basic_grid_data->num_cells);
            free(cell_center_coords);
            if (with_global_ids && (basic_grid_data->num_cells > 0))
              basic_grid_data->cell_ids =
                to_pointer(
                  decomp[decomp_idx].global_ids[comm_rank],
                  basic_grid_data->num_cells * sizeof(decomp[0].global_ids[0][0]));
            if (with_core_cell_mask && (basic_grid_data->num_cells > 0))
              basic_grid_data->core_cell_mask =
                to_pointer(
                  decomp[decomp_idx].core_cell_mask[comm_rank],
                  basic_grid_data->num_cells * sizeof(decomp[0].core_cell_mask[0][0]));

            // set up io configuration
            clear_yac_io_env();
            setenv("YAC_IO_RANK_LIST", "0,2", 1);
            setenv("YAC_IO_MAX_NUM_RANKS_PER_NODE", "3", 1);

            // write distributed grid to file
            yac_basic_grid_to_file_parallel(grid, grid_filename, MPI_COMM_WORLD);

            yac_basic_grid_delete(grid);

            // check generated grid file

            if (comm_rank == 0) {
              enum {NUM_CELLS = 25, NUM_CRN = 4};
              double ref_cla[NUM_CELLS][NUM_CRN] =
                {{0,0,1,1},{0,0,1,1},{0,0,1,1},{0,0,1,1},{0,0,1,1},
                {1,1,2,2},{1,1,2,2},{1,1,2,2},{1,1,2,2},{1,1,2,2},
                {2,2,3,3},{2,2,3,3},{2,2,3,3},{2,2,3,3},{2,2,3,3},
                {3,3,4,4},{3,3,4,4},{3,3,4,4},{3,3,4,4},{3,3,4,4},
                {4,4,5,5},{4,4,5,5},{4,4,5,5},{4,4,5,5},{4,4,5,5}};
              double ref_clo[NUM_CELLS][NUM_CRN] =
                {{0,1,1,0},{1,2,2,1},{2,3,3,2},{3,4,4,3},{4,5,5,4},
                {0,1,1,0},{1,2,2,1},{2,3,3,2},{3,4,4,3},{4,5,5,4},
                {0,1,1,0},{1,2,2,1},{2,3,3,2},{3,4,4,3},{4,5,5,4},
                {0,1,1,0},{1,2,2,1},{2,3,3,2},{3,4,4,3},{4,5,5,4},
                {0,1,1,0},{1,2,2,1},{2,3,3,2},{3,4,4,3},{4,5,5,4}};
              double ref_lat[NUM_CELLS] =
                {0.5,0.5,0.5,0.5,0.5,
                1.5,1.5,1.5,1.5,1.5,
                2.5,2.5,2.5,2.5,2.5,
                3.5,3.5,3.5,3.5,3.5,
                4.5,4.5,4.5,4.5,4.5};
              double ref_lon[NUM_CELLS] =
                {0.5,1.5,2.5,3.5,4.5,
                0.5,1.5,2.5,3.5,4.5,
                0.5,1.5,2.5,3.5,4.5,
                0.5,1.5,2.5,3.5,4.5,
                0.5,1.5,2.5,3.5,4.5};
              int ref_global_ids[NUM_CELLS] =
                {0,1,2,3,4,
                5,6,7,8,9,
                10,11,12,13,14,
                15,16,17,18,19,
                20,21,22,23,24};
              int ref_core_cell_mask[NUM_CELLS] =
                {1,0,1,0,1,
                0,1,0,1,0,
                1,0,1,0,1,
                0,1,0,1,0,
                1,0,1,0,1};

              check_grid_file(
                grid_filename, grid_name, NUM_CELLS, NUM_CRN,
                &ref_cla[0][0], &ref_clo[0][0],
                with_cell_centers?ref_lat:NULL,
                with_cell_centers?ref_lon:NULL,
                with_global_ids?ref_global_ids:NULL,
                with_core_cell_mask?ref_core_cell_mask:NULL);
            } // comm_rank == 0
          } // with global ids
          delete_file(grid_filename);
        } // with cell centers
      } // with core mask
      delete_file(grid_filename);
    } // decomp
  }

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

static int compare_cell_coords(double * a, double * b, int count) {

  for (int order = -1; order <= 1; order += 2) {
    for (int start = 0; start < count; ++start) {

      int differences = 0;

      for (int i = 0; i < count; ++i) {

        int j = (count + start + order * i) % count;

        if (fabs(a[i] - b[j]) > 1e-6) ++differences;
      }

      if (!differences) return 0;
    }
  }
  return 1;
}

static void check_grid_file(
  char const * filename, char const * grid_name,
  size_t ref_num_cells, size_t ref_num_crn,
  double * ref_cla, double * ref_clo, double * ref_lat, double * ref_lon,
  int * ref_global_ids,int * ref_core_cell_mask) {

  if (!yac_file_exists(filename)) {
    PUT_ERR("error file does not exist");
    return;
  }

  size_t grid_name_len = strlen(grid_name) + 1;

  char crn_dim_name[4 + grid_name_len];
  char x_dim_name[2 + grid_name_len];
  char y_dim_name[2 + grid_name_len];

  char cla_var_name[4 + grid_name_len];
  char clo_var_name[4 + grid_name_len];
  char lat_var_name[4 + grid_name_len];
  char lon_var_name[4 + grid_name_len];
  char gid_var_name[4 + grid_name_len];
  char cmk_var_name[4 + grid_name_len];

  snprintf(crn_dim_name, 4 + grid_name_len, "crn_%s", grid_name);
  snprintf(x_dim_name, 4 + grid_name_len, "x_%s", grid_name);
  snprintf(y_dim_name, 4 + grid_name_len, "y_%s", grid_name);

  snprintf(cla_var_name, 4 + grid_name_len, "%s.cla", grid_name);
  snprintf(clo_var_name, 4 + grid_name_len, "%s.clo", grid_name);
  snprintf(lat_var_name, 4 + grid_name_len, "%s.lat", grid_name);
  snprintf(lon_var_name, 4 + grid_name_len, "%s.lon", grid_name);
  snprintf(gid_var_name, 4 + grid_name_len, "%s.gid", grid_name);
  snprintf(cmk_var_name, 4 + grid_name_len, "%s.cmk", grid_name);

  int ncid;
  yac_nc_open(filename, NC_NOWRITE, &ncid);

  int crn_dim_id, x_dim_id, y_dim_id;
  yac_nc_inq_dimid(ncid, crn_dim_name, &crn_dim_id);
  yac_nc_inq_dimid(ncid, x_dim_name, &x_dim_id);
  yac_nc_inq_dimid(ncid, y_dim_name, &y_dim_id);

  int cla_var_id, clo_var_id, lat_var_id, lon_var_id, gid_var_id, cmk_var_id;
  yac_nc_inq_varid(ncid, cla_var_name, &cla_var_id);
  yac_nc_inq_varid(ncid, clo_var_name, &clo_var_id);
  if (ref_lat)
    yac_nc_inq_varid(ncid, lat_var_name, &lat_var_id);
  if (ref_lon)
    yac_nc_inq_varid(ncid, lon_var_name, &lon_var_id);
  if (ref_global_ids)
    yac_nc_inq_varid(ncid, gid_var_name, &gid_var_id);
  if (ref_core_cell_mask)
    yac_nc_inq_varid(ncid, cmk_var_name, &cmk_var_id);

  size_t crn_dim_len, x_dim_len, y_dim_len;
  YAC_HANDLE_ERROR(nc_inq_dimlen(ncid, crn_dim_id, &crn_dim_len));
  YAC_HANDLE_ERROR(nc_inq_dimlen(ncid, x_dim_id, &x_dim_len));
  YAC_HANDLE_ERROR(nc_inq_dimlen(ncid, y_dim_id, &y_dim_len));

  if (crn_dim_len != ref_num_crn) PUT_ERR("wrong crn dim size");
  if (y_dim_len != 1) PUT_ERR("wrong y dim size");
  if (x_dim_len < ref_num_cells) PUT_ERR("wrong x dim size");

  nc_type type;
  int ndims;
  int dimids[NC_MAX_VAR_DIMS];

  YAC_HANDLE_ERROR(
    nc_inq_var(ncid, cla_var_id, NULL, &type, &ndims, dimids, NULL));
  if (type != NC_DOUBLE) PUT_ERR("wrong type for cla");
  if (ndims != 3) PUT_ERR("wrong ndims for cla");
  if ((dimids[0] != crn_dim_id) ||
      (dimids[1] != y_dim_id) ||
      (dimids[2] != x_dim_id)) PUT_ERR("wrong dimensions for cla");

  YAC_HANDLE_ERROR(
    nc_inq_var(ncid, clo_var_id, NULL, &type, &ndims, dimids, NULL));
  if (type != NC_DOUBLE) PUT_ERR("wrong type for clo");
  if (ndims != 3) PUT_ERR("wrong ndims for clo");
  if ((dimids[0] != crn_dim_id) ||
      (dimids[1] != y_dim_id) ||
      (dimids[2] != x_dim_id)) PUT_ERR("wrong dimensions for clo");

  if (ref_lat) {
    YAC_HANDLE_ERROR(
      nc_inq_var(ncid, lat_var_id, NULL, &type, &ndims, dimids, NULL));
    if (type != NC_DOUBLE) PUT_ERR("wrong type for lat");
    if (ndims != 2) PUT_ERR("wrong ndims for lat");
    if ((dimids[0] != y_dim_id) ||
        (dimids[1] != x_dim_id)) PUT_ERR("wrong dimensions for lat");
  }

  if (ref_lon) {
    YAC_HANDLE_ERROR(
      nc_inq_var(ncid, lon_var_id, NULL, &type, &ndims, dimids, NULL));
    if (type != NC_DOUBLE) PUT_ERR("wrong type for lon");
    if (ndims != 2) PUT_ERR("wrong ndims for lon");
    if ((dimids[0] != y_dim_id) ||
        (dimids[1] != x_dim_id)) PUT_ERR("wrong dimensions for lon");
  }

  if (ref_global_ids) {
    YAC_HANDLE_ERROR(
      nc_inq_var(ncid, gid_var_id, NULL, &type, &ndims, dimids, NULL));
    if (type != NC_INT) PUT_ERR("wrong type for gid");
    if (ndims != 2) PUT_ERR("wrong ndims for gid");
    if ((dimids[0] != y_dim_id) ||
        (dimids[1] != x_dim_id)) PUT_ERR("wrong dimensions for gid");
  }

  if (ref_core_cell_mask) {
    YAC_HANDLE_ERROR(
      nc_inq_var(ncid, cmk_var_id, NULL, &type, &ndims, dimids, NULL));
    if (type != NC_INT) PUT_ERR("wrong type for cmk");
    if (ndims != 2) PUT_ERR("wrong ndims for cmk");
    if ((dimids[0] != y_dim_id) ||
        (dimids[1] != x_dim_id)) PUT_ERR("wrong dimensions for cmk");
  }

  double * clo = malloc(x_dim_len * crn_dim_len * sizeof(*clo));
  double * cla = malloc(x_dim_len * crn_dim_len * sizeof(*cla));
  double * lon = ref_lon?malloc(x_dim_len * sizeof(*lon)):NULL;
  double * lat = ref_lat?malloc(x_dim_len * sizeof(*lat)):NULL;
  int * gid = ref_global_ids?malloc(x_dim_len * sizeof(*gid)):NULL;
  int * cmk = ref_core_cell_mask?malloc(x_dim_len * sizeof(*cmk)):NULL;
  double temp_clon[crn_dim_len], temp_clat[crn_dim_len];

  YAC_HANDLE_ERROR(nc_get_var_double(ncid, cla_var_id, cla));
  YAC_HANDLE_ERROR(nc_get_var_double(ncid, clo_var_id, clo));
  if (ref_lat)
    YAC_HANDLE_ERROR(nc_get_var_double(ncid, lat_var_id, lat));
  if (ref_lon)
    YAC_HANDLE_ERROR(nc_get_var_double(ncid, lon_var_id, lon));
  if (ref_global_ids)
    YAC_HANDLE_ERROR(nc_get_var_int(ncid, gid_var_id, gid));
  if (ref_core_cell_mask)
    YAC_HANDLE_ERROR(nc_get_var_int(ncid, cmk_var_id, cmk));

  int * ref_cell_flag = calloc(ref_num_cells, sizeof(*ref_cell_flag));

  // for all cells in the grid file
  for (size_t i = 0; i < x_dim_len; ++i) {

    // get the coordinates of the current cell
    for (size_t j = 0; j < ref_num_crn; ++j) {
      temp_clat[j] = cla[i + j * x_dim_len];
      temp_clon[j] = clo[i + j * x_dim_len];
    }

    // match the current cell with the reference cells
    size_t match_idx = SIZE_MAX;
    {
      if (ref_global_ids) {
        for (size_t j = 0; (j < ref_num_cells) && (match_idx == SIZE_MAX); ++j)
          if (gid[i] == ref_global_ids[j])
            match_idx = j;
      } else if (ref_lat && ref_lon) {
        for (size_t j = 0; (j < ref_num_cells) && (match_idx == SIZE_MAX); ++j)
          if ((fabs(lat[i] - ref_lat[j]) < 1e-3) &&
              (fabs(lon[i] - ref_lon[j]) < 1e-3))
            match_idx = j;
      } else {
        for (size_t j = 0; (j < ref_num_cells) && (match_idx == SIZE_MAX); ++j)
          if (!compare_cell_coords(
                temp_clat, ref_cla + j * ref_num_crn, ref_num_crn) &&
              !compare_cell_coords(
                temp_clon, ref_clo + j * ref_num_crn, ref_num_crn))
            match_idx = j;
      }
    }

    if (match_idx == SIZE_MAX) {

      PUT_ERR("error no matching cell");

    } else {

      ref_cell_flag[match_idx] = 1;

      if (compare_cell_coords(
            temp_clat, ref_cla + match_idx * ref_num_crn, ref_num_crn))
        PUT_ERR("wrong cla");
      if (compare_cell_coords(
            temp_clon, ref_clo + match_idx * ref_num_crn, ref_num_crn))
        PUT_ERR("wrong clo");
      if (ref_lat)
        if (fabs(lat[i] - ref_lat[match_idx]) > 1e-3) PUT_ERR("wrong lat");
      if (ref_lon)
        if (fabs(lon[i] - ref_lon[match_idx]) > 1e-3) PUT_ERR("wrong lon");
      if (ref_global_ids)
        if (gid[i] != (int)(ref_global_ids[match_idx])) PUT_ERR("wrong gid");
      if (ref_core_cell_mask)
        if (cmk[i] != (ref_core_cell_mask[match_idx]))
          PUT_ERR("wrong cmk");
    }
  }

  size_t match_count = 0;
  for (size_t i = 0; i < ref_num_cells; ++i)
    if (ref_cell_flag[i]) match_count++;

  if (match_count != ref_num_cells) PUT_ERR("missing cells");

  free(gid);
  free(lat);
  free(lon);
  free(clo);
  free(cla);

  YAC_HANDLE_ERROR(nc_close(ncid));
}

static void delete_file(char const * filename) {

  int rank;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Barrier(MPI_COMM_WORLD);
  if (rank == 0) unlink(filename);
  MPI_Barrier(MPI_COMM_WORLD);
}
