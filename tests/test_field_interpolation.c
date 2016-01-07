/**
 * @file test_field_interpolation.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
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
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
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

#include "tests.h"

#include "grid.h"
#include "grid_reg2d.h"
#include "communicator.h"
#include "communicator_local.h"
#include "domain.h"
#include "global_search.h"
#include "fields.h"
#include "interpolation_method_avg.h"
#include "interpolation_method_fixed.h"
#include "interpolation_method_file.h"
#include "field_interpolation_gen_src.h"
#include "field_interpolation_gen_tgt.h"
#include "utils.h"

#ifdef HAVE_C_NETCDF
#include <netcdf.h>
#endif

#ifdef HAVE_C_NETCDF
static void
write_weight_file(char const * file_name, int * src_address, int * tgt_address,
                  double * weights, unsigned num_links, unsigned num_src_fields,
                  unsigned * num_links_per_src_field);

static void
check_weight_file(char const * file_name, int * ref_src_address,
                  int * ref_tgt_address, double * ref_weights,
                  unsigned ref_num_links, unsigned ref_num_src_fields,
                  unsigned * ref_num_links_per_src_field);

int main(void) {

   unsigned i;

   int component_id = yac_pointer_to_unique_id(NULL);

   { // simple fixed value "interpolation" on a single process

      //--------------------
      // set up global search
      //--------------------

         // one directional global search with two domains on two processes with one subdomain each

         // comm worlds on both processes
         struct communicator * comm_p1, * comm_p2;

         comm_p1 = yac_local_comm_new();
         comm_p2 = yac_local_comm_new();
         
         // named comms for the domains on both processes
         struct communicator * comm_named_p1, * comm_named_p2;

         comm_named_p1 = yac_named_local_comm_new(comm_p1, "P1");
         comm_named_p2 = yac_named_local_comm_new(comm_p2, "P2");

         // define a domain on P1

         struct grid * grid_p1;
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};
         double coordinates_x[2][3] = {{-1,0,1}, {-1.5,-0.5,0.5}};
         double coordinates_y[2][3] = {{-1,0,1}, {-1.5,-0.5,0.5}};

         for ( unsigned i = 0; i < 2; ++i ) {
            for ( unsigned j = 0; j < 3; ++j ) {
               coordinates_x[i][j] *= rad;
               coordinates_y[i][j] *= rad;
            }
         }

         grid_p1 = yac_reg2d_grid_new(coordinates_x[0], coordinates_y[0],
                                      num_cells, cyclic);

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

         struct grid * grid_p2;

         grid_p2 = yac_reg2d_grid_new(coordinates_x[1], coordinates_y[1],
                                      num_cells, cyclic);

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

         search[0] = yac_global_search_new(&l_domain_p1, "domain_p2", comm_p1, 1,0);
         search[1] = yac_global_search_new(&l_domain_p2, "domain_p1", comm_p2, 0,1);

         // finish initialisation of global search

         yac_enddef_global_search(search[0]);
         yac_enddef_global_search(search[1]);

         // define points

         struct points points[2];

         yac_init_points(points+0,grid_p1, CORNER,
                         coordinates_x[0], coordinates_y[0]);
         yac_init_points(points+1,grid_p2, CORNER,
                         coordinates_x[1], coordinates_y[1]);

         // set up coupling field

         struct coupling_field * field[2];
         struct points * points_per_subdomain[2][1] = {{points+0}, {points+1}};
         struct points ** points_set[2] = {points_per_subdomain[0],
                                           points_per_subdomain[1]};

         field[0] = yac_coupling_field_new("source field", component_id, &l_domain_p1, points_set + 0, NULL, 1);
         field[1] = yac_coupling_field_new("target field", component_id, &l_domain_p2, points_set + 1, NULL, 1);

         // set up fixed interpolation method

         struct interpolation_method * method_fixed;
         double fixed_value = 1337;

         method_fixed = yac_new_interpolation_method_fixed(fixed_value, search[0]);

      //---------------------------
      // set up field interpolation
      //---------------------------

      struct field_interpolation_gen * interpolation_gen[2];
      struct interpolation_method * interpolation_method_stack[] = {method_fixed,
                                                                    NULL};

      interpolation_gen[0] =
        yac_new_field_interpolation_gen(points_set + 0, 1, "source field", search[0],
                                        "target field", 1, 0,
                                        interpolation_method_stack, 0, NULL);
      interpolation_gen[1] =
        yac_new_field_interpolation_gen(points_set + 1, 1, "target field", search[1],
                                        "source field", 0, 1, NULL, 0, NULL);
      yac_enddef_field_interpolation_gen(interpolation_gen[0]);
      yac_enddef_field_interpolation_gen(interpolation_gen[1]);

      struct field_interpolation * interpolation[2];

      interpolation[0] =
        yac_get_field_interpolation(interpolation_gen[0], "source field",
                                    "target field");
      interpolation[1] =
        yac_get_field_interpolation(interpolation_gen[1], "target field",
                                    "source field");

      //---------------------
      // do the interpolation
      //---------------------

      double source_field[9] = {1,1,1, 1,1,1, 1,1,1};
      double * source_field_[1] = {source_field};
      double ** source_field__[1] = {source_field_};
      double target_field[9] = {-1,-1,-1, -1,-1,-1, -1,-1,-1};
      double * target_field_[1] = {target_field};

      double *** source_data[1] = {source_field__};
      double ** target_data[1] = {target_field_};

      yac_put_field(interpolation[0], source_data, 1);
      yac_get_field(interpolation[1], target_data, 1);

      //---------------------------------
      // testing results of interpolation
      //---------------------------------

      for (i = 0; i < 9; ++i)
         if (target_field[i] != fixed_value)
            PUT_ERR("error in results\n");

      //---------------
      // cleanup
      //---------------

      yac_delete_field_interpolation_gen(interpolation_gen[0]);
      yac_delete_field_interpolation_gen(interpolation_gen[1]);

      yac_delete_field_interpolation(interpolation[0]);
      yac_delete_field_interpolation(interpolation[1]);

      yac_delete_interpolation_method(method_fixed);

      yac_coupling_field_delete(field[0]);
      yac_coupling_field_delete(field[1]);

      yac_free_points(points+0);
      yac_free_points(points+1);

      yac_global_search_delete(search[0]);
      yac_global_search_delete(search[1]);

      yac_free_domain(&l_domain_p1);
      yac_free_domain(&l_domain_p2);

      yac_delete_grid(grid_p1);
      yac_delete_grid(grid_p2);

      yac_free_communicator(comm_p1);
      yac_free_communicator(comm_p2);

      yac_free_communicator(comm_named_p1);
      yac_free_communicator(comm_named_p2);

      yac_reset_interpolation_method();
   }

   { // simple fixed value "interpolation" on a single process
     // for two domains that do not overlap -> points are not interpolated
     // add "#define DEBUG" in field_interpolation_gen_tgt.c to get a list of
     // the respective points

      //--------------------
      // set up global search
      //--------------------

         // one directional global search with two domains on two processes with one subdomain each

         // comm worlds on both processes
         struct communicator * comm_p1, * comm_p2;

         comm_p1 = yac_local_comm_new();
         comm_p2 = yac_local_comm_new();
         
         // named comms for the domains on both processes
         struct communicator * comm_named_p1, * comm_named_p2;

         comm_named_p1 = yac_named_local_comm_new(comm_p1, "P1");
         comm_named_p2 = yac_named_local_comm_new(comm_p2, "P2");

         // define a domain on P1

         struct grid * grid_p1;
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};
         double coordinates_x[2][3] = {{-1,0,1}, {-181.5,-180.5,180.5}};
         double coordinates_y[2][3] = {{-1,0,1}, {-1,0,1}};

         for ( unsigned i = 0; i < 2; ++i ) {
            for ( unsigned j = 0; j < 3; ++j ) {
               coordinates_x[i][j] *= rad;
               coordinates_y[i][j] *= rad;
            }
         }

         grid_p1 = yac_reg2d_grid_new(coordinates_x[0], coordinates_y[0],
                                      num_cells, cyclic);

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

         struct grid * grid_p2;

         grid_p2 = yac_reg2d_grid_new(coordinates_x[1], coordinates_y[1],
                                      num_cells, cyclic);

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

         search[0] = yac_global_search_new(&l_domain_p1, "domain_p2", comm_p1, 1,0);
         search[1] = yac_global_search_new(&l_domain_p2, "domain_p1", comm_p2, 0,1);

         // finish initialisation of global search

         yac_enddef_global_search(search[0]);
         yac_enddef_global_search(search[1]);

         // define points

         struct points points[2];

         yac_init_points(points+0, grid_p1, CORNER,
                         coordinates_x[0], coordinates_y[0]);
         yac_init_points(points+1, grid_p2, CORNER,
                         coordinates_x[1], coordinates_y[1]);

         // set up coupling field

         struct coupling_field * field[2];
         struct points * points_per_subdomain[2][1] = {{points+0}, {points+1}};
         struct points ** points_set[2] = {points_per_subdomain[0],
                                           points_per_subdomain[1]};

         field[0] = yac_coupling_field_new("source field", component_id, &l_domain_p1, points_set + 0, NULL, 1);
         field[1] = yac_coupling_field_new("target field", component_id, &l_domain_p2, points_set + 1, NULL, 1);

         // set up fixed interpolation method

         struct interpolation_method * method_fixed;
         double fixed_value = 1337;

         method_fixed = yac_new_interpolation_method_fixed(fixed_value, search[0]);

      //---------------------------
      // set up field interpolation
      //---------------------------

      struct field_interpolation_gen * interpolation_gen[2];
      struct interpolation_method * interpolation_method_stack[] = {method_fixed,
                                                                    NULL};

      interpolation_gen[0] =
        yac_new_field_interpolation_gen(points_set + 1, 1, "source field", search[0],
                                        "target field", 1, 0,
                                        interpolation_method_stack, 0, NULL);
      interpolation_gen[1] =
        yac_new_field_interpolation_gen(points_set + 1, 1, "target field", search[1],
                                        "source field", 0, 1, NULL, 0, NULL);
      yac_enddef_field_interpolation_gen(interpolation_gen[0]);
      yac_enddef_field_interpolation_gen(interpolation_gen[1]);

      struct field_interpolation * interpolation[2];

      interpolation[0] =
        yac_get_field_interpolation(interpolation_gen[0], "source field",
                                    "target field");
      interpolation[1] =
        yac_get_field_interpolation(interpolation_gen[1], "target field",
                                    "source field");

      //---------------------
      // do the interpolation
      //---------------------

      double source_field[9] = {1,1,1, 1,1,1, 1,1,1};
      double * source_field_[1] = {source_field};
      double ** source_field__[1] = {source_field_};

      double target_field[9] = {-1,-1,-1, -1,-1,-1, -1,-1,-1};
      double *target_field_[1] = {target_field};

      double *** source_data[1] = {source_field__};
      double ** target_data[1] = {target_field_};

      yac_put_field(interpolation[0], source_data, 1);
      yac_get_field(interpolation[1], target_data, 1);

      //---------------------------------
      // testing results of interpolation
      //---------------------------------

      for (i = 0; i < 9; ++i)
         if (target_data[0][0][i] != -1)
            PUT_ERR("error in results\n");

      //---------------
      // cleanup
      //---------------

      yac_delete_field_interpolation(interpolation[0]);
      yac_delete_field_interpolation(interpolation[1]);

      yac_delete_field_interpolation_gen(interpolation_gen[0]);
      yac_delete_field_interpolation_gen(interpolation_gen[1]);

      yac_delete_interpolation_method(method_fixed);

      yac_coupling_field_delete(field[0]);
      yac_coupling_field_delete(field[1]);

      yac_free_points(points+0);
      yac_free_points(points+1);

      yac_global_search_delete(search[0]);
      yac_global_search_delete(search[1]);

      yac_free_domain(&l_domain_p1);
      yac_free_domain(&l_domain_p2);

      yac_delete_grid(grid_p1);
      yac_delete_grid(grid_p2);

      yac_free_communicator(comm_p1);
      yac_free_communicator(comm_p2);

      yac_free_communicator(comm_named_p1);
      yac_free_communicator(comm_named_p2);

      yac_reset_interpolation_method();
   }

   { // tests writing of weight files
     // input data consists of multiple point sets, which are all in use by the
     // interpolation stack

      //--------------------
      // set up global search
      //--------------------

         // one directional global search with one source process and four
         // target processes

         // the global source domain is a 4x4 grid (4 processes):
         //
         //       20--36--21--37--22--38--23--39--24
         //       |       |       |       |       |
         //       28  12  30  13  32  14  34  15  35
         //       |       |       |       |       |
         //       15--27--16--29--17--31--18--33--19
         //       |       |       |       |       |
         //       19  08  21  09  23  10  25  11  26
         //       |       |       |       |       |
         //       10--18--11--20--12--22--13--24--14
         //       |       |       |       |       |
         //       10  04  12  05  14  06  16  07  17
         //       |       |       |       |       |
         //       05--09--06--11--07--13--08--15--09
         //       |       |       |       |       |
         //       01  00  03  01  05  02  07  03  08
         //       |       |       |       |       |
         //       00--00--01--02--02--04--03--06--04
         //
         // the global target domain is a 3x3 grid (1 process):
         //
         //       12--21--13--22--14--23--15
         //       |       |       |       |
         //       15  06  17  07  19  08  20
         //       |       |       |       |
         //       08--14--09--16--10--18--11
         //       |       |       |       |
         //       08  03  10  04  12  05  13
         //       |       |       |       |
         //       04--07--05--09--06--11--07
         //       |       |       |       |
         //       01  00  03  01  05  02  06
         //       |       |       |       |
         //       00--00--01--02--02--04--03

#define NUM_SRC (4)
#define NUM_TGT (1)

         // comm worlds all processes
         struct communicator * comm_src[NUM_SRC], * comm_tgt[NUM_TGT];

         for (int i = 0; i < NUM_SRC; ++i)
            comm_src[i] = yac_local_comm_new();
         for (int i = 0; i < NUM_TGT; ++i)
            comm_tgt[i] = yac_local_comm_new();
         
         // named comms for the domains on both processes
         struct communicator * comm_named_src[NUM_SRC],
                             * comm_named_tgt[NUM_TGT];

         for (int i = 0; i < NUM_SRC; ++i)
            comm_named_src[i] = yac_named_local_comm_new(comm_src[i], "src");
         for (int i = 0; i < NUM_TGT; ++i)
            comm_named_tgt[i] = yac_named_local_comm_new(comm_tgt[i], "tgt");

         // define domains on source

         struct grid * grid_src[NUM_SRC];
         unsigned num_cells_src[2] = {3,3};
         unsigned cyclic_src[2] = {0,0};
         double coordinates_x_src[NUM_SRC][4] = {{0.0,1.0,2.0,3.0},
                                                 {    1.0,2.0,3.0,4.0},
                                                 {0.0,1.0,2.0,3.0},
                                                 {    1.0,2.0,3.0,4.0}};
         double coordinates_y_src[NUM_SRC][4] = {{0.0,1.0,2.0,3.0},
                                                 {0.0,1.0,2.0,3.0},
                                                 {    1.0,2.0,3.0,4.0},
                                                 {    1.0,2.0,3.0,4.0}};


         for (unsigned j = 0; j < NUM_SRC; ++j) {
            for (unsigned i = 0; i < 4; ++i) {
               coordinates_x_src[j][i] *= rad;
               coordinates_y_src[j][i] *= rad;
            }
         }

         for (int i = 0; i < NUM_SRC; ++i)
            grid_src[i] = yac_reg2d_grid_new(coordinates_x_src[i],
                                             coordinates_y_src[i],
                                             num_cells_src, cyclic_src);

         struct subdomain subdomain_src[NUM_SRC];

         int global_corner_ids_src[NUM_SRC][16] = {{0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18},
                                                   {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19},
                                                   {5,6,7,8, 10,11,12,13, 15,16,17,18, 20,21,22,23},
                                                   {6,7,8,9, 11,12,13,14, 16,17,18,19, 21,22,23,24}};
         unsigned corner_is_on_rank_src[NUM_SRC][16] = {{-1,-1,-1,1, -1,-1,-1,1, 2,2,-1,1, 2,2,3,3},
                                                        {0,0,-1,-1, 0,0,-1,-1, 2,0,-1,-1, 2,3,3,3},
                                                        {0,0,0,1, -1,-1,0,1, -1,-1,3,3, -1,-1,3,3},
                                                        {0,0,1,1, 2,0,1,1, 2,-1,-1,-1, 2,-1,-1,-1}};
         int global_cell_ids_src[NUM_SRC][9] = {{0,1,2, 4,5,6, 8,9,10},
                                                {1,2,3, 5,6,7, 9,10,11},
                                                {4,5,6, 8,9,10, 12,13,14},
                                                {5,6,7, 9,10,11, 13,14,15}};
         unsigned cell_is_on_rank_src[NUM_SRC][9] = {{-1,-1,1, -1,-1,1, 2,2,3},
                                                     {0,-1,-1, 0,-1,-1, 2,3,3},
                                                     {0,0,1, -1,-1,3, -1,-1,3},
                                                     {0,1,1, 2,-1,-1, 2,-1,-1}};

         for (int i = 0; i < NUM_SRC; ++i)
            yac_init_subdomain_unstruct(&subdomain_src[i], grid_src[i], comm_named_src[i],
                                    global_corner_ids_src[i], corner_is_on_rank_src[i],
                                    global_cell_ids_src[i], cell_is_on_rank_src[i],
                                    NULL, NULL);


         struct subdomain * blocks_src[NUM_SRC];
         for (int i = 0; i < NUM_SRC; ++i)
            blocks_src[i] = &subdomain_src[i];

         struct domain l_domain_src[NUM_SRC];
         for (int i = 0; i < NUM_SRC; ++i)
            yac_init_domain(&l_domain_src[i], comm_named_src[i], &blocks_src[i],
                            1, "domain_src");

         // define a domain on target

         struct grid * grid_tgt[NUM_TGT];
         unsigned num_cells_tgt[2] = {3,3};
         unsigned cyclic_tgt[2] = {0,0};
         double coordinates_x_tgt[4] = {0.5,1.5,2.5,3.5};
         double coordinates_y_tgt[4] = {0.5,1.5,2.5,3.5};

         for ( unsigned i = 0; i < 4; ++i ) {
            coordinates_x_tgt[i] *= rad;
            coordinates_y_tgt[i] *= rad;
         }

         for (int i = 0; i < NUM_TGT; ++i)
            grid_tgt[i] = yac_reg2d_grid_new(coordinates_x_tgt,
                                             coordinates_y_tgt,
                                             num_cells_tgt, cyclic_tgt);

         struct subdomain subdomain_tgt[NUM_TGT];

         int global_corner_ids_tgt[NUM_TGT][16] = {{0,1,2,3, 4,5,6,7,
                                                    8,9,10,11, 12,13,14,15}};
         unsigned corner_is_on_rank_tgt[NUM_TGT][16] = {{-1,-1,-1,-1, -1,-1,-1,-1,
                                                         -1,-1,-1,-1, -1,-1,-1,-1}};
         int global_cell_ids_tgt[NUM_TGT][9] = {{0,1,2,3,4,5,6,7,8}};
         unsigned cell_is_on_rank_tgt[NUM_TGT][9] = {{-1,-1,-1,-1,-1,-1,-1,-1,-1}};

         for (int i = 0; i < NUM_TGT; ++i)
            yac_init_subdomain_unstruct(&subdomain_tgt[i], grid_tgt[i], comm_named_tgt[i],
                                    global_corner_ids_tgt[i], corner_is_on_rank_tgt[i],
                                    global_cell_ids_tgt[i], cell_is_on_rank_tgt[i],
                                    NULL, NULL);


         struct subdomain * blocks_tgt[NUM_TGT];
         for (int i = 0; i < NUM_TGT; ++i)
            blocks_tgt[i] = &subdomain_tgt[i];

         struct domain l_domain_tgt[NUM_TGT];
         for (int i = 0; i < NUM_TGT; ++i)
            yac_init_domain(&l_domain_tgt[i], comm_named_tgt[i], &blocks_tgt[i], 1, "domain_tgt");

         // finish domain definition
         for (int i = 0; i < NUM_SRC; ++i)
            yac_enddef_domain(&l_domain_src[i]);
         for (int i = 0; i < NUM_TGT; ++i)
            yac_enddef_domain(&l_domain_tgt[i]);

         // init global search on both processes

         struct global_search * search[NUM_SRC + NUM_TGT];

         for (int i = 0; i < NUM_SRC; ++i)
            search[i] = yac_global_search_new(&l_domain_src[i], "domain_tgt", comm_src[i], 1,0);
         for (int i = 0; i < NUM_TGT; ++i)
            search[NUM_SRC + i] = yac_global_search_new(&l_domain_tgt[i], "domain_src", comm_tgt[i], 0,1);

         // finish initialisation of global search

         for (int i = 0; i < NUM_SRC + NUM_TGT; ++i)
            yac_enddef_global_search(search[i]);

         // define points

         struct points corner_points_src[NUM_SRC];

         for (int i = 0; i < NUM_SRC; ++i)
            yac_init_points(&corner_points_src[i], grid_tgt[i], CORNER,
                            coordinates_x_src[i], coordinates_y_src[i]);


         double cell_coordinates_x_src[NUM_SRC][3] = {{0.5,1.5,2.5},
                                                      {    1.5,2.5,3.5},
                                                      {0.5,1.5,2.5},
                                                      {    1.5,2.5,3.5}};
         double cell_coordinates_y_src[NUM_SRC][3] = {{0.5,1.5,2.5},
                                                      {0.5,1.5,2.5},
                                                      {    1.5,2.5,3.5},
                                                      {    1.5,2.5,3.5}};

         struct points cell_points_src[NUM_SRC];

         for (int i = 0; i < NUM_SRC; ++i)
            yac_init_points(&cell_points_src[i], grid_tgt[i], CELL,
                            cell_coordinates_x_src[i],
                            cell_coordinates_y_src[i]);

         struct points corner_points_tgt[NUM_TGT];

         for (int i = 0; i < NUM_TGT; ++i)
            yac_init_points(&corner_points_tgt[i], grid_tgt[i], CORNER,
                            coordinates_x_tgt, coordinates_y_tgt);

         // set up coupling field

         struct points * points_per_subdomain_src[NUM_SRC][2];
         struct points ** points_set_src[NUM_SRC];

         for (int i = 0; i < NUM_SRC; ++i) {
            points_per_subdomain_src[i][0] = &corner_points_src[i];
            points_per_subdomain_src[i][1] = &cell_points_src[i];
            points_set_src[i] = points_per_subdomain_src[i];
         }

         struct points * points_per_subdomain_tgt[NUM_TGT][1];
         struct points ** points_set_tgt[NUM_TGT];

         for (int i = 0; i < NUM_TGT; ++i) {
            points_per_subdomain_tgt[i][0] = &corner_points_tgt[i];
            points_set_tgt[i] = points_per_subdomain_tgt[i];
         }

         struct coupling_field * field_src[NUM_SRC], * field_tgt[NUM_SRC];

         for (int i = 0; i < NUM_SRC; ++i)
            field_src[i] = yac_coupling_field_new("source field", component_id,
                                                  &l_domain_src[i],
                                                  &points_set_src[i], NULL, 2);
         for (int i = 0; i < NUM_TGT; ++i)
            field_tgt[i] = yac_coupling_field_new("target field", component_id,
                                                  &l_domain_tgt[i],
                                                  &points_set_tgt[i], NULL, 1);

         // create weight file

         char const filename_in[] = "weight_file_in.nc";
         char const filename_out[] = "weight_file_out.nc";

#define NUM_LINKS (9*4)
         int src_address[NUM_LINKS] = {0,1,2,4,5,6,8,9,10,
                                       1,2,3,5,6,7,9,10,11,
                                       4,5,6,8,9,10,12,13,14,
                                       5,6,7,9,10,11,13,14,15};
         int tgt_address[NUM_LINKS] = {5,5,5,5,5,5,5,5,5,
                                       6,6,6,6,6,6,6,6,6,
                                       9,9,9,9,9,9,9,9,9,
                                       10,10,10,10,10,10,10,10,10};
         double weights[NUM_LINKS];
         unsigned num_src_fields = 2;
         unsigned num_links_per_src_field[2] = {0,NUM_LINKS};

         for (int i = 0; i < NUM_LINKS; ++i)
           weights[i] = 1.0/9.0;

         write_weight_file(filename_in, src_address, tgt_address, weights,
                           NUM_LINKS, 2, num_links_per_src_field);
#undef NUM_LINKS


         // set up interpolation method

         struct interpolation_method * method_file[NUM_SRC];
         struct interpolation_method * method_avg[NUM_SRC];
         enum yac_location locations[2] = {CORNER, CELL};

         for (int i = 0; i < NUM_SRC; ++i) {
            method_file[i] =
              yac_new_interpolation_method_file(
                search[i], &l_domain_src[i], "file/avg stack", locations, 2,
                filename_in);
            method_avg[i] =
              yac_new_interpolation_method_avg(
                search[i], &l_domain_src[i], "file/avg stack",
                &points_set_src[i], NULL, 2, 0, 0, 0);
         }

      //---------------------------
      // set up field interpolation
      //---------------------------

      struct interpolation_method * interpolation_method_stack[NUM_SRC][3];

      for (int i = 0; i < NUM_SRC; ++i) {
         interpolation_method_stack[i][0] = method_file[i];
         interpolation_method_stack[i][1] = method_avg[i];
         interpolation_method_stack[i][2] = NULL;
      }

      struct field_interpolation_gen * interpolation_gen_src[NUM_SRC],
                                     * interpolation_gen_tgt[NUM_TGT];

      for (int i = 0; i < NUM_SRC; ++i)
         interpolation_gen_src[i] =
            yac_new_field_interpolation_gen_src(
               &points_set_src[i], 2, "source field", search[i], "target field",
               interpolation_method_stack[i], filename_out);
      for (int i = 0; i < NUM_TGT; ++i)
         interpolation_gen_tgt[i] =
            yac_new_field_interpolation_gen_tgt(
               &points_set_tgt[i], 1, "target field", search[NUM_SRC + i],
               "source field", 0);

      for (int i = 0; i < NUM_SRC; ++i)
         yac_enddef_field_interpolation_gen(interpolation_gen_src[i]);
      for (int i = 0; i < NUM_TGT; ++i)
         yac_enddef_field_interpolation_gen(interpolation_gen_tgt[i]);

      struct field_interpolation * interpolation_src[NUM_SRC],
                                 * interpolation_tgt[NUM_TGT];

      for (int i = 0; i < NUM_SRC; ++i)
         interpolation_src[i] =
           yac_get_field_interpolation(interpolation_gen_src[i], "source field",
                                       "target field");
      for (int i = 0; i < NUM_TGT; ++i)
         interpolation_tgt[i] =
           yac_get_field_interpolation(interpolation_gen_tgt[i], "target field",
                                       "source field");

      //---------------------
      // do the interpolation
      //---------------------

      double corner_source_field[NUM_SRC][16] = {{0,1,2,-1, 5,6,7,-1, -1,-1,12,-1, -1,-1,-1,-1},
                                                 {-1,-1,3,4, -1,-1,8,9, -1,-1,13,14, -1,-1,-1,-1},
                                                 {-1,-1,-1,-1, 10,11,-1,-1, 15,16,-1,-1, 20,21,-1,-1},
                                                 {-1,-1,-1,-1, -1,-1,-1,-1, -1,17,18,19, -1,22,23,24}};
      double cell_source_field[NUM_SRC][9] = {{0,1,-1, 4,5,-1, -1,-1,-1},
                                              {-1,2,3, -1,6,7, -1,-1,-1},
                                              {-1,-1,-1, 8,9,-1, 12,13,-1},
                                              {-1,-1,-1, -1,10,11, -1,14,15}};

      double * source_field_[NUM_SRC][2]; // num points sets
      double ** source_field__[NUM_SRC][1]; // num subdomains
      double *** source_data[NUM_SRC];

      for (int i = 0; i < NUM_SRC; ++i) {
        source_field_[i][0] = corner_source_field[i];
        source_field_[i][1] = cell_source_field[i];
        source_field__[i][0] = source_field_[i];
        source_data[i] = source_field__[i];
      }

      double target_field[NUM_TGT][16] = {{-1,-1,-1,-1, -1,-1,-1,-1,
                                           -1,-1,-1,-1, -1,-1,-1,-1}};

      double *target_field_[NUM_TGT][1]; // num subdomains
      double ** target_data[NUM_TGT];

      for (int i = 0; i < NUM_TGT; ++i) {
        target_field_[i][0] = target_field[i];
        target_data[i] = target_field_[i];
      }

      for (int i = 0; i < NUM_SRC; ++i)
        yac_put_field(interpolation_src[i], &source_data[i], 1);
      for (int i = 0; i < NUM_TGT; ++i)
        yac_get_field(interpolation_tgt[i], &target_data[i], 1);

      //---------------------------------
      // testing results of interpolation
      //---------------------------------


      double ref_target_field[NUM_TGT][1][16];

      for (unsigned i = 0; i < 16; ++i) {
        ref_target_field[0][0][i] = 0 + 1 + 5 + 6 + 20 * (i / 4) + 4 * (i % 4);
        ref_target_field[0][0][i] /= 4.0;
      }

      ref_target_field[0][0][5]  = ((double)(0+1+2+4+5+6+8+9+10)) / 9.0;
      ref_target_field[0][0][6]  = ((double)(1+2+3+5+6+7+9+10+11)) / 9.0;
      ref_target_field[0][0][9]  = ((double)(4+5+6+8+9+10+12+13+14)) / 9.0;
      ref_target_field[0][0][10] = ((double)(5+6+7+9+10+11+13+14+15)) / 9.0;

      for (int i = 0; i < NUM_TGT; ++i)
         for (int j = 0; j < 16; ++j)
            if (fabs(target_data[i][0][j] - ref_target_field[i][0][j]) > 1e-10)
               PUT_ERR("error in results\n");

      //---------------
      // cleanup
      //---------------

      for (int i = 0; i < NUM_SRC; ++i) {
        yac_delete_field_interpolation(interpolation_src[i]);
        yac_delete_field_interpolation_gen(interpolation_gen_src[i]);
        yac_delete_interpolation_method(method_file[i]);
        yac_delete_interpolation_method(method_avg[i]);
        yac_coupling_field_delete(field_src[i]);
        yac_free_points(&cell_points_src[i]);
        yac_free_points(&corner_points_src[i]);
        yac_global_search_delete(search[i]);
        yac_free_domain(&l_domain_src[i]);
        yac_delete_grid(grid_src[i]);
        yac_free_communicator(comm_named_src[i]);
        yac_free_communicator(comm_src[i]);
      }

      for (int i = 0; i < NUM_TGT; ++i) {
        yac_delete_field_interpolation(interpolation_tgt[i]);
        yac_delete_field_interpolation_gen(interpolation_gen_tgt[i]);
        yac_coupling_field_delete(field_tgt[i]);
        yac_free_points(&corner_points_tgt[i]);
        yac_global_search_delete(search[NUM_SRC + i]);
        yac_free_domain(&l_domain_tgt[i]);
        yac_delete_grid(grid_tgt[i]);
        yac_free_communicator(comm_named_tgt[i]);
        yac_free_communicator(comm_tgt[i]);
      }

      unlink(filename_in);
      unlink(filename_out);

      yac_reset_interpolation_method();
   }

   return TEST_EXIT_CODE;
}

static void handle_error(int status) {
  const char *err_string;
  err_string = nc_strerror(status);
  printf ("%s \n", err_string);
  if (status != NC_NOERR) {
    exit(EXIT_FAILURE);
  }
}

static void
write_weight_file(char const * file_name, int * src_id, int * tgt_id,
                  double * weights, unsigned num_links, unsigned num_src_fields,
                  unsigned * num_links_per_src_field) {

  int ncid, status;

  // create file
  status = nc_create(file_name, NC_CLOBBER, &ncid);
  if (status != NC_NOERR) handle_error(status);

  int dim_weight_id[3];

  // define map size dimensions
  status = nc_def_dim(ncid, "num_links", num_links, &dim_weight_id[0]);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_dim(ncid, "num_wgts", 1, &dim_weight_id[1]);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_dim(ncid, "num_src_fields", num_src_fields, &dim_weight_id[2]);
  if (status != NC_NOERR) handle_error(status);

  int var_src_add_id, var_dst_add_id, var_weight_id, var_num_links_id;

  // define mapping array
  status = nc_def_var(ncid, "src_address", NC_INT, 1, dim_weight_id, &var_src_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "dst_address", NC_INT, 1, dim_weight_id, &var_dst_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "remap_matrix", NC_DOUBLE, 2, dim_weight_id, &var_weight_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "num_links_per_src_field", NC_INT, 1, dim_weight_id + 2, &var_num_links_id);
  if (status != NC_NOERR) handle_error(status);

  // end definition
  status = nc_enddef(ncid);
  if (status != NC_NOERR) handle_error(status);

  // write mapping data

  int * src_address = malloc(num_links * sizeof(*src_address));
  int * tgt_address = malloc(num_links * sizeof(*tgt_address));

  for (unsigned i = 0; i < num_links; i++) {
    src_address[i] = src_id[i] + 1;
    tgt_address[i] = tgt_id[i] + 1;
  }

  status = nc_put_var_int(ncid, var_src_add_id, src_address);
  if (status != NC_NOERR) handle_error(status);
  status = nc_put_var_int(ncid, var_dst_add_id, tgt_address);
  if (status != NC_NOERR) handle_error(status);

  free(src_address);
  free(tgt_address);

  status = nc_put_var_double(ncid, var_weight_id, weights);
  if (status != NC_NOERR) handle_error(status);

  status = nc_put_var_int(ncid, var_num_links_id, num_links_per_src_field);
  if (status != NC_NOERR) handle_error(status);

  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);
}

static void
check_weight_file(char const * file_name, int * ref_src_address,
                  int * ref_tgt_address, double * ref_weights,
                  unsigned ref_num_links, unsigned ref_num_src_fields,
                  unsigned * ref_num_links_per_src_field) {

  int ncid, status;

  // open file
  status = nc_open(file_name, NC_NOWRITE, &ncid);
  if (status != NC_NOERR) handle_error(status);

  int dimid;
  size_t dimlen;
  status = nc_inq_dimid(ncid, "num_wgts", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &dimlen);
  if (status != NC_NOERR) handle_error(status);
  if (dimlen != 1)
      yac_internal_abort_message("ERROR(check_weight_file): test only supports "
                                 "num_wgts == 1", __FILE__, __LINE__);

  // get number of links from file
  size_t num_links;
  status = nc_inq_dimid(ncid, "num_links", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &num_links);
  if (status != NC_NOERR) handle_error(status);
  if (num_links == 0)
      yac_internal_abort_message("ERROR(check_weight_file): no links defined",
                                 __FILE__, __LINE__);
  if (ref_num_links != num_links)
    PUT_ERR("wrong number of links in weight file\n");

  // get number of links from file
  size_t num_src_fields;
  status = nc_inq_dimid(ncid, "num_src_fields", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &num_src_fields);
  if (status != NC_NOERR) handle_error(status);
  if (num_src_fields == 0)
      yac_internal_abort_message("ERROR(check_weight_file): no source fields",
                                 __FILE__, __LINE__);
  if (ref_num_src_fields != num_src_fields)
    PUT_ERR("wrong number of source fields in weight file\n");

  int * src_address = malloc(num_links * sizeof(*src_address));
  int * tgt_address = malloc(num_links * sizeof(*tgt_address));
  double * weights = malloc(num_links * sizeof(*weights));
  int * num_links_per_src_field =
    malloc(num_src_fields * sizeof(*num_links_per_src_field));

  // read data
  int var_id;
  status = nc_inq_varid(ncid, "src_address", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_int(ncid, var_id, src_address);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid(ncid, "dst_address", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_int(ncid, var_id, tgt_address);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid(ncid, "remap_matrix", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_double(ncid, var_id, weights);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid(ncid, "num_links_per_src_field", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_int(ncid, var_id, num_links_per_src_field);
  if (status != NC_NOERR) handle_error(status);

  // check data
  for (unsigned i = 0; i < num_links; ++i)
    if (ref_src_address[i] != src_address[i] - 1)
      PUT_ERR("wrong src_address\n");
  for (unsigned i = 0; i < num_links; ++i)
    if (ref_tgt_address[i] != tgt_address[i] - 1)
      PUT_ERR("wrong tgt_address\n");
  for (unsigned i = 0; i < num_links; ++i)
    if (fabs(ref_weights[i] - weights[i]) > 1e-10)
      PUT_ERR("wrong weight\n");
  for (unsigned i = 0; i < num_src_fields; ++i)
    if (ref_num_links_per_src_field[i] != num_links_per_src_field[i])
      PUT_ERR("wrong number of links per source field\n");

  // clean up
  free(src_address);
  free(tgt_address);
  free(weights);
  free(num_links_per_src_field);

  // close file
  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);
}

#else // HAVE_C_NETCDF

int main(void) {
   return EXIT_SKIP_TEST;
}

#endif
