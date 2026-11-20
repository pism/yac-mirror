// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <string.h>

#include "tests.h"
#include "test_common.h"
#include "geometry.h"
#include "interpolation/methods/interp_method.h"
#include "interpolation/methods/interp_method_hcsbb.h"
#include "interpolation/methods/interp_method_config.h"
#include "interpolation/methods/interp_method_fixed.h"
#include "dist_grid_utils.h"
#include "yac_mpi.h"

#include <mpi.h>
#include <yaxt.h>

/** \file test_interp_method_hcsbb_parallel.c
 *  \test
 * A test for the parallel Hybrid cubic spherical Bernstein-Bezier interpolation method.
 */

enum yac_interp_weights_reorder_type reorder_types[] =
  {YAC_MAPPING_ON_SRC, YAC_MAPPING_ON_TGT};
enum {NUM_REORDER_TYPES = sizeof(reorder_types) / sizeof(reorder_types[0])};

static void utest_compute_field_data_XYZ(
  double (*vertices)[3], size_t num_vertices, double * f_v);
static char const * grid_names[2] = {"src_grid", "tgt_grid"};

// all tests are run once for each derivative estimator
static enum yac_interp_hcsbb_deriv_type deriv_estimators[] =
  {YAC_INTERP_HCSBB_DERIV_GAUSS_IDW, YAC_INTERP_HCSBB_DERIV_LSQ};
enum {NUM_DERIV_ESTIMATORS =
        sizeof(deriv_estimators) / sizeof(deriv_estimators[0])};
static enum yac_interp_hcsbb_deriv_type curr_deriv_estimator;

static struct interp_method * hcsbb_new(void) {
  struct yac_interp_method_config * config =
    yac_interp_method_config_default_from_name_new("bernstein_bezier");
  // gauss_idw is the default estimator
  // (the source grids of these tests are small, max_n is set such that the
  //  stencils never exceed the number of source points)
  if (curr_deriv_estimator == YAC_INTERP_HCSBB_DERIV_LSQ) {
    yac_interp_method_config_set_param_int(
      config, "derivative_estimator.lsq.n",
      YAC_INTERP_HCSBB_DERIV_LSQ_N_DEFAULT);
    yac_interp_method_config_set_param_int(
      config, "derivative_estimator.lsq.max_n", 32);
  }
  struct interp_method * method = yac_interp_method_config_generate(config);
  yac_interp_method_config_delete(config);
  return method;
}

