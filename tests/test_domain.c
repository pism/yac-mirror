/**
 * @file test_domain.c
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
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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

#include "tests.h"

#include "grid.h"
#include "grid_reg2d.h"
#include "communicator.h"
#include "communicator_local.h"
#include "domain.h"

static struct sin_cos_angle sin_cos_angle_new_deg(double angle) {

  double sin_angle = sin(angle * YAC_RAD);
  double cos_angle = cos(angle * YAC_RAD);
  return sin_cos_angle_new(sin_angle, cos_angle);
}

int main (void) {

   { // tests with a single "process"

      struct communicator * comm;

      comm = yac_local_comm_new();

      { // tests setting up of a domain with only a single subdomain

         //---------------
         // setup
         //---------------
         struct grid * grid;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};
         double coordinates_x[4] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};
         double coordinates_y[4] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};

         grid = yac_reg2d_grid_new(coordinates_x, coordinates_y, num_cells,
                                   cyclic);

         struct subdomain subdomain;

         yac_init_subdomain_unstruct(&subdomain, grid, comm, NULL, NULL,
                                 NULL, NULL, NULL, NULL);

         struct domain domain;

         struct subdomain * subdomains[1] = {&subdomain};

         //---------------
         // testing
         //---------------
         yac_init_domain(&domain, comm, subdomains, 1, "dummy");
         yac_enddef_domain(&domain);

         //---------------
         // cleanup
         //---------------
         yac_free_domain(&domain);
         yac_delete_grid(grid);
      }

      { // tests a domain (4x3) that is distributed among two subdomain on the
        // same process:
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
        // the domain is distributed among the subdomains as follows:
        // (index == subdomain id)
        //
        // 0--0--0--0--0--1--1--1--1
        // |     |     |     |     |
        // 0  0  0  0  0  1  1  1  1
        // |     |     |     |     |
        // 0--0--0--0--0--1--1--1--1
        // |     |     |     |     |
        // 0  0  0  0  0  1  1  1  1
        // |     |     |     |     |
        // 0--0--0--0--0--1--1--1--1
        // |     |     |     |     |
        // 0  0  0  0  0  1  1  1  1
        // |     |     |     |     |
        // 0--0--0--0--0--1--1--1--1

         //---------------
         // setup
         //---------------
         struct grid * grid_a, * grid_b;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};
         double coordinates_x[2][4] = {{0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD},
                                       {1*YAC_RAD,2*YAC_RAD,3*YAC_RAD,4*YAC_RAD}};
         double coordinates_y[4] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};

         grid_a = yac_reg2d_grid_new(coordinates_x[0], coordinates_y, num_cells,
                                     cyclic);
         grid_b = yac_reg2d_grid_new(coordinates_x[1], coordinates_y, num_cells,
                                     cyclic);

         struct subdomain subdomain_a;

         int global_corner_ids_a[16] = {0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18};
         unsigned corner_is_on_rank_a[16] = {-1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0};
         int global_cell_ids_a[9] = {0,1,2, 4,5,6, 8,9,10};
         unsigned cell_is_on_rank_a[9] = {-1,-1,0, -1,-1,0, -1,-1,0};
         int global_edge_ids_a[24] = {0,1,2,3,4,5,7,9,10,11,12,13,14,16,18,19,20,21,22,23,25,27,28,29};
         unsigned edge_is_on_rank_a[24] = {-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,0};

         yac_init_subdomain_unstruct(&subdomain_a, grid_a, comm,
                                     global_corner_ids_a, corner_is_on_rank_a,
                                     global_cell_ids_a, cell_is_on_rank_a,
                                     global_edge_ids_a, edge_is_on_rank_a);

         struct subdomain subdomain_b;

         int global_corner_ids_b[16] = {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19};
         unsigned corner_is_on_rank_b[16] = {0,0,-1,-1, 0,0,-1,-1, 0,0,-1,-1, 0,0,-1,-1};
         int global_cell_ids_b[9] = {1,2,3, 5,6,7, 9,10,11};
         unsigned cell_is_on_rank_b[9] = {0,-1,-1, 0,-1,-1, 0,-1,-1};
         int global_edge_ids_b[24] = {2,3,4,5,6,7,8,11,12,13,14,15,16,17,20,21,22,23,24,25,26,28,29,30};
         unsigned edge_is_on_rank_b[24] = {0,0,-1,0,-1,-1,-1,0,0,-1,0,-1,-1,-1,0,0,-1,0,-1,-1,-1,0,-1,-1};

         yac_init_subdomain_unstruct(&subdomain_b, grid_b, comm,
                                     global_corner_ids_b, corner_is_on_rank_b,
                                     global_cell_ids_b, cell_is_on_rank_b,
                                     global_edge_ids_b, edge_is_on_rank_b);

         struct subdomain * subdomains[2];

         subdomains[0] = &subdomain_a;
         subdomains[1] = &subdomain_b;

         struct domain domain;

         yac_init_domain(&domain, comm, subdomains, 2, "dummy");
         yac_enddef_domain(&domain);

         //---------------
         // testing
         //---------------

         //---------------
         // cleanup
         //---------------

         yac_free_domain(&domain);
         yac_delete_grid(grid_a);
         yac_delete_grid(grid_b);
      }
      
      yac_free_communicator(comm);
   }

   { // tests with a four "process"

      // the global domain is a 7x7 grid (4 processes):
      //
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

#define NPROC 4
      struct communicator * comm[NPROC];

      for (int i = 0; i < NPROC; ++i)
         comm[i] = yac_local_comm_new();

      //---------------
      // setup
      //---------------

      struct grid * grid[NPROC];
      unsigned num_cells[NPROC][2] = {{7,3},{4,5},{5,5},{7,3}};
      unsigned cyclic[2] = {0,0};
      double coordinates_x[NPROC][8] = {{0,1,2,3,4,5,6,7},{0,1,2,3,4},
                                        {2,3,4,5,6,7},{0,1,2,3,4,5,6,7}};
      double coordinates_y[NPROC][8] = {{0,1,2,3},{1,2,3,4,5,6},
                                        {1,2,3,4,5,6},{4,5,6,7}};

      for ( unsigned j = 0; j < NPROC; ++j ) {
         for ( unsigned i = 0; i < 8; ++i ) {
            coordinates_x[j][i] *= YAC_RAD;
            coordinates_y[j][i] *= YAC_RAD;
         }
      }

      for (int i = 0; i < NPROC; ++i)
         grid[i] = yac_reg2d_grid_new(coordinates_x[i],
                                      coordinates_y[i],
                                      num_cells[i], cyclic);

      struct subdomain subdomain[NPROC];

      int global_corner_ids[NPROC][36] = {{ 0, 1, 2, 3, 4, 5, 6, 7,
                                            8, 9,10,11,12,13,14,15,
                                           16,17,18,19,20,21,22,23,
                                           24,25,26,27,28,29,30,31},
                                          { 8, 9,10,11,12,
                                           16,17,18,19,20,
                                           24,25,26,27,28,
                                           32,33,34,35,36,
                                           40,41,42,43,44,
                                           48,49,50,51,52},
                                          {10,11,12,13,14,15,
                                           18,19,20,21,22,23,
                                           26,27,28,29,30,31,
                                           34,35,36,37,38,39,
                                           42,43,44,45,46,47,
                                           50,51,52,53,54,55},
                                          {32,33,34,35,36,37,38,39,
                                           40,41,42,43,44,45,46,47,
                                           48,49,50,51,52,53,54,55,
                                           56,57,58,59,60,61,62,63}};
      unsigned corner_is_on_rank[NPROC][36] = {{-1,-1,-1,-1,-1,-1,-1,-1,
                                                -1,-1,-1,-1,-1,-1,-1,-1,
                                                 1, 1, 1,-1,-1,-1, 2, 2},
                                               { 0, 0, 0, 0, 0,
                                                -1,-1,-1, 0, 0,
                                                -1,-1,-1,-1, 2,
                                                -1,-1,-1, 2, 2,
                                                 3, 3, 3,-1, 2,
                                                 3, 3, 3, 3, 3},
                                               { 0, 0, 0, 0, 0, 0,
                                                 1, 0, 0, 0,-1,-1,
                                                 1, 1,-1,-1,-1,-1,
                                                 1,-1,-1,-1,-1,-1,
                                                 3, 1,-1,-1, 3, 3,
                                                 3, 3, 3, 3, 3, 3},
                                               { 1, 1, 1, 2, 2, 2, 2, 2,
                                                -1,-1,-1, 1, 2, 2,-1,-1,
                                                -1,-1,-1,-1,-1,-1,-1,-1,
                                                -1,-1,-1,-1,-1,-1,-1,-1}};
      int global_cell_ids[NPROC][25] = {{ 0, 1, 2, 3, 4, 5, 6,
                                          7, 8, 9,10,11,12,13,
                                         14,15,16,17,18,19,20},
                                        { 7, 8, 9,10,
                                         14,15,16,17,
                                         21,22,23,24,
                                         28,29,30,31,
                                         35,36,37,38},
                                        { 9,10,11,12,13,
                                         16,17,18,19,20,
                                         23,24,25,26,27,
                                         30,31,32,33,34,
                                         37,38,39,40,41},
                                        {28,29,30,31,32,33,34,
                                         35,36,37,38,39,40,41,
                                         42,43,44,45,46,47,48}};
      unsigned cell_is_on_rank[NPROC][25] = {{-1,-1,-1,-1,-1,-1,-1,
                                              -1,-1,-1,-1,-1,-1,-1,
                                               1, 1, 1, 2, 2, 2, 2},
                                             { 0, 0, 0, 0,
                                              -1,-1,-1, 2,
                                              -1,-1,-1, 2,
                                              -1,-1,-1, 2,
                                               3, 3, 3, 3},
                                             { 0, 0, 0, 0, 0,
                                               1,-1,-1,-1,-1,
                                               1,-1,-1,-1,-1,
                                               1,-1,-1,-1,-1,
                                               3, 3, 3, 3, 3},
                                             { 1, 1, 1, 2, 2, 2, 2,
                                               -1, -1, -1, -1, -1, -1, -1,
                                               -1, -1, -1, -1, -1, -1, -1}};

      for (int i = 0; i < NPROC; ++i)
         yac_init_subdomain_unstruct(&subdomain[i], grid[i], comm[i],
                                     global_corner_ids[i], corner_is_on_rank[i],
                                     global_cell_ids[i], cell_is_on_rank[i],
                                     NULL, NULL);

      struct domain l_domain[NPROC];

      struct subdomain * blocks[NPROC];

      for (unsigned i = 0; i < NPROC; ++i)
         blocks[i] = &subdomain[i];

      for (int i = 0; i < NPROC; ++i)
         yac_init_domain(&l_domain[i], comm[i], &blocks[i], 1, "domain");

      // finish domain definition
      for (int i = 0; i < NPROC; ++i)
         yac_enddef_domain(&l_domain[i]);

      //-------------------
      // testing
      //-------------------

      //---------------------------------------
      // clean up
      //---------------------------------------

      for (int i = 0; i < NPROC; ++i)
         yac_free_domain(&l_domain[i]);

      for (int i = 0; i < NPROC; ++i)
         yac_delete_grid(grid[i]);

      for (int i = 0; i < NPROC; ++i)
         yac_free_communicator(comm[i]);

#undef NPROC
   }

   { // test packing and unpacking of domains

      struct communicator * comm;

      comm = yac_local_comm_new();

      { // tests a domain with only a single subdomain, which has no overlap
        // with the packing extent

         //---------------
         // setup
         //---------------
         struct grid * grid;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};

         double coords_x[4] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};
         double coords_y[4] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};

         grid = yac_reg2d_grid_new(coords_x, coords_y, num_cells, cyclic);

         struct subdomain subdomain;

         int global_cell_ids_a[9] = {0,1,2,3,4,5,6,7,8};
         unsigned cell_is_on_rank_a[9] = {-1,-1,-1, -1,-1,-1, -1,-1,-1};

         yac_init_subdomain_unstruct(&subdomain, grid, comm, NULL, NULL,
                                     global_cell_ids_a, cell_is_on_rank_a, NULL, NULL);

         struct domain domain;

         struct subdomain * subdomains[1] = {&subdomain};

         yac_init_domain(&domain, comm, subdomains, 1, "dummy");
         yac_enddef_domain(&domain);

         //---------------
         // testing
         //---------------

         yac_free_domain(&domain);

         //---------------
         // cleanup
         //---------------

         yac_delete_grid(grid);
      }

      { // tests a domain with only a single subdomain

         //---------------
         // setup
         //---------------
         struct grid * grid;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};

         double coords_x[4] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};
         double coords_y[4] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};

         grid = yac_reg2d_grid_new(coords_x, coords_y, num_cells, cyclic);

         struct subdomain subdomain;

         int global_cell_ids_a[9] = {0,1,2,3,4,5,6,7,8};
         unsigned cell_is_on_rank_a[9] = {-1,-1,-1, -1,-1,-1, -1,-1,-1};

         yac_init_subdomain_unstruct(&subdomain, grid, comm, NULL, NULL,
                                     global_cell_ids_a, cell_is_on_rank_a, NULL, NULL);

         struct domain domain;

         struct subdomain * subdomains[1] = {&subdomain};

         yac_init_domain(&domain, comm, subdomains, 1, "dummy");
         yac_enddef_domain(&domain);

         //---------------
         // testing
         //---------------

         //---------------
         // cleanup
         //---------------

         yac_delete_grid(grid);
      }

      { // tests a domain (4x3) that is distributed among two subdomain on the
        // same process

         //---------------
         // setup
         //---------------
         struct grid * grid_a, * grid_b;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};

         double coords_x[5] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD,4*YAC_RAD};
         double coords_y[4] = {0*YAC_RAD,1*YAC_RAD,2*YAC_RAD,3*YAC_RAD};

         grid_a = yac_reg2d_grid_new(coords_x, coords_y, num_cells, cyclic);
         grid_b = yac_reg2d_grid_new(coords_x+1, coords_y, num_cells, cyclic);

         struct subdomain subdomain_a;

         int global_corner_ids_a[16] = {0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18};
         unsigned corner_is_on_rank_a[16] = {-1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0};
         int global_cell_ids_a[9] = {0,1,2, 4,5,6, 8,9,10};
         unsigned cell_is_on_rank_a[9] = {-1,-1,0, -1,-1,0, -1,-1,0};
         int global_edge_ids_a[24] = {0,1,2,3,4,5,7,9,10,11,12,13,14,16,18,19,20,21,22,23,25,27,28,29};
         unsigned edge_is_on_rank_a[24] = {-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,0};

         yac_init_subdomain_unstruct(&subdomain_a, grid_a, comm,
                                     global_corner_ids_a, corner_is_on_rank_a,
                                     global_cell_ids_a, cell_is_on_rank_a,
                                     global_edge_ids_a, edge_is_on_rank_a);

         struct subdomain subdomain_b;

         int global_corner_ids_b[16] = {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19};
         unsigned corner_is_on_rank_b[16] = {0,0,-1,-1, 0,0,-1,-1, 0,0,-1,-1, 0,0,-1,-1};
         int global_cell_ids_b[9] = {1,2,3, 5,6,7, 9,10,11};
         unsigned cell_is_on_rank_b[9] = {0,-1,-1, 0,-1,-1, 0,-1,-1};
         int global_edge_ids_b[24] = {2,3,4,5,6,7,8,11,12,13,14,15,16,17,20,21,22,23,24,25,26,28,29,30};
         unsigned edge_is_on_rank_b[24] = {0,0,-1,0,-1,-1,-1,0,0,-1,0,-1,-1,-1,0,0,-1,0,-1,-1,-1,0,-1,-1};

         yac_init_subdomain_unstruct(&subdomain_b, grid_b, comm,
                                     global_corner_ids_b, corner_is_on_rank_b,
                                     global_cell_ids_b, cell_is_on_rank_b,
                                     global_edge_ids_b, edge_is_on_rank_b);

         struct subdomain * subdomains[2];

         subdomains[0] = &subdomain_a;
         subdomains[1] = &subdomain_b;

         struct domain domain;

         yac_init_domain(&domain, comm, subdomains, 2, "dummy");
         yac_enddef_domain(&domain);

         //---------------
         // testing
         //---------------

         //---------------
         // cleanup
         //---------------
         yac_free_domain(&domain);
         yac_delete_grid(grid_a);
         yac_delete_grid(grid_b);
      }

      yac_free_communicator(comm);
   }
   
   yac_comm_finalize();

   return TEST_EXIT_CODE;
}

