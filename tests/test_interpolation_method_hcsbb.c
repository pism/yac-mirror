/**
 * @file test_interpolation_method_hcsbb.c
 *
 * @copyright Copyright  (C)  2018 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "tests.h"

#include "grid.h"
#include "grid_reg2d.h"
#include "grid_unstruct.h"
#include "communicator.h"
#include "communicator_local.h"
#include "domain.h"
#include "global_search.h"
#include "interpolation_method_hcsbb.h"
#include "interpolation_method_fixed.h"
#include "utils.h"

#define TO_POINTER(a) (to_pointer(&a, sizeof(a)))

double const tol = 1e-7;

void check_data_request(struct interpolation_method_data_request * request,
                        struct interpolation_method_data_request* ref_request,
                        unsigned num_points_per_subdomain);

void
delete_interpolation_method_data_request_stack(
   struct interpolation_method_data_request * request,
   unsigned num_points_per_subdomain);

void * to_pointer(void * data, size_t size_data) {

  void * ret_value = malloc(size_data);
  memcpy(ret_value, data, size_data);
  return ret_value;
}

void compute_field_data_XYZ(
  double (*vertices)[3], size_t num_vertices, double * f_v);

void compute_field_data(
  double * coordinates_x, double * coordinates_y,
  size_t num_vertices, double * f_v);

int main(void) {
  { // interpolation on a single process (1 src and 1 tgt)
    // each target point has an exactly matching source point
    // -> trivial interpolation

    //--------------------
    // set up global search
    //--------------------

    // one directional global search with two domains on two processes with one subdomain each

    // comm worlds on both processes
    struct communicator * comm_p1 = yac_local_comm_new();
    struct communicator * comm_p2 = yac_local_comm_new();

    // named comms for the domains on both processes
    struct communicator * comm_named_p1 = yac_named_local_comm_new(comm_p1, "P1");
    struct communicator * comm_named_p2 = yac_named_local_comm_new(comm_p2, "P2");

    // define a domain on P1
    unsigned num_cells[2] = {2,2};
    unsigned cyclic[2] = {0,0};
    double coordinates_x[3] = {-1*YAC_RAD,0,1*YAC_RAD};
    double coordinates_y[3] = {-1*YAC_RAD,0,1*YAC_RAD};

    struct grid * grid_p1 =
      yac_reg2d_grid_new(coordinates_x, coordinates_y, num_cells, cyclic);

    struct subdomain subdomain_p1;

    int global_corner_ids_p1[9] = {0,1,2,3,4,5,6,7,8};
    unsigned corner_is_on_rank_p1[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
    int global_cell_ids_p1[4] = {0,1,2,3};
    unsigned cell_is_on_rank_p1[4] = {-1,-1,-1,-1};
    int global_edge_ids_p1[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
    unsigned edge_is_on_rank_p1[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

    yac_init_subdomain_unstruct(&subdomain_p1, grid_p1, comm_named_p1,
                                global_corner_ids_p1, corner_is_on_rank_p1,
                                global_cell_ids_p1, cell_is_on_rank_p1,
                                global_edge_ids_p1, edge_is_on_rank_p1);

    struct domain l_domain_p1;

    struct subdomain * blocks_p1[1] = {&subdomain_p1};

    yac_init_domain(&l_domain_p1, comm_named_p1, blocks_p1, 1, "domain_p1");

    // define a domain on P2, which matches the one on P1

    struct grid * grid_p2 =
      yac_reg2d_grid_new(coordinates_x, coordinates_y, num_cells, cyclic);

    struct subdomain subdomain_p2;

    int global_corner_ids_p2[9] = {0,1,2,3,4,5,6,7,8};
    unsigned corner_is_on_rank_p2[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
    int global_cell_ids_p2[4] = {0,1,2,3};
    unsigned cell_is_on_rank_p2[4] = {-1,-1,-1,-1};
    int global_edge_ids_p2[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
    unsigned edge_is_on_rank_p2[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

    yac_init_subdomain_unstruct(&subdomain_p2, grid_p2, comm_named_p2,
                                global_corner_ids_p2, corner_is_on_rank_p2,
                                global_cell_ids_p2, cell_is_on_rank_p2,
                                global_edge_ids_p2, edge_is_on_rank_p2);

    struct domain l_domain_p2;

    struct subdomain * blocks_p2[1] = {&subdomain_p2};

    yac_init_domain(&l_domain_p2, comm_named_p2, blocks_p2, 1, "domain_p2");

    // finish domain definition
    yac_enddef_domain(&l_domain_p1);
    yac_enddef_domain(&l_domain_p2);

    // init global search on both processes

    struct global_search * search[2];

    search[0] = yac_global_search_new(&l_domain_p1, "domain_p2", comm_p1,
                                      1,0, "component_p1", "component_p2");
    search[1] = yac_global_search_new(&l_domain_p2, "domain_p1", comm_p2,
                                      0,1, "component_p2", "component_p1");

    // finish initialisation of global search

    yac_enddef_global_search(search[0]);
    yac_enddef_global_search(search[1]);

    // points

    struct points points_p1;

    yac_init_points(&points_p1, grid_p1, CORNER, coordinates_x, coordinates_y);

    // point set

    struct points * points_per_subdomain[1] = {&points_p1};
    struct points ** points_set[1] = {&(points_per_subdomain[0])};

    //----------------------------------------
    // generation of interpolation method
    //----------------------------------------

    struct interpolation_method * method_hcsbb =
      yac_new_interpolation_method_hcsbb(
        search[0], &l_domain_p1, "hcsbb stack", points_set, 1, 0);

    //----------
    // do search
    //----------

    struct interpolation_method * interpolation_method_stack[2] =
       {method_hcsbb, NULL};
    struct interpolation_plan_element * interpolation_plan_element_stack[2] =
       {NULL, NULL};
    int global_ids[9] = {0,1,2,3,4,5,6,7,8};
    unsigned num_points = 9;
    unsigned num_interpolated_points;
    double coordinates_x_tgt[9] = {-1,0,1,-1,0,1,-1,0,1};
    double coordinates_y_tgt[9] = {-1,-1,-1,0,0,0,1,1,1};
    double coordinates_xyz_tgt[9][3];

    for (size_t i = 0; i < 9; ++i)
       LLtoXYZ_deg(coordinates_x_tgt[i],
                   coordinates_y_tgt[i],
                   coordinates_xyz_tgt[i]);

    yac_do_search_interpolation_method(interpolation_method_stack,
       interpolation_plan_element_stack, global_ids, coordinates_xyz_tgt,
       CORNER, num_points, &num_interpolated_points, 0);
    yac_enddef_interpolation_method(interpolation_method_stack);

    //---------------------
    // do the interpolation
    //---------------------

    double input_per_subdomain_raw[1][9] = {{0,1,2,3,4,5,6,7,8}};
    double * input_per_subdomain[1][1] = {{input_per_subdomain_raw[0]}};
    double ** input[1 + 1] = {NULL, input_per_subdomain[0]};
    double output[9];

    yac_execute_interpolation_plan_element(
      interpolation_plan_element_stack, input, output);

    //---------------------------------
    // testing results of interpolation
    //---------------------------------

    struct interpolation_method_data_request data_request_;
    struct interpolation_method_data_request * data_request = &data_request_;

    yac_get_source_exchange_data_interpolation_method(
      interpolation_method_stack, &data_request, 1);

    double ref_output[9] = {0,1,2,3,4,5,6,7,8};

    for (size_t i = 0; i < sizeof(ref_output)/sizeof(ref_output[0]); ++i)
      if (fabs(output[i] - ref_output[i]) > tol)
        PUT_ERR("wrong result output buffer a\n");

    //---------------
    // cleanup
    //---------------

    yac_delete_interpolation_method(method_hcsbb);

    for (size_t i = 0; i < sizeof(interpolation_plan_element_stack) /
                           sizeof(interpolation_plan_element_stack[0]); ++i) {
       yac_free_interpolation_plan_element(interpolation_plan_element_stack[i]);
       free(interpolation_plan_element_stack[i]);
       delete_interpolation_method_data_request_stack(&data_request_, 1);
    }

    yac_global_search_delete(search[0]);
    yac_global_search_delete(search[1]);

    yac_free_domain(&l_domain_p1);
    yac_free_domain(&l_domain_p2);

    yac_free_points(&points_p1);

    yac_delete_grid(grid_p1);
    yac_delete_grid(grid_p2);

    yac_free_communicator(comm_p1);
    yac_free_communicator(comm_p2);

    yac_free_communicator(comm_named_p1);
    yac_free_communicator(comm_named_p2);

    yac_reset_interpolation_method();
  }

#define NUM_SRC 2
  { // parallel interpolation process (2 src and 1 tgt)
    // each target point has an exactly matching source point
    // -> trivial interpolation
    // corner, cell and edge ids for a 4 x 3 grid
    // 15--27--16--28--17--29--18--30--19
    //  |       |       |       |       |
    // 19  08  21  09  23  10  25  11  26
    //  |       |       |       |       |
    // 10--18--11--20--12--22--13--24--14
    //  |       |       |       |       |
    // 10  04  12  05  14  06  16  07  17
    //  |       |       |       |       |
    // 05--09--06--11--07--13--08--15--09
    //  |       |       |       |       |
    // 01  00  03  01  05  02  07  03  08
    //  |       |       |       |       |
    // 00--00--01--02--02--04--03--06--04
    // the domain is distributed among the processes as follows:
    // (index == process)
    //
    // 0--0--0--0--0--1--1--1--1
    // |     |     |     |     |
    // 0  0  0  0  0  1  1  1  1
    // |     |     |     |     |
    // 0--0--0--0--0--1--1--1--1
    // |     |     |     |     |
    // 0  0  0  0  0  1  1  1  1
    // |     |     |     |     |
    // 0--0--0--0--1--1--1--1--1
    // |     |     |     |     |
    // 0  0  0  0  1  1  1  1  1
    // |     |     |     |     |
    // 0--0--0--0--1--1--1--1--1

    //--------------------
    // set up global search
    //--------------------

    // comm worlds on both processes
    struct communicator * comm_src[NUM_SRC];
    struct communicator * comm_tgt = yac_local_comm_new();
    for (size_t i = 0; i < NUM_SRC; ++i) comm_src[i] = yac_local_comm_new();

    // named comms for the domains on both processes
    struct communicator * comm_named_src[NUM_SRC];
    struct communicator * comm_named_tgt =
      yac_named_local_comm_new(comm_tgt, "tgt");
    for (size_t i = 0; i < NUM_SRC; ++i)
      comm_named_src[i] = yac_named_local_comm_new(comm_src[i], "src");

    // define a domain on src
    struct grid * grid_src[NUM_SRC];
    unsigned num_cells_src[2] = {3,3};
    unsigned cyclic[2] = {0,0};
    double coordinates_src_x[NUM_SRC][4] = {{0,1,2,3},{1,2,3,4}};
    double coordinates_src_y[NUM_SRC][4] = {{0,1,2,3},{0,1,2,3}};

    for (size_t i = 0;
         i < sizeof(coordinates_src_x)/sizeof(coordinates_src_x[0][0]); ++i) {
      ((double*)&(coordinates_src_x[0][0]))[i] *= YAC_RAD;
      ((double*)&(coordinates_src_y[0][0]))[i] *= YAC_RAD;
    }

    for (size_t i = 0; i < NUM_SRC; ++i)
      grid_src[i] =
        yac_reg2d_grid_new(
          coordinates_src_x[i], coordinates_src_y[i], num_cells_src, cyclic);

    struct subdomain subdomain_src[NUM_SRC];

    int global_corner_ids_src[NUM_SRC][16] =
      {{0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18},
       {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19}};
    unsigned corner_is_on_rank_src[NUM_SRC][16] =
      {{-1,-1,1,1, -1,-1,1,1, -1,-1,-1,1, -1,-1,-1,1},
       {0,-1,-1,-1, 0,-1,-1,-1, 0,0,-1,-1, 0,0,-1,-1}};
    int global_cell_ids_src[NUM_SRC][9] =
      {{0,1,2, 4,5,6, 8,9,10},{1,2,3, 5,6,7, 9,10,11}};
    unsigned cell_is_on_rank_src[NUM_SRC][9] =
      {{-1,-1,1, -1,-1,1, -1,-1,1}, {0,-1,-1, 0,-1,-1, 0,-1,-1}};
    int global_edge_ids_src[NUM_SRC][24] =
      {{0,1,2,3,4,5,7, 9,10,11,12,13,14,16, 18,19,20,21,22,23,25, 27,28,29},
       {2,3,4,5,6,7,8, 11,12,13,14,15,16,17, 20,21,22,23,24,25,26, 28,29,30}};
    unsigned edge_is_on_rank_src[NUM_SRC][24] =
      {{-1,-1,-1,-1,1,1,1, -1,-1,-1,-1,1,-1,1, -1,-1,-1,-1,1,-1,1, -1,-1,1},
       {0,0,-1,-1,-1,-1,-1, 0,0,-1,0,-1,-1,-1, 0,0,-1,0,-1,-1,-1, 0,-1,-1}};

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_init_subdomain_unstruct(
        &subdomain_src[i], grid_src[i], comm_named_src[i],
        global_corner_ids_src[i], corner_is_on_rank_src[i],
        global_cell_ids_src[i], cell_is_on_rank_src[i],
        global_edge_ids_src[i], edge_is_on_rank_src[i]);

    struct domain domain_src[NUM_SRC];

    struct subdomain * blocks_src[NUM_SRC][1];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      blocks_src[i][0] = &subdomain_src[i];
      yac_init_domain(
        &domain_src[i], comm_named_src[i], blocks_src[i], 1, "domain_src");
    }

    // define a domain on tgt, which matches the one on src

    struct grid * grid_tgt;
    unsigned num_cells_tgt[2] = {4,3};
    unsigned cyclic_tgt[2] = {0,0};
    double coordinates_tgt_x[5] = {0,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD,4*YAC_RAD};
    double coordinates_tgt_y[4] = {0,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};

    grid_tgt =
      yac_reg2d_grid_new(
        coordinates_tgt_x, coordinates_tgt_y, num_cells_tgt, cyclic_tgt);

    struct subdomain subdomain_tgt;

    int global_corner_ids_tgt[20] =
      {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19};
    unsigned corner_is_on_rank_tgt[20] =
      {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, -1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
    int global_cell_ids_tgt[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
    unsigned cell_is_on_rank_tgt[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
    int global_edge_ids_tgt[31] =
      {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,
       17,18,19,20,21,22,23,24,25,26,27,28,29,30};
    unsigned edge_is_on_rank_tgt[31] =
      {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
       -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

    yac_init_subdomain_unstruct(&subdomain_tgt, grid_tgt, comm_named_tgt,
                                global_corner_ids_tgt, corner_is_on_rank_tgt,
                                global_cell_ids_tgt, cell_is_on_rank_tgt,
                                global_edge_ids_tgt, edge_is_on_rank_tgt);

    struct domain domain_tgt;

    struct subdomain * blocks_tgt[1] = {&subdomain_tgt};

    yac_init_domain(&domain_tgt, comm_named_tgt, blocks_tgt, 1, "domain_tgt");

    // finish domain definition
    for (size_t i = 0; i < NUM_SRC; ++i) yac_enddef_domain(&domain_src[i]);
    yac_enddef_domain(&domain_tgt);

    // init global search on both processes

    struct global_search * search[NUM_SRC + 1];

    for (size_t i = 0; i < NUM_SRC; ++i)
      search[i] =
        yac_global_search_new(
          &domain_src[i], "domain_tgt", comm_src[i], 1,0,
          "component_src", "component_tgt");
    search[NUM_SRC] =
      yac_global_search_new(
        &domain_tgt, "domain_src", comm_tgt, 0,1,
        "component_tgt", "component_src");

    // finish initialisation of global search

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_enddef_global_search(search[i]);
    yac_enddef_global_search(search[NUM_SRC]);

    // points

    struct points points_src[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_init_points(&points_src[i], grid_src[i], CORNER,
                      coordinates_src_x[i], coordinates_src_y[i]);

    // point set

    struct points * points_per_subdomain[NUM_SRC][1];
    struct points ** points_set[NUM_SRC][1];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      points_per_subdomain[i][0] = &points_src[i];
      points_set[i][0] = points_per_subdomain[i];
    }

    //----------------------------------------
    // generation of interpolation method
    //----------------------------------------

    struct interpolation_method * method_hcsbb[NUM_SRC];
    struct interpolation_method * method_fixed[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      method_hcsbb[i] =
        yac_new_interpolation_method_hcsbb(
          search[i], &domain_src[i], "hcsbb stack", points_set[i], 1, 0);
      method_fixed[i] = yac_new_interpolation_method_fixed(-10, search[i]);
    }

    //----------
    // do search
    //----------

    struct interpolation_method * interpolation_method_stack[NUM_SRC][3];
    struct interpolation_plan_element * interpolation_plan_element_stack[NUM_SRC][3];
    int global_ids[NUM_SRC][16] =
      {{0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18},
       {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19}};
    unsigned num_points = 16;
    unsigned num_interpolated_points[NUM_SRC][2];
    double coordinates_x_tgt[NUM_SRC][16] =
      {{0,1,2,3, 0,1,2,3, 0,1,2,3, 0,1,2,3},
       {1,2,3,4, 1,2,3,4, 1,2,3,4, 1,2,3,4}};
    double coordinates_y_tgt[NUM_SRC][16] =
      {{0,0,0,0, 1,1,1,1, 2,2,2,2, 3,3,3,3},
       {0,0,0,0, 1,1,1,1, 2,2,2,2, 3,3,3,3}};
    double coordinates_xyz_tgt[NUM_SRC][16][3];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      interpolation_method_stack[i][0] = method_hcsbb[i];
      interpolation_method_stack[i][1] = method_fixed[i];
      interpolation_method_stack[i][2] = NULL;
      for (size_t j = 0; j < 3; ++j)
        interpolation_plan_element_stack[i][j] = NULL;
    }

    for (size_t i = 0; i < NUM_SRC; ++i)
      for (size_t j = 0; j < 16; ++j)
        LLtoXYZ_deg(coordinates_x_tgt[i][j],
                    coordinates_y_tgt[i][j],
                    coordinates_xyz_tgt[i][j]);

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_do_search_interpolation_method(interpolation_method_stack[i],
         interpolation_plan_element_stack[i], global_ids[i],
         coordinates_xyz_tgt[i], CORNER, num_points,
         &(num_interpolated_points[i][0]), 0);
    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_enddef_interpolation_method(interpolation_method_stack[i]);

    //------------------------------------
    // get information on requested points
    //------------------------------------

    struct interpolation_method_data_request data_request_[NUM_SRC];
    struct interpolation_method_data_request * data_request[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i) data_request[i] = &data_request_[i];

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_get_source_exchange_data_interpolation_method(
        interpolation_method_stack[i], &data_request[i], 1);

    //---------------------
    // do the interpolation
    //---------------------

    double input_per_subdomain_raw[NUM_SRC][16] =
      {{0,1,-1,-1,5,6,-1,-1,10,11,12,-1,15,16,17,-1},
       {-1,2,3,4,-1,7,8,9,-1,-1,13,14,-1,-1,18,19}};
    double * input_per_subdomain[NUM_SRC];
    double input_remote_data_raw[NUM_SRC][16];
    double * input_remote_data[NUM_SRC];
    double ** input[NUM_SRC][1 + 1];
    double output[NUM_SRC][16];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      input_per_subdomain[i] = input_per_subdomain_raw[i];
      input_remote_data[i] = input_remote_data_raw[i];
      input[i][0] = &input_remote_data[i];
      input[i][1] = &input_per_subdomain[i];
    }

    // set requested remote data
    for (size_t i = 0; i < NUM_SRC; ++i)
      for (size_t j = 0; j < data_request_[i].num_values; ++j)
        input_remote_data[i][j] = (double)(data_request_[i].global_ids[j]);

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_execute_interpolation_plan_element(
        interpolation_plan_element_stack[i], input[i], output[i]);

    //---------------------------------
    // testing results of interpolation
    //---------------------------------

    unsigned ref_num_interpolated_points[NUM_SRC][2] = {{10, 0},{10,0}};
    int ref_interpolated_global_ids[NUM_SRC][16] =
      {{0,1,5,6,10,11,12,15,16,17},{2,3,4,7,8,9,13,14,18,19}};
    double ref_output[NUM_SRC][16] =
      {{0,1,5,6,10,11,12,15,16,17},{2,3,4,7,8,9,13,14,18,19}};

    for (size_t i = 0; i < NUM_SRC; ++i) {
      for (size_t j = 0, offset = 0; j < 2; ++j) {
        if (ref_num_interpolated_points[i][j] !=
            num_interpolated_points[i][j]) {
          PUT_ERR("wrong num of interpolated points\n");
        } else {
          for (size_t k = 0; k < ref_num_interpolated_points[i][j]; ++k) {
            if (ref_interpolated_global_ids[i][offset + k] !=
                global_ids[i][offset + k])
              PUT_ERR("wrong global ids interpolated by a process\n");
            if (fabs(ref_output[i][offset + k] - output[i][offset + k]) > tol)
              PUT_ERR("wrong result output buffer b\n");
          }
          offset += ref_num_interpolated_points[i][j];
        }
      }
    }

    //---------------
    // cleanup
    //---------------

    for (size_t i = 0; i < NUM_SRC; ++i) {
      yac_delete_interpolation_method(method_hcsbb[i]);
      yac_delete_interpolation_method(method_fixed[i]);
    }

    for (size_t i = 0; i < NUM_SRC; ++i) {
      for (size_t j = 0; j < sizeof(interpolation_plan_element_stack[0]) /
                            sizeof(interpolation_plan_element_stack[0][0]); ++j) {
        yac_free_interpolation_plan_element(
          interpolation_plan_element_stack[i][j]);
        free(interpolation_plan_element_stack[i][j]);
      }
      delete_interpolation_method_data_request_stack(data_request[i], 1);
    }

    for (size_t i = 0; i < NUM_SRC; ++i) {
      yac_global_search_delete(search[i]);
      yac_free_domain(&domain_src[i]);
      yac_free_points(&points_src[i]);
      yac_delete_grid(grid_src[i]);
      yac_free_communicator(comm_src[i]);
      yac_free_communicator(comm_named_src[i]);
    }

    yac_global_search_delete(search[NUM_SRC]);
    yac_free_domain(&domain_tgt);
    yac_delete_grid(grid_tgt);
    yac_free_communicator(comm_tgt);
    yac_free_communicator(comm_named_tgt);

    yac_reset_interpolation_method();
  }
#undef NUM_SRC

#define NUM_SRC 1
  { // interpolation on a single process (1 src and 1 tgt)
    // single target point in the middle of the grid
    //
    //  the source grid looks as follows
    //  (numbers == global cell/vertex indices)
    //
    // 00----01----02----03----04
    //  \ 00 /\ 11 /\ 12 /\ 13 /
    //   \  /  \  /  \  /  \  /
    //    \/ 01 \/ 10 \/ 14 \/
    //    05----06----07----08
    //     \ 02 /\ 09 /\ 15 /
    //      \  /  \  /  \  /
    //       \/ 03 \/ 08 \/
    //       09----10----11
    //        \ 04 /\ 07 /
    //         \  /  \  /
    //          \/ 05 \/
    //          12----13
    //           \ 06 /
    //            \  /
    //             \/
    //             14

    //--------------------
    // set up global search
    //--------------------

    // comm worlds on both processes
    struct communicator * comm_src[NUM_SRC];
    struct communicator * comm_tgt = yac_local_comm_new();
    for (size_t i = 0; i < NUM_SRC; ++i) comm_src[i] = yac_local_comm_new();

    // named comms for the domains on both processes
    struct communicator * comm_named_src[NUM_SRC];
    struct communicator * comm_named_tgt =
      yac_named_local_comm_new(comm_tgt, "tgt");
    for (size_t i = 0; i < NUM_SRC; ++i)
      comm_named_src[i] = yac_named_local_comm_new(comm_src[i], "src");

    // define a domain on src
    struct grid * grid_src[NUM_SRC];
    unsigned num_cells_src[NUM_SRC] = {16};
    unsigned num_vertices_src[NUM_SRC] = {15};
    double coordinates_src_x[NUM_SRC][15] =
      {{-2,-1,0,1,2, -1.5,-0.5,0.5,1.5, -1,0,1, -0.5,0.5, 0}};
    double coordinates_src_y[NUM_SRC][15] =
      {{1.5,1.5,1.5,1.5,1.5, 0.5,0.5,0.5,0.5, -0.5,-0.5,-0.5, -1.5,-1.5, -2.5}};
    unsigned num_vertices_per_cell_src[NUM_SRC][16] =
      {{3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3}};
    int vertices_of_cell_src[NUM_SRC][16][3] =
    {{{0,1,5},{1,5,6},{5,6,9},{6,9,10},{9,10,12},{10,12,13},{12,13,14},
      {10,11,13},{7,10,11},{6,7,10},{2,6,7},{1,2,6},{2,3,7},{3,4,8},{3,7,8},
      {7,8,11}}};
    struct dep_list cell_to_vertex_src[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_set_dependencies(
        &(cell_to_vertex_src[i]), num_cells_src[i],
        TO_POINTER(num_vertices_per_cell_src[i]),
        TO_POINTER(vertices_of_cell_src[i]));

    for (size_t i = 0;
         i < sizeof(coordinates_src_x)/sizeof(coordinates_src_x[0][0]); ++i)
      ((double*)&(coordinates_src_x[0][0]))[i] *= YAC_RAD;
    for (size_t i = 0;
         i < sizeof(coordinates_src_y)/sizeof(coordinates_src_y[0][0]); ++i)
      ((double*)&(coordinates_src_y[0][0]))[i] *= YAC_RAD;

    for (size_t i = 0; i < NUM_SRC; ++i)
      grid_src[i] =
        yac_unstruct_grid_new(coordinates_src_x[i], coordinates_src_y[i],
                              num_vertices_src[i], cell_to_vertex_src[i]);

    struct subdomain subdomain_src[NUM_SRC];

    int global_corner_ids_src[NUM_SRC][15] =
      {{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14}};
    unsigned corner_is_on_rank_src[NUM_SRC][15] =
      {{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};
    int global_cell_ids_src[NUM_SRC][16] =
      {{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}};
    unsigned cell_is_on_rank_src[NUM_SRC][16] =
      {{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_init_subdomain_unstruct(
        &subdomain_src[i], grid_src[i], comm_named_src[i],
        global_corner_ids_src[i], corner_is_on_rank_src[i],
        global_cell_ids_src[i], cell_is_on_rank_src[i], NULL, NULL);

    struct domain domain_src[NUM_SRC];
    struct subdomain * blocks_src[NUM_SRC][1];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      blocks_src[i][0] = &subdomain_src[i];
      yac_init_domain(
        &domain_src[i], comm_named_src[i], blocks_src[i], 1, "domain_src");
    }

    // define a domain on tgt, which matches the one on src

    struct grid * grid_tgt;
    unsigned num_cells_tgt[2] = {1,1};
    unsigned cyclic_tgt[2] = {0,0};
    double coordinates_tgt_x[2] = {-1*YAC_RAD,1*YAC_RAD};
    double coordinates_tgt_y[2] = {-1*YAC_RAD,1*YAC_RAD};

    grid_tgt =
      yac_reg2d_grid_new(
        coordinates_tgt_x, coordinates_tgt_y, num_cells_tgt, cyclic_tgt);

    struct subdomain subdomain_tgt;

    int global_corner_ids_tgt[4] = {0,1,2,3};
    unsigned corner_is_on_rank_tgt[4] = {-1,-1,-1,-1};
    int global_cell_ids_tgt[1] = {0};
    unsigned cell_is_on_rank_tgt[1] = {-1};

    yac_init_subdomain_unstruct(&subdomain_tgt, grid_tgt, comm_named_tgt,
                                global_corner_ids_tgt, corner_is_on_rank_tgt,
                                global_cell_ids_tgt, cell_is_on_rank_tgt,
                                NULL, NULL);

    struct domain domain_tgt;

    struct subdomain * blocks_tgt[1] = {&subdomain_tgt};

    yac_init_domain(&domain_tgt, comm_named_tgt, blocks_tgt, 1, "domain_tgt");

    // finish domain definition
    for (size_t i = 0; i < NUM_SRC; ++i) yac_enddef_domain(&domain_src[i]);
    yac_enddef_domain(&domain_tgt);

    // init global search on both processes

    struct global_search * search[NUM_SRC + 1];

    for (size_t i = 0; i < NUM_SRC; ++i)
      search[i] =
        yac_global_search_new(
          &domain_src[i], "domain_tgt", comm_src[i], 1,0,
          "component_src", "component_tgt");
    search[NUM_SRC] =
      yac_global_search_new(
        &domain_tgt, "domain_src", comm_tgt, 0,1,
        "component_tgt", "component_src");

    // finish initialisation of global search

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_enddef_global_search(search[i]);
    yac_enddef_global_search(search[NUM_SRC]);

    // points

    struct points points_src[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_init_points(&points_src[i], grid_src[i], CORNER,
                      coordinates_src_x[i], coordinates_src_y[i]);

    // point set

    struct points * points_per_subdomain[NUM_SRC][1];
    struct points ** points_set[NUM_SRC][1];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      points_per_subdomain[i][0] = &points_src[i];
      points_set[i][0] = points_per_subdomain[i];
    }

    //----------------------------------------
    // generation of interpolation method
    //----------------------------------------

    struct interpolation_method * method_hcsbb[NUM_SRC];
    struct interpolation_method * method_fixed[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      method_hcsbb[i] =
        yac_new_interpolation_method_hcsbb(
          search[i], &domain_src[i], "hcsbb stack", points_set[i], 1, 0);
      method_fixed[i] = yac_new_interpolation_method_fixed(-10, search[i]);
    }

    //----------
    // do search
    //----------

    struct interpolation_method * interpolation_method_stack[NUM_SRC][3];
    struct interpolation_plan_element * interpolation_plan_element_stack[NUM_SRC][3];
    int global_ids[NUM_SRC][1] = {{0}};
    unsigned num_points = 1;
    unsigned num_interpolated_points[NUM_SRC][2] = {{0,0}};
    double coordinates_xyz_tgt[NUM_SRC+1][1][3];

    for (size_t i = 0; i < NUM_SRC + 1; ++i)
      LLtoXYZ_deg(0.0, 0.0, coordinates_xyz_tgt[i][0]);

    for (size_t i = 0; i < NUM_SRC; ++i) {
      interpolation_method_stack[i][0] = method_hcsbb[i];
      interpolation_method_stack[i][1] = method_fixed[i];
      interpolation_method_stack[i][2] = NULL;
      for (size_t j = 0; j < 3; ++j)
        interpolation_plan_element_stack[i][j] = NULL;
    }

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_do_search_interpolation_method(interpolation_method_stack[i],
         interpolation_plan_element_stack[i], global_ids[i],
         coordinates_xyz_tgt[i], CORNER, num_points,
         &(num_interpolated_points[i][0]), 0);
    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_enddef_interpolation_method(interpolation_method_stack[i]);

    //------------------------------------
    // get information on requested points
    //------------------------------------

    struct interpolation_method_data_request data_request_[NUM_SRC];
    struct interpolation_method_data_request * data_request[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i) data_request[i] = &data_request_[i];

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_get_source_exchange_data_interpolation_method(
        interpolation_method_stack[i], &data_request[i], 1);

    //---------------------
    // do the interpolation
    //---------------------

    double input_per_subdomain_raw[NUM_SRC][15];
    double * input_per_subdomain[NUM_SRC];
    double input_remote_data_raw[NUM_SRC][15];
    double * input_remote_data[NUM_SRC];
    double ** input[NUM_SRC][1 + 1];
    double output[NUM_SRC][1];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      input_per_subdomain[i] = input_per_subdomain_raw[i];
      input_remote_data[i] = input_remote_data_raw[i];
      input[i][0] = &input_remote_data[i];
      input[i][1] = &input_per_subdomain[i];

      compute_field_data(coordinates_src_x[i], coordinates_src_y[i],
                         num_vertices_src[i], input_per_subdomain_raw[i]);
      for (size_t j = 0; j < 15; ++j)
        if (corner_is_on_rank_src[i][j] != -1)
          input_per_subdomain_raw[i][j] = -1.0;
    }

    // set requested remote data
    for (size_t i = 0; i < NUM_SRC; ++i) {
      for (size_t j = 0; j < data_request_[i].num_values; ++j) {
        unsigned rank = data_request_[i].ranks[j];
        int global_id = data_request_[i].global_ids[j];
        for (size_t k = 0; k < num_vertices_src[rank]; ++k) {
          if ((global_corner_ids_src[rank][k] == global_id) &&
              (corner_is_on_rank_src[rank][k] == -1)) {
            input_remote_data[i][j] = input_per_subdomain_raw[rank][k];
            break;
          }
        }
      }
    }

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_execute_interpolation_plan_element(
        interpolation_plan_element_stack[i], input[i], output[i]);

    //---------------------------------
    // testing results of interpolation
    //---------------------------------

    int interp_flag[1];
    double ref_output[1];

    compute_field_data_XYZ(coordinates_xyz_tgt[NUM_SRC], 1, &(ref_output[0]));

    for (size_t i = 0; i < sizeof(interp_flag)/sizeof(interp_flag[0]); ++i)
      interp_flag[i] = 0;

    for (size_t i = 0; i < NUM_SRC; ++i) {
      for (size_t j = 0; j < 2; ++j) {
        for (size_t k = 0; k < num_interpolated_points[i][j]; ++k) {
          int global_id = global_ids[i][k];
          if (interp_flag[global_id])
            PUT_ERR("tgt point interpolated by multiple src procs");
          interp_flag[global_id] = 1;
          double err = fabs(ref_output[global_id] - output[i][k]) /
                       MAX(fabs(ref_output[global_id]), fabs(output[i][k]));
          if (err > 1e-3) PUT_ERR("wrong interpolation result");
        }
      }
    }
    for (size_t i = 0; i < sizeof(interp_flag)/sizeof(interp_flag[0]); ++i)
      if (!interp_flag[i]) PUT_ERR("missing tgt point");

    //---------------
    // cleanup
    //---------------

    for (size_t i = 0; i < NUM_SRC; ++i) {
      yac_delete_interpolation_method(method_hcsbb[i]);
      yac_delete_interpolation_method(method_fixed[i]);
    }

    for (size_t i = 0; i < NUM_SRC; ++i) {
      for (size_t j = 0; j < sizeof(interpolation_plan_element_stack[0]) /
                            sizeof(interpolation_plan_element_stack[0][0]); ++j) {
        yac_free_interpolation_plan_element(
          interpolation_plan_element_stack[i][j]);
        free(interpolation_plan_element_stack[i][j]);
      }
      delete_interpolation_method_data_request_stack(data_request[i], 1);
    }

    for (size_t i = 0; i < NUM_SRC; ++i) {
      yac_global_search_delete(search[i]);
      yac_free_domain(&domain_src[i]);
      yac_free_points(&points_src[i]);
      yac_delete_grid(grid_src[i]);
      yac_free_communicator(comm_src[i]);
      yac_free_communicator(comm_named_src[i]);
    }

    yac_global_search_delete(search[NUM_SRC]);
    yac_free_domain(&domain_tgt);
    yac_delete_grid(grid_tgt);
    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_free_dep_list(&cell_to_vertex_src[i]);
    yac_free_communicator(comm_tgt);
    yac_free_communicator(comm_named_tgt);

    yac_reset_interpolation_method();
  }
#undef NUM_SRC
#define NUM_SRC 5
  { // parallel interpolation process (5 src and 1 tgt)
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
    // the domain is distributed among the processes as follows:
    // (index == process)
    //
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 4---4---4---4---4---4---4---4
    // | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
    // 3---3---3---3---4---4---4---4
    // | 3 | 3 | 3 | 3 | 3 | 3 | 3 |
    // 2---2---2---2---3---3---3---3
    // | 2 | 2 | 2 | 2 | 2 | 2 | 2 |
    // 1---1---1---1---2---2---2---2
    // | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
    // 0---0---0---0---1---1---1---1
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0
    // | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
    // 0---0---0---0---0---0---0---0

    //--------------------
    // set up global search
    //--------------------

    // comm worlds on both processes
    struct communicator * comm_src[NUM_SRC];
    struct communicator * comm_tgt = yac_local_comm_new();
    for (size_t i = 0; i < NUM_SRC; ++i) comm_src[i] = yac_local_comm_new();

    // named comms for the domains on both processes
    struct communicator * comm_named_src[NUM_SRC];
    struct communicator * comm_named_tgt =
      yac_named_local_comm_new(comm_tgt, "tgt");
    for (size_t i = 0; i < NUM_SRC; ++i)
      comm_named_src[i] = yac_named_local_comm_new(comm_src[i], "src");

    // define a domain on src
    struct grid * grid_src[NUM_SRC];
    unsigned num_cells_src[2] = {7,3};
    unsigned cyclic[2] = {0,0};
    double coordinates_src_x[NUM_SRC][8] =
      {{0,1,2,3,4,5,6,7}, {0,1,2,3,4,5,6,7}, {0,1,2,3,4,5,6,7},
       {0,1,2,3,4,5,6,7}, {0,1,2,3,4,5,6,7}};
    double coordinates_src_y[NUM_SRC][4] =
      {{0,1,2,3}, {1,2,3,4}, {2,3,4,5}, {3,4,5,6}, {4,5,6,7}};

    for (size_t i = 0;
         i < sizeof(coordinates_src_x)/sizeof(coordinates_src_x[0][0]); ++i)
      ((double*)&(coordinates_src_x[0][0]))[i] *= YAC_RAD;
    for (size_t i = 0;
         i < sizeof(coordinates_src_y)/sizeof(coordinates_src_y[0][0]); ++i)
      ((double*)&(coordinates_src_y[0][0]))[i] *= YAC_RAD;

    for (size_t i = 0; i < NUM_SRC; ++i)
      grid_src[i] =
        yac_reg2d_grid_new(
          coordinates_src_x[i], coordinates_src_y[i], num_cells_src, cyclic);

    struct subdomain subdomain_src[NUM_SRC];

    unsigned corner_owner[64] = {0, 0, 0, 0, 0, 0, 0, 0,
                                 0, 0, 0, 0, 0, 0, 0, 0,
                                 0, 0, 0, 0, 1, 1, 1, 1,
                                 1, 1, 1, 1, 2, 2, 2, 2,
                                 2, 2, 2, 2, 3, 3, 3, 3,
                                 3, 3, 3, 3, 4, 4, 4, 4,
                                 4, 4, 4, 4, 4, 4, 4, 4,
                                 4, 4, 4, 4, 4, 4, 4, 4};
    unsigned cell_owner[49] = {0, 0, 0, 0, 0, 0, 0,
                               0, 0, 0, 0, 0, 0, 0,
                               1, 1, 1, 1, 1, 1, 1,
                               2, 2, 2, 2, 2, 2, 2,
                               3, 3, 3, 3, 3, 3, 3,
                               4, 4, 4, 4, 4, 4, 4,
                               4, 4, 4, 4, 4, 4, 4};

    int global_corner_ids_src[NUM_SRC][32];
    unsigned corner_is_on_rank_src[NUM_SRC][32];
    int global_cell_ids_src[NUM_SRC][21];
    unsigned cell_is_on_rank_src[NUM_SRC][21];

    for (size_t i = 0; i < NUM_SRC; ++i) {

      for (size_t j = 0; j < 32; ++j) {
        int global_id = i * 8 + j;
        unsigned owner = corner_owner[global_id];
        global_corner_ids_src[i][j] = global_id;
        corner_is_on_rank_src[i][j] = (owner == i)?-1:owner;
      }
      for (size_t j = 0; j < 21; ++j) {
        int global_id = i * 7 + j;
        unsigned owner = cell_owner[global_id];
        global_cell_ids_src[i][j] = global_id;
        cell_is_on_rank_src[i][j] = (owner == i)?-1:owner;
      }
    }

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_init_subdomain_unstruct(
        &subdomain_src[i], grid_src[i], comm_named_src[i],
        global_corner_ids_src[i], corner_is_on_rank_src[i],
        global_cell_ids_src[i], cell_is_on_rank_src[i], NULL, NULL);

    struct domain domain_src[NUM_SRC];
    struct subdomain * blocks_src[NUM_SRC][1];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      blocks_src[i][0] = &subdomain_src[i];
      yac_init_domain(
        &domain_src[i], comm_named_src[i], blocks_src[i], 1, "domain_src");
    }

    // define a domain on tgt, which matches the one on src

    struct grid * grid_tgt;
    unsigned num_cells_tgt[2] = {9,9};
    unsigned cyclic_tgt[2] = {0,0};
    double coordinates_tgt_x[10];
    double coordinates_tgt_y[10];

    for (size_t i = 0; i < 10; ++i) {

      coordinates_tgt_x[i] = (2.5 + 2.0 * ((double)i / 9.0)) * YAC_RAD;
      coordinates_tgt_y[i] = (2.5 + 2.0 * ((double)i / 9.0)) * YAC_RAD;
    }

    grid_tgt =
      yac_reg2d_grid_new(
        coordinates_tgt_x, coordinates_tgt_y, num_cells_tgt, cyclic_tgt);

    struct subdomain subdomain_tgt;

    int global_corner_ids_tgt[100];
    unsigned corner_is_on_rank_tgt[100];
    int global_cell_ids_tgt[81];
    unsigned cell_is_on_rank_tgt[81];

    for (size_t i = 0; i < 100; ++i) {
      global_corner_ids_tgt[i] = i;
      corner_is_on_rank_tgt[i] = -1;
    }
    for (size_t i = 0; i < 81; ++i) {
      global_cell_ids_tgt[i] = i;
      cell_is_on_rank_tgt[i] = -1;
    }

    yac_init_subdomain_unstruct(&subdomain_tgt, grid_tgt, comm_named_tgt,
                                global_corner_ids_tgt, corner_is_on_rank_tgt,
                                global_cell_ids_tgt, cell_is_on_rank_tgt,
                                NULL, NULL);

    struct domain domain_tgt;

    struct subdomain * blocks_tgt[1] = {&subdomain_tgt};

    yac_init_domain(&domain_tgt, comm_named_tgt, blocks_tgt, 1, "domain_tgt");

    // finish domain definition
    for (size_t i = 0; i < NUM_SRC; ++i) yac_enddef_domain(&domain_src[i]);
    yac_enddef_domain(&domain_tgt);

    // init global search on both processes

    struct global_search * search[NUM_SRC + 1];

    for (size_t i = 0; i < NUM_SRC; ++i)
      search[i] =
        yac_global_search_new(
          &domain_src[i], "domain_tgt", comm_src[i], 1,0,
          "component_src", "component_tgt");
    search[NUM_SRC] =
      yac_global_search_new(
        &domain_tgt, "domain_src", comm_tgt, 0,1,
        "component_tgt", "component_src");

    // finish initialisation of global search

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_enddef_global_search(search[i]);
    yac_enddef_global_search(search[NUM_SRC]);

    // points

    struct points points_src[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_init_points(&points_src[i], grid_src[i], CORNER,
                      coordinates_src_x[i], coordinates_src_y[i]);

    // point set

    struct points * points_per_subdomain[NUM_SRC][1];
    struct points ** points_set[NUM_SRC][1];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      points_per_subdomain[i][0] = &points_src[i];
      points_set[i][0] = points_per_subdomain[i];
    }

    //----------------------------------------
    // generation of interpolation method
    //----------------------------------------

    struct interpolation_method * method_hcsbb[NUM_SRC];
    struct interpolation_method * method_fixed[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      method_hcsbb[i] =
        yac_new_interpolation_method_hcsbb(
          search[i], &domain_src[i], "hcsbb stack", points_set[i], 1, 0);
      method_fixed[i] = yac_new_interpolation_method_fixed(-10, search[i]);
    }

    //----------
    // do search
    //----------

    struct interpolation_method * interpolation_method_stack[NUM_SRC][3];
    struct interpolation_plan_element * interpolation_plan_element_stack[NUM_SRC][3];
    int global_ids[NUM_SRC][100];
    unsigned num_points = 100;
    unsigned num_interpolated_points[NUM_SRC][2];
    double coordinates_xyz_tgt[NUM_SRC+1][100][3];

    for (size_t i = 0; i < NUM_SRC; ++i)
      for (size_t j = 0; j < 100; ++j) global_ids[i][j] = j;
    for (size_t i = 0; i < NUM_SRC+1; ++i)
      for (size_t j = 0; j < 10; ++j)
        for (size_t k = 0; k < 10; ++k)
          LLtoXYZ(coordinates_tgt_x[k],
                  coordinates_tgt_y[j],
                  coordinates_xyz_tgt[i][j * 10 + k]);

    for (size_t i = 0; i < NUM_SRC; ++i) {
      interpolation_method_stack[i][0] = method_hcsbb[i];
      interpolation_method_stack[i][1] = method_fixed[i];
      interpolation_method_stack[i][2] = NULL;
      for (size_t j = 0; j < 3; ++j)
        interpolation_plan_element_stack[i][j] = NULL;
    }

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_do_search_interpolation_method(interpolation_method_stack[i],
         interpolation_plan_element_stack[i], global_ids[i],
         coordinates_xyz_tgt[i], CORNER, num_points,
         &(num_interpolated_points[i][0]), 0);
    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_enddef_interpolation_method(interpolation_method_stack[i]);

    //------------------------------------
    // get information on requested points
    //------------------------------------

    struct interpolation_method_data_request data_request_[NUM_SRC];
    struct interpolation_method_data_request * data_request[NUM_SRC];

    for (size_t i = 0; i < NUM_SRC; ++i) data_request[i] = &data_request_[i];

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_get_source_exchange_data_interpolation_method(
        interpolation_method_stack[i], &data_request[i], 1);

    //---------------------
    // do the interpolation
    //---------------------

    double input_per_subdomain_raw[NUM_SRC][32];
    double * input_per_subdomain[NUM_SRC];
    double input_remote_data_raw[NUM_SRC][64];
    double * input_remote_data[NUM_SRC];
    double ** input[NUM_SRC][1 + 1];
    double output[NUM_SRC][100];

    for (size_t i = 0; i < NUM_SRC; ++i) {
      input_per_subdomain[i] = input_per_subdomain_raw[i];
      input_remote_data[i] = input_remote_data_raw[i];
      input[i][0] = &input_remote_data[i];
      input[i][1] = &input_per_subdomain[i];

      double point_coordinates_x[32];
      double point_coordinates_y[32];
      for (size_t j = 0; j < 32; ++j) {
        double coordinates[2];
        yac_get_point_coordinates(&points_src[i], j, &coordinates[0]);
        point_coordinates_x[j] = coordinates[0];
        point_coordinates_y[j] = coordinates[1];
      }
      compute_field_data(point_coordinates_x, point_coordinates_y, 32,
                         input_per_subdomain_raw[i]);
      for (size_t j = 0; j < 32; ++j)
        if (corner_is_on_rank_src[i][j] != -1)
          input_per_subdomain_raw[i][j] = -1.0;
    }

    // set requested remote data
    for (size_t i = 0; i < NUM_SRC; ++i) {
      for (size_t j = 0; j < data_request_[i].num_values; ++j) {
        unsigned rank = data_request_[i].ranks[j];
        int global_id = data_request_[i].global_ids[j];
        for (size_t k = 0; k < 32; ++k) {
          if ((global_corner_ids_src[rank][k] == global_id) &&
              (corner_is_on_rank_src[rank][k] == -1)) {
            input_remote_data[i][j] = input_per_subdomain_raw[rank][k];
            break;
          }
        }
      }
    }

    for (size_t i = 0; i < NUM_SRC; ++i)
      yac_execute_interpolation_plan_element(
        interpolation_plan_element_stack[i], &(input[i][0]), &(output[i][0]));

    //---------------------------------
    // testing results of interpolation
    //---------------------------------

    int interp_flag[100];
    double ref_output[100];

    compute_field_data_XYZ(coordinates_xyz_tgt[NUM_SRC], 100, &(ref_output[0]));

    for (size_t i = 0; i < sizeof(interp_flag)/sizeof(interp_flag[0]); ++i)
      interp_flag[i] = 0;

    for (size_t i = 0; i < NUM_SRC; ++i) {
      for (size_t j = 0; j < 2; ++j) {
        for (size_t k = 0; k < num_interpolated_points[i][j]; ++k) {
          int global_id = global_ids[i][k];
          if (interp_flag[global_id])
            PUT_ERR("tgt point interpolated by multiple src procs");
          interp_flag[global_id] = 1;
          double err = fabs(ref_output[global_id] - output[i][k]) /
                       MAX(fabs(ref_output[global_id]), fabs(output[i][k]));
          if (err > 1e-2) PUT_ERR("wrong interpolation result");
        }
      }
    }
    for (size_t i = 0; i < sizeof(interp_flag)/sizeof(interp_flag[0]); ++i)
      if (!interp_flag[i]) PUT_ERR("missing tgt point");

    //---------------
    // cleanup
    //---------------

    for (size_t i = 0; i < NUM_SRC; ++i) {
      yac_delete_interpolation_method(method_hcsbb[i]);
      yac_delete_interpolation_method(method_fixed[i]);
    }

    for (size_t i = 0; i < NUM_SRC; ++i) {
      for (size_t j = 0; j < sizeof(interpolation_plan_element_stack[0]) /
                            sizeof(interpolation_plan_element_stack[0][0]); ++j) {
        yac_free_interpolation_plan_element(
          interpolation_plan_element_stack[i][j]);
        free(interpolation_plan_element_stack[i][j]);
      }
      delete_interpolation_method_data_request_stack(data_request[i], 1);
    }

    for (size_t i = 0; i < NUM_SRC; ++i) {
      yac_global_search_delete(search[i]);
      yac_free_domain(&domain_src[i]);
      yac_free_points(&points_src[i]);
      yac_delete_grid(grid_src[i]);
      yac_free_communicator(comm_src[i]);
      yac_free_communicator(comm_named_src[i]);
    }

    yac_global_search_delete(search[NUM_SRC]);
    yac_free_domain(&domain_tgt);
    yac_delete_grid(grid_tgt);
    yac_free_communicator(comm_tgt);
    yac_free_communicator(comm_named_tgt);

    yac_reset_interpolation_method();
  }
#undef NUM_SRC

  yac_comm_finalize();
  return TEST_EXIT_CODE;
}

void check_data_request(struct interpolation_method_data_request * request,
                        struct interpolation_method_data_request * ref_request,
                        unsigned num_points_per_subdomain) {

   unsigned i, j;

   for (i = 0; i < num_points_per_subdomain; ++i) {

      if (request[i].num_values != ref_request[i].num_values)
         PUT_ERR("wrong number of requested points\n");

      for (j = 0; j < ref_request[i].num_values; ++j) {

         if (request[i].global_ids[j] != ref_request[i].global_ids[j])
            PUT_ERR("wrong global_id requested\n");

         if (request[i].ranks[j] != ref_request[i].ranks[j])
            PUT_ERR("point from wrong rank requested\n");
      }
   }
}

void delete_interpolation_method_data_request_stack(
   struct interpolation_method_data_request * request,
   unsigned num_points_per_subdomain) {

   if (request != NULL) {

      unsigned i;

      for (i = 0; i < num_points_per_subdomain; ++i) {
         free(request[i].global_ids);
         free(request[i].ranks);
      }
   }
}

void compute_field_data_XYZ(
  double (*vertices)[3], size_t num_vertices, double * f_v) {

  for (size_t i = 0; i < num_vertices; ++i) {

    double x = vertices[i][0];
    double y = vertices[i][1];
    double z = vertices[i][2];

    // f = 1 + x^8 + e^(2y^3) + e^(2x^2) + 10xyz
    f_v[i] = 1.0 + pow(x, 8.0) + exp(2.0*y*y*y) + exp(2.0*x*x) + 10.0*x*y*z;

    // f = x^3 + 3.0 * x*y^2 + 5 * x*y*z
    // f_v[i] = x*x*x + 3.0*x*y*y + 5.0*x*y*z + 1.0;

    // f_v[i] = 1.0;
  }
}

void compute_field_data(
  double * coordinates_x, double * coordinates_y,
  size_t num_vertices, double * f_v) {

  double (*vertices)[3] = malloc(num_vertices * sizeof(*vertices));

  for (size_t i = 0; i < num_vertices; ++i)
    LLtoXYZ(coordinates_x[i], coordinates_y[i], vertices[i]);

  compute_field_data_XYZ(vertices, num_vertices, f_v);

  free(vertices);
}