int main(void) {

  MPI_Init(NULL, NULL);

  xt_initialize(MPI_COMM_WORLD);

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);
  MPI_Barrier(MPI_COMM_WORLD);

  if (comm_size != 6) {
    PUT_ERR("ERROR: wrong number of processes");
    xt_finalize();
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  MPI_Comm split_comm;
  MPI_Comm_split(MPI_COMM_WORLD, comm_rank < 1, 0, &split_comm);

  int split_comm_rank, split_comm_size;
  MPI_Comm_rank(split_comm, &split_comm_rank);
  MPI_Comm_size(split_comm, &split_comm_size);

  for (int deriv_idx = 0; deriv_idx < NUM_DERIV_ESTIMATORS; ++deriv_idx) {
  curr_deriv_estimator = deriv_estimators[deriv_idx];

  { // parallel interpolation process
    // corner and cell ids for a 7 x 7 grid
    // 56-----57-----58-----59-----60-----61-----62-----63
    //  |      |      |      |      |      |      |      |
    //  |  42  |  43  |  44  |  45  |  46  |  47  |  48  |
    //  |      |      |      |      |      |      |      |
    // 48-----49-----50-----51-----52-----53-----54-----55
    //  |      |      |      |      |      |      |      |
    //  |  35  |  36  |  37  |  38  |  39  |  40  |  41  |
    //  |      |      |      |      |      |      |      |
    // 40-----41-----42-----43-----44-----45-----46-----47
    //  |      |      |      |      |      |      |      |
    //  |  28  |  29  |  30  |  31  |  32  |  33  |  34  |
    //  |      |      |      |      |      |      |      |
    // 32-----33-----34-----35-----36-----37-----38-----39
    //  |      |      |      |      |      |      |      |
    //  |  21  |  22  |  23  |  24  |  25  |  26  |  27  |
    //  |      |      |      |      |      |      |      |
    // 24-----25-----26-----27-----28-----29-----30-----31
    //  |      |      |      |      |      |      |      |
    //  |  14  |  15  |  16  |  17  |  18  |  19  |  20  |
    //  |      |      |      |      |      |      |      |
    // 16-----17-----18-----19-----20-----21-----22-----23
    //  |      |      |      |      |      |      |      |
    //  |  07  |  08  |  09  |  10  |  11  |  12  |  13  |
    //  |      |      |      |      |      |      |      |
    // 08-----09-----10-----11-----12-----13-----14-----15
    //  |      |      |      |      |      |      |      |
    //  |  00  |  01  |  02  |  03  |  04  |  05  |  06  |
    //  |      |      |      |      |      |      |      |
    // 00-----01-----02-----03-----04-----05-----06-----07
    //
    // the grid is distributed among the processes as follows:
    // (index == process)
    //
    // case 1)
    //
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 3---3---3---3---4---4---4---4
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 2---2---2---2---3---3---3---3
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 1---1---1---1---2---2---2---2
    // | 1 | 1 | 1 | 1 | 3 | 3 | 3 |
    // 0---0---0---0---1---1---1---1
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    //
    // case 2)
    //
    // 0---0---1---1---3---3---4---4
    // | 0 | 1 | 1 | 3 | 3 | 4 | 4 |
    // 0---0---1---1---3---3---4---4
    // | 0 | 1 | 1 | 3 | 3 | 4 | 4 |
    // 0---0---1---1---3---3---4---4
    // | 0 | 1 | 1 | 3 | 3 | 4 | 4 |
    // 0---0---1---1---3---3---4---4
    // | 0 | 0 | 1 | 3 | 3 | 4 | 4 |
    // 0---0---1---1---2---2---4---4
    // | 0 | 0 | 1 | 2 | 2 | 4 | 4 |
    // 0---0---0---1---2---2---4---4
    // | 0 | 0 | 1 | 2 | 2 | 4 | 4 |
    // 0---0---0---1---2---2---4---4
    // | 0 | 0 | 1 | 2 | 2 | 4 | 4 |
    // 0---0---0---1---2---2---4---4
    //
    //---------------
    // setup
    //---------------

    enum {NUM_SRC_DECOMP = 2};
    size_t num_points[NUM_SRC_DECOMP][NUM_REORDER_TYPES];
    double * tgt_fields[NUM_SRC_DECOMP][NUM_REORDER_TYPES];
    int is_tgt = split_comm_size == 1;
    for (int case_idx = 0; case_idx < NUM_SRC_DECOMP; ++case_idx) {

      double coordinates_x[NUM_SRC_DECOMP][2][10] =
        {{{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}},
         {{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}}};
      double coordinates_y[NUM_SRC_DECOMP][2][10] =
        {{{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}},
         {{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}}};
      size_t const num_cells[2][2] = {{7,7}, {9,9}};
      size_t local_start[NUM_SRC_DECOMP][2][5][2] =
        {{{{0,0},{0,2},{0,3},{4,2},{0,5}}, {{0,0}}},
         {{{0,0},{1,0},{3,0},{3,3},{5,0}}, {{0,0}}}};
      size_t local_count[NUM_SRC_DECOMP][2][5][2] =
        {{{{7,2},{4,1},{4,2},{3,3},{7,2}}, {{9,9}}},
         {{{2,7},{2,7},{2,3},{2,4},{2,7}}, {{9,9}}}};
      int with_halo = 0;
      for (size_t i = 0; i < 10; ++i) {
        coordinates_x[case_idx][1][i] = 2.5 + 2.0 * ((double)i / 9.0);
        coordinates_y[case_idx][1][i] = 2.5 + 2.0 * ((double)i / 9.0);
      }
      for (size_t i = 0; i <= num_cells[is_tgt][0]; ++i)
        coordinates_x[case_idx][is_tgt][i] *= YAC_RAD;
      for (size_t i = 0; i <= num_cells[is_tgt][1]; ++i)
        coordinates_y[case_idx][is_tgt][i] *= YAC_RAD;

      struct yac_basic_grid_data grid_data =
        utest_generate_basic_grid_data_reg2d(
          coordinates_x[case_idx][is_tgt], coordinates_y[case_idx][is_tgt],
          num_cells[is_tgt], local_start[case_idx][is_tgt][split_comm_rank],
          local_count[case_idx][is_tgt][split_comm_rank], with_halo);

      struct yac_basic_grid * grids[2] =
        {yac_basic_grid_new(grid_names[is_tgt], grid_data),
        yac_basic_grid_empty_new(grid_names[is_tgt^1])};

      struct yac_dist_grid_pair * grid_pair =
        yac_dist_grid_pair_new(grids[0], grids[1], MPI_COMM_WORLD);

      struct yac_interp_field src_fields[] =
        {{.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX}};
      size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
      struct yac_interp_field tgt_field =
        {.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX};

      struct yac_interp_grid * interp_grid =
        yac_interp_grid_new(grid_pair, grid_names[0], grid_names[1],
                            num_src_fields, src_fields, tgt_field);

      struct interp_method * method_stack[] =
        {hcsbb_new(),
        yac_interp_method_fixed_new(-1.0), NULL};

      struct yac_interp_weights * weights =
        yac_interp_method_do_search(method_stack, interp_grid);

      for (size_t i = 0; i < NUM_REORDER_TYPES; ++i) {

        struct yac_interpolation * interpolation =
          yac_interp_weights_get_interpolation(
            weights, reorder_types[i], 1,
            YAC_FRAC_MASK_NO_VALUE, 1.0, 0.0, NULL, 1, 1);

        // check generated interpolation
        {
          double * src_field = NULL;
          double ** src_fields = &src_field;
          double * tgt_field = NULL;
          double * ref_tgt_field = NULL;

          if (is_tgt) {
            tgt_field = xmalloc(grid_data.num_vertices * sizeof(*tgt_field));
            ref_tgt_field =
              xmalloc(grid_data.num_vertices * sizeof(*ref_tgt_field));
            utest_compute_field_data_XYZ(
              grid_data.vertex_coordinates, 100, ref_tgt_field);
            for (size_t i = 0; i < 100; ++i) tgt_field[i] = -1;
            num_points[case_idx][i] = grid_data.num_vertices;
            tgt_fields[case_idx][i] = tgt_field;
          } else {
            src_field = xmalloc(grid_data.num_vertices * sizeof(*src_field));
            utest_compute_field_data_XYZ(
              grid_data.vertex_coordinates, grid_data.num_vertices, src_field);
          }

          yac_interpolation_execute(interpolation, &src_fields, &tgt_field);

          if (is_tgt)
            for (size_t i = 0; i < 100; ++i)
              if (fabs(1.0 - ref_tgt_field[i] / tgt_field[i]) > 1e-2)
                PUT_ERR("wrong interpolation result");

          free(ref_tgt_field);
          free(src_field);
        }

        yac_interpolation_delete(interpolation);
      }

      yac_interp_weights_delete(weights);
      yac_interp_method_delete(method_stack);
      yac_interp_grid_delete(interp_grid);
      yac_dist_grid_pair_delete(grid_pair);
      yac_basic_grid_delete(grids[1]);
      yac_basic_grid_delete(grids[0]);
    }

    if (is_tgt) {
      for (int case_idx = 0; case_idx < NUM_SRC_DECOMP; ++case_idx) {
        for (int reorder_type = 0; reorder_type < NUM_REORDER_TYPES;
            ++reorder_type) {

          if (num_points[0][0] != num_points[case_idx][reorder_type])
            PUT_ERR("error in test setup");
          for (size_t i = 0; i < num_points[0][0]; ++i)
            if (tgt_fields[0][0][i] != tgt_fields[case_idx][reorder_type][i])
              PUT_ERR("interpolation results are not "
                      "decomposition-independant");
        }
      }
      for (int case_idx = 0; case_idx < NUM_SRC_DECOMP; ++case_idx)
        for (int reorder_type = 0; reorder_type < NUM_REORDER_TYPES;
            ++reorder_type) free(tgt_fields[case_idx][reorder_type]);
    }
  }

  { // parallel interpolation process
    // corner and cell ids for a 7 x 7 grid
    // 56-----57-----58-----59-----60-----61-----62-----63
    //  |      |      |      |      |      |      |      |
    //  |  42  |  43  |  44  |  45  |  46  |  47  |  48  |
    //  |      |      |      |      |      |      |      |
    // 48-----49-----50-----51-----52-----53-----54-----55
    //  |      |      |      |      |      |      |      |
    //  |  35  |  36  |  37  |  38  |  39  |  40  |  41  |
    //  |      |      |      |      |      |      |      |
    // 40-----41-----42-----43-----44-----45-----46-----47
    //  |      |      |      |      |      |      |      |
    //  |  28  |  29  |  30  |  31  |  32  |  33  |  34  |
    //  |      |      |      |      |      |      |      |
    // 32-----33-----34-----35-----36-----37-----38-----39
    //  |      |      |      |      |      |      |      |
    //  |  21  |  22  |  23  |  24  |  25  |  26  |  27  |
    //  |      |      |      |      |      |      |      |
    // 24-----25-----26-----27-----28-----29-----30-----31
    //  |      |      |      |      |      |      |      |
    //  |  14  |  15  |  16  |  17  |  18  |  19  |  20  |
    //  |      |      |      |      |      |      |      |
    // 16-----17-----18-----19-----20-----21-----22-----23
    //  |      |      |      |      |      |      |      |
    //  |  07  |  08  |  09  |  10  |  11  |  12  |  13  |
    //  |      |      |      |      |      |      |      |
    // 08-----09-----10-----11-----12-----13-----14-----15
    //  |      |      |      |      |      |      |      |
    //  |  00  |  01  |  02  |  03  |  04  |  05  |  06  |
    //  |      |      |      |      |      |      |      |
    // 00-----01-----02-----03-----04-----05-----06-----07
    //
    // the grid is distributed among the processes as follows:
    // (index == process)
    //
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 3---3---3---3---4---4---4---4
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 2---2---2---2---3---3---3---3
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 1---1---1---1---2---2---2---2
    // | 1 | 1 | 1 | 1 | 3 | 3 | 3 |
    // 0---0---0---0---1---1---1---1
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    //
    //---------------
    // setup
    //---------------

    int is_tgt = split_comm_size == 1;
    double coordinates_x[2][10] = {{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}};
    double coordinates_y[2][10] = {{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}};
    size_t const num_cells[2][2] = {{7,7}, {9,9}};
    size_t local_start[2][5][2] = {{{0,0},{0,2},{0,3},{4,2},{0,5}}, {{0,0}}};
    size_t local_count[2][5][2] = {{{7,2},{4,1},{4,2},{3,3},{7,2}}, {{9,9}}};
    int with_halo = 0;
    for (size_t i = 0; i < 10; ++i) {
      coordinates_x[1][i] = 2.0 + 3.0 * ((double)i / 9.0);
      coordinates_y[1][i] = 2.0 + 3.0 * ((double)i / 9.0);
    }
    for (size_t i = 0; i <= num_cells[is_tgt][0]; ++i)
      coordinates_x[is_tgt][i] *= YAC_RAD;
    for (size_t i = 0; i <= num_cells[is_tgt][1]; ++i)
      coordinates_y[is_tgt][i] *= YAC_RAD;

    struct yac_basic_grid_data grid_data =
      utest_generate_basic_grid_data_reg2d(
        coordinates_x[is_tgt], coordinates_y[is_tgt], num_cells[is_tgt],
        local_start[is_tgt][split_comm_rank],
        local_count[is_tgt][split_comm_rank], with_halo);

    struct yac_basic_grid * grids[2] =
      {yac_basic_grid_new(grid_names[is_tgt], grid_data),
       yac_basic_grid_empty_new(grid_names[is_tgt^1])};

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(grids[0], grids[1], MPI_COMM_WORLD);

    struct yac_interp_field src_fields[] =
      {{.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX}};
    size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
    struct yac_interp_field tgt_field =
      {.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX};

    struct yac_interp_grid * interp_grid =
      yac_interp_grid_new(grid_pair, grid_names[0], grid_names[1],
                          num_src_fields, src_fields, tgt_field);

    struct interp_method * method_stack[] =
      {hcsbb_new(),
       yac_interp_method_fixed_new(-1.0), NULL};

    struct yac_interp_weights * weights =
      yac_interp_method_do_search(method_stack, interp_grid);

    for (size_t i = 0; i < NUM_REORDER_TYPES; ++i) {

      struct yac_interpolation * interpolation =
        yac_interp_weights_get_interpolation(
          weights, reorder_types[i], 1,
          YAC_FRAC_MASK_NO_VALUE, 1.0, 0.0, NULL, 1, 1);

      // check generated interpolation
      {
        double * src_field = NULL;
        double ** src_fields = &src_field;
        double * tgt_field = NULL;
        double * ref_tgt_field = NULL;

        if (is_tgt) {
          tgt_field = xmalloc(grid_data.num_vertices * sizeof(*tgt_field));
          ref_tgt_field =
            xmalloc(grid_data.num_vertices * sizeof(*ref_tgt_field));
          utest_compute_field_data_XYZ(
            grid_data.vertex_coordinates, 100, ref_tgt_field);
          for (size_t i = 0; i < 100; ++i) tgt_field[i] = -1;
        } else {
          src_field = xmalloc(grid_data.num_vertices * sizeof(*src_field));
          utest_compute_field_data_XYZ(
            grid_data.vertex_coordinates, grid_data.num_vertices, src_field);
        }

        yac_interpolation_execute(interpolation, &src_fields, &tgt_field);

        if (is_tgt)
          for (size_t i = 0; i < 100; ++i)
            if (fabs(1.0 - ref_tgt_field[i] / tgt_field[i]) > 1e-2)
              PUT_ERR("wrong interpolation result");

        free(ref_tgt_field);
        free(tgt_field);
        free(src_field);
      }

      yac_interpolation_delete(interpolation);
    }

    yac_interp_weights_delete(weights);
    yac_interp_method_delete(method_stack);
    yac_interp_grid_delete(interp_grid);
    yac_dist_grid_pair_delete(grid_pair);
    yac_basic_grid_delete(grids[1]);
    yac_basic_grid_delete(grids[0]);
  }

  { // parallel interpolation process
    // (source point location is at the cell centers)
    // corner and cell ids for a 7 x 7 grid
    // 56-----57-----58-----59-----60-----61-----62-----63
    //  |      |      |      |      |      |      |      |
    //  |  42  |  43  |  44  |  45  |  46  |  47  |  48  |
    //  |      |      |      |      |      |      |      |
    // 48-----49-----50-----51-----52-----53-----54-----55
    //  |      |      |      |      |      |      |      |
    //  |  35  |  36  |  37  |  38  |  39  |  40  |  41  |
    //  |      |      |      |      |      |      |      |
    // 40-----41-----42-----43-----44-----45-----46-----47
    //  |      |      |      |      |      |      |      |
    //  |  28  |  29  |  30  |  31  |  32  |  33  |  34  |
    //  |      |      |      |      |      |      |      |
    // 32-----33-----34-----35-----36-----37-----38-----39
    //  |      |      |      |      |      |      |      |
    //  |  21  |  22  |  23  |  24  |  25  |  26  |  27  |
    //  |      |      |      |      |      |      |      |
    // 24-----25-----26-----27-----28-----29-----30-----31
    //  |      |      |      |      |      |      |      |
    //  |  14  |  15  |  16  |  17  |  18  |  19  |  20  |
    //  |      |      |      |      |      |      |      |
    // 16-----17-----18-----19-----20-----21-----22-----23
    //  |      |      |      |      |      |      |      |
    //  |  07  |  08  |  09  |  10  |  11  |  12  |  13  |
    //  |      |      |      |      |      |      |      |
    // 08-----09-----10-----11-----12-----13-----14-----15
    //  |      |      |      |      |      |      |      |
    //  |  00  |  01  |  02  |  03  |  04  |  05  |  06  |
    //  |      |      |      |      |      |      |      |
    // 00-----01-----02-----03-----04-----05-----06-----07
    //
    // the grid is distributed among the processes as follows:
    // (index == process)
    //
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 3---3---3---3---4---4---4---4
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 2---2---2---2---3---3---3---3
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 1---1---1---1---2---2---2---2
    // | 1 | 1 | 1 | 1 | 3 | 3 | 3 |
    // 0---0---0---0---1---1---1---1
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    //
    //---------------
    // setup
    //---------------

    int is_tgt = split_comm_size == 1;
    double coordinates_x[2][10] = {{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}};
    double coordinates_y[2][10] = {{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}};
    size_t const num_cells[2][2] = {{7,7}, {9,9}};
    size_t local_start[2][5][2] = {{{0,0},{0,2},{0,3},{4,2},{0,5}}, {{0,0}}};
    size_t local_count[2][5][2] = {{{7,2},{4,1},{4,2},{3,3},{7,2}}, {{9,9}}};
    int with_halo = 0;
    for (size_t i = 0; i < 10; ++i) {
      coordinates_x[1][i] = 2.0 + 3.0 * ((double)i / 9.0);
      coordinates_y[1][i] = 2.0 + 3.0 * ((double)i / 9.0);
    }
    for (size_t i = 0; i <= num_cells[is_tgt][0]; ++i)
      coordinates_x[is_tgt][i] *= YAC_RAD;
    for (size_t i = 0; i <= num_cells[is_tgt][1]; ++i)
      coordinates_y[is_tgt][i] *= YAC_RAD;

    struct yac_basic_grid_data grid_data =
      utest_generate_basic_grid_data_reg2d(
        coordinates_x[is_tgt], coordinates_y[is_tgt], num_cells[is_tgt],
        local_start[is_tgt][split_comm_rank],
        local_count[is_tgt][split_comm_rank], with_halo);

    yac_coordinate_pointer src_point_coordinates = NULL;
    if (!is_tgt) {
      src_point_coordinates =
        xmalloc(grid_data.num_cells * sizeof(*src_point_coordinates));
      for (size_t i = 0; i < grid_data.num_cells; ++i) {
        double * middle_point = src_point_coordinates[i];
        for (size_t k = 0; k < 3; ++k) middle_point[k] = 0.0;
        size_t * curr_vertices =
          grid_data.cell_to_vertex + grid_data.cell_to_vertex_offsets[i];
        size_t curr_num_vertices = grid_data.num_vertices_per_cell[i];
        for (size_t j = 0; j < curr_num_vertices; ++j) {
          double * curr_vertex_coord =
            grid_data.vertex_coordinates[curr_vertices[j]];
          for (size_t k = 0; k < 3; ++k)
            middle_point[k] += curr_vertex_coord[k];
        }
        normalise_vector(middle_point);
      }
    }

    struct yac_basic_grid * grids[2] =
      {yac_basic_grid_new(grid_names[is_tgt], grid_data),
       yac_basic_grid_empty_new(grid_names[is_tgt^1])};
    if (!is_tgt)
      yac_basic_grid_add_coordinates_nocpy(
        grids[0], YAC_LOC_CELL, src_point_coordinates);

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(grids[0], grids[1], MPI_COMM_WORLD);
    struct yac_interp_field src_fields[] =
      {{.location = YAC_LOC_CELL, .coordinates_idx = 0, .masks_idx = SIZE_MAX}};
    size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
    struct yac_interp_field tgt_field =
      {.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX};

    struct yac_interp_grid * interp_grid =
      yac_interp_grid_new(grid_pair, grid_names[0], grid_names[1],
                          num_src_fields, src_fields, tgt_field);

    struct interp_method * method_stack[] =
      {hcsbb_new(),
       yac_interp_method_fixed_new(-1.0), NULL};

    struct yac_interp_weights * weights =
      yac_interp_method_do_search(method_stack, interp_grid);

    for (size_t i = 0; i < NUM_REORDER_TYPES; ++i) {

      struct yac_interpolation * interpolation =
        yac_interp_weights_get_interpolation(
          weights, reorder_types[i], 1,
          YAC_FRAC_MASK_NO_VALUE, 1.0, 0.0, NULL, 1, 1);

      // check generated interpolation
      {
        double * src_field = NULL;
        double ** src_fields = &src_field;
        double * tgt_field = NULL;
        double * ref_tgt_field = NULL;

        if (is_tgt) {
          tgt_field = xmalloc(grid_data.num_vertices * sizeof(*tgt_field));
          ref_tgt_field =
            xmalloc(grid_data.num_vertices * sizeof(*ref_tgt_field));
          utest_compute_field_data_XYZ(
            grid_data.vertex_coordinates, 100, ref_tgt_field);
          for (size_t i = 0; i < 100; ++i) tgt_field[i] = -1;
        } else {
          src_field = xmalloc(grid_data.num_cells * sizeof(*src_field));
          utest_compute_field_data_XYZ(
            src_point_coordinates, grid_data.num_cells, src_field);
        }

        yac_interpolation_execute(interpolation, &src_fields, &tgt_field);

        if (is_tgt)
          for (size_t i = 0; i < 100; ++i)
            if (fabs(1.0 - ref_tgt_field[i] / tgt_field[i]) > 1e-2)
              PUT_ERR("wrong interpolation result");

        free(ref_tgt_field);
        free(tgt_field);
        free(src_field);
      }

      yac_interpolation_delete(interpolation);
    }

    yac_interp_weights_delete(weights);
    yac_interp_method_delete(method_stack);
    yac_interp_grid_delete(interp_grid);
    yac_dist_grid_pair_delete(grid_pair);
    yac_basic_grid_delete(grids[1]);
    yac_basic_grid_delete(grids[0]);
  }

  { // parallel interpolation process
    // (source point location is at the cell centers)
    // (target grid contains cells that are not covered by any source cell)
    // corner and cell ids for a 7 x 7 grid
    // 56-----57-----58-----59-----60-----61-----62-----63
    //  |      |      |      |      |      |      |      |
    //  |  42  |  43  |  44  |  45  |  46  |  47  |  48  |
    //  |      |      |      |      |      |      |      |
    // 48-----49-----50-----51-----52-----53-----54-----55
    //  |      |      |      |      |      |      |      |
    //  |  35  |  36  |  37  |  38  |  39  |  40  |  41  |
    //  |      |      |      |      |      |      |      |
    // 40-----41-----42-----43-----44-----45-----46-----47
    //  |      |      |      |      |      |      |      |
    //  |  28  |  29  |  30  |  31  |  32  |  33  |  34  |
    //  |      |      |      |      |      |      |      |
    // 32-----33-----34-----35-----36-----37-----38-----39
    //  |      |      |      |      |      |      |      |
    //  |  21  |  22  |  23  |  24  |  25  |  26  |  27  |
    //  |      |      |      |      |      |      |      |
    // 24-----25-----26-----27-----28-----29-----30-----31
    //  |      |      |      |      |      |      |      |
    //  |  14  |  15  |  16  |  17  |  18  |  19  |  20  |
    //  |      |      |      |      |      |      |      |
    // 16-----17-----18-----19-----20-----21-----22-----23
    //  |      |      |      |      |      |      |      |
    //  |  07  |  08  |  09  |  10  |  11  |  12  |  13  |
    //  |      |      |      |      |      |      |      |
    // 08-----09-----10-----11-----12-----13-----14-----15
    //  |      |      |      |      |      |      |      |
    //  |  00  |  01  |  02  |  03  |  04  |  05  |  06  |
    //  |      |      |      |      |      |      |      |
    // 00-----01-----02-----03-----04-----05-----06-----07
    //
    // the grid is distributed among the processes as follows:
    // (index == process)
    //
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 3---3---3---3---4---4---4---4
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 2---2---2---2---3---3---3---3
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 1---1---1---1---2---2---2---2
    // | 1 | 1 | 1 | 1 | 3 | 3 | 3 |
    // 0---0---0---0---1---1---1---1
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    //
    //---------------
    // setup
    //---------------

    int is_tgt = split_comm_size == 1;
    double coordinates_x[2][10] = {{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}};
    double coordinates_y[2][10] = {{0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0},{-1.0}};
    size_t const num_cells[2][2] = {{7,7}, {9,9}};
    size_t local_start[2][5][2] = {{{0,0},{0,2},{0,3},{4,2},{0,5}}, {{0,0}}};
    size_t local_count[2][5][2] = {{{7,2},{4,1},{4,2},{3,3},{7,2}}, {{9,9}}};
    int with_halo = 0;
    for (size_t i = 0; i < 10; ++i) {
      coordinates_x[1][i] = 4.0 + 4.0 * ((double)i / 9.0);
      coordinates_y[1][i] = 4.0 + 4.0 * ((double)i / 9.0);
    }
    for (size_t i = 0; i <= num_cells[is_tgt][0]; ++i)
      coordinates_x[is_tgt][i] *= YAC_RAD;
    for (size_t i = 0; i <= num_cells[is_tgt][1]; ++i)
      coordinates_y[is_tgt][i] *= YAC_RAD;

    struct yac_basic_grid_data grid_data =
      utest_generate_basic_grid_data_reg2d(
        coordinates_x[is_tgt], coordinates_y[is_tgt], num_cells[is_tgt],
        local_start[is_tgt][split_comm_rank],
        local_count[is_tgt][split_comm_rank], with_halo);

    yac_coordinate_pointer src_point_coordinates = NULL;
    if (!is_tgt) {
      src_point_coordinates =
        xmalloc(grid_data.num_cells * sizeof(*src_point_coordinates));
      for (size_t i = 0; i < grid_data.num_cells; ++i) {
        double * middle_point = src_point_coordinates[i];
        for (size_t k = 0; k < 3; ++k) middle_point[k] = 0.0;
        size_t * curr_vertices =
          grid_data.cell_to_vertex + grid_data.cell_to_vertex_offsets[i];
        size_t curr_num_vertices = grid_data.num_vertices_per_cell[i];
        for (size_t j = 0; j < curr_num_vertices; ++j) {
          double * curr_vertex_coord =
            grid_data.vertex_coordinates[curr_vertices[j]];
          for (size_t k = 0; k < 3; ++k)
            middle_point[k] += curr_vertex_coord[k];
        }
        normalise_vector(middle_point);
      }
    }

    struct yac_basic_grid * grids[2] =
      {yac_basic_grid_new(grid_names[is_tgt], grid_data),
       yac_basic_grid_empty_new(grid_names[is_tgt^1])};
    if (!is_tgt)
      yac_basic_grid_add_coordinates_nocpy(
        grids[0], YAC_LOC_CELL, src_point_coordinates);

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(grids[0], grids[1], MPI_COMM_WORLD);
    struct yac_interp_field src_fields[] =
      {{.location = YAC_LOC_CELL, .coordinates_idx = 0, .masks_idx = SIZE_MAX}};
    size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
    struct yac_interp_field tgt_field =
      {.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX};

    struct yac_interp_grid * interp_grid =
      yac_interp_grid_new(grid_pair, grid_names[0], grid_names[1],
                          num_src_fields, src_fields, tgt_field);

    struct interp_method * method_stack[] =
      {hcsbb_new(),
       yac_interp_method_fixed_new(-1.0), NULL};

    struct yac_interp_weights * weights =
      yac_interp_method_do_search(method_stack, interp_grid);

    for (size_t i = 0; i < NUM_REORDER_TYPES; ++i) {

      struct yac_interpolation * interpolation =
        yac_interp_weights_get_interpolation(
          weights, reorder_types[i], 1,
          YAC_FRAC_MASK_NO_VALUE, 1.0, 0.0, NULL, 1, 1);

      // check generated interpolation
      {
        double * src_field = NULL;
        double ** src_fields = &src_field;
        double * tgt_field = NULL;
        double * ref_tgt_field = NULL;

        if (is_tgt) {
          int is_outside_src_grid[] = {
            0,0,0,0,0,0,1,1,1,1,
            0,0,0,0,0,0,1,1,1,1,
            0,0,0,0,0,0,1,1,1,1,
            0,0,0,0,0,0,1,1,1,1,
            0,0,0,0,0,0,1,1,1,1,
            0,0,0,0,0,0,1,1,1,1,
            1,1,1,1,1,1,1,1,1,1,
            1,1,1,1,1,1,1,1,1,1,
            1,1,1,1,1,1,1,1,1,1,
            1,1,1,1,1,1,1,1,1,1};
          tgt_field = xmalloc(grid_data.num_vertices * sizeof(*tgt_field));
          ref_tgt_field =
            xmalloc(grid_data.num_vertices * sizeof(*ref_tgt_field));
          utest_compute_field_data_XYZ(
            grid_data.vertex_coordinates, 100, ref_tgt_field);
          for (size_t i = 0; i < grid_data.num_vertices; ++i)
          if (is_outside_src_grid[grid_data.vertex_ids[i]])
              ref_tgt_field[i] = -1.0;
          for (size_t i = 0; i < 100; ++i) tgt_field[i] = -2.0;
        } else {
          src_field = xmalloc(grid_data.num_cells * sizeof(*src_field));
          utest_compute_field_data_XYZ(
            src_point_coordinates, grid_data.num_cells, src_field);
        }

        yac_interpolation_execute(interpolation, &src_fields, &tgt_field);

        if (is_tgt)
          for (size_t i = 0; i < 100; ++i)
            if (fabs(1.0 - ref_tgt_field[i] / tgt_field[i]) > 1e-2)
              PUT_ERR("wrong interpolation result");

        free(ref_tgt_field);
        free(tgt_field);
        free(src_field);
      }

      yac_interpolation_delete(interpolation);
    }

    yac_interp_weights_delete(weights);
    yac_interp_method_delete(method_stack);
    yac_interp_grid_delete(interp_grid);
    yac_dist_grid_pair_delete(grid_pair);
    yac_basic_grid_delete(grids[1]);
    yac_basic_grid_delete(grids[0]);
  }

  { // test in which the source grid goes up to the pole
    // parallel interpolation process
    // corner and cell ids for a 7 x 7 grid
    // 56-----57-----58-----59-----60-----61-----62-----63
    //  |      |      |      |      |      |      |      |
    //  |  42  |  43  |  44  |  45  |  46  |  47  |  48  |
    //  |      |      |      |      |      |      |      |
    // 48-----49-----50-----51-----52-----53-----54-----55
    //  |      |      |      |      |      |      |      |
    //  |  35  |  36  |  37  |  38  |  39  |  40  |  41  |
    //  |      |      |      |      |      |      |      |
    // 40-----41-----42-----43-----44-----45-----46-----47
    //  |      |      |      |      |      |      |      |
    //  |  28  |  29  |  30  |  31  |  32  |  33  |  34  |
    //  |      |      |      |      |      |      |      |
    // 32-----33-----34-----35-----36-----37-----38-----39
    //  |      |      |      |      |      |      |      |
    //  |  21  |  22  |  23  |  24  |  25  |  26  |  27  |
    //  |      |      |      |      |      |      |      |
    // 24-----25-----26-----27-----28-----29-----30-----31
    //  |      |      |      |      |      |      |      |
    //  |  14  |  15  |  16  |  17  |  18  |  19  |  20  |
    //  |      |      |      |      |      |      |      |
    // 16-----17-----18-----19-----20-----21-----22-----23
    //  |      |      |      |      |      |      |      |
    //  |  07  |  08  |  09  |  10  |  11  |  12  |  13  |
    //  |      |      |      |      |      |      |      |
    // 08-----09-----10-----11-----12-----13-----14-----15
    //  |      |      |      |      |      |      |      |
    //  |  00  |  01  |  02  |  03  |  04  |  05  |  06  |
    //  |      |      |      |      |      |      |      |
    // 00-----01-----02-----03-----04-----05-----06-----07
    //
    // the grid is distributed among the processes as follows:
    // (index == process)
    //
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 3---3---3---3---4---4---4---4
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 2---2---2---2---3---3---3---3
    // | 2 | 2 | 2 | 2 | 3 | 3 | 3 |
    // 1---1---1---1---2---2---2---2
    // | 1 | 1 | 1 | 1 | 3 | 3 | 3 |
    // 0---0---0---0---1---1---1---1
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    //
    //---------------
    // setup
    //---------------

    int is_tgt = split_comm_size == 1;
    double coordinates_x[2][10] =
      {{72.00,72.25,72.50,72.75,73.00,73.25,73.5,73.75},{-1.0}};
    double coordinates_y[2][10] =
      {{90.0,89.75,89.50,89.25,89.00,88.75,88.50,88.25},{-1.0}};
    size_t const num_cells[2][2] = {{7,7}, {9,9}};
    size_t local_start[2][5][2] = {{{0,0},{0,2},{0,3},{4,2},{0,5}}, {{0,0}}};
    size_t local_count[2][5][2] = {{{7,2},{4,1},{4,2},{3,3},{7,2}}, {{9,9}}};
    int with_halo = 0;
    for (size_t i = 0; i < 10; ++i) {
      coordinates_x[1][i] = 72.50 + 0.90 * ((double)i / 9.0);
      coordinates_y[1][i] = 89.06 + 0.90 * ((double)i / 9.0);
    }
    for (size_t i = 0; i <= num_cells[is_tgt][0]; ++i)
      coordinates_x[is_tgt][i] *= YAC_RAD;
    for (size_t i = 0; i <= num_cells[is_tgt][1]; ++i)
      coordinates_y[is_tgt][i] *= YAC_RAD;

    struct yac_basic_grid_data grid_data =
      utest_generate_basic_grid_data_reg2d(
        coordinates_x[is_tgt], coordinates_y[is_tgt], num_cells[is_tgt],
        local_start[is_tgt][split_comm_rank],
        local_count[is_tgt][split_comm_rank], with_halo);

    struct yac_basic_grid * grids[2] =
      {yac_basic_grid_new(grid_names[is_tgt], grid_data),
       yac_basic_grid_empty_new(grid_names[is_tgt^1])};

    if (!is_tgt) {

      yac_coordinate_pointer vertex_coordinates =
        xmalloc(grid_data.num_vertices * sizeof(*vertex_coordinates));
      memcpy(
        vertex_coordinates, grid_data.vertex_coordinates,
        grid_data.num_vertices * sizeof(*vertex_coordinates));
      // set x and y coordinate of all pole points to 0.0 in order to
      // reproduce an error that occured in ICON
      for (size_t i = 0; i < grid_data.num_vertices; ++i) {
        if (fabs(1.0 - fabs(vertex_coordinates[i][2])) < 1e-9) {
          vertex_coordinates[i][0] = 0.0;
          vertex_coordinates[i][1] = 0.0;
        }
      }
      yac_basic_grid_add_coordinates_nocpy(
        grids[0], YAC_LOC_CORNER, vertex_coordinates);
    }

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(grids[0], grids[1], MPI_COMM_WORLD);

    struct yac_interp_field src_fields[] =
      {{.location = YAC_LOC_CORNER, .coordinates_idx = 0, .masks_idx = SIZE_MAX}};
    size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
    struct yac_interp_field tgt_field =
      {.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX};

    struct yac_interp_grid * interp_grid =
      yac_interp_grid_new(grid_pair, grid_names[0], grid_names[1],
                          num_src_fields, src_fields, tgt_field);

    struct interp_method * method_stack[] =
      {hcsbb_new(),
       yac_interp_method_fixed_new(-1.0), NULL};

    struct yac_interp_weights * weights =
      yac_interp_method_do_search(method_stack, interp_grid);

    for (size_t i = 0; i < NUM_REORDER_TYPES; ++i) {

      struct yac_interpolation * interpolation =
        yac_interp_weights_get_interpolation(
          weights, reorder_types[i], 1,
          YAC_FRAC_MASK_NO_VALUE, 1.0, 0.0, NULL, 1, 1);

      // check generated interpolation
      {
        double * src_field = NULL;
        double ** src_fields = &src_field;
        double * tgt_field = NULL;
        double * ref_tgt_field = NULL;

        if (is_tgt) {
          tgt_field = xmalloc(grid_data.num_vertices * sizeof(*tgt_field));
          ref_tgt_field =
            xmalloc(grid_data.num_vertices * sizeof(*ref_tgt_field));
          utest_compute_field_data_XYZ(
            grid_data.vertex_coordinates, 100, ref_tgt_field);
          for (size_t i = 0; i < 100; ++i) tgt_field[i] = -1;
        } else {
          src_field = xmalloc(grid_data.num_vertices * sizeof(*src_field));
          utest_compute_field_data_XYZ(
            grid_data.vertex_coordinates, grid_data.num_vertices, src_field);
        }

        yac_interpolation_execute(interpolation, &src_fields, &tgt_field);

        // The source grid is a small lon-lat patch at the pole, its points
        // lie almost on a single meridian. The stencils of the lsq estimator
        // are degenerate for all points, so all target points are passed to
        // the next method in the stack (fixed value -1.0).
        if (is_tgt) {
          if (curr_deriv_estimator == YAC_INTERP_HCSBB_DERIV_LSQ) {
            for (size_t i = 0; i < 100; ++i)
              if (tgt_field[i] != -1.0)
                PUT_ERR("target point was not passed to the next method");
          } else {
            for (size_t i = 0; i < 100; ++i)
              if (fabs(1.0 - ref_tgt_field[i] / tgt_field[i]) > 1e-2)
                PUT_ERR("wrong interpolation result");
          }
        }

        free(ref_tgt_field);
        free(tgt_field);
        free(src_field);
      }

      yac_interpolation_delete(interpolation);
    }

    yac_interp_weights_delete(weights);
    yac_interp_method_delete(method_stack);
    yac_interp_grid_delete(interp_grid);
    yac_dist_grid_pair_delete(grid_pair);
    yac_basic_grid_delete(grids[1]);
    yac_basic_grid_delete(grids[0]);
  }

  // the following test is specific to the gauss_idw estimator (its source
  // grid has fewer points than required by the lsq estimator)
  if (curr_deriv_estimator == YAC_INTERP_HCSBB_DERIV_GAUSS_IDW)
  { // parallel interpolation process
    //
    // A source point that coincides with one of the gauss points of the
    // bounding triangle around the HCSBB_D_NNN nearest source points gets the
    // full weight of that gauss point, because all other source points have
    // a non-zero distance to it.
    //
    // The source grid consists of exactly HCSBB_D_NNN points, so all target
    // points share a single bounding triangle. The last source point sits
    // exactly on one of the gauss points of that triangle (it is the fixed
    // point of "move the point onto the gauss point closest to it").

    enum {NUM_SRC_POINTS = 7};
    double src_coordinates_x[NUM_SRC_POINTS] =
      {13.0, 8.5, 8.4999999999999982, 10.6, 9.3000000000000007, 10.9,
       11.211064122277126};
    double src_coordinates_y[NUM_SRC_POINTS] =
      {20.0, 22.598076211353316, 17.401923788646684, 19.399999999999999,
       20.800000000000001, 20.899999999999999, 20.160148507481018};

    // a Delaunay triangulation of the source points
    enum {NUM_SRC_CELLS = 9};
    int src_num_vertices_per_cell[NUM_SRC_CELLS] =
      {3, 3, 3, 3, 3, 3, 3, 3, 3};
    int src_cell_to_vertex[NUM_SRC_CELLS * 3] =
      {0,3,2, 1,5,0, 6,3,0, 5,6,0, 6,5,3, 4,5,1, 5,4,3, 4,1,2, 3,4,2};

    // target points inside the source cells
    enum {NUM_TGT_POINTS = 4};
    double tgt_coordinates_x[NUM_TGT_POINTS] =
      {10.903688, 10.266667, 11.603688, 9.466667};
    double tgt_coordinates_y[NUM_TGT_POINTS] =
      {20.153383, 20.366667, 19.853383, 19.200641};

    int is_tgt = split_comm_size == 1;

    struct yac_basic_grid_data grid_data =
      is_tgt?
        yac_generate_basic_grid_data_cloud_deg(
          NUM_TGT_POINTS, tgt_coordinates_x, tgt_coordinates_y):
        yac_generate_basic_grid_data_unstruct_deg(
          NUM_SRC_POINTS, NUM_SRC_CELLS, src_num_vertices_per_cell,
          src_coordinates_x, src_coordinates_y, src_cell_to_vertex);

    struct yac_basic_grid * grids[2] =
      {yac_basic_grid_new(grid_names[is_tgt], grid_data),
       yac_basic_grid_empty_new(grid_names[is_tgt^1])};

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(grids[0], grids[1], MPI_COMM_WORLD);

    struct yac_interp_field src_fields[] =
      {{.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX,
        .masks_idx = SIZE_MAX}};
    size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
    struct yac_interp_field tgt_field =
      {.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX,
       .masks_idx = SIZE_MAX};

    struct yac_interp_grid * interp_grid =
      yac_interp_grid_new(grid_pair, grid_names[0], grid_names[1],
                          num_src_fields, src_fields, tgt_field);

    struct interp_method * method_stack[] =
      {hcsbb_new(),
       yac_interp_method_fixed_new(-1.0), NULL};

    struct yac_interp_weights * weights =
      yac_interp_method_do_search(method_stack, interp_grid);

    for (size_t i = 0; i < NUM_REORDER_TYPES; ++i) {

      struct yac_interpolation * interpolation =
        yac_interp_weights_get_interpolation(
          weights, reorder_types[i], 1,
          YAC_FRAC_MASK_NO_VALUE, 1.0, 0.0, NULL, 1, 1);

      // a constant source field has to be reproduced exactly, because the
      // generated weights add up to one
      double * src_field = NULL;
      double ** src_fields_ = &src_field;
      double * tgt_field_data = NULL;

      if (is_tgt) {
        tgt_field_data =
          xmalloc(grid_data.num_vertices * sizeof(*tgt_field_data));
        for (size_t j = 0; j < grid_data.num_vertices; ++j)
          tgt_field_data[j] = -1.0;
      } else {
        src_field = xmalloc(grid_data.num_vertices * sizeof(*src_field));
        for (size_t j = 0; j < grid_data.num_vertices; ++j)
          src_field[j] = 3.0;
      }

      yac_interpolation_execute(interpolation, &src_fields_, &tgt_field_data);

      if (is_tgt)
        for (size_t j = 0; j < grid_data.num_vertices; ++j)
          if (fabs(tgt_field_data[j] - 3.0) > 1e-5)
            PUT_ERR("wrong interpolation result");

      free(tgt_field_data);
      free(src_field);

      yac_interpolation_delete(interpolation);
    }

    yac_interp_weights_delete(weights);
    yac_interp_method_delete(method_stack);
    yac_interp_grid_delete(interp_grid);
    yac_dist_grid_pair_delete(grid_pair);
    yac_basic_grid_delete(grids[1]);
    yac_basic_grid_delete(grids[0]);
  }

  { // test for the continuity of the first derivative (C^1) of the
    // interpolant across the edges of the source triangulation
    //
    // source grid: corners of a 7 x 7 regular grid with a spacing of H deg
    // target points: rows of points crossing the source meridian edges
    //                at lon = c = 3*H and c = 4*H (lon = c + k * delta,
    //                k = -4..4) at two latitudes
    //
    // Underlying math:
    //
    // 1. What is measured
    //    Let phi(s) be the interpolant along a row, s = lon - c. A meridian
    //    is a great circle, so the row crosses the edge in the direction
    //    normal to it. On each side of the edge, phi is the restriction of
    //    a single smooth patch (a cubic Bernstein-Bezier polynomial with
    //    rational blending of c_111) and phi is continuous at s = 0. With
    //    phi_k = phi(k * delta), the one-sided fourth-order differences
    //      d_right = (-25 phi_0 + 48 phi_1 - 36 phi_2 + 16 phi_3 - 3 phi_4)
    //                / (12 delta)
    //      d_left  = ( 25 phi_0 - 48 phi_-1 + 36 phi_-2 - 16 phi_-3
    //                 + 3 phi_-4) / (12 delta)
    //    are exact for polynomials of degree <= 4 in s and satisfy
    //      d_right = phi'(0+) - delta^4 / 5 * phi^(5)(0+) + O(delta^5)
    //      d_left  = phi'(0-) - delta^4 / 5 * phi^(5)(0-) + O(delta^5)
    //    (check with phi = s^5: both formulas give -24 instead of 0).
    //    Therefore
    //      d_left - d_right = (phi'(0-) - phi'(0+)) + O(delta^4),
    //    i.e. the difference converges to the jump of the cross-edge
    //    derivative, which is zero if and only if the interpolant is C^1
    //    at this point. The derivative along the edge is continuous anyway,
    //    because the interpolant is continuous (C^0).
    //
    // 2. Why the jump vanishes with the fix and where it did not before
    //    On the edge (barycentric coordinate b_i = 0) the blending function
    //    selects the coefficient alpha_i of that edge, so the cross-edge
    //    derivative along the edge is a quadratic polynomial in the
    //    barycentric coordinates of the edge. Its difference between the two
    //    triangles is therefore a quadratic, too. It vanishes
    //    a) at the middle of the edge, by construction of alpha_i (both
    //       triangles match the same estimate of the derivative in the same
    //       direction g),
    //    b) at the two vertices, if both triangles derive their edge
    //       coefficients from one gradient per vertex. With the fix,
    //         c_210 = f(v) * (1 + d.v) + D_{d_T} p(v) / 3,
    //       which is the coefficient of the homogeneous cubic extension of a
    //       function with value f(v) and tangential gradient grad_T p(v),
    //       for all edge directions d at v. A quadratic with three zeros is
    //       zero, hence the interpolant is C^1. Without the fix, the radial
    //       part of D_d p(v) used the fitted value p(v) instead of f(v), i.e.
    //       c_210 had the error (p(v) - f(v)) * (d.v), where
    //       d.v = -|d|^2 / 2 differs between the edges at v. The two
    //       triangles then imply different gradients at v and the jump is
    //       a quadratic that is zero only at the middle of the edge.
    //    Consequences for the test setup:
    //    * the error d.v = -|d|^2 / 2 grows with the square of the edge
    //      length => a coarse source grid is used (on the 1 deg grid of the
    //      other tests the old jump is hardly larger than the O(delta^4)
    //      term)
    //    * the rows do not cross the edges at their middle (lat = 2.5*H,
    //      3.5*H, ...), where the old jump was zero, too
    //
    // 3. Why delta must not be too small
    //    yac_interp_weights_add_wsum drops all weights w of a target point
    //    with |w| < 1e-9 * max|w|. Some HCSBB weights scale with b_i^3 (e.g.
    //    B_111 * alpha weights), so close to an edge (b_i < ~5e-3) they cross
    //    this threshold and phi has steps of about eps = 1e-9 * |f|. The
    //    finite differences amplify them by (25+48+36+16+3) / 12 / delta,
    //    i.e. about 10 * eps / delta. With delta = 1e-2 * H all points except
    //    the one on the edge (where these weights are zero) have b_i >= 1e-2.
    //
    // 4. Tolerances
    //    The relative difference |d_left - d_right| / (|d_left| + |d_right|)
    //    is compared with a tolerance per estimator. The tolerances are
    //    about five times the differences measured with the fix (O(delta^4)
    //    term) and at least five times smaller than the differences measured
    //    without it. The lsq fit is more accurate, so its old vertex errors
    //    (p(v) - f(v)) were smaller, as are its differences with the fix.

    double const H = 5.0; // in deg
    double const delta = 1e-2 * H; // in deg
    enum {NUM_ROW_POINTS = 9, NUM_EDGES = 2, NUM_LATS = 2};
    double const edge_lon[NUM_EDGES] = {3.0 * H, 4.0 * H};
    double const lat[NUM_LATS] = {2.3 * H, 4.7 * H};
    double const tol =
      (curr_deriv_estimator == YAC_INTERP_HCSBB_DERIV_LSQ)?2e-7:1e-5;

    int is_tgt = split_comm_size == 1;
    double coordinates_x[2][NUM_EDGES * NUM_ROW_POINTS];
    double coordinates_y[2][NUM_EDGES * NUM_ROW_POINTS];
    for (size_t i = 0; i < 8; ++i)
      coordinates_x[0][i] = H * (double)i, coordinates_y[0][i] = H * (double)i;
    for (size_t i = 0; i < NUM_EDGES; ++i)
      for (size_t k = 0; k < NUM_ROW_POINTS; ++k)
        coordinates_x[1][i * NUM_ROW_POINTS + k] =
          edge_lon[i] + ((double)k - 4.0) * delta;
    for (size_t j = 0; j < NUM_LATS; ++j) coordinates_y[1][j] = lat[j];
    size_t const num_cells[2][2] =
      {{7,7}, {NUM_EDGES * NUM_ROW_POINTS - 1, NUM_LATS - 1}};
    size_t local_start[2][5][2] =
      {{{0,0},{0,2},{0,3},{4,2},{0,5}}, {{0,0}}};
    size_t local_count[2][5][2] =
      {{{7,2},{4,1},{4,2},{3,3},{7,2}},
       {{NUM_EDGES * NUM_ROW_POINTS - 1, NUM_LATS - 1}}};
    int with_halo = 0;
    for (size_t i = 0; i <= num_cells[is_tgt][0]; ++i)
      coordinates_x[is_tgt][i] *= YAC_RAD;
    for (size_t i = 0; i <= num_cells[is_tgt][1]; ++i)
      coordinates_y[is_tgt][i] *= YAC_RAD;

    struct yac_basic_grid_data grid_data =
      utest_generate_basic_grid_data_reg2d(
        coordinates_x[is_tgt], coordinates_y[is_tgt], num_cells[is_tgt],
        local_start[is_tgt][split_comm_rank],
        local_count[is_tgt][split_comm_rank], with_halo);

    struct yac_basic_grid * grids[2] =
      {yac_basic_grid_new(grid_names[is_tgt], grid_data),
       yac_basic_grid_empty_new(grid_names[is_tgt^1])};

    struct yac_dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(grids[0], grids[1], MPI_COMM_WORLD);

    struct yac_interp_field src_fields[] =
      {{.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX,
        .masks_idx = SIZE_MAX}};
    size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
    struct yac_interp_field tgt_field =
      {.location = YAC_LOC_CORNER, .coordinates_idx = SIZE_MAX,
       .masks_idx = SIZE_MAX};

    struct yac_interp_grid * interp_grid =
      yac_interp_grid_new(grid_pair, grid_names[0], grid_names[1],
                          num_src_fields, src_fields, tgt_field);

    struct interp_method * method_stack[] =
      {hcsbb_new(), yac_interp_method_fixed_new(-1.0), NULL};

    struct yac_interp_weights * weights =
      yac_interp_method_do_search(method_stack, interp_grid);

    struct yac_interpolation * interpolation =
      yac_interp_weights_get_interpolation(
        weights, YAC_MAPPING_ON_SRC, 1,
        YAC_FRAC_MASK_NO_VALUE, 1.0, 0.0, NULL, 1, 1);

    double * src_field = NULL;
    double ** src_fields_data = &src_field;
    double * tgt_field_data = NULL;

    if (is_tgt) {
      tgt_field_data =
        xmalloc(grid_data.num_vertices * sizeof(*tgt_field_data));
      for (size_t i = 0; i < grid_data.num_vertices; ++i)
        tgt_field_data[i] = -1.0;
    } else {
      src_field = xmalloc(grid_data.num_vertices * sizeof(*src_field));
      utest_compute_field_data_XYZ(
        grid_data.vertex_coordinates, grid_data.num_vertices, src_field);
    }

    yac_interpolation_execute(
      interpolation, &src_fields_data, &tgt_field_data);

    if (is_tgt) {

      // sort target values by global id
      // (global id = lat_idx * NUM_EDGES * NUM_ROW_POINTS + lon_idx)
      double f[NUM_LATS][NUM_EDGES * NUM_ROW_POINTS];
      for (size_t i = 0; i < grid_data.num_vertices; ++i) {
        size_t id = (size_t)grid_data.vertex_ids[i];
        f[id / (NUM_EDGES * NUM_ROW_POINTS)]
         [id % (NUM_EDGES * NUM_ROW_POINTS)] = tgt_field_data[i];
      }

      for (size_t j = 0; j < NUM_LATS; ++j) {
        for (size_t i = 0; i < NUM_EDGES; ++i) {

          // g[0] is on the edge
          double const * g = f[j] + i * NUM_ROW_POINTS + 4;

          for (int k = -4; k <= 4; ++k)
            if (g[k] == -1.0) PUT_ERR("target point was not interpolated");

          // one-sided fourth-order differences
          double d_left =
            ( 25.0 * g[0] - 48.0 * g[-1] + 36.0 * g[-2] -
              16.0 * g[-3] +  3.0 * g[-4]) / (12.0 * delta);
          double d_right =
            (-25.0 * g[0] + 48.0 * g[ 1] - 36.0 * g[ 2] +
              16.0 * g[ 3] -  3.0 * g[ 4]) / (12.0 * delta);

          if (fabs(d_left - d_right) > tol * (fabs(d_left) + fabs(d_right)))
            PUT_ERR("first derivative of the interpolant is not continuous");
        }
      }
    }

    free(tgt_field_data);
    free(src_field);
    yac_interpolation_delete(interpolation);
    yac_interp_weights_delete(weights);
    yac_interp_method_delete(method_stack);
    yac_interp_grid_delete(interp_grid);
    yac_dist_grid_pair_delete(grid_pair);
    yac_basic_grid_delete(grids[1]);
    yac_basic_grid_delete(grids[0]);
  }

  } // deriv_idx

  MPI_Comm_free(&split_comm);

  xt_finalize();

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

#if defined __INTEL_COMPILER
#pragma intel optimization_level 0
#elif defined _CRAYC
#pragma _CRI noopt
#endif
static void utest_compute_field_data_XYZ(
  double (*vertices)[3], size_t num_vertices, double * f_v) {

  for (size_t i = 0; i < num_vertices; ++i) {

    double x = vertices[i][0];
    double y = vertices[i][1];
    double z = vertices[i][2];

    // f = 1 + x^8 + e^(2y^3) + e^(2x^2) + 10xyz
    f_v[i] = 1.0 + pow(x, 8.0);
    f_v[i] += exp(2.0*y*y*y);
    f_v[i] += exp(2.0*x*x) + 10.0*x*y*z;

    // f = x^3 + 3.0 * x*y^2 + 5 * x*y*z
    // f_v[i] = x*x*x + 3.0*x*y*y + 5.0*x*y*z + 1.0;

    // f_v[i] = 1.0;
  }
}
