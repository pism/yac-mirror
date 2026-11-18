// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <float.h>
#include <mpi.h>
#include <yaxt.h>
#include <netcdf.h>
#include <string.h>

#include "tests.h"
#include "test_common.h"
#include "geometry.h"
#include "read_icon_grid.h"
#include "grids/dist_grid_internal.h"
#include "yac_mpi.h"
#include "dist_grid_utils.h"
#include "io_utils.h"

/** \file test_dist_grid_pair_parallel.c
 *  \test
 * A test for distributed grid pairs.
 */

static void utest_icon_grids(int argc, char ** argv);
static void utest_artificial_grids(MPI_Comm comm);
static void utest_identical_grids(MPI_Comm comm);
static void utest_dnn_search(MPI_Comm comm);
static void utest_degenerated_grids(MPI_Comm comm);
static void utest_single_proc_basic_grid_data(MPI_Comm comm);
static void utest_single_proc_hanging_edge(MPI_Comm comm);
static void utest_single_proc_duplicated_cell(MPI_Comm comm);
static void utest_edge_to_cell_pole(MPI_Comm comm);
static void utest_get_vertex_neighbours(MPI_Comm comm);
static void utest_large_exchange(MPI_Comm comm);

// utest_large_exchange lets a single process receive more than INT_MAX bytes
// of grid data. It requires more than 10 GB of memory and runs for about
// 10 s, which is too much for a regular unit test. It is always compiled,
// but only executed if RUN_TEST_LARGE_EXCHANGE is set to a non-zero value.
enum {RUN_TEST_LARGE_EXCHANGE = 0};

