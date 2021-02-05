/**
 * @file test_interp_grid_parallel.c
 *
 * @copyright Copyright  (C)  2019 DKRZ, MPI-M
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

#include "tests.h"
#include "test_common.h"
#include "geometry.h"
#include "read_icon_grid.h"
#include "interp_grid.h"
#include "dist_grid_utils.h"
#include "yac_mpi.h"

#if defined(YAC_NETCDF_ENABLED)

#include <mpi.h>
#include <yaxt.h>
#include <netcdf.h>

int main(void) {

  MPI_Init(NULL, NULL);

  xt_initialize(MPI_COMM_WORLD);

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank), MPI_COMM_WORLD);
  yac_mpi_call(MPI_Comm_size(MPI_COMM_WORLD, &comm_size), MPI_COMM_WORLD);

  { // general test using ICON grid files
    char * filenames[] ={"icon_grid_R02B02.nc", "icon_grid_R02B03_G.nc"};
    struct basic_grid_data * grids[2];
    int grid_ids[2] = {2, 3};

    for (int i = 0; i < 2; ++i)
      grids[i] =
        read_icon_grid_information_parallel2(
          filenames[i], MPI_COMM_WORLD, MIN(comm_size, 2));

    struct yac_field_data_set field_data_set[2] =
      {yac_field_data_set_init(), yac_field_data_set_init()};

    struct dist_grid_pair * grid_pair =
      yac_dist_grid_pair_new(
        grids[0], grid_ids[0], field_data_set[0],
        grids[1], grid_ids[1], field_data_set[1], MPI_COMM_WORLD);

    struct interp_field src_fields[] =
      {{.location = CELL, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX}};
    size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
    struct interp_field tgt_field =
      {.location = CELL, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX};

    struct interp_grid * interp_grid =
      yac_interp_grid_new(grid_pair, grid_ids[0], grid_ids[1],
                          num_src_fields, src_fields, tgt_field);

    if (yac_interp_grid_get_num_src_fields(interp_grid) != 1)
      PUT_ERR("error in yac_interp_grid_get_num_src_fields");

    if (yac_interp_grid_get_src_field_location(interp_grid, 0) !=
        src_fields[0].location)
      PUT_ERR("error in yac_interp_grid_get_src_field_location");

    yac_interp_grid_delete(interp_grid);
    yac_dist_grid_pair_delete(grid_pair);

    for (int i = 0; i < 2; ++i) yac_basic_grid_data_delete(grids[i]);
  }

  if (comm_size >= 4) { // test with artificial grids

    // we only need 4 processes
    int do_test = comm_rank < 4;
    MPI_Comm comm;
    yac_mpi_call(
      MPI_Comm_split(MPI_COMM_WORLD, do_test, 0, &comm), MPI_COMM_WORLD);

    if (do_test) {

      int comm_rank, comm_size;
      yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);
      yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

      int is_tgt = comm_rank >= 2;

      double coordinates_x[2][5] = {{0.0,1.0,2.0,3.0,4.0}, {0.5,1.5,2.5,3.5,-1.0}};
      double coordinates_y[2][4] = {{0.0,1.0,2.0,3.0}, {0.5,1.5,2.5,-1.0}};
      size_t num_cells[2][2] = {{4,3},{3,2}};
      size_t local_start[4][2] = {{0,0},{2,0},{0,0},{2,0}};
      size_t local_count[4][2] = {{2,3},{2,3},{2,2},{1,2}};
      int with_halo = 0;
      for (int i = 0; i < 2; ++i){
        for (int j = 0; j < 5; ++j) coordinates_x[i][j] *= YAC_RAD;
        for (int j = 0; j < 4; ++j) coordinates_y[i][j] *= YAC_RAD;
      }

      struct basic_grid_data * grid_data =
        yac_generate_basic_grid_data_reg2d(
          coordinates_x[is_tgt], coordinates_y[is_tgt], num_cells[is_tgt],
          local_start[comm_rank], local_count[comm_rank], with_halo);

      struct yac_field_data_set field_data_set[2] =
        {yac_field_data_set_init(), yac_field_data_set_init()};

      int grid_ids[2] = {0, 1};

      struct dist_grid_pair * grid_pair =
        yac_dist_grid_pair_new(
          grid_data, grid_ids[is_tgt], field_data_set[is_tgt],
          &basic_grid_data_empty, grid_ids[is_tgt^1], field_data_set[is_tgt^1],
          comm);

      struct interp_field src_fields[] =
        {{.location = CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX}};
      size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
      struct interp_field tgt_field =
        {.location = CORNER, .coordinates_idx = SIZE_MAX, .masks_idx = SIZE_MAX};

      struct interp_grid * interp_grid =
        yac_interp_grid_new(grid_pair, grid_ids[0], grid_ids[1],
                            num_src_fields, src_fields, tgt_field);

      // check

      size_t * tgt_indices, count;
      yac_interp_grid_get_tgt_points(interp_grid, &tgt_indices, &count);

      yac_int tgt_global_ids[12];
      yac_interp_grid_get_tgt_global_ids(
        interp_grid, tgt_indices, count, tgt_global_ids);

      double tgt_coordinates[12][3];
      yac_interp_grid_get_tgt_coordinates(
        interp_grid, tgt_indices, count, tgt_coordinates);

      {
        int count_ = (int)count, counts[4], displs[4];
        yac_mpi_call(
          MPI_Allgather(&count_, 1, MPI_INT, counts, 1, MPI_INT, comm), comm);
        for (int i = 0, accu = 0; i < comm_size; accu += counts[i++])
          displs[i] = accu;

        int global_count = 0;
        for (int i = 0; i < comm_size; ++i) global_count += counts[i];
        if (global_count != 12)
          PUT_ERR("error in yac_interp_grid_get_tgt_points");

        yac_int all_tgt_global_ids[12];
        yac_mpi_call(MPI_Gatherv(tgt_global_ids, count, Xt_int_dt,
                                 all_tgt_global_ids, counts, displs, Xt_int_dt,
                                 0, comm), comm);
        double all_tgt_coordinates[12][3];
        for (int i = 0; i < comm_size; ++i) counts[i] *= 3;
        for (int i = 0; i < comm_size; ++i) displs[i] *= 3;
        yac_mpi_call(MPI_Gatherv(tgt_coordinates, 3*count, MPI_DOUBLE,
                                 all_tgt_coordinates, counts, displs, MPI_DOUBLE,
                                 0, comm), comm);

        if (comm_rank == 0) {
          double ref_tgt_coords[12][3];
          for (size_t i = 0, k = 0; i < num_cells[1][1]+1; ++i)
            for (size_t j = 0; j < num_cells[1][0]+1; ++j, ++k)
              LLtoXYZ(
                coordinates_x[1][j], coordinates_y[1][i],
                &(ref_tgt_coords[k][0]));
          for (yac_int i = 0; i < 12; ++i) {
            if ((all_tgt_global_ids[i] >= 12) || (all_tgt_global_ids[i] < 0))
              PUT_ERR("error in yac_interp_grid_get_tgt_points");
            if (get_vector_angle(ref_tgt_coords[all_tgt_global_ids[i]],
                                 all_tgt_coordinates[i]) > yac_angle_tol)
              PUT_ERR("error in yac_interp_grid_get_tgt_points");
          }
        }
      }

      {
        double search_coords[15][3];
        for (size_t i = 0, k = 0; i < num_cells[1][1]+1; ++i)
          for (size_t j = 0; j < num_cells[1][0]+1; ++j, ++k)
            LLtoXYZ(
              coordinates_x[1][j], coordinates_y[1][i], &(search_coords[k][0]));
        LLtoXYZ(4.5*YAC_RAD, 0.5*YAC_RAD, &(search_coords[12][0]));
        LLtoXYZ(4.5*YAC_RAD, 1.5*YAC_RAD, &(search_coords[13][0]));
        LLtoXYZ(4.5*YAC_RAD, 2.5*YAC_RAD, &(search_coords[14][0]));

        // test yac_interp_grid_do_points_search
        size_t src_cells[15];
        yac_interp_grid_do_points_search(
          interp_grid, search_coords, 15, src_cells);

        struct grid_cell cell;
        yac_init_grid_cell(&cell);

        // check search results
        for (size_t i = 0; i < 15; ++i) {

          size_t curr_src_cell = src_cells[i];
          if (curr_src_cell != SIZE_MAX) {
            yac_interp_grid_get_src_cell(interp_grid, curr_src_cell, &cell);
            if (!yac_point_in_cell(search_coords[i], cell))
              PUT_ERR("error in yac_interp_grid_do_points_search");
          }
        }

        yac_free_grid_cell(&cell);
      }

      free(tgt_indices);
      yac_interp_grid_delete(interp_grid);
      yac_dist_grid_pair_delete(grid_pair);
      yac_basic_grid_data_delete(grid_data);
    }

    yac_mpi_call(MPI_Comm_free(&comm), MPI_COMM_WORLD);

  } else {
    PUT_ERR("insufficient number of processes");
  }

  xt_finalize();

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

#else
int main(void) {return EXIT_SKIP_TEST;}
#endif // YAC_NETCDF_ENABLED

