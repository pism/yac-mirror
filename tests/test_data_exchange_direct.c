#include "tests.h"
#include "communicator.h"
#include "communicator_local.h"
#include "global_grid.h"
#include "points.h"
#include "data_exchange.h"

int main(void) {

   { // direct exchange between two global grids, which are each on a single process

      // comm worlds on both processes
      struct communicator comm_p1, comm_p2;

      init_local_comm(&comm_p1);
      init_local_comm(&comm_p2);
      
      // named comms for the global grids on both processes
      struct communicator comm_named_p1, comm_named_p2;

      init_named_local_comm(&comm_named_p1, "P1");
      init_named_local_comm(&comm_named_p2, "P2");

         // define a global grid on P1

         struct grid grid_p1;
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};

         init_reg2d_grid(&grid_p1, NULL, NULL, num_cells, cyclic);

         struct local_grid_block grid_block_p1;

         unsigned global_corner_ids_p1[9] = {0,1,2,3,4,5,6,7,8};
         unsigned corner_is_on_rank_p1[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
         unsigned global_cell_ids_p1[4] = {0,1,2,3};
         unsigned cell_is_on_rank_p1[4] = {-1,-1,-1,-1};
         unsigned global_edge_ids_p1[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
         unsigned edge_is_on_rank_p1[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

         init_local_grid_block_unstruct(&grid_block_p1, &grid_p1, comm_named_p1,
                                        global_corner_ids_p1, corner_is_on_rank_p1,
                                        global_cell_ids_p1, cell_is_on_rank_p1,
                                        global_edge_ids_p1, edge_is_on_rank_p1);

         struct global_grid l_global_grid_p1;

         struct local_grid_block * blocks_p1[1] = {&grid_block_p1};

         init_global_grid(&l_global_grid_p1, &comm_named_p1, blocks_p1, 1, "grid_p1");

         // define a global grid on P2, which matches the one on P1

         struct grid grid_p2;

         init_reg2d_grid(&grid_p2, NULL, NULL, num_cells, cyclic);

         struct local_grid_block grid_block_p2;

         unsigned global_corner_ids_p2[9] = {0,1,2,3,4,5,6,7,8};
         unsigned corner_is_on_rank_p2[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
         unsigned global_cell_ids_p2[4] = {0,1,2,3};
         unsigned cell_is_on_rank_p2[4] = {-1,-1,-1,-1};
         unsigned global_edge_ids_p2[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
         unsigned edge_is_on_rank_p2[12] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

         init_local_grid_block_unstruct(&grid_block_p2, &grid_p2, comm_named_p2,
                                        global_corner_ids_p2, corner_is_on_rank_p2,
                                        global_cell_ids_p2, cell_is_on_rank_p2,
                                        global_edge_ids_p2, edge_is_on_rank_p2);

         struct global_grid l_global_grid_p2;

         struct local_grid_block * blocks_p2[1] = {&grid_block_p2};

         init_global_grid(&l_global_grid_p2, &comm_named_p2, blocks_p2, 1, "grid_p2");


         // define a remote global grid on P1

         struct global_grid r_global_grid_p1;

         init_remote_global_grid(&r_global_grid_p1, "grid_p2");

         // define a remote global grid on P2

         struct global_grid r_global_grid_p2;

         init_remote_global_grid(&r_global_grid_p2, "grid_p1");

         // finish global grid definition
         enddef_global_grid(l_global_grid_p1);
         enddef_global_grid(l_global_grid_p2);

      // initiate the direct data transfer on P1

      struct data_exchange exchange_p1;
      
      init_direct_data_exchange(&exchange_p1, &l_global_grid_p1, &r_global_grid_p1,
                                &comm_p1, CELL);

      // initiate the direct data transfer on P1

      struct data_exchange exchange_p2;
      
      init_direct_data_exchange(&exchange_p2, &l_global_grid_p2, &r_global_grid_p2,
                                &comm_p2, CELL);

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

      free_data_exchange(&exchange_p1);
      free_data_exchange(&exchange_p2);

      free_global_grid(&l_global_grid_p1);
      free_global_grid(&l_global_grid_p2);
      free_global_grid(&r_global_grid_p1);
      free_global_grid(&r_global_grid_p2);

      free_communicator(&comm_p1);
      free_communicator(&comm_p2);

      free_communicator(&comm_named_p1);
      free_communicator(&comm_named_p2);
   }

   { // direct exchange between two global grids, which are each on a two process

      unsigned i;

      // comm worlds on both processes
      struct communicator comm[4];

      for (i = 0; i < 4; ++i)
         init_local_comm(comm+i);
      
      // named comms for the global grids on both processes
      struct communicator comm_named[4];

      init_named_local_comm(comm_named+0, "P1");
      init_named_local_comm(comm_named+1, "P1");
      init_named_local_comm(comm_named+2, "P2");
      init_named_local_comm(comm_named+3, "P2");

         // define the local grid parts

         struct grid grid[4];
         unsigned num_cells[4][2] = {{3,2},{3,2},{2,3},{2,3}};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 4; ++i)
            init_reg2d_grid(grid+i, NULL, NULL, num_cells[i], cyclic);

         unsigned global_corner_ids[4][12] = {{4,5,6,7,8,9,10,11,12,13,14,15},
                                              {0,1,2,3,4,5,6,7,8,9,10,11},
                                              {0,1,2,4,5,6,8,9,10,12,13,14},
                                              {1,2,3,5,6,7,9,10,11,13,14,15}};
         unsigned corner_is_on_rank[4][12] = {{1,1,1,1,-1,-1,-1,-1,-1,-1,-1,-1},
                                              {-1,-1,-1,-1,-1,-1,-1,-1,0,0,0,0},
                                              {-1,-1,1,-1,-1,1,-1,-1,1,-1,-1,1},
                                              {0,-1,-1,0,-1,-1,0,-1,-1,0,-1,-1}};
         unsigned global_cell_ids[4][6]    = {{3,4,5,6,7,8},
                                              {0,1,2,3,4,5},
                                              {0,1,3,4,6,7},
                                              {1,2,4,5,7,8}};
         unsigned cell_is_on_rank[4][6]    = {{-1,-1,1,-1,-1,-1},
                                              {-1,-1,-1,0,0,-1},
                                              {-1,-1,-1,-1,-1,1},
                                              {0,-1,0,-1,-1,-1}};
         unsigned global_edge_ids[4][17]   = {{7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23},
                                              {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,18},
                                              {0,1,2,3,5,7,8,9,10,12,14,15,16,17,19,21,22},
                                              {2,3,4,5,6,9,10,11,12,13,16,17,18,19,20,22,23}};
         unsigned edge_is_on_rank[4][17]   = {{1,-1,1,-1,1,-1,1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                                              {-1,-1,-1,-1,-1,-1,-1,-1,0,-1,0,-1,0,-1,0,0,0},
                                              {-1,-1,-1,-1,1,-1,-1,-1,-1,1,-1,-1,-1,-1,1,-1,1},
                                              {0,0,-1,-1,-1,0,0,-1,-1,-1,0,0,-1,-1,-1,-1,-1}};

         struct local_grid_block grid_block[4];

         for (i = 0; i < 4; ++i)
            init_local_grid_block_unstruct(grid_block+i, grid+i, comm_named[i],
                                           global_corner_ids[i],
                                           corner_is_on_rank[i],
                                           global_cell_ids[i],
                                           cell_is_on_rank[i],
                                           global_edge_ids[i],
                                           edge_is_on_rank[i]);

         struct global_grid l_global_grid[4];
         struct global_grid r_global_grid[4];

         char * grid_name[4] = {"grid_1","grid_1","grid_2","grid_2"};

         struct local_grid_block * blocks[1];

         for (i = 0; i < 4; ++i) {
            blocks[0] = grid_block + i;
            init_global_grid(l_global_grid+i, comm_named+i, blocks, 1,
                             grid_name[i]);
            init_remote_global_grid(r_global_grid+i, grid_name[3-i]);
         }

         for (i = 0; i < 4; ++i)
            enddef_global_grid(l_global_grid[i]);

      // initiate the direct data transfer

      struct data_exchange exchange[4];

      for (i = 0; i < 4; ++i)
         init_direct_data_exchange(exchange+i, l_global_grid+i,
                                   r_global_grid+i, comm+i, CELL);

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

      for (i = 0; i < 4; ++i)
         free_data_exchange(exchange+i);

      for (i = 0; i < 4; ++i)
         free_global_grid(l_global_grid+i);

      for (i = 0; i < 4; ++i)
         free_global_grid(r_global_grid+i);

      for (i = 0; i < 4; ++i)
         free_communicator(comm+i);

      for (i = 0; i < 4; ++i)
         free_communicator(comm_named+i);
   }

   { // direct exchange between two global grids, which are each on one
     // process and have two blocks each

      unsigned i;

      // comm worlds on both processes
      struct communicator comm[2];

      for (i = 0; i < 2; ++i)
         init_local_comm(comm+i);
      
      // named comms for the global grids on both processes
      struct communicator comm_named[2];

      init_named_local_comm(comm_named+0, "P1");
      init_named_local_comm(comm_named+1, "P2");

         // define the local grid parts

         struct grid grid[4];
         unsigned num_cells[4][2] = {{3,2},{3,2},{2,3},{2,3}};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 4; ++i)
            init_reg2d_grid(grid+i, NULL, NULL, num_cells[i], cyclic);

         unsigned global_corner_ids[4][12] = {{4,5,6,7,8,9,10,11,12,13,14,15},
                                              {0,1,2,3,4,5,6,7,8,9,10,11},
                                              {0,1,2,4,5,6,8,9,10,12,13,14},
                                              {1,2,3,5,6,7,9,10,11,13,14,15}};
         unsigned corner_is_on_rank[4][12] = {{0,0,0,0,-1,-1,-1,-1,-1,-1,-1,-1},
                                              {-1,-1,-1,-1,-1,-1,-1,-1,0,0,0,0},
                                              {-1,-1,1,-1,-1,0,-1,-1,0,-1,-1,0},
                                              {0,-1,-1,1,-1,-1,0,-1,-1,0,-1,-1}};
         unsigned global_cell_ids[4][6]    = {{3,4,5,6,7,8},
                                              {0,1,2,3,4,5},
                                              {0,1,3,4,6,7},
                                              {1,2,4,5,7,8}};
         unsigned cell_is_on_rank[4][6]    = {{-1,-1,0,-1,-1,-1},
                                              {-1,-1,-1,0,0,-1},
                                              {-1,-1,-1,-1,-1,0},
                                              {0,-1,0,-1,-1,-1}};
         unsigned global_edge_ids[4][17]   = {{7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23},
                                              {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,18},
                                              {0,1,2,3,5,7,8,9,10,12,14,15,16,17,19,21,22},
                                              {2,3,4,5,6,9,10,11,12,13,16,17,18,19,20,22,23}};
         unsigned edge_is_on_rank[4][17]   = {{0,-1,0,-1,0,-1,0,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                                              {-1,-1,-1,-1,-1,-1,-1,-1,0,-1,0,-1,0,-1,0,0,0},
                                              {-1,-1,-1,-1,0,-1,-1,-1,-1,0,-1,-1,-1,-1,0,-1,0},
                                              {0,0,-1,-1,-1,0,0,-1,-1,-1,0,0,-1,-1,-1,-1,-1}};

         struct local_grid_block grid_block[4];

         for (i = 0; i < 4; ++i)
            init_local_grid_block_unstruct(grid_block+i, grid+i, comm_named[i>>1],
                                           global_corner_ids[i],
                                           corner_is_on_rank[i],
                                           global_cell_ids[i],
                                           cell_is_on_rank[i],
                                           global_edge_ids[i],
                                           edge_is_on_rank[i]);

         struct global_grid l_global_grid[2];
         struct global_grid r_global_grid[2];

         char * grid_name[2] = {"grid_1","grid_2"};

         struct local_grid_block * blocks[2];

         for (i = 0; i < 2; ++i) {
            blocks[0] = grid_block + 2 * i;
            blocks[1] = grid_block + 2 * i + 1;
            init_global_grid(l_global_grid+i, comm_named+i, blocks, 2,
                             grid_name[i]);
            init_remote_global_grid(r_global_grid+i, grid_name[1-i]);
         }

         for (i = 0; i < 2; ++i)
            enddef_global_grid(l_global_grid[i]);

      // initiate the direct data transfer

      struct data_exchange exchange[2];

      for (i = 0; i < 2; ++i)
         init_direct_data_exchange(exchange+i, l_global_grid+i,
                                   r_global_grid+i, comm+i, CELL);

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

      for (i = 0; i < 2; ++i)
         free_data_exchange(exchange+i);

      for (i = 0; i < 2; ++i)
         free_global_grid(l_global_grid+i);

      for (i = 0; i < 2; ++i)
         free_global_grid(r_global_grid+i);

      for (i = 0; i < 2; ++i)
         free_communicator(comm+i);

      for (i = 0; i < 2; ++i)
         free_communicator(comm_named+i);
   }

   return TEST_EXIT_CODE;
}