int main(int argc, char** argv) {

  MPI_Init(NULL, NULL);

  xt_initialize(MPI_COMM_WORLD);

  utest_set_even_io_rank_list(MPI_COMM_WORLD);

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

  // test with ICON grids
  utest_icon_grids(argc, argv);

  // test with artificial grids
  if (comm_size >= 4) {

    // we only need 4 processes
    int do_test = comm_rank < 4;
    MPI_Comm comm;
    MPI_Comm_split(MPI_COMM_WORLD, do_test, 0, &comm);

    if (do_test) {
      utest_artificial_grids(comm);

      // test with identical grids
      utest_identical_grids(comm);
    }

    MPI_Comm_free(&comm);

  } else {
    PUT_ERR("insufficient number of processes");
  }

  // test yac_dist_grid_pair_do_dnn_search with artificial grids
  if (comm_size >= 2) {

    // we only need 2 processes
    int do_test = comm_rank < 2;
    MPI_Comm comm;
    MPI_Comm_split(MPI_COMM_WORLD, do_test, 0, &comm);

    if (do_test) {
      utest_dnn_search(comm);
    }

    MPI_Comm_free(&comm);

  } else {
    PUT_ERR("insufficient number of processes");
  }

  // test with degenerated artificial grids
  if (comm_size >= 3) {

    // we only need 3 processes
    int do_test = comm_rank < 3;
    MPI_Comm comm;
    MPI_Comm_split(MPI_COMM_WORLD, do_test, 0, &comm);

    if (do_test) {
      utest_degenerated_grids(comm);
    }

    MPI_Comm_free(&comm);

  } else {
    PUT_ERR("insufficient number of processes");
  }

  // test on a single process
  {

    // we only need 1 processes
    int do_test = comm_rank < 1;
    MPI_Comm comm;
    MPI_Comm_split(MPI_COMM_WORLD, do_test, 0, &comm);

    if (do_test) {
      utest_single_proc_basic_grid_data(comm);
    }

    MPI_Comm_free(&comm);
  }

  // test on a single process
  // (with hanging edge and vertex)
  {

    // we only need 1 processes
    int do_test = comm_rank < 1;
    MPI_Comm comm;
    MPI_Comm_split(MPI_COMM_WORLD, do_test, 0, &comm);

    if (do_test) {
      utest_single_proc_hanging_edge(comm);
    }

    MPI_Comm_free(&comm);
  }

  // test on a single process
  // (with duplicated cell)
  {

    // we only need 1 processes
    int do_test = comm_rank < 1;
    MPI_Comm comm;
    MPI_Comm_split(MPI_COMM_WORLD, do_test, 0, &comm);

    if (do_test) {
      utest_single_proc_duplicated_cell(comm);
    }

    MPI_Comm_free(&comm);
  }

  { // generation of edge_to_cell with regular grid containing a pole
    MPI_Comm comm;
    MPI_Comm_dup(MPI_COMM_WORLD, &comm);
    utest_edge_to_cell_pole(comm);
    MPI_Comm_free(&comm);
  }

  { // test routine yac_dist_grid_pair_get_vertex_neighbours
    MPI_Comm comm;
    MPI_Comm_dup(MPI_COMM_WORLD, &comm);
    utest_get_vertex_neighbours(comm);
    MPI_Comm_free(&comm);
  }

  // exchange of grid data above INT_MAX bytes
  // (disabled by default, see RUN_TEST_LARGE_EXCHANGE)
  if (RUN_TEST_LARGE_EXCHANGE) {

    if (comm_size >= 3) {

      // we only need 3 processes
      int do_test = comm_rank < 3;
      MPI_Comm comm;
      MPI_Comm_split(MPI_COMM_WORLD, do_test, 0, &comm);

      if (do_test) {
        utest_large_exchange(comm);
      }

      MPI_Comm_free(&comm);

    } else {
      PUT_ERR("insufficient number of processes");
    }
  }

  xt_finalize();

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

static void utest_get_basic_grid_data(
  char * filename, size_t * num_cells, size_t * num_vertices,
  size_t * num_edges);

static void utest_check_indices(
  const_yac_int_pointer ids, size_t * indices,
  size_t count, size_t global_count);

static void utest_check_global_ids(
  yac_int const * ids, size_t count,
  int * mask, int global_count,
  int * core_mask, MPI_Comm comm);

static void utest_check_unmasked_global_ids(
  yac_int const * ids, size_t count,
  int * mask, int global_count,
  int * global_core_mask, MPI_Comm comm);

static void utest_check_dist_owner(
  struct yac_dist_grid_pair * grid_pair, char const * grid_name,
  enum yac_location location, size_t global_size, int * core_mask,
  int with_cell_ids, MPI_Comm comm);

static void utest_icon_grids(int argc, char ** argv) {

  if (argc != 2) {
    PUT_ERR("ERROR: missing grid file directory");
    return;
  }

  char * filenames[2];
  char * grid_filenames[] =
    {"icon_grid_R02B01.nc", "icon_grid_R03B01.nc"};
  for (int i = 0; i < 2; ++i)
    filenames[i] =
      strcat(
        strcpy(
          malloc(strlen(argv[1]) + strlen(grid_filenames[i]) + 2), argv[1]),
        grid_filenames[i]);

  struct yac_basic_grid_data grid_data[2];
  char const * grid_names[2] = {"grid_1", "grid2"};

  for (int i = 0; i < 2; ++i)
    grid_data[i] =
      yac_read_icon_basic_grid_data_parallel(filenames[i], MPI_COMM_WORLD);

  // generate edge coordinates
  yac_coordinate_pointer edge_coordinates[2];
  for (int i = 0; i < 2; ++i) {

    edge_coordinates[i] =
      xmalloc(grid_data[i].num_edges * sizeof(**edge_coordinates));
    for (size_t j = 0; j < grid_data[i].num_edges; ++j) {

      for (size_t k = 0; k < 3; ++k)
        edge_coordinates[i][j][k] =
          grid_data[i].vertex_coordinates[
            grid_data[i].edge_to_vertex[j][0]][k] +
          grid_data[i].vertex_coordinates[
            grid_data[i].edge_to_vertex[j][1]][k];
      normalise_vector(edge_coordinates[i][j]);
    }
  }

  struct yac_basic_grid * grids[2] =
    {yac_basic_grid_new(grid_names[0], grid_data[0]),
     yac_basic_grid_new(grid_names[1], grid_data[1])};

  struct yac_interp_field edge_field[2];
  for (int i = 0; i < 2; ++i) {
    edge_field[i].location = YAC_LOC_EDGE;
    edge_field[i].coordinates_idx =
      yac_basic_grid_add_coordinates(
        grids[i], YAC_LOC_EDGE, edge_coordinates[i], grid_data[i].num_edges);
    edge_field[i].masks_idx = SIZE_MAX;
  }

  yac_coordinate_pointer search_coordinates[2];
  size_t num_search_coords[2];
  for (int i = 0; i < 2; ++i) {
    search_coordinates[i] = edge_coordinates[i];
    num_search_coords[i] = grid_data[i].num_edges / 32;
    for (size_t j = 0; j < num_search_coords[i]; ++j)
      for (int k = 0; k < 3; ++k)
        search_coordinates[i][j][k] =
          search_coordinates[i][32 * j][k];
    search_coordinates[i] =
      realloc(
        search_coordinates[i],
        num_search_coords[i] * sizeof(*search_coordinates[i]));
  }

  struct {
    yac_int * global_ids;
    int * core_mask;
  } global_ids[2][3];

  for (int i = 0; i < 2; ++i) {
    global_ids[i][0].global_ids = grid_data[i].cell_ids;
    global_ids[i][0].core_mask  = grid_data[i].core_cell_mask;
    global_ids[i][1].global_ids = grid_data[i].vertex_ids;
    global_ids[i][1].core_mask  = grid_data[i].core_vertex_mask;
    global_ids[i][2].global_ids = grid_data[i].edge_ids;
    global_ids[i][2].core_mask  = grid_data[i].core_edge_mask;
  }

  for (int k = 0; k < 8; ++k) {

    for (int i = 0; i < 2; ++i) {
      struct yac_basic_grid_data * curr_basic_grid_data =
        yac_basic_grid_get_data(grids[i]);
      if (k & (1 << 0)) {
        curr_basic_grid_data->cell_ids = NULL;
        curr_basic_grid_data->core_cell_mask = NULL;
      } else {
        curr_basic_grid_data->cell_ids = global_ids[i][0].global_ids;
        curr_basic_grid_data->core_cell_mask = global_ids[i][0].core_mask;
      }
      if (k & (1 << 1)) {
        curr_basic_grid_data->vertex_ids = NULL;
        curr_basic_grid_data->core_vertex_mask = NULL;
      } else {
        curr_basic_grid_data->vertex_ids = global_ids[i][1].global_ids;
        curr_basic_grid_data->core_vertex_mask = global_ids[i][1].core_mask;
      }
      if (k & (1 << 2)) {
        curr_basic_grid_data->edge_ids = NULL;
        curr_basic_grid_data->core_edge_mask = NULL;
      } else {
        curr_basic_grid_data->edge_ids = global_ids[i][2].global_ids;
        curr_basic_grid_data->core_edge_mask = global_ids[i][2].core_mask;
      }
    }

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(grids[0], grids[1], MPI_COMM_WORLD);

    for (int i = 0; i < 2; ++i) {

      // test yac_dist_grid_pair_get_dist_grid
      struct yac_dist_grid * dist_grid =
        yac_dist_grid_pair_get_dist_grid(grid_pair, grid_names[i]);

      enum yac_location locations[] =
        {YAC_LOC_CELL, YAC_LOC_CORNER, YAC_LOC_EDGE};
      size_t counts[3];

      utest_get_basic_grid_data(filenames[i], &counts[0], &counts[1], &counts[2]);

      const struct yac_const_basic_grid_data * dist_grid_data =
        yac_dist_grid_get_basic_grid_data(dist_grid);

      const_yac_int_pointer ids[] =
        {dist_grid_data->ids[YAC_LOC_CELL],
         dist_grid_data->ids[YAC_LOC_CORNER],
         dist_grid_data->ids[YAC_LOC_EDGE]};

      for (size_t j = 0; j < 3; ++j) {

        // test yac_dist_grid_get_local_count
        uint64_t local_count =
          (uint64_t)yac_dist_grid_get_local_count(dist_grid, locations[j]);

        uint64_t global_count;
        MPI_Allreduce(
          &local_count, &global_count, 1, MPI_UINT64_T, MPI_SUM,
          MPI_COMM_WORLD);
        if ((uint64_t)(counts[j]) != global_count)
          PUT_ERR("error in yac_dist_grid_get_local_count\n");

        // test yac_dist_grid_get_local_unmasked_points
        size_t * indices, count;
        yac_dist_grid_get_local_unmasked_points(
          dist_grid, (struct yac_interp_field){.location = locations[j],
                                               .coordinates_idx = SIZE_MAX,
                                               .masks_idx = SIZE_MAX},
          &indices, &count);

        if (count != local_count)
          PUT_ERR("error in yac_dist_grid_get_local_unmasked_points\n");

        utest_check_indices(ids[j], indices, count, counts[j]);

        free(indices);
      }

      // test yac_dist_grid_pair_do_nnn_search
      size_t * result_ids =
        malloc(1 * num_search_coords[i^1] * sizeof(*result_ids));
      yac_dist_grid_pair_do_nnn_search(
        grid_pair, grid_names[i], search_coordinates[i^1],
        num_search_coords[i^1], result_ids, 1, edge_field[i], M_PI);
      free(result_ids);

      // test yac_dist_grid_pair_do_dnn_search
      {
        // create bounding circles from search coordinates
        struct bounding_circle * bnd_circles =
          xmalloc(num_search_coords[i^1] * sizeof(*bnd_circles));
        double search_radius = 0.1; // radians
        for (size_t j = 0; j < num_search_coords[i^1]; ++j) {
          for (int k = 0; k < 3; ++k) {
            bnd_circles[j].base_vector[k] = search_coordinates[i^1][j][k];
          }
          bnd_circles[j].inc_angle =
            sin_cos_angle_new(sin(search_radius), cos(search_radius));
          bnd_circles[j].sq_crd = DBL_MAX;
        }

        size_t * result_points = NULL;
        size_t * num_results_per_bnd_circle =
          xmalloc(num_search_coords[i^1] * sizeof(*num_results_per_bnd_circle));

        yac_dist_grid_pair_do_dnn_search(
          grid_pair, grid_names[i], bnd_circles,
          num_search_coords[i^1], &result_points,
          num_results_per_bnd_circle, edge_field[i]);

        // free results
        free(result_points);
        free(num_results_per_bnd_circle);
        free(bnd_circles);
      }
    }

    yac_dist_grid_pair_delete(grid_pair);

    for (int i = 0; i < 2; ++i) {
      struct yac_basic_grid_data * curr_basic_grid_data =
        yac_basic_grid_get_data(grids[i]);
      if (k & (1 << 0)) {
        free(curr_basic_grid_data->cell_ids);
        free(curr_basic_grid_data->core_cell_mask);
        curr_basic_grid_data->cell_ids = NULL;
        curr_basic_grid_data->core_cell_mask = NULL;
      }
      if (k & (1 << 1)) {
        free(curr_basic_grid_data->vertex_ids);
        free(curr_basic_grid_data->core_vertex_mask);
        curr_basic_grid_data->vertex_ids = NULL;
        curr_basic_grid_data->core_vertex_mask = NULL;
      }
      if (k & (1 << 2)) {
        free(curr_basic_grid_data->edge_ids);
        free(curr_basic_grid_data->core_edge_mask);
        curr_basic_grid_data->edge_ids = NULL;
        curr_basic_grid_data->core_edge_mask = NULL;
      }
    }
  }

  for (int i = 0; i < 2; ++i) {
    yac_basic_grid_delete(grids[i]);
    for (int j = 0; j < 3; ++j) {
      free(global_ids[i][j].global_ids);
      free(global_ids[i][j].core_mask);
    }
    free(filenames[i]);
    free(search_coordinates[i]);
  }
}

static void utest_artificial_grids(MPI_Comm comm) {

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  YAC_ASSERT(
    comm_size == 4, "invalid comm_size");

  int is_tgt = comm_rank >= 2;
  double coordinates_x[2][5] = {{0.0,1.0,2.0,3.0,4.0}, {0.5,1.5,2.5,3.5,-1.0}};
  double coordinates_y[2][4] = {{0.0,1.0,2.0,3.0}, {0.5,1.5,2.5,-1.0}};
  size_t num_cells[2][2] = {{4,3},{3,2}};
  size_t local_start[4][2] = {{0,0},{2,0},{0,0},{2,0}};
  size_t local_count[4][2] = {{2,3},{2,3},{2,2},{1,2}};
  int core_cell_mask[2][12] = {{0,0,0,0,
                                0,1,1,0,
                                0,0,0,0},
                               {0,0,0,
                                0,1,0}};
  int core_vertex_mask[2][20] = {{0,0,0,0,0,
                                  0,1,1,1,0,
                                  0,1,1,1,0,
                                  0,0,0,0,0},
                                 {0,0,0,0,
                                  0,1,1,0,
                                  0,1,1,0}};
  int core_edge_mask[2][31] = {{0,0,0,0,0,0,0,0,0,
                                0,0,1,1,1,1,0,1,0,
                                0,0,1,0,1,0,0,0,0,
                                0,0,0,0},
                                {0,0,0,0,0,0,0,
                                 0,0,1,1,0,1,0,
                                 0,1,0}};
  int with_halo = 0;
  for (int i = 0; i < 2; ++i){
    for (int j = 0; j < 5; ++j) coordinates_x[i][j] *= YAC_RAD;
    for (int j = 0; j < 4; ++j) coordinates_y[i][j] *= YAC_RAD;
  }
  struct yac_basic_grid_data grid_data =
    utest_generate_basic_grid_data_reg2d(
      coordinates_x[is_tgt], coordinates_y[is_tgt], num_cells[is_tgt],
      local_start[comm_rank], local_count[comm_rank], with_halo);
  for (size_t i = 0; i < grid_data.num_cells; ++i)
    grid_data.core_cell_mask[i] =
      core_cell_mask[is_tgt][grid_data.cell_ids[i]];
  for (size_t i = 0; i < grid_data.num_vertices; ++i)
    grid_data.core_vertex_mask[i] =
      core_vertex_mask[is_tgt][grid_data.vertex_ids[i]];
  for (size_t i = 0; i < grid_data.num_edges; ++i)
    grid_data.core_edge_mask[i] =
      core_edge_mask[is_tgt][grid_data.edge_ids[i]];
  char const * grid_names[2] = {"src_grid", "tgt_grid"};
  struct yac_basic_grid * grids[2] =
    {yac_basic_grid_new(grid_names[is_tgt], grid_data),
     yac_basic_grid_empty_new(grid_names[is_tgt^1])};
  struct yac_dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grids[is_tgt], grids[is_tgt^1], comm);
  // check dist owner information
  {
    size_t num_points[2][3] = {{12,20,31}, {6,12,17}};
    enum yac_location locations[3] =
      {YAC_LOC_CELL, YAC_LOC_CORNER, YAC_LOC_EDGE};
    int * core_masks[2][3] =
      {{core_cell_mask[0], core_vertex_mask[0], core_edge_mask[0]},
       {core_cell_mask[1], core_vertex_mask[1], core_edge_mask[1]}};
    for (int i = 0; i < 2; ++i)
      for (int j = 0; j < 3; ++j)
        utest_check_dist_owner(
          grid_pair, grid_names[i], locations[j], num_points[i][j],
          core_masks[i][j], 1, comm);
  }
  // check basic grid data of local part of the grid
  {
    int ref_num_cells[2] = {12, 6};
    int ref_num_vertices[2] = {20, 12};
    int ref_num_edges[2] = {31, 17};
    int ref_cell_to_vertex[2][12][4] =
      {{{0,1,6,5},{1,2,7,6},{2,3,8,7},{3,4,9,8},
        {5,6,11,10},{6,7,12,11},{7,8,13,12},{8,9,14,13},
        {10,11,16,15},{11,12,17,16},{12,13,18,17},{13,14,19,18}},
       {{0,1,5,4},{1,2,6,5},{2,3,7,6},
        {4,5,9,8},{5,6,10,9},{6,7,11,10}}};
    int ref_cell_to_edge[2][12][4] =
      {{{0,3,9,1},{2,5,11,3},{4,7,13,5},{6,8,15,7},
        {9,12,18,10},{11,14,20,12},{13,16,22,14},{15,17,24,16},
        {18,21,27,19},{20,23,28,21},{22,25,29,23},{24,26,30,25}},
       {{0,3,7,1},{2,5,9,3},{4,6,11,5},
        {7,10,14,8},{9,12,15,10},{11,13,16,12}}};
    enum yac_edge_type ref_edge_type[2][31] =
      {{YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE},
       {YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE}};
    int * core_masks[2][3] =
      {{core_cell_mask[0], core_vertex_mask[0], core_edge_mask[0]},
       {core_cell_mask[1], core_vertex_mask[1], core_edge_mask[1]}};
    int cell_mask[12];
    int vertex_mask[20];
    int edge_mask[31];
    for (int i = 0; i < 2; ++i) {
      struct yac_const_basic_grid_data * grid_data =
        yac_dist_grid_get_basic_grid_data(
          yac_dist_grid_pair_get_dist_grid(grid_pair, grid_names[i]));
      utest_check_global_ids(
        grid_data->ids[YAC_LOC_CELL], grid_data->count[YAC_LOC_CELL],
        cell_mask, ref_num_cells[i], core_masks[i][YAC_LOC_CELL], comm);
      utest_check_global_ids(
        grid_data->ids[YAC_LOC_CORNER], grid_data->count[YAC_LOC_CORNER],
        vertex_mask, ref_num_vertices[i], core_masks[i][YAC_LOC_CORNER], comm);
      utest_check_global_ids(
        grid_data->ids[YAC_LOC_EDGE], grid_data->count[YAC_LOC_EDGE],
        edge_mask, ref_num_edges[i], core_masks[i][YAC_LOC_EDGE], comm);
      for (size_t j = 0; j < grid_data->count[YAC_LOC_CELL]; ++j) {
        int curr_cell_id = (int)(grid_data->ids[YAC_LOC_CELL][j]);
        if (grid_data->num_vertices_per_cell[j] != 4)
          PUT_ERR("error in num_vertices_per_cell");
        for (int k = 0; k < 4; ++k) {
          if (ref_cell_to_vertex[i][curr_cell_id][k] !=
              grid_data->ids[YAC_LOC_CORNER][
                grid_data->cell_to_vertex[
                  grid_data->cell_to_vertex_offsets[j]+k]])
            PUT_ERR("error in cell_to_vertex");
          if (ref_cell_to_edge[i][curr_cell_id][k] !=
              grid_data->ids[YAC_LOC_EDGE][
                grid_data->cell_to_edge[
                  grid_data->cell_to_edge_offsets[j]+k]])
            PUT_ERR("error in cell_to_edge");
        }
      }
      for (size_t j = 0; j < grid_data->count[YAC_LOC_EDGE]; ++j)
        if (ref_edge_type[i][grid_data->ids[YAC_LOC_EDGE][j]] !=
            grid_data->edge_type[j])
          PUT_ERR("error in edge_type");
      // check yac_dist_grid_get_local_unmasked_points
      {
        size_t * local_vertex_indices, local_vertex_count;
        yac_dist_grid_get_local_unmasked_points(
          yac_dist_grid_pair_get_dist_grid(grid_pair, grid_names[i]),
          (struct yac_interp_field){.location = YAC_LOC_CORNER,
                                    .coordinates_idx = SIZE_MAX,
                                    .masks_idx = SIZE_MAX},
          &local_vertex_indices, &local_vertex_count);
        yac_int global_vertex_indices[20];
        for (size_t j = 0; j < local_vertex_count; ++j)
          global_vertex_indices[j] =
            grid_data->ids[YAC_LOC_CORNER][local_vertex_indices[j]];
        utest_check_unmasked_global_ids(
          global_vertex_indices, local_vertex_count,
          vertex_mask, ref_num_vertices[i], core_vertex_mask[i],
          comm);
        free(local_vertex_indices);
      }
      // check yac_dist_grid_global_to_local
      {
        yac_int global_edge_ids[ref_num_edges[i]];
        size_t local_edge_ids[ref_num_edges[i]];
        size_t edge_count = 0;
        for (int j = 0; j < ref_num_edges[i]; ++j)
          if (core_edge_mask[i][j])
            global_edge_ids[edge_count++] = j;
        yac_dist_grid_global_to_local(
          yac_dist_grid_pair_get_dist_grid(grid_pair, grid_names[i]),
          YAC_LOC_EDGE, global_edge_ids, edge_count, local_edge_ids);
        struct yac_const_basic_grid_data * grid_data =
          yac_dist_grid_get_basic_grid_data(
            yac_dist_grid_pair_get_dist_grid(grid_pair, grid_names[i]));
        for (size_t j = 0; j < edge_count; ++j) {
          if (grid_data->ids[YAC_LOC_EDGE][local_edge_ids[j]] !=
              global_edge_ids[j])
            PUT_ERR("ERROR in yac_dist_grid_global_to_local");
          if (ref_edge_type[i][global_edge_ids[j]] !=
              grid_data->edge_type[local_edge_ids[j]])
            PUT_ERR("ERROR in yac_dist_grid_global_to_local");
        }
      }
      // check yac_dist_grid_pair_get_corner_cells
      {
        size_t * local_vertex_indices, local_vertex_count;
        yac_dist_grid_get_local_unmasked_points(
          yac_dist_grid_pair_get_dist_grid(grid_pair, grid_names[i]),
          (struct yac_interp_field){.location = YAC_LOC_CORNER,
                                    .coordinates_idx = SIZE_MAX,
                                    .masks_idx = SIZE_MAX},
          &local_vertex_indices, &local_vertex_count);
        size_t * vertex_to_cell;
        size_t num_cells_per_vertex[20];
        yac_dist_grid_pair_get_corner_cells(
          grid_pair, grid_names[i], local_vertex_indices,
          local_vertex_count, &vertex_to_cell, num_cells_per_vertex);
        yac_int const * global_corner_ids =
          yac_dist_grid_get_basic_grid_data(
            yac_dist_grid_pair_get_dist_grid(
              grid_pair, grid_names[i]))->ids[YAC_LOC_CORNER];
        yac_int const * global_cell_ids =
          yac_dist_grid_get_basic_grid_data(
            yac_dist_grid_pair_get_dist_grid(
              grid_pair, grid_names[i]))->ids[YAC_LOC_CELL];
        yac_int ref_corner_cells[2][20][4] =
          {{{-1}, {-1}, {-1}, {-1}, {-1},
            {-1}, {5}, {5,6}, {6}, {-1},
            {-1}, {5}, {5,6}, {6}, {-1},
            {-1}, {-1}, {-1}, {-1}, {-1}},
           {{-1}, {-1}, {-1}, {-1},
            {-1}, {4}, {4}, {-1},
            {-1}, {4}, {4}, {-1}}};
        size_t ref_num_cells_per_corner[2][20] =
          {{0,0,0,0,0, 0,1,2,1,0, 0,1,2,1,0, 0,0,0,0,0},
           {0,0,0,0, 0,1,1,0, 0,1,1,0}};
        for (size_t j = 0, l = 0; j < local_vertex_count; ++j) {
          if (ref_num_cells_per_corner[i][
                global_corner_ids[local_vertex_indices[j]]] !=
              num_cells_per_vertex[j])
            PUT_ERR("ERROR in yac_dist_grid_pair_get_corner_cells");
          for (size_t k = 0; k < num_cells_per_vertex[j]; ++k, ++l)
            if (ref_corner_cells[i][
                  global_corner_ids[
                    local_vertex_indices[j]]][k] !=
                global_cell_ids[vertex_to_cell[l]])
              PUT_ERR("ERROR in yac_dist_grid_pair_get_corner_cells");
        }
        free(local_vertex_indices);
        free(vertex_to_cell);
      }
    }
  }
  yac_dist_grid_pair_delete(grid_pair);
  yac_basic_grid_delete(grids[1]);
  yac_basic_grid_delete(grids[0]);
}

