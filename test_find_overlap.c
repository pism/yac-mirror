#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   struct reg2d_grid reg_tgt_grid;
   struct reg2d_grid reg_src_grid;

   double coordinates_x[2][3] = {{0,1,2}, {0.5,1.5,2.5}};
   double coordinates_y[2][3] = {{0,1,2}, {0.5,1.5,2.5}};

   struct dep_list inital_src_to_tgt;
   struct dep_list src_to_tgt;

   unsigned inital_num_deps_per_element[4] = {0,0,0,1};
   unsigned inital_dependencies = 0;
   unsigned inital_prescan[4] = {0,0,0,0};

   // set up grid data
   reg_tgt_grid.num_cells[0] = 2;
   reg_tgt_grid.num_cells[1] = 2;
   reg_tgt_grid.coordinates_x = coordinates_x[0];
   reg_tgt_grid.coordinates_y = coordinates_y[0];
   reg_tgt_grid.cyclic[0] = 0;
   reg_tgt_grid.cyclic[1] = 0;

   reg_src_grid.num_cells[0] = 2;
   reg_src_grid.num_cells[1] = 2;
   reg_src_grid.coordinates_x = coordinates_x[1];
   reg_src_grid.coordinates_y = coordinates_y[1];
   reg_tgt_grid.cyclic[0] = 0;
   reg_tgt_grid.cyclic[1] = 0;

   // set up inital_src_to_tgt
   inital_src_to_tgt.num_elements         = 4;
   inital_src_to_tgt.num_deps_per_element = inital_num_deps_per_element;
   inital_src_to_tgt.dependencies         = &inital_dependencies;
   inital_src_to_tgt.prescan              = inital_prescan;

   find_overlapping_cells(&reg_src_grid, REG2D, 
                          &reg_tgt_grid, REG2D, 
                          inital_src_to_tgt, &src_to_tgt);

   return EXIT_SUCCESS;
}