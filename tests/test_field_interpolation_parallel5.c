/**
 * @file test_field_interpolation_parallel5.c
 *
 * @copyright Copyright  (C)  2020 DKRZ, MPI-M
 *
 * @version 1.0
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
#include <unistd.h>
#include <string.h>

#include <mpi.h>

#include "tests.h"

#include "tests.h"
#include "interp_method.h"
#include "interp_method_avg.h"
#include "interp_method_fixed.h"
#include "dist_grid_utils.h"
#include "yac_mpi.h"
#include "field_interpolation.h"
#include "test_common.h"
#include "weight_file_common.h"

int main(int argc, char *argv[]) {

  if (argc != 2) {
    PUT_ERR("wrong number of arguments\n");
    return TEST_EXIT_CODE;
  }

  enum interp_weights_reorder_type reorder_type =
   (strcmp(argv[1], "src") == 0)?MAPPING_ON_SRC:MAPPING_ON_TGT;

  if ((reorder_type != MAPPING_ON_SRC) && strcmp(argv[1], "tgt")) {
    PUT_ERR("invalid argument (has to be either \"src\" or \"tgt\")\n");
    return TEST_EXIT_CODE;
  }

  MPI_Init(NULL, NULL);

  xt_initialize(MPI_COMM_WORLD);

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank), MPI_COMM_WORLD);
  yac_mpi_call(MPI_Comm_size(MPI_COMM_WORLD, &comm_size), MPI_COMM_WORLD);
  MPI_Barrier(MPI_COMM_WORLD);

  if (comm_size != 3) {
    PUT_ERR("ERROR: wrong number of processes");
    xt_finalize();
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  unsigned is_source = comm_rank > 0;
  unsigned is_target = comm_rank < 2;

  /*
   * The source domain is distributed among 2 processes, of which one process has
   * one and the other two subdomains.
   *
   * The global source domain is a 5x4 grid:
   *
   *    24--44--25--45--26--46--27--47--28--48--29
   *    |       |       |       |       |       |
   *    34  15  36  16  38  17  40  18  42  19  43
   *    |       |       |       |       |       |
   *    18--33--19--35--20--37--21--39--22--41--23
   *    |       |       |       |       |       |
   *    23  10  25  11  27  12  29  13  31  14  32
   *    |       |       |       |       |       |
   *    12--22--13--24--14--26--15--28--16--30--17
   *    |       |       |       |       |       |
   *    12  05  14  06  16  07  18  08  20  09  21
   *    |       |       |       |       |       |
   *    06--11--07--13--08--15--09--17--10--19--11
   *    |       |       |       |       |       |
   *    01  00  03  01  05  02  07  03  09  04  10
   *    |       |       |       |       |       |
   *    00--01--01--02--02--04--03--06--04--08--05
   */
  /*
   * The target domain is distributed among 2 processes
   *
   * The global target domain is a 6x3 grid:
   *
   *    21--39--22--40--23--41--24--42--25--43--26--44--27
   *    |       |       |       |       |       |       |
   *    27  12  29  13  31  14  33  15  35  16  37  17  38
   *    |       |       |       |       |       |       |
   *    14--26--15--28--16--30--17--32--18--34--19--36--20
   *    |       |       |       |       |       |       |
   *    14  06  16  07  18  08  20  09  22  10  24  11  25
   *    |       |       |       |       |       |       |
   *    07--13--08--15--09--17--10--19--11--21--12--23--13
   *    |       |       |       |       |       |       |
   *    01  00  03  01  05  02  07  03  09  04  11  05  12
   *    |       |       |       |       |       |       |
   *    00--00--01--02--02--04--03--06--04--08--05--10--06
   */

  int const source_grid_id = 2;
  int const target_grid_id = 1;

  double src_coordinates_x[] = {0,1,2,3,4,5};
  double src_coordinates_y[] = {0,1,2,3,4};
  size_t src_global_num_cells[] = {5,4};
  int src_with_halo = 1;
  size_t src_local_start[2][2] = {{0,0}, {0,2}};
  size_t src_local_count[2] = {5,2};

  for (size_t i = 0; i <= src_global_num_cells[0]; ++i)
    src_coordinates_x[i] *= YAC_RAD;
  for (size_t i = 0; i <= src_global_num_cells[1]; ++i)
    src_coordinates_y[i] *= YAC_RAD;

  struct basic_grid_data * src_grid_data =
    (is_source)?
      yac_generate_basic_grid_data_reg2d(
        src_coordinates_x, src_coordinates_y, src_global_num_cells,
        src_local_start[comm_rank-1], src_local_count, src_with_halo):
      &basic_grid_data_empty;

  double tgt_coordinates_x[] = {0.5,1.5,2.5,3.5,4.5,5.5,6.5};
  double tgt_coordinates_y[] = {0.5,1.5,2.5,3.5};
  size_t tgt_global_num_cells[] = {6,3};
  int tgt_with_halo = 1;
  size_t tgt_local_start[2][2] = {{3,0}, {0,0}};
  size_t tgt_local_count[2] = {3,3};

  for (size_t i = 0; i <= tgt_global_num_cells[0]; ++i)
    tgt_coordinates_x[i] *= YAC_RAD;
  for (size_t i = 0; i <= tgt_global_num_cells[1]; ++i)
    tgt_coordinates_y[i] *= YAC_RAD;

  struct basic_grid_data * tgt_grid_data =
    (is_target)?
      yac_generate_basic_grid_data_reg2d(
        tgt_coordinates_x, tgt_coordinates_y, tgt_global_num_cells,
        tgt_local_start[comm_rank], tgt_local_count, tgt_with_halo):
      &basic_grid_data_empty;

  struct dist_grid_pair * grid_pair =
    yac_dist_grid_pair_new(
      src_grid_data, source_grid_id,
      tgt_grid_data, target_grid_id, MPI_COMM_WORLD);

  { // test interpolation

    struct interp_field src_fields[] =
      {{.location = CORNER, .coordinates = NULL, .mask = NULL}};
    size_t num_src_fields = sizeof(src_fields) / sizeof(src_fields[0]);
    struct interp_field tgt_field =
      {.location = CORNER, .coordinates = NULL, .mask = NULL};

    struct interp_grid * interp_grid =
      yac_interp_grid_new(grid_pair, source_grid_id, target_grid_id,
                          num_src_fields, src_fields, tgt_field);

    struct interp_method * method_stack[] =
      {yac_interp_method_avg_new(AVG, 0),
       yac_interp_method_fixed_new(1337),
       NULL};

    struct interp_weights * weights =
      yac_interp_method_do_search(method_stack, interp_grid);

    yac_interp_method_delete(method_stack);

    struct interpolation * interpolation =
      yac_interp_weights_get_interpolation(weights, reorder_type, 1);
    struct field_interpolation * field_interpolation =
      yac_field_interpolation_new(interpolation, is_source, is_target);
    yac_interpolation_delete(interpolation);

    char const weight_file_out[] = "weight_file_out.nc";
    char const src_grid_name[] = "src_grid";
    char const tgt_grid_name[] = "tgt_grid";
    yac_interp_weights_write_to_file(
      weights, weight_file_out, src_grid_name, tgt_grid_name, -1);

    //---------------------
    // do the interpolation
    //---------------------

    double * source_data_field =
      is_source?
        xmalloc(src_grid_data->num_vertices * sizeof(*source_data_field)):NULL;
    double * source_data_pointset[1] = {source_data_field};  // num_pointset == 1
    double ** source_data_subdomains[1] = {source_data_pointset}; // num_subdomains == 1
    double *** source_data[1] = {source_data_subdomains}; // collection_size == 1

    double * target_data_field =
      is_target?
        xmalloc(tgt_grid_data->num_vertices * sizeof(*target_data_field)):NULL;
    double * target_data_subdomains[1] = {target_data_field}; // num_subdomains == 1
    double ** target_data[1] = {target_data_subdomains}; // collection_size == 1

    if (is_source) {

      // source_data dimensions [collection_idx]
      //                        [subdomain_idx]
      //                        [pointset_idx]
      //                        [local_idx]
      for (size_t i = 0; i < src_grid_data->num_vertices; ++i)
        source_data_field[i] =
          (src_grid_data->core_vertex_mask[i])?
            ((double)(src_grid_data->vertex_ids[i])):(-1.0);
    }

    if (is_target) {

      // target_data dimensions [collection_idx]
      //                        [subdomain_idx]
      //                        [local_idx]
      for (size_t i = 0; i < tgt_grid_data->num_vertices; ++i)
        target_data_field[i] = -1.0;
    }

    yac_exchange_field(
      field_interpolation, source_data, target_data, 1);

    if (is_source) free(source_data_field);

    if (is_target) {

      //----------------------------
      // check interpolation results
      //----------------------------

      double ref_target_data[] = {3.5,4.5,5.5,6.5,7.5,1337,1337,
                                  9.5,10.5,11.5,12.5,13.5,1337,1337,
                                  15.5,16.5,17.5,18.5,19.5,1337,1337,
                                  21.5,22.5,23.5,24.5,25.5,1337,1337};

      for (size_t i = 0; i < tgt_grid_data->num_vertices; ++i) {
        if (tgt_grid_data->core_vertex_mask[i]) {
          if (double_are_unequal(
                target_data[0][0][i],
                ref_target_data[tgt_grid_data->vertex_ids[i]]))
            PUT_ERR("error in interpolated data on target side\n");
        } else {
          if (target_data[0][0][i] != -1.0)
            PUT_ERR("error in interpolated data on target side\n");
        }
      }
      free(target_data_field);
    }

    //--------
    // cleanup
    //--------

    if (is_source) yac_delete_field_interpolation(field_interpolation);
    if (is_target) yac_delete_field_interpolation(field_interpolation);
    yac_interp_weights_delete(weights);
    yac_interp_grid_delete(interp_grid);

    if (comm_rank == 0) unlink(weight_file_out);
  }

  //--------
  // cleanup
  //--------

  yac_dist_grid_pair_delete(grid_pair);
  if (is_source) yac_basic_grid_data_delete(src_grid_data);
  if (is_target) yac_basic_grid_data_delete(tgt_grid_data);

  xt_finalize();
  MPI_Finalize();

  return TEST_EXIT_CODE;
}