// -----------------------------------------------------------------------------
// Test yac_dist_grid_pair_new with identical grid pointers
// This checks that the function can handle the case where grid_a == grid_b.
static void utest_identical_grids(MPI_Comm comm) {

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  YAC_ASSERT(
    comm_size == 4, "invalid comm_size");

  // Use the same artificial grid setup as utest_artificial_grids,
  // but only one grid
  double coordinates_x[5] = {0.0, 1.0, 2.0, 3.0, 4.0};
  double coordinates_y[4] = {0.0, 1.0, 2.0, 3.0};
  size_t num_cells[2] = {4, 3};
  size_t local_start[2] = {0, 0};
  size_t local_count[2] = {4, 3};
  int core_cell_mask[12] = {0,0,0,0,
                            0,1,1,0,
                            0,0,0,0};
  int core_vertex_mask[20] = {0,0,0,0,0,
                              0,1,1,1,0,
                              0,1,1,1,0,
                              0,0,0,0,0};
  int core_edge_mask[31] = {0,0,0,0,0,0,0,0,0,
                            0,0,1,1,1,1,0,1,0,
                            0,0,1,0,1,0,0,0,0,
                            0,0,0,0};
  int with_halo = 0;
  for (int j = 0; j < 5; ++j) coordinates_x[j] *= YAC_RAD;
  for (int j = 0; j < 4; ++j) coordinates_y[j] *= YAC_RAD;

  struct yac_basic_grid_data grid_data =
    utest_generate_basic_grid_data_reg2d(
      coordinates_x, coordinates_y, num_cells,
      local_start, local_count, with_halo);
  for (size_t i = 0; i < grid_data.num_cells; ++i)
    grid_data.core_cell_mask[i] = core_cell_mask[grid_data.cell_ids[i]];
  for (size_t i = 0; i < grid_data.num_vertices; ++i)
    grid_data.core_vertex_mask[i] = core_vertex_mask[grid_data.vertex_ids[i]];
  for (size_t i = 0; i < grid_data.num_edges; ++i)
    grid_data.core_edge_mask[i] = core_edge_mask[grid_data.edge_ids[i]];

  const char *grid_name = "identical_artificial_grid";
  struct yac_basic_grid *grid = yac_basic_grid_new(grid_name, grid_data);

  // Call with both pointers the same
  struct yac_dist_grid_pair *pair = yac_dist_grid_pair_new(grid, grid, comm);
  if (!pair) {
    PUT_ERR("yac_dist_grid_pair_new returned NULL for identical grids");
  }

  // Optionally, check basic grid data of local part of the grid
  // (minimal check, as main logic is in utest_artificial_grids)
  struct yac_const_basic_grid_data *grid_data_ptr =
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(pair, grid_name));
  if (!grid_data_ptr) PUT_ERR("yac_dist_grid_get_basic_grid_data returned NULL");

  yac_dist_grid_pair_delete(pair);
  yac_basic_grid_delete(grid);
}

