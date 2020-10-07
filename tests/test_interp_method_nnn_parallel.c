/**
 * @file test_interp_method_nnn_parallel.c
 *
 * @copyright Copyright  (C)  2020 DKRZ, MPI-M
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "tests.h"
#include "interp_method.h"
#include "interp_method_nnn.h"
#include "interp_method_fixed.h"
#include "dist_grid_utils.h"
#include "yac_mpi.h"

#if defined(YAC_NETCDF_ENABLED)

#include <mpi.h>
#include <yaxt.h>
#include <netcdf.h>

int const grid_id_src = 1;
int const grid_id_tgt = 2;

static void target_main(MPI_Comm global_comm, MPI_Comm target_comm);
static void source_main(MPI_Comm global_comm, MPI_Comm source_comm);

int main (void) {

  MPI_Init(NULL, NULL);

  xt_initialize(MPI_COMM_WORLD);

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank), MPI_COMM_WORLD);
  yac_mpi_call(MPI_Comm_size(MPI_COMM_WORLD, &comm_size), MPI_COMM_WORLD);
  MPI_Barrier(MPI_COMM_WORLD);

  if (comm_size != 5) {
    PUT_ERR("ERROR: wrong number of processes");
    xt_finalize();
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  int tgt_flag = comm_rank < 1;

  MPI_Comm split_comm;
  yac_mpi_call(
    MPI_Comm_split(
      MPI_COMM_WORLD, tgt_flag, 0, &split_comm), MPI_COMM_WORLD);

  if (tgt_flag) target_main(MPI_COMM_WORLD, split_comm);
  else          source_main(MPI_COMM_WORLD, split_comm);

  yac_mpi_call(MPI_Comm_free(&split_comm), MPI_COMM_WORLD);
  xt_finalize();
  MPI_Finalize();

  return TEST_EXIT_CODE;
}

static void source_main(MPI_Comm global_comm,
                        MPI_Comm source_comm) {

  // 1 and 5 nearest neighbours per target point with fixed value fallback

  // corner and cell ids for a 7 x 7 grid (x == target point position)

  // 56-----57-----58-----59-----60-----61-----62-----63
  //  |     x|     x|     x|     x|     x|     x|     x|
  //  |  42  |  43  |  44  |  45  |  46  |  47  |  48  |
  //  |      |      |      |      |      |      |      |
  // 48-----49-----50-----51-----52-----53-----54-----55
  //  |     x|     x|     x|     x|     x|     x|     x|
  //  |  35  |  36  |  37  |  38  |  39  |  40  |  41  |
  //  |      |      |      |      |      |      |      |
  // 40-----41-----42-----43-----44-----45-----46-----47
  //  |     x|     x|     x|     x|     x|     x|     x|
  //  |  28  |  29  |  30  |  31  |  32  |  33  |  34  |
  //  |      |      |      |      |      |      |      |
  // 32-----33-----34-----35-----36-----37-----38-----39
  //  |     x|     x|     x|     x|     x|     x|     x|
  //  |  21  |  22  |  23  |  24  |  25  |  26  |  27  |
  //  |      |      |      |      |      |      |      |
  // 24-----25-----26-----27-----28-----29-----30-----31
  //  |     x|     x|     x|     x|     x|     x|     x|
  //  |  14  |  15  |  16  |  17  |  18  |  19  |  20  |
  //  |      |      |      |      |      |      |      |
  // 16-----17-----18-----19-----20-----21-----22-----23
  //  |     x|     x|     x|     x|     x|     x|     x|
  //  |  07  |  08  |  09  |  10  |  11  |  12  |  13  |
  //  |      |      |      |      |      |      |      |
  // 08-----09-----10-----11-----12-----13-----14-----15
  //  |     x|     x|     x|     x|     x|     x|     x|
  //  |  00  |  01  |  02  |  03  |  04  |  05  |  06  |
  //  |      |      |      |      |      |      |      |
  // 00-----01-----02-----03-----04-----05-----06-----07
  //
  // the grid is distributed among the processes as follows:
  // (index == process)
  //
  // 3---3---3---3---3---3---3---3
  // | 3 | 3 | 3 | 3 | 3 | 3 | 3 |
  // 3---3---3---3---3---3---3---3
  // | 3 | 3 | 3 | 3 | 3 | 3 | 3 |
  // 3---3---3---1---2---2---3---3
  // | 1 | 1 | 1 | 2 | 2 | 2 | 2 |
  // 1---1---1---2---2---2---2---2
  // | 1 | 1 | 1 | 2 | 2 | 2 | 2 |
  // 1---1---1---1---2---2---2---2
  // | 1 | 1 | 1 | 2 | 2 | 2 | 2 |
  // 1---1---1---0---0---0---2---2
  // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
  // 0---0---0---0---0---0---0---0
  // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
  // 0---0---0---0---0---0---0---0
  //
  // the source mask looks as follows (# == masked point)
  //
  // +---+---+---+---+---+---+---#
  // |   |   |   |   |   |   |   |
  // +---+---+---+---+---+---#---+
  // |   |   |   |   |   |   |   |
  // +---+---+---+---+---#---+---+
  // |   |   |   |   |   |   |   |
  // +---+---+---+---#---+---+---+
  // |   |   |   |   |   |   |   |
  // +---+---+---#---+---+---+---+
  // |   |   |   |   |   |   |   |
  // +---+---#---+---+---+---+---+
  // |   |   |   |   |   |   |   |
  // +---#---+---+---+---+---+---+
  // |   |   |   |   |   |   |   |
  // #---+---+---+---+---+---+---+

  int my_source_rank;
  yac_mpi_call(MPI_Comm_rank(source_comm, &my_source_rank), source_comm);

  double coordinates_x[] = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0};
  double coordinates_y[] = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0};
  size_t const num_cells[2] = {7,7};
  size_t local_start[4][2] = {{0,0},{0,2},{3,2},{0,5}};
  size_t local_count[4][2] = {{7,2},{3,3},{4,3},{7,2}};
  int with_halo = 0;
  int global_corner_mask[8][8] = {
    {0,1,1,1,1,1,1,1},
    {1,0,1,1,1,1,1,1},
    {1,1,0,1,1,1,1,1},
    {1,1,1,0,1,1,1,1},
    {1,1,1,1,0,1,1,1},
    {1,1,1,1,1,0,1,1},
    {1,1,1,1,1,1,0,1},
    {1,1,1,1,1,1,1,0}};
  for (size_t i = 0; i <= num_cells[0]; ++i) coordinates_x[i] *= YAC_RAD;
  for (size_t i = 0; i <= num_cells[1]; ++i) coordinates_y[i] *= YAC_RAD;

  struct basic_grid_data * grid_data =
    yac_generate_basic_grid_data_reg2d(
      coordinates_x, coordinates_y, num_cells,
      local_start[my_source_rank], local_count[my_source_rank], with_halo);

  struct dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grid_data, grid_id_src,
                           &basic_grid_data_empty, grid_id_tgt, MPI_COMM_WORLD);

  int * local_corner_mask =
    xmalloc(grid_data->num_vertices * sizeof(*local_corner_mask));
  for (size_t i = 0; i < grid_data->num_vertices; ++i)
    local_corner_mask[i] =
      ((int*)(&(global_corner_mask[0][0])))[grid_data->vertex_ids[i]];

  struct interp_field src_fields[] =
    {{.location = CORNER, .coordinates = NULL, .mask = local_corner_mask}};
  size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
  struct interp_field tgt_field =
    {.location = CELL, .coordinates = NULL, .mask = NULL};

  struct interp_grid * interp_grid =
    yac_interp_grid_new(grid_pair, grid_id_src, grid_id_tgt,
                        num_src_fields, src_fields, tgt_field);

  struct interp_method * method_stack[2][3] = {
    {yac_interp_method_nnn_new(
       (struct yac_nnn_config){.type = NNN_AVG, .n = 1}),
     yac_interp_method_fixed_new(-1), NULL},
    {yac_interp_method_nnn_new(
       (struct yac_nnn_config){.type = NNN_AVG, .n = 5}),
     yac_interp_method_fixed_new(-1), NULL}};

  struct interp_weights * weights[2] =
    {yac_interp_method_do_search(method_stack[0], interp_grid),
     yac_interp_method_do_search(method_stack[1], interp_grid)};

  yac_interp_method_delete(method_stack[1]);
  yac_interp_method_delete(method_stack[0]);

  enum interp_weights_reorder_type reorder_type[2] =
    {MAPPING_ON_SRC, MAPPING_ON_TGT};

  for (size_t i = 0; i < 2; ++i) {
    for (size_t j = 0; j < 2; ++j) {
      for (size_t collection_size = 1; collection_size < 4;
           collection_size += 2) {

        struct interpolation * interpolation =
          yac_interp_weights_get_interpolation(
            weights[i], reorder_type[j], collection_size);

        // check generated interpolation
        {
          double *** src_data = xmalloc(collection_size * sizeof(*src_data));

          for (size_t collection_idx = 0; collection_idx < collection_size;
               ++collection_idx) {
            // only one field
            src_data[collection_idx] = xmalloc(1 * sizeof(**src_data));
            src_data[collection_idx][0] =
              xmalloc(grid_data->num_vertices * sizeof(***src_data));
            for (size_t i = 0; i < grid_data->num_vertices; ++i)
              src_data[collection_idx][0][i] =
                (double)(grid_data->vertex_ids[i]) +
                (double)(collection_idx * 49);
          }

          yac_interpolation_execute(interpolation, src_data, NULL);

          for (size_t collection_idx = 0; collection_idx < collection_size;
               ++collection_idx) {
            free(src_data[collection_idx][0]);
            free(src_data[collection_idx]);
          }
          free(src_data);
        }

        yac_interpolation_delete(interpolation);
      }
    }
  }

  yac_basic_grid_data_delete(grid_data);
  yac_interp_weights_delete(weights[1]);
  yac_interp_weights_delete(weights[0]);
  yac_interp_grid_delete(interp_grid);
  yac_dist_grid_pair_delete(grid_pair);
  free(local_corner_mask);
}

static void target_main(MPI_Comm global_comm,
                        MPI_Comm target_comm) {

  double coordinates_x[] = {0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0};
  double coordinates_y[] = {0.0,1.0,2.0,3.0,4.0,5.0,6.0,7.0};
  double cell_coordinates_x[] = {0.75,1.75,2.75,3.75,4.75,5.75,6.75};
  double cell_coordinates_y[] = {0.75,1.75,2.75,3.75,4.75,5.75,6.75};
  double cell_coordinates[49][3];
  size_t const num_cells[2] = {7,7};
  size_t local_start[2] = {0,0};
  size_t local_count[2] = {7,7};
  int with_halo = 0;
  for (size_t i = 0; i <= num_cells[0]; ++i) coordinates_x[i] *= YAC_RAD;
  for (size_t i = 0; i <= num_cells[1]; ++i) coordinates_y[i] *= YAC_RAD;
  for (size_t i = 0, k = 0; i < num_cells[1]; ++i)
    for (size_t j = 0; j < num_cells[0]; ++j, ++k)
      LLtoXYZ_deg(
        cell_coordinates_x[j], cell_coordinates_y[i], cell_coordinates[k]);

  struct basic_grid_data * grid_data =
    yac_generate_basic_grid_data_reg2d(
      coordinates_x, coordinates_y, num_cells,
      local_start, local_count, with_halo);

  struct dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(grid_data, grid_id_tgt,
                           &basic_grid_data_empty, grid_id_src, MPI_COMM_WORLD);

  struct interp_field src_fields[] =
    {{.location = CORNER, .coordinates = NULL, .mask = NULL}};
  size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
  struct interp_field tgt_field =
    {.location = CELL,
     .coordinates = (coordinate_pointer)&(cell_coordinates[0][0]),
     .mask = NULL};

  struct interp_grid * interp_grid =
    yac_interp_grid_new(grid_pair, grid_id_src, grid_id_tgt,
                        num_src_fields, src_fields, tgt_field);

  struct interp_method * method_stack[2][2] = {
    {yac_interp_method_nnn_new(
       (struct yac_nnn_config){.type = NNN_AVG, .n = 1}), NULL},
    {yac_interp_method_nnn_new(
       (struct yac_nnn_config){.type = NNN_AVG, .n = 5}), NULL}};

  struct interp_weights * weights[2] =
    {yac_interp_method_do_search(method_stack[0], interp_grid),
     yac_interp_method_do_search(method_stack[1], interp_grid)};

  yac_interp_method_delete(method_stack[1]);
  yac_interp_method_delete(method_stack[0]);

  enum interp_weights_reorder_type reorder_type[2] =
    {MAPPING_ON_SRC, MAPPING_ON_TGT};

  for (size_t i = 0; i < 2; ++i) {
    for (size_t j = 0; j < 2; ++j) {
      for (size_t collection_size = 1; collection_size < 4;
           collection_size += 2) {

        struct interpolation * interpolation =
          yac_interp_weights_get_interpolation(
            weights[i], reorder_type[j], collection_size);

        // check generated interpolation
        {
          double ref_tgt_field[2][49] =
            {{8,10,11,12,13,14,15,
              17,17,19,20,21,22,23,
              25,26,26,28,29,30,31,
              33,34,35,35,37,38,39,
              41,42,43,44,44,46,47,
              49,50,51,52,53,53,55,
              57,58,59,60,61,62,62},
             {(1+8+10+16+17)/5.0,(1+2+10+11+17)/5.0,
              (2+3+10+11+12)/5.0,(3+4+11+12+13)/5.0,
              (4+5+12+13+14)/5.0,(5+6+13+14+15)/5.0,
              (6+7+14+15+23)/5.0,(8+16+17+24+25)/5.0,
              (10+17+19+25+26)/5.0,(10+11+19+20+26)/5.0,
              (11+12+19+20+21)/5.0,(12+13+20+21+22)/5.0,
              (13+14+21+22+23)/5.0,(14+15+22+23+31)/5.0,
              (16+17+24+25+26)/5.0,(17+19+25+26+34)/5.0,
              (19+20+26+28+35)/5.0,(19+20+21+28+29)/5.0,
              (20+21+28+29+30)/5.0,(21+22+29+30+31)/5.0,
              (22+23+30+31+39)/5.0,(24+25+32+33+34)/5.0,
              (25+26+33+34+35)/5.0,(26+28+34+35+43)/5.0,
              (28+29+35+37+44)/5.0,(28+29+30+37+38)/5.0,
              (29+30+37+38+39)/5.0,(30+31+38+39+47)/5.0,
              (32+33+40+41+42)/5.0,(33+34+41+42+43)/5.0,
              (34+35+42+43+44)/5.0,(35+37+43+44+52)/5.0,
              (37+38+44+46+53)/5.0,(37+38+39+46+47)/5.0,
              (38+39+46+47+55)/5.0,(40+41+48+49+50)/5.0,
              (41+42+49+50+51)/5.0,(42+43+50+51+52)/5.0,
              (43+44+51+52+53)/5.0,(44+46+52+53+61)/5.0,
              (46+47+53+55+62)/5.0,(46+47+53+55+62)/5.0,
              (48+49+56+57+58)/5.0,(49+50+57+58+59)/5.0,
              (50+51+58+59+60)/5.0,(51+52+59+60+61)/5.0,
              (52+53+60+61+62)/5.0,(53+55+60+61+62)/5.0,
              (47+53+55+61+62)/5.0}};

          double ** tgt_data = xmalloc(collection_size * sizeof(*tgt_data));
          for (size_t collection_idx = 0; collection_idx < collection_size;
               ++collection_idx)
            tgt_data[collection_idx] =
              xmalloc(grid_data->num_cells * sizeof(**tgt_data));

          yac_interpolation_execute(interpolation, NULL, tgt_data);

          for (size_t collection_idx = 0; collection_idx < collection_size;
               ++collection_idx)
            for (size_t j = 0, offset = collection_idx * 49;
                 j < grid_data->num_cells; ++j)
              if (fabs((ref_tgt_field[i][j] + (double)offset) -
                       tgt_data[collection_idx][j]) > 1e-9)
                PUT_ERR("wrong interpolation result");

          for (size_t collection_idx = 0; collection_idx < collection_size;
               ++collection_idx)
            free(tgt_data[collection_idx]);
          free(tgt_data);
        }

        yac_interpolation_delete(interpolation);
      }
    }
  }

  yac_basic_grid_data_delete(grid_data);
  yac_interp_weights_delete(weights[1]);
  yac_interp_weights_delete(weights[0]);
  yac_interp_grid_delete(interp_grid);
  yac_dist_grid_pair_delete(grid_pair);
}

#else
int main(void) {return EXIT_SKIP_TEST;}
#endif // YAC_NETCDF_ENABLED
