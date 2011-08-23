#include <stdlib.h>
#include <stdio.h>

#include "grid.h"
#include "communicator.h"
#include "communicator_local.h"
#include "global_grid.h"

int main (void) {

   unsigned num_errors = 0;

   { // tests with a single "process"

      struct communicator comm;

      init_local_comm(&comm);

      { // tests a parallel grid with only a single local grid

         struct grid grid;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};

         init_reg2d_grid(&grid, NULL, NULL, num_cells, cyclic);

         struct local_grid_block grid_block;

         init_local_grid_block_unstruct(&grid_block, &grid, comm, NULL, NULL,
                                        NULL, NULL, NULL, NULL);

         struct global_grid global_grid;

         struct local_grid_block * blocks[1] = {&grid_block};

         init_global_grid(&global_grid, &comm, blocks, 1, "dummy");
         enddef_global_grid(global_grid);
         free_global_grid(&global_grid);
      }

      { // tests a parallel grid (4x3) that is distributed among two block on the
        // same process

         struct grid grid_a, grid_b;
         unsigned num_cells[2] = {3,3};
         unsigned cyclic[2] = {0,0};

         init_reg2d_grid(&grid_a, NULL, NULL, num_cells, cyclic);
         init_reg2d_grid(&grid_b, NULL, NULL, num_cells, cyclic);

         struct local_grid_block grid_block_a;

         unsigned global_corner_ids_a[16] = {0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18};
         unsigned corner_is_on_rank_a[16] = {-1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0, -1,-1,-1,0};
         unsigned global_cell_ids_a[9] = {0,1,2, 4,5,6, 8,9,10};
         unsigned cell_is_on_rank_a[9] = {-1,-1,0, -1,-1,0, -1,-1,0};
         unsigned global_edge_ids_a[24] = {0,1,2,3,4,5,7,9,10,11,12,13,14,16,18,19,20,21,22,23,25,27,28,29};
         unsigned edge_is_on_rank_a[24] = {-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,-1,-1,0,-1,0,-1,-1,0};

         init_local_grid_block_unstruct(&grid_block_a, &grid_a, comm,
                                        global_corner_ids_a, corner_is_on_rank_a,
                                        global_cell_ids_a, cell_is_on_rank_a,
                                        global_edge_ids_a, edge_is_on_rank_a);

         struct local_grid_block grid_block_b;

         unsigned global_corner_ids_b[16] = {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19};
         unsigned corner_is_on_rank_b[16] = {0,0,-1,-1, 0,0,-1,-1, 0,0,-1,-1, 0,0,-1,-1};
         unsigned global_cell_ids_b[9] = {1,2,3, 5,6,7, 9,10,11};
         unsigned cell_is_on_rank_b[9] = {0,-1,-1, 0,-1,-1, 0,-1,-1};
         unsigned global_edge_ids_b[24] = {2,3,4,5,6,7,8,11,12,13,14,15,16,17,20,21,22,23,24,25,26,28,29,30};
         unsigned edge_is_on_rank_b[24] = {0,0,-1,0,-1,-1,-1,0,0,-1,0,-1,-1,-1,0,0,-1,0,-1,-1,-1,0,-1,-1};

         init_local_grid_block_unstruct(&grid_block_b, &grid_b, comm,
                                        global_corner_ids_b, corner_is_on_rank_b,
                                        global_cell_ids_b, cell_is_on_rank_b,
                                        global_edge_ids_b, edge_is_on_rank_b);

         struct local_grid_block * local_blocks[2];

         local_blocks[0] = &grid_block_a;
         local_blocks[1] = &grid_block_b;

         struct global_grid global_grid;

         init_global_grid(&global_grid, &comm, local_blocks, 2, "dummy");
         enddef_global_grid(global_grid);

         // cell halo exchange tests
         {
            double cell_data_a[9] = {0,1,-1,4,5,-6,8,9,-1};
            double cell_data_b[9] = {-1,2,3,-1,6,7,-9,10,11};
            double * cell_data[2] = {cell_data_a, cell_data_b};

            update_halo_data(global_grid, cell_data, CELL);

            double cell_ref_data_a[9] = {0,1,2,4,5,6,8,9,10};
            double cell_ref_data_b[9] = {1,2,3,5,6,7,9,10,11};

            unsigned i;

            for (i = 0; i < 9; ++i) {

               if (cell_ref_data_a[i] != cell_data_a[i] ||
                   cell_ref_data_b[i] != cell_data_b[i])
                  fputs("error in update_halo_data cell\n",stderr), num_errors++;
            }
         }

         // corner halo exchange tests
         {
            double corner_data_a[16] = {0,1,2,-1, 5,6,7,-1, 10,11,12,-1, 15,16,17,-1};
            double corner_data_b[16] = {-1,-1,3,4, -1,-1,8,9, -1,-1,13,14, -1,-1,18,19};
            double * corner_data[2] = {corner_data_a, corner_data_b};

            update_halo_data(global_grid, corner_data, CORNER);

            double corner_ref_data_a[16] = {0,1,2,3, 5,6,7,8, 10,11,12,13, 15,16,17,18};
            double corner_ref_data_b[16] = {1,2,3,4, 6,7,8,9, 11,12,13,14, 16,17,18,19};

            unsigned i;

            for (i = 0; i < 16; ++i) {

               if (corner_ref_data_a[i] != corner_data_a[i] ||
                   corner_ref_data_b[i] != corner_data_b[i])
                  fputs("error in update_halo_data corner\n",stderr), num_errors++;
            }
         }

         // corner halo exchange tests
         {
            double edge_data_a[24] = {0,1,2,3,-1,5,-1,9,10,11,12,-1,14,-1,18,19,20,21,-4,23,-1,27,28,-1};
            double edge_data_b[24] = {-1,-1,4,-1,6,7,8,-1,-1,13,-1,15,16,17,-1,-1,22,-1,24,25,26,-1,29,30};
            double * edge_data[2] = {edge_data_a, edge_data_b};

            update_halo_data(global_grid, edge_data, EDGE);

            double edge_ref_data_a[24] = {0,1,2,3,4,5,7,9,10,11,12,13,14,16,18,19,20,21,22,23,25,27,28,29};
            double edge_ref_data_b[24] = {2,3,4,5,6,7,8,11,12,13,14,15,16,17,20,21,22,23,24,25,26,28,29,30};

            unsigned i;

            for (i = 0; i < 24; ++i) {

               if (edge_ref_data_a[i] != edge_data_a[i] ||
                   edge_ref_data_b[i] != edge_data_b[i])
                  fputs("error in update_halo_data edge\n",stderr), num_errors++;
            }
         }

         free_global_grid(&global_grid);
      }
      
      free_communicator(&comm);
   }

   { // tests with "two parallel processes"

      struct communicator comm[2];

      unsigned i, j;

      for (i = 0; i < 2; ++i)
         init_local_comm(comm + i);

      {
         // the following shows the global corner, cell, and edge ids of the grid being used in the following tests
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

         // the grid is distributed among two processes with two blocks each
         // the partitioning is as follows:
         // xy (x == process; y == block)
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

         struct grid grid[4];
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 4; ++i)
            init_reg2d_grid(grid + i, NULL, NULL, num_cells, cyclic);

         struct local_grid_block block[4];

         unsigned global_corner_ids[4][9] = {{10,11,12,15,16,17,20,21,22}, {12,13,14,17,18,19,22,23,24}, {2,3,4,7,8,9,12,13,14}, {0,1,2,5,6,7,10,11,12}};
         unsigned corner_is_on_rank[4][9] ={{1,1,1,-1,-1,-1,-1,-1,-1}, {-1,-1,-1,0,-1,-1,0,-1,-1}, {-1,-1,-1,-1,-1,-1,1,1,1}, {-1,-1,0,-1,-1,0,-1,-1,1}};
         unsigned global_cell_ids[4][4] ={{8,9,12,13}, {10,11,14,15}, {2,3,6,7}, {0,1,4,5}};
         unsigned cell_is_on_rank[4][4] ={{-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}};
         unsigned global_edge_ids[4][12] ={{18,19,20,21,23,27,28,29,30,32,36,37}, {22,23,24,25,26,31,32,33,34,35,38,39}, {4,5,6,7,8,13,14,15,16,17,22,24}, {0,1,2,3,5,9,10,11,12,14,18,20}};
         unsigned edge_is_on_rank[4][12] ={{1,-1,1,-1,-1,-1,-1,-1,-1,-1,-1,-1}, {-1,0,-1,-1,-1,-1,0,-1,-1,-1,-1,-1}, {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,1,1}, {-1,-1,-1,-1,0,-1,-1,-1,-1,0,-1,-1}};

         for (i = 0; i < 4; ++i)
            init_local_grid_block_unstruct(block + i, grid + i, comm[i&1],
                                           global_corner_ids[i], corner_is_on_rank[i],
                                           global_cell_ids[i], cell_is_on_rank[i],
                                           global_edge_ids[i], edge_is_on_rank[i]);

         struct local_grid_block * local_blocks[2][2] = {{block+0,block+2},
                                                         {block+1,block+3}};

         struct global_grid global_grid[2];

         for (i = 0; i < 2; ++i)
            init_global_grid(global_grid + i, comm + i, local_blocks[i], 2, "dummy");
         for (i = 0; i < 2; ++i)
            enddef_global_grid(global_grid[i]);

         { // cell halo exchange tests (no halo cells defined)
            double cell_data_input[4][4] = {{0,0,0,0}, {1,1,1,1}, {2,2,2,2}, {3,3,3,3}};
            double * cell_data[2][2] = {{cell_data_input[0], cell_data_input[2]},
                                        {cell_data_input[1], cell_data_input[3]}};

            for (i = 0; i < 2; ++i)
               update_halo_data_async(global_grid[i], cell_data[i], CELL);

            for (i = 0; i < 2; ++i)
               update_halo_data_sync(global_grid[i], CELL);

            double cell_ref_data[4][4] = {{0,0,0,0}, {1,1,1,1}, {2,2,2,2}, {3,3,3,3}};

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (cell_data_input[i][j] != cell_ref_data[i][j])
                     fputs("error in update_halo_data cell\n",stderr), num_errors++;
         }

         { // corner halo exchange tests (no halo cells defined)
            double corner_data_input[4][9] = {{-1,-1,-1,15,16,17,20,21,22}, {12,13,14,-1,18,19,-1,23,24}, {2,3,4,7,8,9,-1,-1,-1}, {0,1,-1,5,6,-1,10,11,-1}};
            double * corner_data[2][2] = {{corner_data_input[0], corner_data_input[2]},
                                        {corner_data_input[1], corner_data_input[3]}};

            for (i = 0; i < 2; ++i)
               update_halo_data_async(global_grid[i], corner_data[i], CORNER);

            for (i = 0; i < 2; ++i)
               update_halo_data_sync(global_grid[i], CORNER);

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (corner_data_input[i][j] != global_corner_ids[i][j])
                     fputs("error in update_halo_data corner\n",stderr), num_errors++;
         }

         { // edge halo exchange tests (no halo cells defined)
            double edge_data_input[4][12] = {{-1,19,-1,21,23,27,28,29,30,32,36,37}, {22,-1,24,25,26,31,-1,33,34,35,38,39}, {4,5,6,7,8,13,14,15,16,17,-1,-1}, {0,1,2,3,-1,9,10,11,12,-1,18,20}};
            double * edge_data[2][2] = {{edge_data_input[0], edge_data_input[2]},
                                        {edge_data_input[1], edge_data_input[3]}};

            for (i = 0; i < 2; ++i)
               update_halo_data_async(global_grid[i], edge_data[i], EDGE);

            for (i = 0; i < 2; ++i)
               update_halo_data_sync(global_grid[i], EDGE);

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (edge_data_input[i][j] != global_edge_ids[i][j])
                     fputs("error in update_halo_data edge\n",stderr), num_errors++;
         }

         for (i = 0; i < 2; ++i)
            free_global_grid(global_grid + i);
      }

      for (i = 0; i < 2; ++i)
         free_communicator(comm + i);
   }

   { // tests with "four parallel processes" with one block each

      struct communicator comm[4];

      unsigned i, j;

      for (i = 0; i < 4; ++i)
         init_local_comm(comm + i);

      {
         // the following shows the global corner, cell, and edge ids of the grid being used in the following tests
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

         // the grid is distributed among four processes with one blocks each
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

         struct grid grid[4];
         unsigned num_cells[2] = {2,2};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 4; ++i)
            init_reg2d_grid(grid + i, NULL, NULL, num_cells, cyclic);

         struct local_grid_block block[4];

         unsigned global_corner_ids[4][9] = {{10,11,12,15,16,17,20,21,22}, {12,13,14,17,18,19,22,23,24}, {2,3,4,7,8,9,12,13,14}, {0,1,2,5,6,7,10,11,12}};
         unsigned corner_is_on_rank[4][9] ={{3,3,1,-1,-1,-1,-1,-1,-1}, {-1,-1,-1,0,-1,-1,0,-1,-1}, {-1,-1,-1,-1,-1,-1,1,1,1}, {-1,-1,2,-1,-1,2,-1,-1,1}};
         unsigned global_cell_ids[4][4] ={{8,9,12,13}, {10,11,14,15}, {2,3,6,7}, {0,1,4,5}};
         unsigned cell_is_on_rank[4][4] ={{-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}};
         unsigned global_edge_ids[4][12] ={{18,19,20,21,23,27,28,29,30,32,36,37}, {22,23,24,25,26,31,32,33,34,35,38,39}, {4,5,6,7,8,13,14,15,16,17,22,24}, {0,1,2,3,5,9,10,11,12,14,18,20}};
         unsigned edge_is_on_rank[4][12] ={{3,-1,3,-1,-1,-1,-1,-1,-1,-1,-1,-1}, {-1,0,-1,-1,-1,-1,0,-1,-1,-1,-1,-1}, {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,1,1}, {-1,-1,-1,-1,2,-1,-1,-1,-1,2,-1,-1}};

         for (i = 0; i < 4; ++i)
            init_local_grid_block_unstruct(block + i, grid + i, comm[i],
                                           global_corner_ids[i], corner_is_on_rank[i],
                                           global_cell_ids[i], cell_is_on_rank[i],
                                           global_edge_ids[i], edge_is_on_rank[i]);

         struct local_grid_block * local_blocks[4] = {block+0,block+1,
                                                      block+2,block+3};

         struct global_grid global_grid[4];

         for (i = 0; i < 4; ++i)
            init_global_grid(global_grid + i, comm + i, local_blocks + i, 1, "dummy");
         for (i = 0; i < 4; ++i)
            enddef_global_grid(global_grid[i]);

         { // cell halo exchange tests (no halo cells defined)
            double cell_data_input[4][4] = {{0,0,0,0}, {1,1,1,1}, {2,2,2,2}, {3,3,3,3}};
            double * cell_data[4] = {cell_data_input[0], cell_data_input[1],
                                     cell_data_input[2], cell_data_input[3]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(global_grid[i], cell_data + i, CELL);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(global_grid[i], CELL);

            double cell_ref_data[4][4] = {{0,0,0,0}, {1,1,1,1}, {2,2,2,2}, {3,3,3,3}};

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (cell_data_input[i][j] != cell_ref_data[i][j])
                     fputs("error in update_halo_data cell\n",stderr), num_errors++;
         }

         { // corner halo exchange tests (no halo cells defined)
            double corner_data_input[4][9] = {{-1,-1,-1,15,16,17,20,21,22}, {12,13,14,-1,18,19,-1,23,24}, {2,3,4,7,8,9,-1,-1,-1}, {0,1,-1,5,6,-1,10,11,-1}};
            double * corner_data[4] = {corner_data_input[0], corner_data_input[1],
                                       corner_data_input[2], corner_data_input[3]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(global_grid[i], corner_data + i, CORNER);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(global_grid[i], CORNER);

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (corner_data_input[i][j] != global_corner_ids[i][j])
                     fputs("error in update_halo_data corner\n",stderr), num_errors++;
         }

         { // edge halo exchange tests (no halo cells defined)
            double edge_data_input[4][12] = {{-1,19,-1,21,23,27,28,29,30,32,36,37}, {22,-1,24,25,26,31,-1,33,34,35,38,39}, {4,5,6,7,8,13,14,15,16,17,-1,-1}, {0,1,2,3,-1,9,10,11,12,-1,18,20}};
            double * edge_data[4] = {edge_data_input[0], edge_data_input[1],
                                     edge_data_input[2], edge_data_input[3]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(global_grid[i], edge_data + i, EDGE);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(global_grid[i], EDGE);

            for (i = 0; i < 4; ++i)
               for (j = 0; j < 4; ++j)
                  if (edge_data_input[i][j] != global_edge_ids[i][j])
                     fputs("error in update_halo_data edge\n",stderr), num_errors++;
         }

         for (i = 0; i < 4; ++i)
            free_global_grid(global_grid + i);
      }

      for (i = 0; i < 4; ++i)
         free_communicator(comm + i);
   }

{ // tests with "two parallel processes" with two grids and one block each

      struct communicator comm[2];

      unsigned i, j;

      for (i = 0; i < 2; ++i)
         init_local_comm(comm + i);

      {
         // the following shows the global corner, cell, and edge ids of the grid being used in the following tests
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

         // grid a is distributed among two processes with one blocks each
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

         // grid b is distributed among two processes with one blocks each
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

         struct grid grid_a[2];
         unsigned num_cells_a[2] = {2,2};
         unsigned cyclic[2] = {0,0};

         for (i = 0; i < 2; ++i)
            init_reg2d_grid(grid_a + i, NULL, NULL, num_cells_a, cyclic);

         struct grid grid_b[2];
         unsigned num_cells_b[2] = {4,1};

         for (i = 0; i < 2; ++i)
            init_reg2d_grid(grid_b + i, NULL, NULL, num_cells_b, cyclic);

         struct local_grid_block block[4];

         unsigned global_corner_ids_a[2][9] = {{0,1,2,5,6,7,10,11,12},{2,3,4,7,8,9,12,13,14}};
         unsigned corner_is_on_rank_a[2][9] = {{-1,-1,-1,-1,-1,-1,-1,-1,-1},{0,-1,-1,0,-1,-1,0,-1,-1}};
         unsigned global_cell_ids_a[2][4]   = {{0,1,4,5},{2,3,6,7}};
         unsigned cell_is_on_rank_a[2][4]   = {{-1,-1,-1,-1},{-1,-1,-1,-1}};
         unsigned global_edge_ids_a[2][12]  = {{0,1,2,3,5,9,10,11,12,14,18,19},{4,5,6,7,8,13,14,15,16,17,20,21}};
         unsigned edge_is_on_rank_a[2][12]  = {{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},{-1,0,-1,-1,-1,-1,0,-1,-1,-1,-1,-1}};

         unsigned global_corner_ids_b[2][10] = {{5,6,7,8,9,10,11,12,13,14},{0,1,2,3,4,5,6,7,8,9}};
         unsigned corner_is_on_rank_b[2][10] = {{1,1,1,1,1,-1,-1,-1,-1,-1},{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};
         unsigned global_cell_ids_b[2][4]    = {{4,5,6,7},{0,1,2,3}};
         unsigned cell_is_on_rank_b[2][4]    = {{-1,-1,-1,-1},{-1,-1,-1,-1}};
         unsigned global_edge_ids_b[2][13]   = {{9,10,11,12,13,14,15,16,17,18,19,20,21},{0,1,2,3,4,5,6,7,8,9,11,13,15}};
         unsigned edge_is_on_rank_b[2][13]   = {{1,-1,1,-1,1,-1,1,-1,-1,-1,-1,-1,-1},{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};


         init_local_grid_block_unstruct(block + 0, grid_a + 0, comm[0],
                                        global_corner_ids_a[0], corner_is_on_rank_a[0],
                                        global_cell_ids_a[0], cell_is_on_rank_a[0],
                                        global_edge_ids_a[0], edge_is_on_rank_a[0]);
         init_local_grid_block_unstruct(block + 1, grid_a + 1, comm[1],
                                        global_corner_ids_a[1], corner_is_on_rank_a[1],
                                        global_cell_ids_a[1], cell_is_on_rank_a[1],
                                        global_edge_ids_a[1], edge_is_on_rank_a[1]);
         init_local_grid_block_unstruct(block + 2, grid_b + 0, comm[0],
                                        global_corner_ids_b[0], corner_is_on_rank_b[0],
                                        global_cell_ids_b[0], cell_is_on_rank_b[0],
                                        global_edge_ids_b[0], edge_is_on_rank_b[0]);
         init_local_grid_block_unstruct(block + 3, grid_b + 1, comm[1],
                                        global_corner_ids_b[1], corner_is_on_rank_b[1],
                                        global_cell_ids_b[1], cell_is_on_rank_b[1],
                                        global_edge_ids_b[1], edge_is_on_rank_b[1]);

         struct local_grid_block * local_blocks[4] = {block+0,block+1,block+2,block+3};

         struct global_grid global_grid[4];

         init_global_grid(global_grid + 0, comm + 0, local_blocks + 0, 1, "grid a");
         init_global_grid(global_grid + 1, comm + 0, local_blocks + 2, 1, "grid b");
         init_global_grid(global_grid + 2, comm + 1, local_blocks + 1, 1, "grid a");
         init_global_grid(global_grid + 3, comm + 1, local_blocks + 3, 1, "grid b");

         for (i = 0; i < 4; ++i)
            enddef_global_grid(global_grid[i]);

         { // cell halo exchange tests (no halo cells defined)
            double cell_data_input_a[2][4] = {{0,1,4,5},{2,3,6,7}};
            double cell_data_input_b[2][4] = {{4,5,6,7},{0,1,2,3}};
            double * cell_data[4] = {cell_data_input_a[0], cell_data_input_b[0],
                                     cell_data_input_a[1], cell_data_input_b[1]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(global_grid[i], cell_data + i, CELL);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(global_grid[i], CELL);

            double cell_ref_data_a[2][4] = {{0,1,4,5},{2,3,6,7}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 4; ++j)
                  if (cell_data_input_a[i][j] != cell_ref_data_a[i][j])
                     fputs("error in update_halo_data cell\n",stderr), num_errors++;

            double cell_ref_data_b[2][4] = {{4,5,6,7},{0,1,2,3}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 4; ++j)
                  if (cell_data_input_b[i][j] != cell_ref_data_b[i][j])
                     fputs("error in update_halo_data cell\n",stderr), num_errors++;
         }

         { // corner halo exchange tests
            double corner_data_input_a[2][9] = {{0,1,2,5,6,7,10,11,12},{-1,3,4,-1,8,9,-1,13,14}};
            double corner_data_input_b[2][10] = {{-1,-1,-1,-1,-1,10,11,12,13,14},{0,1,2,3,4,5,6,7,8,9}};
            double * corner_data[4] = {corner_data_input_a[0], corner_data_input_b[0],
                                       corner_data_input_a[1], corner_data_input_b[1]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(global_grid[i], corner_data + i, CORNER);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(global_grid[i], CORNER);

            double corner_ref_data_a[2][9] = {{0,1,2,5,6,7,10,11,12},{2,3,4,7,8,9,12,13,14}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 9; ++j)
                  if (corner_data_input_a[i][j] != corner_ref_data_a[i][j])
                     fputs("error in update_halo_data corner\n",stderr), num_errors++;

            double corner_ref_data_b[2][10] = {{5,6,7,8,9,10,11,12,13,14},{0,1,2,3,4,5,6,7,8,9}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 10; ++j)
                  if (corner_data_input_b[i][j] != corner_ref_data_b[i][j])
                     fputs("error in update_halo_data corner\n",stderr), num_errors++;
         }

         { // edge halo exchange tests
            double edge_data_input_a[2][12] = {{0,1,2,3,5,9,10,11,12,14,18,19},{4,-1,6,7,8,13,-1,15,16,17,20,21}};
            double edge_data_input_b[2][13] = {{-1,10,-1,12,-1,14,-1,16,17,18,19,20,21},{0,1,2,3,4,5,6,7,8,9,11,13,15}};
            double * edge_data[4] = {edge_data_input_a[0], edge_data_input_b[0],
                                       edge_data_input_a[1], edge_data_input_b[1]};

            for (i = 0; i < 4; ++i)
               update_halo_data_async(global_grid[i], edge_data + i, EDGE);

            for (i = 0; i < 4; ++i)
               update_halo_data_sync(global_grid[i], EDGE);

            double edge_ref_data_a[2][12] = {{0,1,2,3,5,9,10,11,12,14,18,19},{4,5,6,7,8,13,14,15,16,17,20,21}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 12; ++j)
                  if (edge_data_input_a[i][j] != edge_ref_data_a[i][j])
                     fputs("error in update_halo_data edge\n",stderr), num_errors++;

            double edge_ref_data_b[2][13] = {{9,10,11,12,13,14,15,16,17,18,19,20,21},{0,1,2,3,4,5,6,7,8,9,11,13,15}};

            for (i = 0; i < 2; ++i)
               for (j = 0; j < 13; ++j)
                  if (edge_data_input_b[i][j] != edge_ref_data_b[i][j])
                     fputs("error in update_halo_data edge\n",stderr), num_errors++;
         }

         for (i = 0; i < 4; ++i)
            free_global_grid(global_grid + i);
      }

      for (i = 0; i < 2; ++i)
         free_communicator(comm + i);
   }

   return (num_errors == 0)?EXIT_SUCCESS:EXIT_FAILURE;
}
