/**
 * @file test_data_exchange_direct.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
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
#include "communicator.h"
#include "communicator_local.h"
#include "domain.h"
#include "points.h"
#include "data_exchange.h"
#include "direct_data_exchange.h"
#include "grid.h"
#include "grid_reg2d.h"

int main(void) {

   { // direct exchange between two global domains, which are each on a single process

      //---------------
      // setup
      //---------------

      // each global domain consists of a 2x2 grid (graphics shows global corner and cell ids)
      //
      // 6---7---8
      // | 2 | 3 |
      // 3---4---5
      // | 0 | 1 |
      // 0---1---2

      // comm worlds on both processes
      struct communicator * comm_p1, * comm_p2;

      comm_p1 = local_comm_new();
      comm_p2 = local_comm_new();
      
      // named comms for the domains on both processes
      struct communicator * comm_named_p1, * comm_named_p2;

      comm_named_p1 = named_local_comm_new(comm_p1, "P1");
      comm_named_p2 = named_local_comm_new(comm_p2, "P2");

         // define a domain on P1

         struct grid * grid_p1;
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};

         grid_p1 = reg2d_grid_new(NULL, NULL, num_cells, cyclic);

         struct subdomain subdomain_p1;

         int global_corner_ids_p1[9] = {0,1,2,3,4,5,6,7,8};
         unsigned corner_is_on_rank_p1[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
         int global_cell_ids_p1[4] = {0,1,2,3};
         unsigned cell_is_on_rank_p1[4] = {-1,-1,-1,-1};
         int global_edge_ids_p1[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
         unsigned edge_is_on_rank_p1[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

         init_subdomain_unstruct(&subdomain_p1, grid_p1, comm_named_p1,
                                 global_corner_ids_p1, corner_is_on_rank_p1,
                                 global_cell_ids_p1, cell_is_on_rank_p1,
                                 global_edge_ids_p1, edge_is_on_rank_p1);

         struct domain l_domain_p1;

         struct subdomain * blocks_p1[1] = {&subdomain_p1};

         init_domain(&l_domain_p1, comm_named_p1, blocks_p1, 1, "domain_p1");

         // define a domain on P2, which matches the one on P1

         struct grid * grid_p2;

         grid_p2 = reg2d_grid_new(NULL, NULL, num_cells, cyclic);

         struct subdomain subdomain_p2;

         int global_corner_ids_p2[9] = {0,1,2,3,4,5,6,7,8};
         unsigned corner_is_on_rank_p2[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
         int global_cell_ids_p2[4] = {0,1,2,3};
         unsigned cell_is_on_rank_p2[4] = {-1,-1,-1,-1};
         int global_edge_ids_p2[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
         unsigned edge_is_on_rank_p2[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

         init_subdomain_unstruct(&subdomain_p2, grid_p2, comm_named_p2,
                                 global_corner_ids_p2, corner_is_on_rank_p2,
                                 global_cell_ids_p2, cell_is_on_rank_p2,
                                 global_edge_ids_p2, edge_is_on_rank_p2);

         struct domain l_domain_p2;

         struct subdomain * blocks_p2[1] = {&subdomain_p2};

         init_domain(&l_domain_p2, comm_named_p2, blocks_p2, 1, "domain_p2");

         // finish domain definition
         enddef_domain(&l_domain_p1);
         enddef_domain(&l_domain_p2);

      //---------------
      // testing
      //---------------

      // initiate the direct data transfer on P1
      struct data_exchange exchange_p1;
      
      init_direct_data_exchange(&exchange_p1, &l_domain_p1, "domain_p2",
                                comm_p1, CELL);

      // initiate the direct data transfer on P2
      struct data_exchange exchange_p2;
      
      init_direct_data_exchange(&exchange_p2, &l_domain_p2, "domain_p1",
                                comm_p2, CELL);

      // finish initialisation
      enddef_data_exchange(&exchange_p1);
      enddef_data_exchange(&exchange_p2);

      // put data on P1
      double send_buffer[4] = {1,2,3,4};
      double * send_buffers_per_block[1];
      send_buffers_per_block[0] = send_buffer;

      exchange_data_put(exchange_p1, send_buffers_per_block);

      // get data on P2
      double recv_buffer[4] = {-1,-1,-1,-1};
      double * recv_buffers_per_block[1];
      recv_buffers_per_block[0] = recv_buffer;

      exchange_data_get(exchange_p2, recv_buffers_per_block);

      unsigned i;

      for (i = 0; i < 4; ++i)
         if (send_buffer[i] != recv_buffer[i])
            PUT_ERR("error in exchange_data_get\n")

      //---------------
      // cleanup
      //---------------

      free_data_exchange(&exchange_p1);
      free_data_exchange(&exchange_p2);

      free_domain(&l_domain_p1);
      free_domain(&l_domain_p2);

      free_communicator(comm_p1);
      free_communicator(comm_p2);

      free_communicator(comm_named_p1);
      free_communicator(comm_named_p2);
   }

   { // direct exchange between two domains, which are each on a two process

      //---------------
      // setup
      //---------------

      // both global domains consist of a 3x3 grid with the following global corner,
      // cell, and edge ids
      // 12--21--13--22--14--23--15
      //  |       |       |       |
      // 15  06  17  07  19  08  20
      //  |       |       |       |
      // 08--14--09--16--10--18--11
      //  |       |       |       |
      // 08  03  10  04  12  05  13
      //  |       |       |       |
      // 04--07--05--09--06--11--07
      //  |       |       |       |
      // 01  00  03  01  05  02  06
      //  |       |       |       |
      // 00--00--01--02--02--04--03
      // global domain 0 is distributed as follows
      // (index == domain rank):
      // 0--0--0--0--0--0--0
      // |     |     |     |
      // 0  0  0  0  0  0  0
      // |     |     |     |
      // 0--0--0--0--0--0--0
      // |     |     |     |
      // 0  0  0  0  0  1  1
      // |     |     |     |
      // 1--1--1--1--1--1--1
      // |     |     |     |
      // 1  1  1  1  1  1  1
      // |     |     |     |
      // 1--1--1--1--1--1--1
      // global domain 1 is distributed as follows
      // (index == domain rank):
      // 0--0--0--1--1--1--1
      // |     |     |     |
      // 0  0  0  1  1  1  1
      // |     |     |     |
      // 0--0--0--0--1--1--1
      // |     |     |     |
      // 0  0  0  0  1  1  1
      // |     |     |     |
      // 0--0--0--0--1--1--1
      // |     |     |     |
      // 0  0  0  0  1  1  1
      // |     |     |     |
      // 0--0--0--0--1--1--1

      unsigned i;

      // comm worlds on both processes
      struct communicator * comm[4];

      for (i = 0; i < 4; ++i)
         comm[i] = local_comm_new();
      
      // named comms for the domains on both processes
      struct communicator * comm_named[4];

      comm_named[0] = named_local_comm_new(comm[0], "P1");
      comm_named[1] = named_local_comm_new(comm[1], "P1");
      comm_named[2] = named_local_comm_new(comm[2], "P2");
      comm_named[3] = named_local_comm_new(comm[3], "P2");

         // define the local grid parts

         struct grid * grid[4];
         unsigned num_cells[4][2] = {{3,2},{3,2},{2,3},{2,3}};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 4; ++i)
            grid[i] = reg2d_grid_new(NULL, NULL, num_cells[i], cyclic);

         int global_corner_ids[4][12] = {{4,5,6,7,8,9,10,11,12,13,14,15},
                                         {0,1,2,3,4,5,6,7,8,9,10,11},
                                         {0,1,2,4,5,6,8,9,10,12,13,14},
                                         {1,2,3,5,6,7,9,10,11,13,14,15}};
         unsigned corner_is_on_rank[4][12] = {{1,1,1,1,-1,-1,-1,-1,-1,-1,-1,-1},
                                              {-1,-1,-1,-1,-1,-1,-1,-1,0,0,0,0},
                                              {-1,-1,1,-1,-1,1,-1,-1,1,-1,-1,1},
                                              {0,-1,-1,0,-1,-1,0,-1,-1,0,-1,-1}};
         int global_cell_ids[4][6]    = {{3,4,5,6,7,8},
                                         {0,1,2,3,4,5},
                                         {0,1,3,4,6,7},
                                         {1,2,4,5,7,8}};
         unsigned cell_is_on_rank[4][6]    = {{-1,-1,1,-1,-1,-1},
                                              {-1,-1,-1,0,0,-1},
                                              {-1,-1,-1,-1,-1,1},
                                              {0,-1,0,-1,-1,-1}};
         int global_edge_ids[4][17]   = {{7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23},
                                         {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,18},
                                         {0,1,2,3,5,7,8,9,10,12,14,15,16,17,19,21,22},
                                         {2,3,4,5,6,9,10,11,12,13,16,17,18,19,20,22,23}};
         unsigned edge_is_on_rank[4][17]   = {{1,-1,1,-1,1,-1,1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                                              {-1,-1,-1,-1,-1,-1,-1,-1,0,-1,0,-1,0,-1,0,0,0},
                                              {-1,-1,-1,-1,1,-1,-1,-1,-1,1,-1,-1,-1,-1,1,-1,1},
                                              {0,0,-1,-1,-1,0,0,-1,-1,-1,0,0,-1,-1,-1,-1,-1}};

         struct subdomain subdomain[4];

         for (i = 0; i < 4; ++i)
            init_subdomain_unstruct(subdomain+i, grid[i], comm_named[i],
                                    global_corner_ids[i],
                                    corner_is_on_rank[i],
                                    global_cell_ids[i],
                                    cell_is_on_rank[i],
                                    global_edge_ids[i],
                                    edge_is_on_rank[i]);

         struct domain l_domain[4];

         char * domain_name[4] = {"domain_1","domain_1","domain_2","domain_2"};

         struct subdomain * blocks[1];

         for (i = 0; i < 4; ++i) {
            blocks[0] = subdomain + i;
            init_domain(l_domain+i, comm_named[i], blocks, 1,
                             domain_name[i]);
         }

         for (i = 0; i < 4; ++i)
            enddef_domain(&l_domain[i]);

      //---------------
      // testing
      //---------------

      // initiate the direct data transfer
      struct data_exchange exchange[4];

      for (i = 0; i < 4; ++i)
         init_direct_data_exchange(exchange+i, l_domain+i,
                                   domain_name[3-i], comm[i], CELL);

      // finish initialisation
      for (i = 0; i < 4; ++i)
         enddef_data_exchange(exchange+i);

      {
         // put data on P1
         double send_buffer[2][6] = {{3,4,-1,6,7,8}, {0,1,2,-1,-1,5}};
         double * send_buffers_per_block[2];

         send_buffers_per_block[0] = send_buffer[0];
         send_buffers_per_block[1] = send_buffer[1];

         exchange_data_put(exchange[0], send_buffers_per_block+0);
         exchange_data_put(exchange[1], send_buffers_per_block+1);

         // get data on P2
         double recv_buffer[2][6] = {{-1,-1,-1,-1,-1,-1}, {-1,-1,-1,-1,-1,-1}};
         double * recv_buffers_per_block[2];

         recv_buffers_per_block[0] = recv_buffer[0];
         recv_buffers_per_block[1] = recv_buffer[1];

         exchange_data_get(exchange[2], recv_buffers_per_block+0);
         exchange_data_get(exchange[3], recv_buffers_per_block+1);

         unsigned j;

         double ref_recv_buffer[2][6] = {{0,1,3,4,6,-1}, {-1,2,-1,5,7,8}};

         for (i = 0; i < 2; ++i)
            for (j = 0; j < 6; ++j)
               if (ref_recv_buffer[i][j] != recv_buffer[i][j])
                  PUT_ERR("error in exchange_data_get\n")
      }
      {
         // get data on P1
         double recv_buffer[2][6] = {{-1,-1,-1,-1,-1,-1}, {-1,-1,-1,-1,-1,-1}};
         double * recv_buffers_per_block[2];

         recv_buffers_per_block[0] = recv_buffer[0];
         recv_buffers_per_block[1] = recv_buffer[1];

         exchange_data_get_async(exchange[0], recv_buffers_per_block+0);
         exchange_data_get_async(exchange[1], recv_buffers_per_block+1);

         // put data on P2
         double send_buffer[2][6] = {{0,1,3,4,6,-7}, {-1,2,-1,5,7,8}};
         double * send_buffers_per_block[2];

         send_buffers_per_block[0] = send_buffer[0];
         send_buffers_per_block[1] = send_buffer[1];

         exchange_data_put(exchange[2], send_buffers_per_block+0);
         exchange_data_put(exchange[3], send_buffers_per_block+1);

         exchange_data_sync(exchange[0]);
         exchange_data_sync(exchange[1]);

         unsigned j;

         double ref_recv_buffer[2][6] = {{3,4,-1,6,7,8}, {0,1,2,-1,-1,5}};

         for (i = 0; i < 2; ++i)
            for (j = 0; j < 6; ++j)
               if (ref_recv_buffer[i][j] != recv_buffer[i][j])
                  PUT_ERR("error in exchange_data_get\n")
      }

      //---------------
      // cleanun
      //---------------

      for (i = 0; i < 4; ++i)
         free_data_exchange(exchange+i);

      for (i = 0; i < 4; ++i)
         free_domain(l_domain+i);

      for (i = 0; i < 4; ++i)
         free_communicator(comm[i]);

      for (i = 0; i < 4; ++i)
         free_communicator(comm_named[i]);
   }

   { // direct exchange between two domains, which are each on one
     // process and have two blocks each

      //---------------
      // setup
      //---------------

      // both global domains have the same 3x3 grid as in the test before, however
      // instead of being distributed among two processes each global domain is on
      // a single process with two subdomains

      unsigned i;

      // comm worlds on both processes
      struct communicator * comm[2];

      for (i = 0; i < 2; ++i)
         comm[i] = local_comm_new();
      
      // named comms for the domains on both processes
      struct communicator * comm_named[2];

      comm_named[0] = named_local_comm_new(comm[0], "P1");
      comm_named[1] = named_local_comm_new(comm[1], "P2");

         // define the local grid parts

         struct grid * grid[4];
         unsigned num_cells[4][2] = {{3,2},{3,2},{2,3},{2,3}};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 4; ++i)
            grid[i] = reg2d_grid_new(NULL, NULL, num_cells[i], cyclic);

         int global_corner_ids[4][12] = {{4,5,6,7,8,9,10,11,12,13,14,15},
                                         {0,1,2,3,4,5,6,7,8,9,10,11},
                                         {0,1,2,4,5,6,8,9,10,12,13,14},
                                         {1,2,3,5,6,7,9,10,11,13,14,15}};
         unsigned corner_is_on_rank[4][12] = {{0,0,0,0,-1,-1,-1,-1,-1,-1,-1,-1},
                                              {-1,-1,-1,-1,-1,-1,-1,-1,0,0,0,0},
                                              {-1,-1,0,-1,-1,0,-1,-1,0,-1,-1,0},
                                              {0,-1,-1,0,-1,-1,0,-1,-1,0,-1,-1}};
         int global_cell_ids[4][6]    = {{3,4,5,6,7,8},
                                         {0,1,2,3,4,5},
                                         {0,1,3,4,6,7},
                                         {1,2,4,5,7,8}};
         unsigned cell_is_on_rank[4][6]    = {{-1,-1,0,-1,-1,-1},
                                              {-1,-1,-1,0,0,-1},
                                              {-1,-1,-1,-1,-1,0},
                                              {0,-1,0,-1,-1,-1}};
         int global_edge_ids[4][17]   = {{7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23},
                                         {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,18},
                                         {0,1,2,3,5,7,8,9,10,12,14,15,16,17,19,21,22},
                                         {2,3,4,5,6,9,10,11,12,13,16,17,18,19,20,22,23}};
         unsigned edge_is_on_rank[4][17]   = {{0,-1,0,-1,0,-1,0,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                                              {-1,-1,-1,-1,-1,-1,-1,-1,0,-1,0,-1,0,-1,0,0,0},
                                              {-1,-1,-1,-1,0,-1,-1,-1,-1,0,-1,-1,-1,-1,0,-1,0},
                                              {0,0,-1,-1,-1,0,0,-1,-1,-1,0,0,-1,-1,-1,-1,-1}};

         struct subdomain subdomain[4];

         for (i = 0; i < 4; ++i)
            init_subdomain_unstruct(subdomain+i, grid[i], comm_named[i>>1],
                                    global_corner_ids[i],
                                    corner_is_on_rank[i],
                                    global_cell_ids[i],
                                    cell_is_on_rank[i],
                                    global_edge_ids[i],
                                    edge_is_on_rank[i]);

         struct domain l_domain[2];

         char * domain_name[2] = {"domain_1","domain_2"};

         struct subdomain * blocks[2];

         for (i = 0; i < 2; ++i) {
            blocks[0] = subdomain + 2 * i;
            blocks[1] = subdomain + 2 * i + 1;
            init_domain(l_domain+i, comm_named[i], blocks, 2,
                             domain_name[i]);
         }

         for (i = 0; i < 2; ++i)
            enddef_domain(&l_domain[i]);

      //---------------
      // testing
      //---------------

      // initiate the direct data transfer
      struct data_exchange exchange[2];

      for (i = 0; i < 2; ++i)
         init_direct_data_exchange(exchange+i, l_domain+i,
                                   domain_name[1-i], comm[i], CELL);

      // finish initialisation
      for (i = 0; i < 2; ++i)
         enddef_data_exchange(exchange+i);

      {
         // put data on P1
         double send_buffer[2][6] = {{3,4,-1,6,7,8}, {0,1,2,-1,-1,5}};
         double * send_buffers_per_block[2];

         send_buffers_per_block[0] = send_buffer[0];
         send_buffers_per_block[1] = send_buffer[1];

         exchange_data_put(exchange[0], send_buffers_per_block);

         // get data on P2
         double recv_buffer[2][6] = {{-1,-1,-1,-1,-1,-1}, {-1,-1,-1,-1,-1,-1}};
         double * recv_buffers_per_block[2];

         recv_buffers_per_block[0] = recv_buffer[0];
         recv_buffers_per_block[1] = recv_buffer[1];

         exchange_data_get(exchange[1], recv_buffers_per_block);

         unsigned j;

         double ref_recv_buffer[2][6] = {{0,1,3,4,6,-1}, {-1,2,-1,5,7,8}};

         for (i = 0; i < 2; ++i)
            for (j = 0; j < 6; ++j)
               if (ref_recv_buffer[i][j] != recv_buffer[i][j])
                  PUT_ERR("error in exchange_data_get\n")
      }
      {
         // get data on P1
         double recv_buffer[2][6] = {{-1,-1,-1,-1,-1,-1}, {-1,-1,-1,-1,-1,-1}};
         double * recv_buffers_per_block[2];

         recv_buffers_per_block[0] = recv_buffer[0];
         recv_buffers_per_block[1] = recv_buffer[1];

         exchange_data_get_async(exchange[0], recv_buffers_per_block);

         // put data on P2
         double send_buffer[2][6] = {{0,1,3,4,6,-7}, {-1,2,-1,5,7,8}};
         double * send_buffers_per_block[2];

         send_buffers_per_block[0] = send_buffer[0];
         send_buffers_per_block[1] = send_buffer[1];

         exchange_data_put(exchange[1], send_buffers_per_block);

         exchange_data_sync(exchange[1]);

         unsigned j;

         double ref_recv_buffer[2][6] = {{3,4,-1,6,7,8}, {0,1,2,-1,-1,5}};

         for (i = 0; i < 2; ++i)
            for (j = 0; j < 6; ++j)
               if (ref_recv_buffer[i][j] != recv_buffer[i][j])
                  PUT_ERR("error in exchange_data_get\n")
      }

      //---------------
      // cleanup
      //---------------

      for (i = 0; i < 2; ++i)
         free_data_exchange(exchange+i);

      for (i = 0; i < 2; ++i)
         free_domain(l_domain+i);

      for (i = 0; i < 2; ++i)
         free_communicator(comm[i]);

      for (i = 0; i < 2; ++i)
         free_communicator(comm_named[i]);
   }

   comm_finalize();

   return TEST_EXIT_CODE;
}
