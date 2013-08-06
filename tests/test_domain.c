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

#include <stdlib.h>
#include <stdio.h>

#include "tests.h"

#include "grid.h"
#include "grid_reg2d.h"
#include "communicator.h"
#include "communicator_local.h"
#include "domain.h"

int main (void) {

   { // tests with a single "process"

      struct communicator comm;

      init_local_comm(&comm);

      { // tests setting up of a domain with only a single subdomain

         //---------------
         // setup
         //---------------
         struct grid * grid;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};

         grid = reg2d_grid_new(NULL, NULL, num_cells, cyclic);

         struct subdomain subdomain;

         init_subdomain_unstruct(&subdomain, grid, comm, NULL, NULL,
                                 NULL, NULL, NULL, NULL);

         struct domain domain;

         struct subdomain * subdomains[1] = {&subdomain};

         //---------------
         // testing
         //---------------
         init_domain(&domain, &comm, subdomains, 1, "dummy");
         enddef_domain(&domain);

         //---------------
         // cleanup
         //---------------
         free_domain(&domain);
         delete_grid(grid);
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

         grid_a = reg2d_grid_new(NULL, NULL, num_cells, cyclic);
         grid_b = reg2d_grid_new(NULL, NULL, num_cells, cyclic);

         struct subdomain subdomain_a;

         int global_corner_ids_a[16] = {0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18};
         unsigned corner_is_on_rank_a[16] = {-1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0};
         int global_cell_ids_a[9] = {0,1,2, 4,5,6, 8,9,10};
         unsigned cell_is_on_rank_a[9] = {-1,-1,0, -1,-1,0, -1,-1,0};
         int global_edge_ids_a[24] = {0,1,2,3,4,5,7,9,10,11,12,13,14,16,18,19,20,21,22,23,25,27,28,29};
         unsigned edge_is_on_rank_a[24] = {-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,0};

         init_subdomain_unstruct(&subdomain_a, grid_a, comm,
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

         init_subdomain_unstruct(&subdomain_b, grid_b, comm,
                                 global_corner_ids_b, corner_is_on_rank_b,
                                 global_cell_ids_b, cell_is_on_rank_b,
                                 global_edge_ids_b, edge_is_on_rank_b);

         struct subdomain * subdomains[2];

         subdomains[0] = &subdomain_a;
         subdomains[1] = &subdomain_b;

         struct domain domain;

         init_domain(&domain, &comm, subdomains, 2, "dummy");
         enddef_domain(&domain);

         //---------------
         // testing
         //---------------

         // cell halo exchange tests
         {
            double cell_data_a[9] = {0,1,-1,4,5,-6,8,9,-1};
            double cell_data_b[9] = {-1,2,3,-1,6,7,-1,10,11};
            double * cell_data[2] = {cell_data_a, cell_data_b};

            update_halo_data(domain, cell_data, CELL);

            double cell_ref_data_a[9] = {0,1,2,4,5,6,8,9,10};
            double cell_ref_data_b[9] = {1,2,3,5,6,7,9,10,11};

            unsigned i;

            for (i = 0; i < 9; ++i) {

               if (cell_ref_data_a[i] != cell_data_a[i] ||
                   cell_ref_data_b[i] != cell_data_b[i])
                  PUT_ERR("error in update_halo_data cell\n")
            }
         }

         // corner halo exchange tests
         {
            double corner_data_a[16] = {0,1,2,-1, 5,6,7,-1, 10,11,12,-1, 15,16,17,-1};
            double corner_data_b[16] = {-1,-1,3,4, -1,-1,8,9, -1,-1,13,14, -1,-1,18,19};
            double * corner_data[2] = {corner_data_a, corner_data_b};

            update_halo_data(domain, corner_data, CORNER);

            double corner_ref_data_a[16] = {0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18};
            double corner_ref_data_b[16] = {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19};

            unsigned i;

            for (i = 0; i < 16; ++i) {

               if (corner_ref_data_a[i] != corner_data_a[i] ||
                   corner_ref_data_b[i] != corner_data_b[i])
                  PUT_ERR("error in update_halo_data corner\n")
            }
         }

         // corner halo exchange tests
         {
            double edge_data_a[24] = {0,1,2,3,-1,5,-1,9,10,11,12,-1,14,-1,18,19,20,21,-4,23,-1,27,28,-1};
            double edge_data_b[24] = {-1,-1,4,-1,6,7,8,-1,-1,13,-1,15,16,17,-1,-1,22,-1,24,25,26,-1,29,30};
            double * edge_data[2] = {edge_data_a, edge_data_b};

            update_halo_data(domain, edge_data, EDGE);

            double edge_ref_data_a[24] = {0,1,2,3,4,5,7,9,10,11,12,13,14,16,18,19,20,21,22,23,25,27,28,29};
            double edge_ref_data_b[24] = {2,3,4,5,6,7,8,11,12,13,14,15,16,17,20,21,22,23,24,25,26,28,29,30};

            unsigned i;

            for (i = 0; i < 24; ++i) {

               if (edge_ref_data_a[i] != edge_data_a[i] ||
                   edge_ref_data_b[i] != edge_data_b[i])
                  PUT_ERR("error in update_halo_data edge\n")
            }
         }

         // is_halo_point test
         {
            { // corner points
               unsigned i;

               for (i = 0; i < 16; ++i) {

                  unsigned a, b;

                  a = (is_halo_value(&domain, 0, CORNER, i, NULL))?1:0;
                  b = (corner_is_on_rank_a[i] == (unsigned)-1)?0:1;

                  if (a^b) PUT_ERR("error in is_halo_value corner\n");

                  a = (is_halo_value(&domain, 1, CORNER, i, NULL))?1:0;
                  b = (corner_is_on_rank_b[i] == (unsigned)-1)?0:1;

                  if (a^b) PUT_ERR("error in is_halo_value corner\n");
               }
            }

            { // cell points
               unsigned i;

               for (i = 0; i < 9; ++i) {

                  unsigned a, b;

                  a = (is_halo_value(&domain, 0, CELL, i, NULL))?1:0;
                  b = (cell_is_on_rank_a[i] == (unsigned)-1)?0:1;

                  if (a^b) PUT_ERR("error in is_halo_value cell\n");

                  a = (is_halo_value(&domain, 1, CELL, i, NULL))?1:0;
                  b = (cell_is_on_rank_b[i] == (unsigned)-1)?0:1;

                  if (a^b) PUT_ERR("error in is_halo_value cell\n");
               }
            }

            { // edge points
               unsigned i;

               for (i = 0; i < 16; ++i) {

                  unsigned a, b;

                  a = (is_halo_value(&domain, 0, EDGE, i, NULL))?1:0;
                  b = (edge_is_on_rank_a[i] == (unsigned)-1)?0:1;

                  if (a^b) PUT_ERR("error in is_halo_value edge\n");

                  a = (is_halo_value(&domain, 1, EDGE, i, NULL))?1:0;
                  b = (edge_is_on_rank_b[i] == (unsigned)-1)?0:1;

                  if (a^b) PUT_ERR("error in is_halo_value edge\n");
               }
            }
         }

         //---------------
         // cleanup
         //---------------

         free_domain(&domain);
         delete_grid(grid_a);
         delete_grid(grid_b);
      }
      
      free_communicator(&comm);
   }

   { // tests with "two parallel processes"

      //---------------
      // setup
      //---------------

      struct communicator comm[2];

      unsigned i, j;

      for (i = 0; i < 2; ++i)
         init_local_comm(comm + i);

      {
         // the following shows the global corner, cell, and edge ids of the domain being used in the following tests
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

         // the domain is distributed among two processes with two subdomains each
         // the partitioning is as follows:
         // xy (x == process; y == subdomain)
         //
         //       00--00--00--00--00--10--10--10--10
         //       |       |       |       |       |
         //       00  00  00  00  00  10  10  10  10
         //       |       |       |       |       |
         //       00--00--00--00--00--10--10--10--10
         //       |       |       |       |       |
         //       00  00  00  00  00  10  10  10  10
         //       |       |       |       |       |
         //       11--11--11--11--10--10--10--10--10
         //       |       |       |       |       |
         //       11  11  11  11  01  01  01  01  01
         //       |       |       |       |       |
         //       11--11--11--11--01--01--01--01--01
         //       |       |       |       |       |
         //       11  11  11  11  01  01  01  01  01
         //       |       |       |       |       |
         //       11--11--11--11--01--01--01--01--01

         struct grid * grid[4];
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 4; ++i)
            grid[i] = reg2d_grid_new(NULL, NULL, num_cells, cyclic);

         struct subdomain subdomain[4];

         int global_corner_ids[4][9] = {{10,11,12,15,16,17,20,21,22}, {12,13,14,17,18,19,22,23,24}, {2,3,4,7,8,9,12,13,14}, {0,1,2,5,6,7,10,11,12}};
         unsigned corner_is_on_rank[4][9] ={{1,1,1,-1,-1,-1,-1,-1,-1}, {-1,-1,-1,0,-1,-1,0,-1,-1}, {-1,-1,-1,-1,-1,-1,1,1,1}, {-1,-1,0,-1,-1,0,-1,-1,1}};
         int global_cell_ids[4][4] ={{8,9,12,13}, {10,11,14,15}, {2,3,6,7}, {0,1,4,5}};
         unsigned cell_is_on_rank[4][4] ={{-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}};
         int global_edge_ids[4][12] ={{18,19,20,21,23,27,28,29,30,32,36,37}, {22,23,24,25,26,31,32,33,34,35,38,39}, {4,5,6,7,8,13,14,15,16,17,22,24}, {0,1,2,3,5,9,10,11,12,14,18,20}};
         unsigned edge_is_on_rank[4][12] ={{1,-1,1,-1,-1,-1,-1,-1,-1,-1,-1,-1}, {-1,0,-1,-1,-1,-1,0,-1,-1,-1,-1,-1}, {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,1,1}, {-1,-1,-1,-1,0,-1,-1,-1,-1,0,-1,-1}};

         for (i = 0; i < 4; ++i)
            init_subdomain_unstruct(subdomain + i, grid[i], comm[i&1],
                                    global_corner_ids[i], corner_is_on_rank[i],
                                    global_cell_ids[i], cell_is_on_rank[i],
                                    global_edge_ids[i], edge_is_on_rank[i]);

         struct subdomain * subdomains[2][2] = {{subdomain+0,subdomain+2},
                                                {subdomain+1,subdomain+3}};

         struct domain domain[2];

         for (i = 0; i < 2; ++i)
            init_domain(domain + i, comm + i, subdomains[i], 2, "dummy");
         for (i = 0; i < 2; ++i)
            enddef_domain(&domain[i]);

         //---------------
         // testing
         //---------------

         { // cell halo exchange tests (no halo cells defined)
            double cell_data_input[4][4] = {{0,0,0,0}, {1,1,1,1}, {2,2,2,2}, {3,3,3,3}};
            double * cell_data[2][2] = {{cell_data_input[0], cell_data_input[2]},
                                        {cell_data_input[1], cell_data_input[3]}};

            for (i = 0; i < 2; ++i)
               update_halo_data_async(domain[i], cell_data[i], CELL);

            for (i = 0; i < 2; ++i)
               update_halo_data_sync(domain[i], CELL);

            double cell_ref_data[4][4] = {{0,0,0,0}, {1,1,1,1}, {2,2,2,2}, {3,3,3,3}};

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (cell_data_input[i][j] != cell_ref_data[i][j])
                     PUT_ERR("error in update_halo_data cell\n")
         }

         { // corner halo exchange tests (no halo cells defined)
            double corner_data_input[4][9] = {{-1,-1,-1,15,16,17,20,21,22}, {12,13,14,-1,18,19,-1,23,24}, {2,3,4,7,8,9,-1,-1,-1}, {0,1,-1,5,6,-1,10,11,-1}};
            double * corner_data[2][2] = {{corner_data_input[0], corner_data_input[2]},
                                        {corner_data_input[1], corner_data_input[3]}};

            for (i = 0; i < 2; ++i)
               update_halo_data_async(domain[i], corner_data[i], CORNER);

            for (i = 0; i < 2; ++i)
               update_halo_data_sync(domain[i], CORNER);

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (corner_data_input[i][j] != global_corner_ids[i][j])
                     PUT_ERR("error in update_halo_data corner\n")
         }

         { // edge halo exchange tests (no halo cells defined)
            double edge_data_input[4][12] = {{-1,19,-1,21,23,27,28,29,30,32,36,37}, {22,-1,24,25,26,31,-1,33,34,35,38,39}, {4,5,6,7,8,13,14,15,16,17,-1,-1}, {0,1,2,3,-1,9,10,11,12,-1,18,20}};
            double * edge_data[2][2] = {{edge_data_input[0], edge_data_input[2]},
                                        {edge_data_input[1], edge_data_input[3]}};

            for (i = 0; i < 2; ++i)
               update_halo_data_async(domain[i], edge_data[i], EDGE);

            for (i = 0; i < 2; ++i)
               update_halo_data_sync(domain[i], EDGE);

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (edge_data_input[i][j] != global_edge_ids[i][j])
                     PUT_ERR("error in update_halo_data edge\n")
         }

         //---------------
         // cleanup
         //---------------

         for (i = 0; i < 2; ++i)
            free_domain(domain + i);
         for (i = 0; i < 4; ++i)
            free(grid[i]);
      }

      for (i = 0; i < 2; ++i)
         free_communicator(comm + i);
   }

   { // tests with "four parallel processes" with one subdomain each

      //---------------
      // setup
      //---------------
      struct communicator comm[4];

      unsigned i, j;

      for (i = 0; i < 4; ++i)
         init_local_comm(comm + i);

      {
         // the following shows the global corner, cell, and edge ids of the domain being used in the following tests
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

         // the domain is distributed among four processes with one subdomains each
         // the partitioning is as follows:
         //
         //       0--0--0--0--0--1--1--1--1
         //       |     |     |     |     |
         //       0  0  0  0  0  1  1  1  1
         //       |     |     |     |     |
         //       0--0--0--0--0--1--1--1--1
         //       |     |     |     |     |
         //       0  0  0  0  0  1  1  1  1
         //       |     |     |     |     |
         //       3--3--3--3--1--1--1--1--1
         //       |     |     |     |     |
         //       3  3  3  3  2  2  2  2  2
         //       |     |     |     |     |
         //       3--3--3--3--2--2--2--2--2
         //       |     |     |     |     |
         //       3  3  3  3  2  2  2  2  2
         //       |     |     |     |     |
         //       3--3--3--3--2--2--2--2--2

         struct grid * grid[4];
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 4; ++i)
            grid[i] = reg2d_grid_new(NULL, NULL, num_cells, cyclic);

         struct subdomain subdomain[4];

         int global_corner_ids[4][9] = {{10,11,12,15,16,17,20,21,22}, {12,13,14,17,18,19,22,23,24}, {2,3,4,7,8,9,12,13,14}, {0,1,2,5,6,7,10,11,12}};
         unsigned corner_is_on_rank[4][9] ={{3,3,1,-1,-1,-1,-1,-1,-1}, {-1,-1,-1,0,-1,-1,0,-1,-1}, {-1,-1,-1,-1,-1,-1,1,1,1}, {-1,-1,2,-1,-1,2,-1,-1,1}};
         int global_cell_ids[4][4] ={{8,9,12,13}, {10,11,14,15}, {2,3,6,7}, {0,1,4,5}};
         unsigned cell_is_on_rank[4][4] ={{-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}};
         int global_edge_ids[4][12] ={{18,19,20,21,23,27,28,29,30,32,36,37}, {22,23,24,25,26,31,32,33,34,35,38,39}, {4,5,6,7,8,13,14,15,16,17,22,24}, {0,1,2,3,5,9,10,11,12,14,18,20}};
         unsigned edge_is_on_rank[4][12] ={{3,-1,3,-1,-1,-1,-1,-1,-1,-1,-1,-1}, {-1,0,-1,-1,-1,-1,0,-1,-1,-1,-1,-1}, {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,1,1}, {-1,-1,-1,-1,2,-1,-1,-1,-1,2,-1,-1}};

         for (i = 0; i < 4; ++i)
            init_subdomain_unstruct(subdomain + i, grid[i], comm[i],
                                    global_corner_ids[i], corner_is_on_rank[i],
                                    global_cell_ids[i], cell_is_on_rank[i],
                                    global_edge_ids[i], edge_is_on_rank[i]);

         struct subdomain * subdomains[4] = {subdomain+0,subdomain+1,
                                             subdomain+2,subdomain+3};

         struct domain domain[4];

         for (i = 0; i < 4; ++i)
            init_domain(domain + i, comm + i, subdomains + i, 1, "dummy");
         for (i = 0; i < 4; ++i)
            enddef_domain(&domain[i]);

         //---------------
         // testing
         //---------------
         { // cell halo exchange tests (no halo cells defined)
            double cell_data_input[4][4] = {{0,0,0,0}, {1,1,1,1}, {2,2,2,2}, {3,3,3,3}};
            double * cell_data[4] = {cell_data_input[0], cell_data_input[1],
                                     cell_data_input[2], cell_data_input[3]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(domain[i], cell_data + i, CELL);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(domain[i], CELL);

            double cell_ref_data[4][4] = {{0,0,0,0}, {1,1,1,1}, {2,2,2,2}, {3,3,3,3}};

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (cell_data_input[i][j] != cell_ref_data[i][j])
                     PUT_ERR("error in update_halo_data cell\n")
         }

         { // corner halo exchange tests (no halo cells defined)
            double corner_data_input[4][9] = {{-1,-1,-1,15,16,17,20,21,22}, {12,13,14,-1,18,19,-1,23,24}, {2,3,4,7,8,9,-1,-1,-1}, {0,1,-1,5,6,-1,10,11,-1}};
            double * corner_data[4] = {corner_data_input[0], corner_data_input[1],
                                       corner_data_input[2], corner_data_input[3]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(domain[i], corner_data + i, CORNER);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(domain[i], CORNER);

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (corner_data_input[i][j] != global_corner_ids[i][j])
                     PUT_ERR("error in update_halo_data corner\n")
         }

         { // edge halo exchange tests (no halo cells defined)
            double edge_data_input[4][12] = {{-1,19,-1,21,23,27,28,29,30,32,36,37}, {22,-1,24,25,26,31,-1,33,34,35,38,39}, {4,5,6,7,8,13,14,15,16,17,-1,-1}, {0,1,2,3,-1,9,10,11,12,-1,18,20}};
            double * edge_data[4] = {edge_data_input[0], edge_data_input[1],
                                     edge_data_input[2], edge_data_input[3]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(domain[i], edge_data + i, EDGE);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(domain[i], EDGE);

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (edge_data_input[i][j] != global_edge_ids[i][j])
                     PUT_ERR("error in update_halo_data edge\n")
         }

         //---------------
         // cleanup
         //---------------
         for (i = 0; i < 4; ++i)
            free_domain(domain + i);
         for (i = 0; i < 4; ++i)
            delete_grid(grid[i]);
      }

      for (i = 0; i < 4; ++i)
         free_communicator(comm + i);
   }

   { // tests with "two parallel processes" with two domains and one subdomain each

      //---------------
      // setup
      //---------------
      struct communicator comm[2];

      unsigned i, j;

      for (i = 0; i < 2; ++i)
         init_local_comm(comm + i);

      {
         // the following shows the global corner, cell, and edge ids of the domain being used in the following tests
         //
         //       10--18--11--19--12--20--13--21--14
         //       |       |       |       |       |
         //       10  04  12  05  14  06  16  07  17
         //       |       |       |       |       |
         //       05--09--06--11--07--13--08--15--09
         //       |       |       |       |       |
         //       01  00  03  01  05  02  07  03  08
         //       |       |       |       |       |
         //       00--00--01--02--02--04--03--06--04

         // domain_a is distributed among two processes with one subdomains each
         // the partitioning is as follows:
         //
         //       0--0--0--0--0--1--1--1--1
         //       |     |     |     |     |
         //       0  0  0  0  0  1  1  1  1
         //       |     |     |     |     |
         //       0--0--0--0--0--1--1--1--1
         //       |     |     |     |     |
         //       0  0  0  0  0  1  1  1  1
         //       |     |     |     |     |
         //       0--0--0--0--0--1--1--1--1

         // domain_b is distributed among two processes with one subdomains each
         // the partitioning is as follows:
         //
         //       0--0--0--0--0--0--0--0--0
         //       |     |     |     |     |
         //       0  0  0  0  0  0  0  0  0
         //       |     |     |     |     |
         //       1--1--1--1--1--1--1--1--1
         //       |     |     |     |     |
         //       1  1  1  1  1  1  1  1  1
         //       |     |     |     |     |
         //       1--1--1--1--1--1--1--1--1

         struct grid * grid_a[2];
         unsigned num_cells_a[2] = {2,2};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 2; ++i)
            grid_a[i] = reg2d_grid_new(NULL, NULL, num_cells_a, cyclic);

         struct grid * grid_b[2];
         unsigned num_cells_b[2] = {4,1};

         for (i = 0; i < 2; ++i)
            grid_b[i] = reg2d_grid_new(NULL, NULL, num_cells_b, cyclic);

         struct subdomain subdomain[4];

         int global_corner_ids_a[2][9] = {{0,1,2,5,6,7,10,11,12},{2,3,4,7,8,9,12,13,14}};
         unsigned corner_is_on_rank_a[2][9] = {{-1,-1,-1,-1,-1,-1,-1,-1,-1},{0,-1,-1,0,-1,-1,0,-1,-1}};
         int global_cell_ids_a[2][4]   = {{0,1,4,5},{2,3,6,7}};
         unsigned cell_is_on_rank_a[2][4]   = {{-1,-1,-1,-1},{-1,-1,-1,-1}};
         int global_edge_ids_a[2][12]  = {{0,1,2,3,5,9,10,11,12,14,18,19},{4,5,6,7,8,13,14,15,16,17,20,21}};
         unsigned edge_is_on_rank_a[2][12]  = {{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},{-1,0,-1,-1,-1,-1,0,-1,-1,-1,-1,-1}};

         int global_corner_ids_b[2][10] = {{5,6,7,8,9,10,11,12,13,14},{0,1,2,3,4,5,6,7,8,9}};
         unsigned corner_is_on_rank_b[2][10] = {{1,1,1,1,1,-1,-1,-1,-1,-1},{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};
         int global_cell_ids_b[2][4]    = {{4,5,6,7},{0,1,2,3}};
         unsigned cell_is_on_rank_b[2][4]    = {{-1,-1,-1,-1},{-1,-1,-1,-1}};
         int global_edge_ids_b[2][13]   = {{9,10,11,12,13,14,15,16,17,18,19,20,21},{0,1,2,3,4,5,6,7,8,9,11,13,15}};
         unsigned edge_is_on_rank_b[2][13]   = {{1,-1,1,-1,1,-1,1,-1,-1,-1,-1,-1,-1},{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};


         init_subdomain_unstruct(subdomain + 0, grid_a[0], comm[0],
                                 global_corner_ids_a[0], corner_is_on_rank_a[0],
                                 global_cell_ids_a[0], cell_is_on_rank_a[0],
                                 global_edge_ids_a[0], edge_is_on_rank_a[0]);
         init_subdomain_unstruct(subdomain + 1, grid_a[1], comm[1],
                                 global_corner_ids_a[1], corner_is_on_rank_a[1],
                                 global_cell_ids_a[1], cell_is_on_rank_a[1],
                                 global_edge_ids_a[1], edge_is_on_rank_a[1]);
         init_subdomain_unstruct(subdomain + 2, grid_b[0], comm[0],
                                 global_corner_ids_b[0], corner_is_on_rank_b[0],
                                 global_cell_ids_b[0], cell_is_on_rank_b[0],
                                 global_edge_ids_b[0], edge_is_on_rank_b[0]);
         init_subdomain_unstruct(subdomain + 3, grid_b[1], comm[1],
                                 global_corner_ids_b[1], corner_is_on_rank_b[1],
                                 global_cell_ids_b[1], cell_is_on_rank_b[1],
                                 global_edge_ids_b[1], edge_is_on_rank_b[1]);

         struct subdomain * subdomains[4] = {subdomain+0,subdomain+1,
                                             subdomain+2,subdomain+3};

         struct domain domain[4];

         init_domain(domain + 0, comm + 0, subdomains + 0, 1, "grid a");
         init_domain(domain + 1, comm + 0, subdomains + 2, 1, "grid b");
         init_domain(domain + 2, comm + 1, subdomains + 1, 1, "grid a");
         init_domain(domain + 3, comm + 1, subdomains + 3, 1, "grid b");

         for (i = 0; i < 4; ++i)
            enddef_domain(&domain[i]);

         //---------------
         // testing
         //---------------
         { // cell halo exchange tests (no halo cells defined)
            double cell_data_input_a[2][4] = {{0,1,4,5},{2,3,6,7}};
            double cell_data_input_b[2][4] = {{4,5,6,7},{0,1,2,3}};
            double * cell_data[4] = {cell_data_input_a[0], cell_data_input_b[0],
                                     cell_data_input_a[1], cell_data_input_b[1]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(domain[i], cell_data + i, CELL);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(domain[i], CELL);

            double cell_ref_data_a[2][4] = {{0,1,4,5},{2,3,6,7}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 4; ++j)
                  if (cell_data_input_a[i][j] != cell_ref_data_a[i][j])
                     PUT_ERR("error in update_halo_data cell\n")

            double cell_ref_data_b[2][4] = {{4,5,6,7},{0,1,2,3}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 4; ++j)
                  if (cell_data_input_b[i][j] != cell_ref_data_b[i][j])
                     PUT_ERR("error in update_halo_data cell\n")
         }

         { // corner halo exchange tests
            double corner_data_input_a[2][9] = {{0,1,2,5,6,7,10,11,12},{-1,3,4,-1,8,9,-1,13,14}};
            double corner_data_input_b[2][10] = {{-1,-1,-1,-1,-1,10,11,12,13,14},{0,1,2,3,4,5,6,7,8,9}};
            double * corner_data[4] = {corner_data_input_a[0], corner_data_input_b[0],
                                       corner_data_input_a[1], corner_data_input_b[1]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(domain[i], corner_data + i, CORNER);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(domain[i], CORNER);

            double corner_ref_data_a[2][9] = {{0,1,2,5,6,7,10,11,12},{2,3,4,7,8,9,12,13,14}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 9; ++j)
                  if (corner_data_input_a[i][j] != corner_ref_data_a[i][j])
                     PUT_ERR("error in update_halo_data corner\n")

            double corner_ref_data_b[2][10] = {{5,6,7,8,9,10,11,12,13,14},{0,1,2,3,4,5,6,7,8,9}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 10; ++j)
                  if (corner_data_input_b[i][j] != corner_ref_data_b[i][j])
                     PUT_ERR("error in update_halo_data corner\n")
         }

         { // edge halo exchange tests
            double edge_data_input_a[2][12] = {{0,1,2,3,5,9,10,11,12,14,18,19},{4,-1,6,7,8,13,-1,15,16,17,20,21}};
            double edge_data_input_b[2][13] = {{-1,10,-1,12,-1,14,-1,16,17,18,19,20,21},{0,1,2,3,4,5,6,7,8,9,11,13,15}};
            double * edge_data[4] = {edge_data_input_a[0], edge_data_input_b[0],
                                       edge_data_input_a[1], edge_data_input_b[1]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(domain[i], edge_data + i, EDGE);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(domain[i], EDGE);

            double edge_ref_data_a[2][12] = {{0,1,2,3,5,9,10,11,12,14,18,19},{4,5,6,7,8,13,14,15,16,17,20,21}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 12; ++j)
                  if (edge_data_input_a[i][j] != edge_ref_data_a[i][j])
                     PUT_ERR("error in update_halo_data edge\n")

            double edge_ref_data_b[2][13] = {{9,10,11,12,13,14,15,16,17,18,19,20,21},{0,1,2,3,4,5,6,7,8,9,11,13,15}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 13; ++j)
                  if (edge_data_input_b[i][j] != edge_ref_data_b[i][j])
                     PUT_ERR("error in update_halo_data edge\n")
         }

         //---------------
         // cleanup
         //---------------
         for (i = 0; i < 4; ++i)
            free_domain(domain + i);
         for (i = 0; i < 2; ++i)
            delete_grid(grid_a[i]);
         for (i = 0; i < 2; ++i)
            delete_grid(grid_b[i]);
      }

      for (i = 0; i < 2; ++i)
         free_communicator(comm + i);
   }

   { // test packing and unpacking of domains

      struct communicator comm;

      init_local_comm(&comm);

      { // tests a domain with only a single subdomain

         //---------------
         // setup
         //---------------
         struct grid * grid;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};

         double coords_x[4] = {0,1,2,3};
         double coords_y[4] = {0,1,2,3};

         grid = reg2d_grid_new(coords_x, coords_y, num_cells, cyclic);

         struct subdomain subdomain;

         int global_cell_ids_a[9] = {0,1,2,3,4,5,6,7,8};
         unsigned cell_is_on_rank_a[9] = {-1,-1,-1, -1,-1,-1, -1,-1,-1};

         init_subdomain_unstruct(&subdomain, grid, comm, NULL, NULL,
                                 global_cell_ids_a, cell_is_on_rank_a, NULL, NULL);

         struct domain domain;

         struct subdomain * subdomains[1] = {&subdomain};

         init_domain(&domain, &comm, subdomains, 1, "dummy");
         enddef_domain(&domain);

         //---------------
         // testing
         //---------------
         int global_cell_ids[9] = {0,1,2,3,4,5,6,7,8};
         double * dble_buf;
         int * int_buf;
         unsigned dble_buf_size, int_buf_size;

         pack_domain(&domain, global_cell_ids, 9, &dble_buf, &dble_buf_size,
                     &int_buf, &int_buf_size);

         free_domain(&domain);

         unsigned dble_data_size, int_data_size;

         struct domain unpacked_domain;

         unpack_domain(&unpacked_domain, &comm, "dummy", dble_buf, &dble_data_size,
                       int_buf, &int_data_size);

         //---------------
         // cleanup
         //---------------
         free(dble_buf);
         free(int_buf);

         free_domain(&unpacked_domain);
         delete_grid(grid);
      }

      { // tests a domain (4x3) that is distributed among two subdomain on the
        // same process

         //---------------
         // setup
         //---------------
         struct grid * grid_a, * grid_b;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};

         double coords_x[5] = {0,1,2,3,4};
         double coords_y[4] = {0,1,2,3};

         grid_a = reg2d_grid_new(coords_x, coords_y, num_cells, cyclic);
         grid_b = reg2d_grid_new(coords_x+1, coords_y, num_cells, cyclic);

         struct subdomain subdomain_a;

         int global_corner_ids_a[16] = {0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18};
         unsigned corner_is_on_rank_a[16] = {-1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0};
         int global_cell_ids_a[9] = {0,1,2, 4,5,6, 8,9,10};
         unsigned cell_is_on_rank_a[9] = {-1,-1,0, -1,-1,0, -1,-1,0};
         int global_edge_ids_a[24] = {0,1,2,3,4,5,7,9,10,11,12,13,14,16,18,19,20,21,22,23,25,27,28,29};
         unsigned edge_is_on_rank_a[24] = {-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,0};

         init_subdomain_unstruct(&subdomain_a, grid_a, comm,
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

         init_subdomain_unstruct(&subdomain_b, grid_b, comm,
                                 global_corner_ids_b, corner_is_on_rank_b,
                                 global_cell_ids_b, cell_is_on_rank_b,
                                 global_edge_ids_b, edge_is_on_rank_b);

         struct subdomain * subdomains[2];

         subdomains[0] = &subdomain_a;
         subdomains[1] = &subdomain_b;

         struct domain domain;

         init_domain(&domain, &comm, subdomains, 2, "dummy");
         enddef_domain(&domain);

         //---------------
         // testing
         //---------------
         { // pack whole domain
            int global_cell_ids[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
            double * dble_buf;
            int * int_buf;
            unsigned dble_buf_size, int_buf_size;

            pack_domain(&domain, global_cell_ids, 12, &dble_buf, &dble_buf_size,
                        &int_buf, &int_buf_size);

            unsigned dble_data_size, int_data_size;

            struct domain unpacked_domain;

            unpack_domain(&unpacked_domain, &comm, "dummy", dble_buf, &dble_data_size,
                          int_buf, &int_data_size);

            free(dble_buf);
            free(int_buf);

            free_domain(&unpacked_domain);
         }

         { // pack only a part of the domain, which is associated to one subdomain
            int global_cell_ids[4] = {0,1,4,5};
            double * dble_buf;
            int * int_buf;
            unsigned dble_buf_size, int_buf_size;

            pack_domain(&domain, global_cell_ids, 4, &dble_buf, &dble_buf_size,
                        &int_buf, &int_buf_size);

            unsigned dble_data_size, int_data_size;

            struct domain unpacked_domain;

            unpack_domain(&unpacked_domain, &comm, "dummy", dble_buf, &dble_data_size,
                          int_buf, &int_data_size);

            free(dble_buf);
            free(int_buf);

            free_domain(&unpacked_domain);
         }

         { // pack only a part of the domain, which is associated to both subdomains
            int global_cell_ids[4] = {1,2,5,6};
            double * dble_buf;
            int * int_buf;
            unsigned dble_buf_size, int_buf_size;

            pack_domain(&domain, global_cell_ids, 4, &dble_buf, &dble_buf_size,
                        &int_buf, &int_buf_size);

            unsigned dble_data_size, int_data_size;

            struct domain unpacked_domain;

            unpack_domain(&unpacked_domain, &comm, "dummy", dble_buf, &dble_data_size,
                          int_buf, &int_data_size);

            free(dble_buf);
            free(int_buf);

            free_domain(&unpacked_domain);
         }

         //---------------
         // cleanup
         //---------------
         free_domain(&domain);
         delete_grid(grid_a);
         delete_grid(grid_b);
      }

      free_communicator(&comm);
   }

   return TEST_EXIT_CODE;
}
