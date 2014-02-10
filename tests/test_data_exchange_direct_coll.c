/**
 * @file test_data_exchange_direct_coll.c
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
#include "communicator_mpi.h"
#include "domain.h"
#include "points.h"
#include "data_exchange.h"
#include "direct_data_exchange_coll.h"
#include "grid.h"
#include "grid_reg2d.h"

int main(void) {

#ifndef USE_MPI
   return EXIT_SKIP_TEST;
#endif

   //---------------
   // setup
   //---------------

   struct communicator * comm;

   comm = mpi_comm_new();

   unsigned comm_size;
   unsigned comm_rank;

   comm_size = get_comm_size(comm);
   comm_rank = get_comm_rank(comm);

   // the program expects to run with 4 processes in parallel
   if (comm_size == 4) { // tests the direct exchange between two global domains

      // the global domains consist of a regular 4x4 grid (graphics show global cell ids)
      // +----+----+----+----+
      // | 12 | 13 | 14 | 15 |
      // +----+----+----+----+
      // |  8 |  9 | 10 | 11 |
      // +----+----+----+----+
      // |  4 |  5 |  6 |  7 |
      // +----+----+----+----+
      // |  0 |  1 |  2 |  3 |
      // +----+----+----+----+
      // global domain 0 is distributed as follows
      // (index xy => x = domain rank, y = subdomain idx):
      // +----+----+----+----+
      // | 11 | 11 | 01 | 01 |
      // +----+----+----+----+
      // | 11 | 11 | 01 | 01 |
      // +----+----+----+----+
      // | 00 | 00 | 10 | 10 |
      // +----+----+----+----+
      // | 00 | 00 | 10 | 10 |
      // +----+----+----+----+
      // global domain 1 is distributed as follows
      // (index xy => x = domain rank, y = subdomain idx):
      // +----+----+----+----+
      // | 00 | 10 | 01 | 11 |
      // +----+----+----+----+
      // | 00 | 10 | 01 | 11 |
      // +----+----+----+----+
      // | 00 | 10 | 01 | 11 |
      // +----+----+----+----+
      // | 00 | 10 | 01 | 11 |
      // +----+----+----+----+

      int color, key;

      color = comm_rank & 1;
      key = comm_rank >> 1;

      struct communicator * domain_comm;

      // generate a communicator for each domain
      domain_comm = comm_split(comm, color, key);

      struct grid * grid[2];
      unsigned num_cells[2][2] = {{2,2}, {1,4}};
      unsigned cyclic[2] = {0,0};

      // generate a grid
      grid[0] = reg2d_grid_new(NULL, NULL, num_cells[color], cyclic);
      grid[1] = reg2d_grid_new(NULL, NULL, num_cells[color], cyclic);

      // [global domain id][rank within domain comm][subdomain idx][points idx]
      int global_cell_ids[2][2][2][4] = {{{{0,1,4,5}, {10,11,14,15}},{{2,3,6,7},{8,9,12,13}}},
                                         {{{0,4,8,12}, {2,6,10,14}},{{1,5,9,13},{3,7,11,15}}}};
      unsigned cell_is_on_rank[4] = {-1,-1,-1,-1};

      struct subdomain subdomain[2];

      // generate subdomains (global corner and edge ids are irrelevant in this test => NULL)
      init_subdomain_unstruct(subdomain+0, grid[0], domain_comm, NULL, NULL,
                              global_cell_ids[color][key][0], cell_is_on_rank,
                              NULL, NULL);
      init_subdomain_unstruct(subdomain+1, grid[1], domain_comm, NULL, NULL,
                              global_cell_ids[color][key][1], cell_is_on_rank,
                              NULL, NULL);

      struct subdomain * subdomains[2] = {subdomain+0, subdomain+1};
      char * domain_names[2] = {"domain 1", "domain 2"};

      struct domain domain;

      // generate domain
      init_domain(&domain, domain_comm, subdomains, 2, domain_names[color]);

      enddef_domain(&domain);

      //---------------
      // testing
      //---------------

      struct data_exchange exchange;

      // set up exchange data structure
      init_direct_data_exchange_coll(&exchange, &domain, domain_names[color^1],
                                     comm, CELL);

      enddef_data_exchange(&exchange);

      unsigned i;

      double put_data[2][4];
      double get_data[2][4];

      for (i = 0; i < 4; ++i) {
         put_data[0][i] = global_cell_ids[color][key][0][i];
         put_data[1][i] = global_cell_ids[color][key][1][i];
      }

      double * p_put_data[2];
      double * p_get_data[2];

      p_put_data[0] = &(put_data[0][0]), p_put_data[1] = &(put_data[1][0]);
      p_get_data[0] = &(get_data[0][0]), p_get_data[1] = &(get_data[1][0]);

      // this simulates first the direct exchange from global domain 0 to 1 and the other
      // way round afterwards
      if (color) {
         exchange_data_put(exchange, p_put_data);
         exchange_data_get(exchange, p_get_data);
      } else {
         exchange_data_get(exchange, p_get_data);
         exchange_data_put(exchange, p_put_data);
      }

      for (i = 0; i < 4; ++i)
         if ((put_data[0][i] != get_data[0][i]) || (put_data[1][i] != get_data[1][i]))
            PUT_ERR("error in exchange_data_get/exchange_data_put\n")

      //---------------
      // cleanup
      //---------------

      free_data_exchange(&exchange);

      free_domain(&domain);

      free_communicator(domain_comm);
   }

   free_communicator(comm);

   if (TEST_EXIT_CODE) {
      struct communicator * comm;
      comm = mpi_comm_new();
      comm_abort(comm);
   }

   comm_finalize();

   return TEST_EXIT_CODE;
}
