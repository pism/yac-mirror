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

   struct communicator comm;

   init_mpi_comm(&comm);

   unsigned comm_size;
   unsigned comm_rank;

   comm_size = get_comm_size(comm);
   comm_rank = get_comm_rank(comm);

   if (comm_size == 4) { // tests the direct exchange between two domains

      int color, key;

      color = comm_rank & 1;
      key = comm_rank >> 1;

      struct communicator domain_comm;

      // generate a communicator for each domain
      comm_split(comm, color, key, &domain_comm);

      struct grid grid[2];
      unsigned num_cells[2][2] = {{2,2}, {1,4}};
      unsigned cyclic[2] = {0,0};

      // generate a grid
      init_reg2d_grid(grid+0, NULL, NULL, num_cells[color], cyclic);
      init_reg2d_grid(grid+1, NULL, NULL, num_cells[color], cyclic);

      int global_cell_ids[2][2][2][4] = {{{{0,1,4,5}, {10,11,14,15}},{{2,3,6,7},{8,9,12,13}}},
                                         {{{0,4,8,12}, {2,6,10,14}},{{1,5,9,13},{3,7,11,15}}}};
      unsigned cell_is_on_rank[4] = {-1,-1,-1,-1};

      struct subdomain subdomain[2];

      // generate subdomains
      init_subdomain_unstruct(subdomain+0, grid+0, domain_comm, NULL, NULL,
                              global_cell_ids[color][key][0], cell_is_on_rank,
                              NULL, NULL);
      init_subdomain_unstruct(subdomain+1, grid+1, domain_comm, NULL, NULL,
                              global_cell_ids[color][key][1], cell_is_on_rank,
                              NULL, NULL);

      struct subdomain * subdomains[2] = {subdomain+0, subdomain+1};
      char * domain_names[2] = {"domain 1", "domain 2"};

      struct domain domain;

      // generate domain
      init_domain(&domain, &domain_comm, subdomains, 2, domain_names[color]);

      enddef_domain(&domain);

      struct data_exchange exchange;

      // set up exchange data structure
      init_direct_data_exchange_coll(&exchange, &domain, domain_names[color^1],
                                     &comm, CELL);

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

      free_data_exchange(&exchange);

      free_domain(&domain);

      free_communicator(&domain_comm);
   }

   free_communicator(&comm);

   if (TEST_EXIT_CODE) {
      struct communicator comm;
      init_mpi_comm(&comm);
      comm_abort(comm);
   }

   comm_finalize(MPI);

   return TEST_EXIT_CODE;
}
