#include <stdlib.h>
#include <stdio.h>

#include "tests.h"

#include "grid.h"
#include "grid_reg2d.h"
#include "communicator.h"
#include "communicator_local.h"
#include "domain.h"
#include "global_search.h"

int main (void) {

   { // one directional global search with two domains on two processes with one subdomain each

      // comm worlds on both processes
      struct communicator comm_p1, comm_p2;

      init_local_comm(&comm_p1);
      init_local_comm(&comm_p2);
      
      // named comms for the domains on both processes
      struct communicator comm_named_p1, comm_named_p2;

      init_named_local_comm(&comm_named_p1, "P1");
      init_named_local_comm(&comm_named_p2, "P2");

         // define a domain on P1

         struct grid grid_p1;
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};
         double coordiantes_x[2][3] = {{-1,0,1}, {-1.5,-0.5,0.5}};
         double coordiantes_y[2][3] = {{-1,0,1}, {-1.5,-0.5,0.5}};

         init_reg2d_grid(&grid_p1, coordiantes_x[0], coordiantes_y[0],
                         num_cells, cyclic);

         struct subdomain subdomain_p1;

         int global_corner_ids_p1[9] = {0,1,2,3,4,5,6,7,8};
         unsigned corner_is_on_rank_p1[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
         int global_cell_ids_p1[4] = {0,1,2,3};
         unsigned cell_is_on_rank_p1[4] = {-1,-1,-1,-1};
         int global_edge_ids_p1[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
         unsigned edge_is_on_rank_p1[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

         init_subdomain_unstruct(&subdomain_p1, &grid_p1, comm_named_p1,
                                 global_corner_ids_p1, corner_is_on_rank_p1,
                                 global_cell_ids_p1, cell_is_on_rank_p1,
                                 global_edge_ids_p1, edge_is_on_rank_p1);

         struct domain l_domain_p1;

         struct subdomain * blocks_p1[1] = {&subdomain_p1};

         init_domain(&l_domain_p1, &comm_named_p1, blocks_p1, 1, "domain_p1");

         // define a domain on P2, which matches the one on P1

         struct grid grid_p2;

         init_reg2d_grid(&grid_p2, coordiantes_x[1], coordiantes_y[1],
                         num_cells, cyclic);

         struct subdomain subdomain_p2;

         int global_corner_ids_p2[9] = {0,1,2,3,4,5,6,7,8};
         unsigned corner_is_on_rank_p2[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
         int global_cell_ids_p2[4] = {0,1,2,3};
         unsigned cell_is_on_rank_p2[4] = {-1,-1,-1,-1};
         int global_edge_ids_p2[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
         unsigned edge_is_on_rank_p2[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

         init_subdomain_unstruct(&subdomain_p2, &grid_p2, comm_named_p2,
                                 global_corner_ids_p2, corner_is_on_rank_p2,
                                 global_cell_ids_p2, cell_is_on_rank_p2,
                                 global_edge_ids_p2, edge_is_on_rank_p2);

         struct domain l_domain_p2;

         struct subdomain * blocks_p2[1] = {&subdomain_p2};

         init_domain(&l_domain_p2, &comm_named_p2, blocks_p2, 1, "domain_p2");

         // finish domain definition
         enddef_domain(&l_domain_p1);
         enddef_domain(&l_domain_p2);

      // init global search on both processes

      struct global_search search[2];

      init_global_search(search + 0, &l_domain_p1, "domain_p2", &comm_p1, 1,0);
      init_global_search(search + 1, &l_domain_p2, "domain_p1", &comm_p2, 0,1);

      // finish initialisation of global search

      enddef_global_search(search + 0);
      enddef_global_search(search + 1);

      // test results
      {
         if (get_num_matching_cells(search[0], 0) != 0)
            PUT_ERR("error in get_num_matching_cells\n");

         if (get_num_matching_cells(search[0], 1) != 4)
            PUT_ERR("error in get_num_matching_cells\n");

         int const * global_cell_ids;
         int ref_global_cell_ids[] = {0, 1, 2, 3};

         unsigned i;

         global_cell_ids = get_matching_global_cell_ids(search[0], 0);

         if (global_cell_ids != NULL)
            PUT_ERR("error in get_matching_global_cell_ids\n");

         global_cell_ids = get_matching_global_cell_ids(search[0], 1);

         for (i = 0; i < 4; ++i)
            if (global_cell_ids[i] != ref_global_cell_ids[i])
               PUT_ERR("error in get_matching_global_cell_ids\n");
      }

      free_global_search(search + 0);
      free_global_search(search + 1);

      free_domain(&l_domain_p1);
      free_domain(&l_domain_p2);

      free_grid(&grid_p1);
      free_grid(&grid_p2);

      free_communicator(&comm_p1);
      free_communicator(&comm_p2);

      free_communicator(&comm_named_p1);
      free_communicator(&comm_named_p2);
   }

   { // bidirectional global search with two domains on two processes with one subdomain each

      // comm worlds on both processes
      struct communicator comm_p1, comm_p2;

      init_local_comm(&comm_p1);
      init_local_comm(&comm_p2);
      
      // named comms for the domains on both processes
      struct communicator comm_named_p1, comm_named_p2;

      init_named_local_comm(&comm_named_p1, "P1");
      init_named_local_comm(&comm_named_p2, "P2");

         // define a domain on P1

         struct grid grid_p1;
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};
         double coordiantes_x[2][3] = {{-1,0,1}, {-1.5,-0.5,0.5}};
         double coordiantes_y[2][3] = {{-1,0,1}, {-1.5,-0.5,0.5}};

         init_reg2d_grid(&grid_p1, coordiantes_x[0], coordiantes_y[0],
                         num_cells, cyclic);

         struct subdomain subdomain_p1;

         int global_corner_ids_p1[9] = {0,1,2,3,4,5,6,7,8};
         unsigned corner_is_on_rank_p1[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
         int global_cell_ids_p1[4] = {0,1,2,3};
         unsigned cell_is_on_rank_p1[4] = {-1,-1,-1,-1};
         int global_edge_ids_p1[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
         unsigned edge_is_on_rank_p1[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

         init_subdomain_unstruct(&subdomain_p1, &grid_p1, comm_named_p1,
                                 global_corner_ids_p1, corner_is_on_rank_p1,
                                 global_cell_ids_p1, cell_is_on_rank_p1,
                                 global_edge_ids_p1, edge_is_on_rank_p1);

         struct domain l_domain_p1;

         struct subdomain * blocks_p1[1] = {&subdomain_p1};

         init_domain(&l_domain_p1, &comm_named_p1, blocks_p1, 1, "domain_p1");

         // define a domain on P2, which matches the one on P1

         struct grid grid_p2;

         init_reg2d_grid(&grid_p2, coordiantes_x[1], coordiantes_y[1],
                         num_cells, cyclic);

         struct subdomain subdomain_p2;

         int global_corner_ids_p2[9] = {0,1,2,3,4,5,6,7,8};
         unsigned corner_is_on_rank_p2[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
         int global_cell_ids_p2[4] = {0,1,2,3};
         unsigned cell_is_on_rank_p2[4] = {-1,-1,-1,-1};
         int global_edge_ids_p2[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
         unsigned edge_is_on_rank_p2[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

         init_subdomain_unstruct(&subdomain_p2, &grid_p2, comm_named_p2,
                                 global_corner_ids_p2, corner_is_on_rank_p2,
                                 global_cell_ids_p2, cell_is_on_rank_p2,
                                 global_edge_ids_p2, edge_is_on_rank_p2);

         struct domain l_domain_p2;

         struct subdomain * blocks_p2[1] = {&subdomain_p2};

         init_domain(&l_domain_p2, &comm_named_p2, blocks_p2, 1, "domain_p2");

         // finish domain definition
         enddef_domain(&l_domain_p1);
         enddef_domain(&l_domain_p2);

      // init global search on both processes

      struct global_search search[2];

      init_global_search(search + 0, &l_domain_p1, "domain_p2", &comm_p1, 1,1);
      init_global_search(search + 1, &l_domain_p2, "domain_p1", &comm_p2, 1,1);

      // finish initialisation of global search

      enddef_global_search(search + 0);
      enddef_global_search(search + 1);

      // test results
      {
         if (get_num_matching_cells(search[0], 0) != 0)
            PUT_ERR("error in get_num_matching_cells\n");

         if (get_num_matching_cells(search[0], 1) != 4)
            PUT_ERR("error in get_num_matching_cells\n");

         int const * global_cell_ids;
         int ref_global_cell_ids[] = {0, 1, 2, 3};

         unsigned i;

         global_cell_ids = get_matching_global_cell_ids(search[0], 0);

         if (global_cell_ids != NULL)
            PUT_ERR("error in get_matching_global_cell_ids\n");

         global_cell_ids = get_matching_global_cell_ids(search[0], 1);

         for (i = 0; i < 4; ++i)
            if (global_cell_ids[i] != ref_global_cell_ids[i])
               PUT_ERR("error in get_matching_global_cell_ids\n");
      }

      free_global_search(search + 0);
      free_global_search(search + 1);

      free_domain(&l_domain_p1);
      free_domain(&l_domain_p2);

      free_grid(&grid_p1);
      free_grid(&grid_p2);

      free_communicator(&comm_p1);
      free_communicator(&comm_p2);

      free_communicator(&comm_named_p1);
      free_communicator(&comm_named_p2);
   }

   return TEST_EXIT_CODE;
}
