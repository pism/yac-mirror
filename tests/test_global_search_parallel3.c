/**
 * @file test_global_search_parallel3.c
 *
 * @copyright Copyright  (C)  2017 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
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
#include <math.h>

#include <mpi.h>

#include "tests.h"

#include "grid.h"
#include "grid_reg2d.h"
#include "communicator.h"
#include "communicator_mpi.h"
#include "domain.h"
#include "global_search.h"

int main (void) {

  struct communicator * global_comm = yac_mpi_comm_new();

  if (yac_get_comm_size(global_comm) == 7) {

    unsigned num_cells[2][2] = {{7,3}, {3,7}};
    unsigned cyclic[2] = {0,0};
    double coordinates_x[2][5][8] =
      {{{0,1,2,3,4,5,6,7},
        {0,1,2,3,4,5,6,7},
        {0,1,2,3,4,5,6,7},
        {0,1,2,3,4,5,6,7},
        {0,1,2,3,4,5,6,7}},
       {{0,1,2,3},
        {1,2,3,4},
        {2,3,4,5},
        {3,4,5,6},
        {4,5,6,7}}};
    double coordinates_y[2][5][8] =
      {{{0,1,2,3},
        {1,2,3,4},
        {2,3,4,5},
        {3,4,5,6},
        {4,5,6,7}},
       {{0,1,2,3,4,5,6,7},
        {0,1,2,3,4,5,6,7},
        {0,1,2,3,4,5,6,7},
        {0,1,2,3,4,5,6,7},
        {0,1,2,3,4,5,6,7}}};

    for (unsigned i = 0; i < 2; ++i) {
      for (unsigned j = 0; j < 5; ++j) {
        for (unsigned k = 0; k < 8; ++k) {
          coordinates_x[i][j][k] *= YAC_RAD;
          coordinates_y[i][j][k] *= YAC_RAD;
        }
      }
    }

    int global_corner_ids[2][5][32] =
      {{{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,
         25,26,27,28,29,30,31},
        {8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,
         31,32,33,34,35,36,37,38,39},
        {16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,
         38,39,40,41,42,43,44,45,46,47},
        {24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,
         46,47,48,49,50,51,52,53,54,55},
        {32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,
         54,55,56,57,58,59,60,61,62,63}},
       {{0,1,2,3,8,9,10,11,16,17,18,19,24,25,26,27,32,33,34,35,40,41,42,43,
         48,49,50,51,56,57,58,59},
        {1,2,3,4,9,10,11,12,17,18,19,20,25,26,27,28,33,34,35,36,41,42,43,44,
         49,50,51,52,57,58,59,60},
        {2,3,4,5,10,11,12,13,18,19,20,21,26,27,28,29,34,35,36,37,42,43,44,
         45,50,51,52,53,58,59,60,61},
        {3,4,5,6,11,12,13,14,19,20,21,22,27,28,29,30,35,36,37,38,43,44,45,
         46,51,52,53,54,59,60,61,62},
        {4,5,6,7,12,13,14,15,20,21,22,23,28,29,30,31,36,37,38,39,44,45,46,
         47,52,53,54,55,60,61,62,63}}};
    unsigned corner_is_on_rank[2][5][32];
    int global_cell_ids[2][5][21] =
      {{{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20},
        {7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27},
        {14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34},
        {21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41},
        {28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48}},
       {{0,1,2,7,8,9,14,15,16,21,22,23,28,29,30,35,36,37,42,43,44},
        {1,2,3,8,9,10,15,16,17,22,23,24,29,30,31,36,37,38,43,44,45},
        {2,3,4,9,10,11,16,17,18,23,24,25,30,31,32,37,38,39,44,45,46},
        {3,4,5,10,11,12,17,18,19,24,25,26,31,32,33,38,39,40,45,46,47},
        {4,5,6,11,12,13,18,19,20,25,26,27,32,33,34,39,40,41,46,47,48}}};
    unsigned cell_is_on_rank[2][5][21];

    size_t corner_owner[64] = {0, 0, 0, 0, 0, 0, 0, 0,
                               0, 0, 0, 0, 0, 0, 0, 0,
                               0, 0, 0, 0, 1, 1, 1, 1,
                               1, 1, 1, 1, 2, 2, 2, 2,
                               2, 2, 2, 2, 3, 3, 3, 3,
                               3, 3, 3, 3, 4, 4, 4, 4,
                               4, 4, 4, 4, 4, 4, 4, 4,
                               4, 4, 4, 4, 4, 4, 4, 4};
    size_t cell_owner[49] = {0, 0, 0, 0, 0, 0, 0,
                             0, 0, 0, 0, 0, 0, 0,
                             1, 1, 1, 1, 1, 1, 1,
                             2, 2, 2, 2, 2, 2, 2,
                             3, 3, 3, 3, 3, 3, 3,
                             4, 4, 4, 4, 4, 4, 4,
                             4, 4, 4, 4, 4, 4, 4};

    for (size_t i = 0; i < 2; ++i) {
      for (size_t j = 0; j < 5; ++j) {
        for (size_t k = 0; k < 32; ++k) {
          unsigned owner = corner_owner[global_corner_ids[i][j][k]];
          corner_is_on_rank[i][j][k] = (owner == i)?-1:owner;
        }
        for (size_t k = 0; k < 21; ++k) {
          unsigned owner = cell_owner[global_cell_ids[i][j][k]];
          cell_is_on_rank[i][j][k] = (owner == i)?-1:owner;
        }
      }
    }

    unsigned global_rank = yac_get_comm_rank(global_comm);

    unsigned define_comp[2] = {global_rank < 5, global_rank > 1};
    unsigned order = global_rank & 1;

    struct communicator * domain_comms[2] =
      {yac_comm_split(global_comm, define_comp[0], 0),
       yac_comm_split(global_comm, define_comp[1], 0)};

    for (unsigned domain_flag = 1; domain_flag < 4; ++domain_flag) {

      unsigned domain_is_source[2] = {domain_flag & 1, domain_flag & 2};

      struct grid * grids[2];
      struct subdomain subdomains[2];
      struct subdomain * blocks[2][1] = {{&(subdomains[0])},{&(subdomains[1])}};
      char domain_names[2][16] = {"domain 1", "domain 2"};
      char component_names[2][16] = {"component 1", "component 2"};
      struct domain domains[2];

      for (unsigned order_flag = 0; order_flag < 2; ++order_flag) {

        unsigned domain_idx = order_flag ^ order;

        if (!define_comp[domain_idx]) continue;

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
        //
        // 0---0---1---2---3---4---4---4
        // | 0 | 0 | 1 | 2 | 3 | 4 | 4 |
        // 0---0---1---2---3---4---4---4
        // | 0 | 0 | 1 | 2 | 3 | 4 | 4 |
        // 0---0---1---2---3---4---4---4
        // | 0 | 0 | 1 | 2 | 3 | 4 | 4 |
        // 0---0---1---2---3---4---4---4
        // | 0 | 0 | 1 | 2 | 3 | 4 | 4 |
        // 0---0---0---1---2---3---4---4
        // | 0 | 0 | 1 | 2 | 3 | 4 | 4 |
        // 0---0---0---1---2---3---4---4
        // | 0 | 0 | 1 | 2 | 3 | 4 | 4 |
        // 0---0---0---1---2---3---4---4
        // | 0 | 0 | 1 | 2 | 3 | 4 | 4 |
        // 0---0---0---1---2---3---4---4

        unsigned domain_rank = yac_get_comm_rank(domain_comms[domain_idx]);

        // define domain

        grids[domain_idx] =
          yac_reg2d_grid_new(coordinates_x[domain_idx][domain_rank],
                             coordinates_y[domain_idx][domain_rank],
                             num_cells[domain_idx], cyclic);

        yac_init_subdomain_unstruct(&(subdomains[domain_idx]), grids[domain_idx],
                                    domain_comms[domain_idx],
                                    global_corner_ids[domain_idx][domain_rank],
                                    corner_is_on_rank[domain_idx][domain_rank],
                                    global_cell_ids[domain_idx][domain_rank],
                                    cell_is_on_rank[domain_idx][domain_rank],
                                    NULL, NULL);
        yac_init_domain(&(domains[domain_idx]), domain_comms[domain_idx],
                        blocks[domain_idx], 1, domain_names[domain_idx]);
      }

      for (unsigned j = 0; j < 2; ++j) {

        unsigned domain_idx = j ^ order;
        // finish domain definition
        if (define_comp[domain_idx]) yac_enddef_domain(&(domains[domain_idx]));
      }

      if (define_comp[0] && define_comp[1]) {

        struct global_search * searches[2];

        struct domain * domains_[2] = {&(domains[order]), &(domains[order^1])};
        unsigned domain_is_source_[2] = {domain_is_source[order],
                                         domain_is_source[order^1]};
        char const * component_names_[2] = {component_names[order],
                                            component_names[order^1]};

        yac_global_search_all_local_new(
          domains_, global_comm, domain_is_source_, component_names_, searches);

        yac_enddef_global_search(searches[0]);
        yac_enddef_global_search(searches[1]);

        yac_global_search_delete(searches[0]);
        yac_global_search_delete(searches[1]);
        yac_free_domain(&(domains[0]));
        yac_free_domain(&(domains[1]));
        yac_delete_grid(grids[0]);
        yac_delete_grid(grids[1]);

      } else {

        unsigned domain_idx = (define_comp[0])?0:1;

        struct global_search * search =
          yac_global_search_new(&(domains[domain_idx]),
                                domain_names[domain_idx^1], global_comm,
                                domain_is_source[domain_idx],
                                domain_is_source[domain_idx^1],
                                component_names[domain_idx],
                                component_names[domain_idx^1]);

        yac_enddef_global_search(search);

        yac_global_search_delete(search);
        yac_free_domain(&(domains[domain_idx]));
        yac_delete_grid(grids[domain_idx]);
      }
    }

    yac_free_communicator(domain_comms[0]);
    yac_free_communicator(domain_comms[1]);

  } else
    PUT_ERR("Wrong number of processes.");

  yac_free_communicator(global_comm);

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