static void utest_dnn_search(MPI_Comm comm) {

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  YAC_ASSERT(comm_size == 2, "invalid comm_size");

  // Create a simple 4x3 regular grid
  // Grid spans from 0 to 4 degrees in longitude and
  // 0 to 3 degrees in latitude
  enum {NUM_CELLS_X = 4, NUM_CELLS_Y = 3};
  double coordinates_x[NUM_CELLS_X+1] = {0.0, 1.0, 2.0, 3.0, 4.0};
  double coordinates_y[NUM_CELLS_Y+1] = {0.0, 1.0, 2.0, 3.0};
  size_t const num_cells[2] = {NUM_CELLS_X, NUM_CELLS_Y};
  size_t const local_start[2][2] = {{0, 0}, {2, 0}};
  size_t const local_count[2][2] = {{2, 3}, {2, 3}};
  int const with_halo = 0;

  for (int i = 0; i <= NUM_CELLS_X; ++i) coordinates_x[i] *= YAC_RAD;
  for (int i = 0; i <= NUM_CELLS_Y; ++i) coordinates_y[i] *= YAC_RAD;

  struct yac_basic_grid_data grid_data =
    utest_generate_basic_grid_data_reg2d(
      coordinates_x, coordinates_y, num_cells,
      local_start[comm_rank], local_count[comm_rank], with_halo);

  char const * grid_name = "test_grid";
  struct yac_basic_grid * grid = yac_basic_grid_new(grid_name, grid_data);
  struct yac_basic_grid * empty_grid =
    yac_basic_grid_empty_new("empty_grid");

  struct yac_dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grid, empty_grid, comm);

  // Set up an interp field for vertices
  struct yac_interp_field vertex_field =
    {.location = YAC_LOC_CORNER,
     .coordinates_idx = SIZE_MAX,
     .masks_idx = SIZE_MAX};

  // Define bounding circles at specific locations
  struct {
    struct {double lon, lat;} center;
    double inc_angle_rad;
  } bnd_circle_conifgs[] = {
    {.center.lon = 1.5, .center.lat = 1.5, .inc_angle_rad = 0.6 * YAC_RAD},
    {.center.lon = 2.5, .center.lat = 0.5, .inc_angle_rad = 0.8 * YAC_RAD},
    {.center.lon = 3.5, .center.lat = 2.0, .inc_angle_rad = 0.5 * YAC_RAD}
  };
  enum {
    NUM_BND_CIRCLE_CONFIGS =
      sizeof(bnd_circle_conifgs) / sizeof(bnd_circle_conifgs[0])};
  struct bounding_circle bnd_circles[NUM_BND_CIRCLE_CONFIGS];

  for (size_t i = 0; i < NUM_BND_CIRCLE_CONFIGS; ++i) {
    LLtoXYZ_deg(
      bnd_circle_conifgs[i].center.lon,
      bnd_circle_conifgs[i].center.lat, bnd_circles[i].base_vector);
    bnd_circles[i].inc_angle =
      sin_cos_angle_new(
        sin(bnd_circle_conifgs[i].inc_angle_rad),
        cos(bnd_circle_conifgs[i].inc_angle_rad));
    bnd_circles[i].sq_crd = DBL_MAX;
  }

  // Allocate output arrays
  size_t * result_points = NULL;
  size_t num_results_per_bnd_circle[NUM_BND_CIRCLE_CONFIGS];

  // Call the function under test
  yac_dist_grid_pair_do_dnn_search(
    grid_pair, grid_name, bnd_circles,
    NUM_BND_CIRCLE_CONFIGS, &result_points,
    num_results_per_bnd_circle, vertex_field);

  // Verify results
  struct yac_const_basic_grid_data * basic_grid_data =
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(grid_pair, grid_name));

  yac_const_coordinate_pointer vertex_coords =
    basic_grid_data->vertex_coordinates;

  for (size_t i = 0, offset = 0; i < NUM_BND_CIRCLE_CONFIGS; ++i) {

    size_t const * curr_results = result_points + offset;

    // Check that each returned point is within the bounding circle
    for (size_t j = 0; j < num_results_per_bnd_circle[i]; ++j) {
      size_t const point_idx = curr_results[j];

      // Calculate distance from circle center to point
      double const distance = get_vector_angle(
        bnd_circles[i].base_vector, vertex_coords[point_idx]);

      // The distance must not exceed the circle radius
      if (distance > bnd_circle_conifgs[i].inc_angle_rad + yac_angle_tol)
        PUT_ERR("ERROR: yac_dist_grid_pair_do_dnn_search returned "
                "point outside bounding circle");
    }
    offset += num_results_per_bnd_circle[i];
  }

  // Clean up
  free(result_points);

  yac_dist_grid_pair_delete(grid_pair);
  yac_basic_grid_delete(empty_grid);
  yac_basic_grid_delete(grid);
}

