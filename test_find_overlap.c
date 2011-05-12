#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   struct grid reg_tgt_grid;
   struct grid reg_src_grid;

   double coordinates_x[2][3] = {{0,1,2}, {0.5,1.5,2.5}};
   double coordinates_y[2][3] = {{0,1,2}, {0.5,1.5,2.5}};
   unsigned num_cells[2] = {2,2};
   unsigned cyclic[2] = {0,0};

   struct dep_list inital_src_to_tgt;
   struct dep_list src_to_tgt;

   unsigned inital_num_deps_per_element[4] = {0,0,0,1};
   unsigned inital_dependencies = 0;

   // set up grid data
   init_reg2d_grid(&reg_tgt_grid, coordinates_x[0], coordinates_y[0], num_cells, cyclic);
   init_reg2d_grid(&reg_src_grid, coordinates_x[1], coordinates_y[1], num_cells, cyclic);

   // set up inital_src_to_tgt
   init_dep_list(&inital_src_to_tgt);
   set_dependencies(&inital_src_to_tgt, 4, inital_num_deps_per_element,
                    &inital_dependencies);

   find_overlapping_cells(reg_src_grid, reg_tgt_grid,
                          *(struct const_dep_list *)&inital_src_to_tgt,
                          &src_to_tgt);

   return EXIT_SUCCESS;
}