static void utest_degenerated_grids(MPI_Comm comm) {

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  YAC_ASSERT(
    comm_size == 3, "invalid comm_size");

  int is_tgt = comm_rank == 2;

  for (int with_cell_ids = 0; with_cell_ids < 2; ++with_cell_ids) {

    struct yac_basic_grid_data grid_data;
    if (is_tgt) {
      size_t nbr_vertices[2] = {5, 2};
      int cyclic[2] = {0,0};
      double lon_vertices[] = {-2.0,-1.0,0.0,1.0,2.0};
      double lat_vertices[] = {-0.5,0.5};
      grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          nbr_vertices, cyclic, lon_vertices, lat_vertices);
    } else {
      size_t nbr_vertices[2] = {7,8};
      size_t nbr_cells[2] = {4,4};
      int num_vertices_per_cell[2][4] = {{5,3,3,0}, {3,6,3,0}};
      double x_vertices[2][8] = {{-1.5,-0.5,0.5,-2.0,0.0,-0.75,0.5},
                                {-0.5,0.5,1.5,0.0,2.0,-0.75,0.5,1.5}};
      double y_vertices[2][8] = {{-0.5,-0.5,-0.5,0.0,0.0,0.5,0.5},
                                {-0.5,-0.5,-0.5,0.0,0.0,0.5,0.5,0.5}};
      int cell_to_vertex[2][12] = {{0,1,4,5,3, 1,2,4, 4,6,5},
                                  {0,1,3, 1,2,4,7,6,3, 3,6,5}};
      static yac_int cell_ids[2][4] = {{0,1,2,4}, {1,3,2,4}};
      static yac_int vertex_ids[2][8] = {{0,1,2,4,5,7,8}, {1,2,3,4,6,7,8,9}};
      static yac_int edge_ids[2][10] = {{0,1,2,3,5,7,8,9,11}, {2,3,4,5,6,8,9,10,11,12}};
      static int core_cell_mask[2][4] = {{1,0,0,1},{0,1,0,1}};
      static int core_vertex_mask[2][8] = {{1,1,0,1,1,1,0},{0,1,1,1,1,0,1,1}};
      static int core_edge_mask[2][10] = {{1,1,0,1,0,1,1,0,0}, {0,0,1,1,1,0,1,1,0,1}};
      grid_data =
        yac_generate_basic_grid_data_unstruct_deg(
          nbr_vertices[comm_rank], nbr_cells[comm_rank],
          num_vertices_per_cell[comm_rank],
          x_vertices[comm_rank], y_vertices[comm_rank],
          cell_to_vertex[comm_rank]);

      grid_data.cell_ids =
        (with_cell_ids)?(TO_POINTER(cell_ids[comm_rank])):NULL;
      grid_data.vertex_ids = TO_POINTER(vertex_ids[comm_rank]);
      grid_data.edge_ids = TO_POINTER(edge_ids[comm_rank]);
      grid_data.core_cell_mask = TO_POINTER(core_cell_mask[comm_rank]);
      grid_data.core_vertex_mask = TO_POINTER(core_vertex_mask[comm_rank]);
      grid_data.core_edge_mask = TO_POINTER(core_edge_mask[comm_rank]);
    }

    char const * grid_names[2] = {"src_grid", "tgt_grid"};
    struct yac_basic_grid * grids[2] =
      {yac_basic_grid_new(grid_names[is_tgt], grid_data),
      yac_basic_grid_empty_new(grid_names[is_tgt^1])};

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(grids[is_tgt], grids[is_tgt^1], comm);

    // check dist owner information
    {
      size_t num_points[2][3] = {{5,10,13}, {4,10,13}};
      enum yac_location locations[3] =
        {YAC_LOC_CELL, YAC_LOC_CORNER, YAC_LOC_EDGE};
      int core_masks[2][3][13] =
        {{{1,0,0,1,1}, {1,1,1,1,1,1,1,1,1,1}, {1,1,0,1,1,1,1,1,1,1,1,0,1}},
        {{1,1,1,1},
          {1,1,1,1,1,1,1,1,1,1},
          {1,1,1,1,1,1,1,1,1,1,1,1,1}}};
      for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 3; ++j)
          utest_check_dist_owner(
            grid_pair, grid_names[i], locations[j], num_points[i][j],
            core_masks[i][j], with_cell_ids, comm);
    }

    yac_dist_grid_pair_delete(grid_pair);
    yac_basic_grid_delete(grids[1]);
    yac_basic_grid_delete(grids[0]);

  } // with_cell_ids
}

static void utest_single_proc_basic_grid_data(MPI_Comm comm) {

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  YAC_ASSERT(
    comm_size, "wrong number of processes");

  double coordinates_x[2][5] = {{0.0,1.0,2.0,3.0,4.0}, {0.5,1.5,2.5,3.5,-1.0}};
  double coordinates_y[2][4] = {{0.0,1.0,2.0,3.0}, {0.5,1.5,2.5,-1.0}};
  size_t num_cells[2][2] = {{4,3},{3,2}};
  size_t local_start[2][2] = {{0,0},{0,0}};
  size_t local_count[2][2] = {{4,3},{3,2}};
  int with_halo = 0;
  for (int i = 0; i < 2; ++i){
    for (int j = 0; j < 5; ++j) coordinates_x[i][j] *= YAC_RAD;
    for (int j = 0; j < 4; ++j) coordinates_y[i][j] *= YAC_RAD;
  }

  struct yac_basic_grid_data grid_data[2] =
    {utest_generate_basic_grid_data_reg2d(
       coordinates_x[0], coordinates_y[0], num_cells[0],
       local_start[0], local_count[0], with_halo),
     utest_generate_basic_grid_data_reg2d(
       coordinates_x[1], coordinates_y[1], num_cells[1],
       local_start[1], local_count[1], with_halo)};
  char const * grid_names[2] = {"src_grid", "tgt_grid"};
  struct yac_basic_grid * grids[2] =
    {yac_basic_grid_new(grid_names[0], grid_data[0]),
     yac_basic_grid_new(grid_names[1], grid_data[1])};


  struct yac_dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grids[0], grids[1], comm);

  // check basic grid data of local part of the grid
  {
    int ref_num_cells[2] = {12, 6};
    int ref_num_vertices[2] = {20, 12};
    int ref_num_edges[2] = {31, 17};
    int ref_cell_to_vertex[2][12][4] =
      {{{0,1,6,5},{1,2,7,6},{2,3,8,7},{3,4,9,8},
        {5,6,11,10},{6,7,12,11},{7,8,13,12},{8,9,14,13},
        {10,11,16,15},{11,12,17,16},{12,13,18,17},{13,14,19,18}},
       {{0,1,5,4},{1,2,6,5},{2,3,7,6},
        {4,5,9,8},{5,6,10,9},{6,7,11,10}}};
    int ref_cell_to_edge[2][12][4] =
      {{{0,3,9,1},{2,5,11,3},{4,7,13,5},{6,8,15,7},
        {9,12,18,10},{11,14,20,12},{13,16,22,14},{15,17,24,16},
        {18,21,27,19},{20,23,28,21},{22,25,29,23},{24,26,30,25}},
       {{0,3,7,1},{2,5,9,3},{4,6,11,5},
        {7,10,14,8},{9,12,15,10},{11,13,16,12}}};
    enum yac_edge_type ref_edge_type[2][31] =
      {{YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE},
       {YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LON_CIRCLE_EDGE, YAC_LON_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE, YAC_LAT_CIRCLE_EDGE,
        YAC_LAT_CIRCLE_EDGE}};

     int cell_mask[12];
     int vertex_mask[20];
     int edge_mask[31];

     for (int i = 0; i < 2; ++i) {

       struct yac_const_basic_grid_data * grid_data =
         yac_dist_grid_get_basic_grid_data(
           yac_dist_grid_pair_get_dist_grid(grid_pair, grid_names[i]));

       utest_check_global_ids(
         grid_data->ids[YAC_LOC_CELL], grid_data->count[YAC_LOC_CELL],
         cell_mask, ref_num_cells[i], NULL, comm);
       utest_check_global_ids(
         grid_data->ids[YAC_LOC_CORNER], grid_data->count[YAC_LOC_CORNER],
         vertex_mask, ref_num_vertices[i], NULL, comm);
       utest_check_global_ids(
         grid_data->ids[YAC_LOC_EDGE], grid_data->count[YAC_LOC_EDGE],
         edge_mask, ref_num_edges[i], NULL, comm);

       for (size_t j = 0; j < grid_data->count[YAC_LOC_CELL]; ++j) {

         int curr_cell_id = (int)(grid_data->ids[YAC_LOC_CELL][j]);

         if (grid_data->num_vertices_per_cell[j] != 4)
           PUT_ERR("error in num_vertices_per_cell");

         for (int k = 0; k < 4; ++k) {
           if (ref_cell_to_vertex[i][curr_cell_id][k] !=
               grid_data->ids[YAC_LOC_CORNER][
                 grid_data->cell_to_vertex[
                   grid_data->cell_to_vertex_offsets[j]+k]])
             PUT_ERR("error in cell_to_vertex");

           if (ref_cell_to_edge[i][curr_cell_id][k] !=
               grid_data->ids[YAC_LOC_EDGE][
                 grid_data->cell_to_edge[
                   grid_data->cell_to_edge_offsets[j]+k]])
             PUT_ERR("error in cell_to_edge");
         }
       }

       for (size_t j = 0; j < grid_data->count[YAC_LOC_EDGE]; ++j)
         if (ref_edge_type[i][grid_data->ids[YAC_LOC_EDGE][j]] !=
             grid_data->edge_type[j])
           PUT_ERR("error in edge_type");
     }
  }

  yac_dist_grid_pair_delete(grid_pair);
  yac_basic_grid_delete(grids[1]);
  yac_basic_grid_delete(grids[0]);
}

static void utest_single_proc_hanging_edge(MPI_Comm comm) {

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  double x_vertices[] = {0,1,2,3,0,1,2,3};
  double y_vertices[] = {0,0,0,0,1,1,1,1};
  int cell_to_vertex[][4] = {{0,1,5,4},{1,2,6,5},{2,3,7,6}};
  int num_vertices_per_cell[] = {4,4,4};
  size_t nbr_vertices = sizeof(x_vertices)/sizeof(x_vertices[0]);
  size_t nbr_cells = sizeof(cell_to_vertex)/sizeof(cell_to_vertex[0]);

  yac_int cell_ids[] = {0,1,2};
  yac_int vertex_ids[] = {0,1,2,3,4,5,6,7};
  yac_int edge_ids[] = {0,1,2,3,4,5,6,7,8,9};
  int core_cell_mask[] = {0,1,0};
  int core_vertex_mask[] = {0,1,1,1,0,1,1,1};
  int core_edge_mask[] = {0,0,1,1,0,1,0,0,1,1};

  struct yac_basic_grid_data grid_data[2];
  char const * grid_names[2] = {"src_grid", "tgt_grid"};
  struct yac_basic_grid * grids[2];

  for (int i = 0; i < 2; ++i) {
    grid_data[i] =
      yac_generate_basic_grid_data_unstruct_deg(
       nbr_vertices, nbr_cells, num_vertices_per_cell,
       x_vertices, y_vertices, (int*)cell_to_vertex);
    grid_data[i].cell_ids = TO_POINTER(cell_ids);
    grid_data[i].vertex_ids = TO_POINTER(vertex_ids);
    grid_data[i].edge_ids = TO_POINTER(edge_ids);
    grid_data[i].core_cell_mask = TO_POINTER(core_cell_mask);
    grid_data[i].core_vertex_mask = TO_POINTER(core_vertex_mask);
    grid_data[i].core_edge_mask = TO_POINTER(core_edge_mask);
    grids[i] = yac_basic_grid_new(grid_names[i], grid_data[i]);
  }

  struct yac_dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grids[0], grids[1], comm);

  {
    enum yac_location locations[3] =
      {YAC_LOC_CELL, YAC_LOC_CORNER, YAC_LOC_EDGE};
    size_t ref_local_count[] = {1, 6, 5};

    for (int grid_idx = 0; grid_idx < 2; ++grid_idx) {

      struct yac_dist_grid * dist_grid =
        yac_dist_grid_pair_get_dist_grid(grid_pair, grid_names[grid_idx]);

      for (int i = 0; i < 3; ++i) {

        if (ref_local_count[i] !=
            yac_dist_grid_get_local_count(dist_grid, locations[i]))
          PUT_ERR("ERROR in yac_dist_grid_get_local_count");
      }
    }
  }

  yac_dist_grid_pair_delete(grid_pair);
  yac_basic_grid_delete(grids[1]);
  yac_basic_grid_delete(grids[0]);
}

static void utest_single_proc_duplicated_cell(MPI_Comm comm) {

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  double x_vertices[] = {-1.0,0.0,1.0,-0.5,0.5,0.0};
  double y_vertices[] = {0.0,0.0,0.0,1.0,1.0,2.0};
  int cell_to_vertex[][3] = {{0,1,3},{1,2,4},{1,4,3},{3,4,5},{1,4,3}};
  int num_vertices_per_cell[] = {3,3,3,3,3};
  size_t nbr_vertices = sizeof(x_vertices)/sizeof(x_vertices[0]);
  size_t nbr_cells = sizeof(cell_to_vertex)/sizeof(cell_to_vertex[0]);

  yac_int cell_ids[] = {0,1,2,3,4};
  int core_cell_mask[] = {1,1,1,1,0};

  struct yac_basic_grid_data grid_data[2];
  char const * grid_names[2] = {"src_grid", "tgt_grid"};
  struct yac_basic_grid * grids[2];

  for (int i = 0; i < 2; ++i) {
    grid_data[i] =
      yac_generate_basic_grid_data_unstruct_deg(
       nbr_vertices, nbr_cells, num_vertices_per_cell,
       x_vertices, y_vertices, (int*)cell_to_vertex);
    grid_data[i].cell_ids = TO_POINTER(cell_ids);
    grid_data[i].core_cell_mask = TO_POINTER(core_cell_mask);
    grids[i] = yac_basic_grid_new(grid_names[i], grid_data[i]);
  }

  struct yac_dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grids[0], grids[1], comm);

  yac_dist_grid_pair_delete(grid_pair);
  yac_basic_grid_delete(grids[1]);
  yac_basic_grid_delete(grids[0]);
}

static void utest_edge_to_cell_pole(MPI_Comm comm) {

  double coordinates_x[] = {0.0, 0.1, 0.2, 0.3};
  double coordinates_y[] = {-M_PI_2, 0.1-M_PI_2, 0.2-M_PI_2, 0.3-M_PI_2};
  size_t num_vertices[] = {4,4};
  int cyclic[] = {0,0};

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  int is_tgt = comm_rank == 0;

  struct yac_basic_grid_data grid_data =
    yac_generate_basic_grid_data_reg_2d(
      num_vertices, cyclic, coordinates_x, coordinates_y);

  char const * grid_names[2] = {"src_grid", "tgt_grid"};
  struct yac_basic_grid * grids[2] =
    {yac_basic_grid_new(grid_names[is_tgt], grid_data),
     yac_basic_grid_empty_new(grid_names[is_tgt^1])};


  struct yac_dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grids[is_tgt], grids[is_tgt^1], comm);

  // testing yac_dist_grid_generate_edge_to_cell
  // should complete successfully without crashing)
  for (int i = 0; i < 2; ++i) {
    yac_size_t_2_pointer edge_to_cell =
      yac_dist_grid_generate_edge_to_cell(grid_pair, grid_names[i]);
    free(edge_to_cell);
  }

  yac_dist_grid_pair_delete(grid_pair);
  yac_basic_grid_delete(grids[1]);
  yac_basic_grid_delete(grids[0]);
}

static void utest_get_basic_grid_data(
  char * filename, size_t * num_cells, size_t * num_vertices,
  size_t * num_edges) {

  int ncid;

  yac_nc_open(filename, NC_NOWRITE, &ncid);

  int dimid;
  yac_nc_inq_dimid(ncid, "cell", &dimid);
  YAC_HANDLE_ERROR(nc_inq_dimlen(ncid, dimid, num_cells));
  yac_nc_inq_dimid(ncid, "vertex", &dimid);
  YAC_HANDLE_ERROR(nc_inq_dimlen(ncid, dimid, num_vertices));
  yac_nc_inq_dimid(ncid, "edge", &dimid);
  YAC_HANDLE_ERROR(nc_inq_dimlen(ncid, dimid, num_edges));

  YAC_HANDLE_ERROR(nc_close(ncid));
}

static void utest_check_indices(
  const_yac_int_pointer ids, size_t * indices,
  size_t count, size_t global_count) {

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

  size_t local_start =
    (global_count * (size_t)comm_rank + (size_t)comm_size - 1) /
    (size_t)comm_size;
  size_t next_local_start =
    (global_count * (size_t)(comm_rank + 1) + (size_t)comm_size - 1) /
    (size_t)comm_size;
  size_t local_size = next_local_start - local_start;

  Xt_int * src_global_ids = xmalloc(count * sizeof(*src_global_ids));
  for (size_t i = 0; i < count; ++i)
    src_global_ids[i] = (Xt_int)(ids[indices[i]]);

  struct Xt_stripe dst_stripe =
    {.start = (Xt_int)local_start, .stride = 1, .nstrides = (int)local_size};

  Xt_idxlist src_idxlist = xt_idxvec_new(src_global_ids, (int)count);
  Xt_idxlist dst_idxlist = xt_idxstripes_new(&dst_stripe, 1);
  Xt_xmap xmap = xt_xmap_dist_dir_new(src_idxlist, dst_idxlist, MPI_COMM_WORLD);
  Xt_redist redist = xt_redist_p2p_new(xmap, Xt_int_dt);

  Xt_int * collected_ids = xmalloc(local_size * sizeof(*collected_ids));

  xt_redist_s_exchange1(redist, src_global_ids, collected_ids);

  for (size_t i = 0; i < local_size; ++i)
    if (collected_ids[i] != (Xt_int)(i + local_start)) PUT_ERR("missing id");

  free(collected_ids);
  xt_redist_delete(redist);
  xt_xmap_delete(xmap);
  xt_idxlist_delete(dst_idxlist);
  xt_idxlist_delete(src_idxlist);
  free(src_global_ids);
}

static void utest_check_global_ids(yac_int const * ids, size_t count,
                             int * mask, int global_count,
                             int * core_mask, MPI_Comm comm) {

  for (int i = 0; i < global_count; ++i) mask[i] = 0;

  for (size_t i = 0; i < count; ++i) mask[ids[i]] = 1;

  MPI_Allreduce(MPI_IN_PLACE, mask, global_count, MPI_INT, MPI_MAX, comm);

  for (int i = 0; i < global_count; ++i) {
    if (((core_mask == NULL) || core_mask[i]) || core_mask == NULL) {
      if(!mask[i]) PUT_ERR("missing id");
    } else {
      if(mask[i]) PUT_ERR("masked id available");
    }
  }
}

static void utest_check_unmasked_global_ids(yac_int const * ids, size_t count,
                                      int * mask, int global_count,
                                      int * global_core_mask, MPI_Comm comm) {

  for (int i = 0; i < global_count; ++i) mask[i] = 0;

  for (size_t i = 0; i < count; ++i) mask[ids[i]] = 1;

  MPI_Allreduce(MPI_IN_PLACE, mask, global_count, MPI_INT, MPI_SUM, comm);

  for (int i = 0; i < global_count; ++i) {
    if (mask[i] > 1) PUT_ERR("multiple owners");
    if (mask[i] != global_core_mask[i])
      PUT_ERR("masked data is owned by a process");
  }
}

static void utest_check_dist_owner(
  struct yac_dist_grid_pair * grid_pair, char const * grid_name,
  enum yac_location location, size_t global_size, int * core_mask,
  int with_cell_ids, MPI_Comm comm) {

  struct yac_const_basic_grid_data * grid_data =
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(grid_pair, grid_name));

  size_t local_size = grid_data->count[location];
  yac_int const * local_ids = grid_data->ids[location];

  size_t points[local_size];
  for (size_t i = 0; i < local_size; ++i) points[i] = i;

  // request dist owners for all points in the local part of the dist grid
  int local_ranks[local_size];
  yac_dist_grid_pair_determine_dist_owner(
    grid_pair, grid_name, points, local_size, location, local_ranks);

  // combine the result from all processes
  int global_ranks[global_size];
  for (size_t i = 0; i < global_size; ++i) global_ranks[i] = INT_MAX;
  for (size_t i = 0; i < local_size; ++i)
    global_ranks[local_ids[i]] = local_ranks[i];
  MPI_Allreduce(
    MPI_IN_PLACE, global_ranks, (int)global_size, MPI_INT, MPI_MIN, comm);

  // every unmasked point should be available on at least one process
  if (core_mask) {
    if (with_cell_ids) {
      for (size_t i = 0; i < global_size; ++i)
        if (((global_ranks[i] == INT_MAX) && core_mask[i]) ||
            ((global_ranks[i] != INT_MAX) && !core_mask[i]))
          PUT_ERR("ERROR in yac_dist_grid_pair_determine_dist_owner");
    } else {
      size_t num_unmasked = 0;
      size_t num_owners = 0;
      for (size_t i = 0; i < global_size; ++i) {
        if (core_mask[i]) ++num_unmasked;
        if (global_ranks[i] != INT_MAX) ++num_owners;
      }
      if (num_unmasked != num_owners)
        PUT_ERR("ERROR in yac_dist_grid_pair_determine_dist_owner");
    }
  } else {
    for (size_t i = 0; i < global_size; ++i)
      if (global_ranks[i] == INT_MAX)
        PUT_ERR("ERROR in yac_dist_grid_pair_determine_dist_owner");
  }

  // for any point the dist owner should be the same on all ranks
  for (size_t i = 0; i < local_size; ++i)
    if (global_ranks[local_ids[i]] != local_ranks[i])
      PUT_ERR("ERROR in yac_dist_grid_pair_determine_dist_owner");

  int comm_rank;
  MPI_Comm_rank(comm, &comm_rank);

  // all points should be available on the dist owners
  for (size_t i = 0; i < global_size; ++i) {
    if (global_ranks[i] == comm_rank) {
      int found = 0;
      for(size_t j = 0; (j < local_size) && !found; ++j)
        if (local_ids[j] == (yac_int)i) found = 1;
      if (!found)
        PUT_ERR("ERROR in yac_dist_grid_pair_determine_dist_owner");
    }
  }
}

static int utest_int_compare(const void * a_, const void * b_) {
  yac_int a = *(const yac_int*)a_;
  yac_int b = *(const yac_int*)b_;
  return (a > b) - (a < b);
}

static void utest_get_vertex_neighbours(MPI_Comm comm) {

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  // Create a regular 16x16 grid
  // (only root defines it, other processes create an empty grid)
  enum {NUM_CELLS_X = 16, NUM_CELLS_Y = 16};
  double coordinates_x[NUM_CELLS_X + 1];
  double coordinates_y[NUM_CELLS_Y + 1];
  yac_int cell_ids[NUM_CELLS_X * NUM_CELLS_Y];
  yac_int vertex_ids[(NUM_CELLS_X + 1) * (NUM_CELLS_Y + 1)];
  size_t const num_cells[2] = {NUM_CELLS_X, NUM_CELLS_Y};
  size_t const local_start[2] = {0, 0};
  size_t const local_count[2] = {NUM_CELLS_X, NUM_CELLS_Y};
  int const with_halo = 0;
  int global_vertex_mask[NUM_CELLS_X + 1][NUM_CELLS_Y + 1];

  for (int i = 0; i <= NUM_CELLS_X; ++i) coordinates_x[i] = i * YAC_RAD;
  for (int i = 0; i <= NUM_CELLS_Y; ++i) coordinates_y[i] = i * YAC_RAD;
  for (size_t i = 0; i < NUM_CELLS_X * NUM_CELLS_Y; ++i)
    cell_ids[i] = (yac_int)i;
  for (size_t i = 0; i < (NUM_CELLS_X + 1) * (NUM_CELLS_Y + 1); ++i)
    vertex_ids[i] = (yac_int)i;

  // make the lower left half triangle of the vertices as valid
  for (int i = 0; i <= NUM_CELLS_X; ++i) {
    for (int j = 0; j <= NUM_CELLS_Y; ++j) {
      global_vertex_mask[i][j] = (i + j <= NUM_CELLS_X);
    }
  }

  // Define a set of vertices to be tested
  yac_int test_vertex_indices[] = {
    0, // lower left corner
    NUM_CELLS_X / 2, // middle of the lower edge
    (2 * NUM_CELLS_X) / 3, // another point on the lower edge
    NUM_CELLS_X, // lower right corner
    (NUM_CELLS_X + 1) * (NUM_CELLS_Y / 2), // middle of the left edge
    (NUM_CELLS_X + 1) * (NUM_CELLS_Y / 2) + NUM_CELLS_X / 2, // middle of the grid
    (NUM_CELLS_X + 1) * (NUM_CELLS_Y / 2) + (3 * NUM_CELLS_X) / 2, // another point in the middle of the grid
    (NUM_CELLS_X + 1) * (NUM_CELLS_Y / 2) + NUM_CELLS_X, // middle of the right edge
    (NUM_CELLS_X + 1) * NUM_CELLS_Y, // upper left corner
    (NUM_CELLS_X + 1) * NUM_CELLS_Y + NUM_CELLS_X / 2, // middle of the upper edge
    (NUM_CELLS_X + 1) * NUM_CELLS_Y + (2 * NUM_CELLS_X) / 3, // another point on the upper edge
    (NUM_CELLS_X + 1) * (NUM_CELLS_Y + 1) - 1 // upper right corner
  };
  enum {
    NUM_TEST_VERTICES =
    sizeof(test_vertex_indices) / sizeof(test_vertex_indices[0])};

  // Define the expected neighbours for each test vertex
  int temp_ref_num_neighs[NUM_TEST_VERTICES] =
    {2, 3, 3, 2, 3, 4, 4, 3, 2, 3, 3, 2};
  enum {
    BELOW = - (NUM_CELLS_X + 1),
    LEFT = -1,
    RIGHT = 1,
    ABOVE = NUM_CELLS_X + 1
  };
  yac_int temp_ref_neighs[NUM_TEST_VERTICES][4] = {
    // lower left corner
    {test_vertex_indices[0] + RIGHT,
     test_vertex_indices[0] + ABOVE},
    // middle of the lower edge
    {test_vertex_indices[1] + LEFT,
     test_vertex_indices[1] + RIGHT,
     test_vertex_indices[1] + ABOVE},
    // another point on the lower edge
    {test_vertex_indices[2] + LEFT,
     test_vertex_indices[2] + RIGHT,
     test_vertex_indices[2] + ABOVE},
    // lower right corner
    {test_vertex_indices[3] + LEFT,
     test_vertex_indices[3] + ABOVE},
    // middle of the left edge
    {test_vertex_indices[4] + BELOW,
     test_vertex_indices[4] + RIGHT,
     test_vertex_indices[4] + ABOVE},
    // middle of the grid
    {test_vertex_indices[5] + BELOW,
     test_vertex_indices[5] + LEFT,
     test_vertex_indices[5] + RIGHT,
     test_vertex_indices[5] + ABOVE},
    // another point in the middle of the grid
    {test_vertex_indices[6] + BELOW,
     test_vertex_indices[6] + LEFT,
     test_vertex_indices[6] + RIGHT,
     test_vertex_indices[6] + ABOVE},
    // middle of the right edge
    {test_vertex_indices[7] + BELOW,
     test_vertex_indices[7] + LEFT,
     test_vertex_indices[7] + ABOVE},
    // upper left corner
    {test_vertex_indices[8] + BELOW,
     test_vertex_indices[8] + RIGHT},
    // middle of the upper edge
    {test_vertex_indices[9] + BELOW,
     test_vertex_indices[9] + LEFT,
     test_vertex_indices[9] + RIGHT},
    // another point on the upper edge
    {test_vertex_indices[10] + BELOW,
     test_vertex_indices[10] + LEFT,
     test_vertex_indices[10] + RIGHT},
    // upper right corner
    {test_vertex_indices[11] + BELOW,
     test_vertex_indices[11] + LEFT}
  };

  for (int with_vertex_mask = 0; with_vertex_mask <= 1; ++with_vertex_mask) {

    char const * grid_name = "test_grid";
    struct yac_basic_grid * test_grid, * empty_grid;

    // Only the root process creates the grid, other processes create an
    // empty grid
    if (comm_rank == 0) {
      struct yac_basic_grid_data grid_data =
        utest_generate_basic_grid_data_reg2d(
          coordinates_x, coordinates_y, num_cells,
          local_start, local_count, with_halo);
      memcpy(grid_data.cell_ids, cell_ids, sizeof(cell_ids));
      memcpy(grid_data.vertex_ids, vertex_ids, sizeof(vertex_ids));
      test_grid = yac_basic_grid_new(grid_name, grid_data);
      if (with_vertex_mask) {
        yac_basic_grid_add_mask(
          test_grid, YAC_LOC_CORNER, (int const *)global_vertex_mask,
          (NUM_CELLS_X + 1) * (NUM_CELLS_Y + 1), NULL);
      }
    } else {
      test_grid = yac_basic_grid_empty_new(grid_name);
    }
    empty_grid = yac_basic_grid_empty_new("empty_grid");

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(test_grid, empty_grid, comm);

    // Set up an interp field for vertices
    struct yac_interp_field vertex_field =
      {.location = YAC_LOC_CORNER,
       .coordinates_idx = SIZE_MAX,
       .masks_idx = with_vertex_mask ? 0 : SIZE_MAX};

    // The grid is distributed according to YAC-internal decomposition,
    // so we need to determine which of the test vertices are local to
    // the current process
    size_t local_test_vertices[NUM_TEST_VERTICES];
    size_t num_local_test_vertices = 0;
    struct yac_const_basic_grid_data * dist_basic_grid_data =
      yac_dist_grid_get_basic_grid_data(
        yac_dist_grid_pair_get_dist_grid(grid_pair, grid_name));
    for (size_t i = 0; i < NUM_TEST_VERTICES; ++i) {
      for (size_t j = 0; j < dist_basic_grid_data->count[YAC_LOC_CORNER]; ++j) {
        if (dist_basic_grid_data->ids[YAC_LOC_CORNER][j] ==
            test_vertex_indices[i]) {
          local_test_vertices[num_local_test_vertices++] = j;
          break;
        }
      }
    }

    // Get the neighbours of the local test vertices
    size_t * neigh_vertices;
    int num_neigh_vertices[NUM_TEST_VERTICES];
    yac_dist_grid_pair_get_vertex_neighbours(
      grid_pair, grid_name, local_test_vertices, num_local_test_vertices,
      &neigh_vertices, num_neigh_vertices, vertex_field);

    // Generate reference data for the neighbours of the test vertices
    yac_int ref_neighs[NUM_TEST_VERTICES][4];
    int ref_num_neighs[NUM_TEST_VERTICES];
    for (size_t i = 0; i < NUM_TEST_VERTICES; ++i) {
      ref_num_neighs[i] = 0;
      for (int j = 0; j < temp_ref_num_neighs[i]; ++j) {
        if (!with_vertex_mask ||
            ((int const *)global_vertex_mask)[temp_ref_neighs[i][j]]) {
            ref_neighs[i][ref_num_neighs[i]++] = temp_ref_neighs[i][j];
        }
      }
    }

    // Check the results
    for (size_t i = 0, offset = 0; i < num_local_test_vertices; ++i) {

      // Extract the neighbours returned by yac_dist_grid_pair_get_vertex_neighbours
      size_t vertex_idx = local_test_vertices[i];
      yac_int vertex_id =
        dist_basic_grid_data->ids[YAC_LOC_CORNER][vertex_idx];
      int num_neigh = num_neigh_vertices[i];
      size_t * neighs = neigh_vertices + offset;
      offset += num_neigh;
      yac_int neigh_ids[4];
      for (int j = 0; j < num_neigh; ++j) {
        neigh_ids[j] = dist_basic_grid_data->ids[YAC_LOC_CORNER][neighs[j]];
      }

      // Sort the neighbour ids for easier comparison
      qsort(neigh_ids, num_neigh, sizeof(neigh_ids[0]), utest_int_compare);

      size_t ref_vertex_idx = SIZE_MAX;
      for (size_t j = 0; (j < NUM_TEST_VERTICES) &&
          (ref_vertex_idx == SIZE_MAX); ++j) {
        if (test_vertex_indices[j] == vertex_id) {
          ref_vertex_idx = j;
        }
      }

      if (ref_vertex_idx == SIZE_MAX) {
        PUT_ERR(
          "ERROR in yac_dist_grid_pair_get_vertex_neighbours: "
          "unexpected vertex id");
      } else {
        // Compare the neighbours returned by
        // yac_dist_grid_pair_get_vertex_neighbours with the expected neighbours
        if (num_neigh != ref_num_neighs[ref_vertex_idx]) {
          PUT_ERR(
            "ERROR in yac_dist_grid_pair_get_vertex_neighbours: "
            "wrong number of neighbours");
        } else {
          for (int j = 0; j < num_neigh; ++j) {
            if (neigh_ids[j] != ref_neighs[ref_vertex_idx][j]) {
              PUT_ERR(
                "ERROR in yac_dist_grid_pair_get_vertex_neighbours: "
                "wrong neighbour ids");
            }
          }
        }
      }
    }

    // Clean up
    free(neigh_vertices);
    yac_dist_grid_pair_delete(grid_pair);
    yac_basic_grid_delete(empty_grid);
    yac_basic_grid_delete(test_grid);

  } // with_vertex_mask
}

// The root process defines a regular grid with additional coordinate fields
// for the vertices, which inflate the packed size of each cell. The YAC
// internal decomposition distributes the cells among three processes. The
// root process then searches for all cells of the grid, which requires it to
// receive the cells stored on the other processes. The data received from
// each process stays below INT_MAX bytes (yac_alltoallv_p2p rejects larger
// messages per process pair), while the total exceeds it.
static void utest_large_exchange(MPI_Comm comm) {

  enum {
    NUM_CELLS_LON = 1280,
    NUM_CELLS_LAT = 600,
    NUM_VERTEX_COORDINATE_FIELDS = 64,
  };

  int comm_rank, comm_size;
  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  if (comm_size != 3) {
    PUT_ERR("ERROR: wrong number of processes");
    return;
  }

  size_t const num_cells = (size_t)NUM_CELLS_LON * (size_t)NUM_CELLS_LAT;

  char const * grid_name = "large_grid";
  struct yac_basic_grid * grid;

  if (comm_rank == 0) {

    size_t num_vertices[2] = {NUM_CELLS_LON + 1, NUM_CELLS_LAT + 1};
    int cyclic[2] = {0, 0};
    double * lon_vertices = xmalloc(num_vertices[0] * sizeof(*lon_vertices));
    double * lat_vertices = xmalloc(num_vertices[1] * sizeof(*lat_vertices));
    for (size_t i = 0; i < num_vertices[0]; ++i) {
      lon_vertices[i] = -180.0 + 360.0 * (double)i / (double)NUM_CELLS_LON;
    }
    for (size_t i = 0; i < num_vertices[1]; ++i) {
      lat_vertices[i] = -89.0 + 178.0 * (double)i / (double)NUM_CELLS_LAT;
    }

    grid =
      yac_basic_grid_new(
        grid_name,
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, lon_vertices, lat_vertices));
    free(lon_vertices);
    free(lat_vertices);

    struct yac_basic_grid_data * grid_data =
      yac_basic_grid_get_data(grid);
    for (int i = 0; i < NUM_VERTEX_COORDINATE_FIELDS; ++i) {
      yac_basic_grid_add_coordinates(
        grid, YAC_LOC_CORNER, grid_data->vertex_coordinates,
        grid_data->num_vertices);
    }

  } else {
    grid = yac_basic_grid_empty_new(grid_name);
  }
  struct yac_basic_grid * empty_grid = yac_basic_grid_empty_new("empty_grid");

  struct yac_dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grid, empty_grid, comm);

  // bounding circle that overlaps with all cells
  // (the search requires an angle smaller than PI)
  double const inc_angle = M_PI - 1e-3;
  struct bounding_circle bnd_circle = {
    .base_vector = {1.0, 0.0, 0.0},
    .inc_angle = sin_cos_angle_new(sin(inc_angle), cos(inc_angle)),
    .sq_crd = DBL_MAX};
  size_t count = (comm_rank == 0)?1:0;

  struct yac_interp_field cell_field =
    {.location = YAC_LOC_CELL,
     .coordinates_idx = SIZE_MAX,
     .masks_idx = SIZE_MAX};

  size_t * cells = NULL;
  size_t num_results = 0;
  yac_dist_grid_pair_do_bnd_circle_search(
    grid_pair, grid_name, &bnd_circle, count, &cells, &num_results,
    cell_field);

  if (comm_rank == 0) {

    if (num_results != num_cells) {
      PUT_ERR("wrong number of results");
    } else {

      struct yac_const_basic_grid_data * dist_grid_data =
        yac_dist_grid_get_basic_grid_data(
          yac_dist_grid_pair_get_dist_grid(grid_pair, grid_name));

      // each global cell id is found exactly once and each cell has four
      // vertices
      char * found = xcalloc(num_cells, sizeof(*found));
      for (size_t i = 0; i < num_results; ++i) {
        size_t cell = cells[i];
        yac_int global_id = dist_grid_data->ids[YAC_LOC_CELL][cell];
        if ((global_id < 0) || ((size_t)global_id >= num_cells) ||
            found[global_id]) {
          PUT_ERR("wrong global cell id");
          break;
        }
        found[global_id] = 1;
        if (dist_grid_data->num_vertices_per_cell[cell] != 4) {
          PUT_ERR("wrong number of vertices per cell");
          break;
        }
      }
      free(found);
    }
  }
  free(cells);

  yac_dist_grid_pair_delete(grid_pair);
  yac_basic_grid_delete(empty_grid);
  yac_basic_grid_delete(grid);
}
