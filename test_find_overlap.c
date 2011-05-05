#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   struct reg2d_grid reg_tgt_grid;
   struct reg2d_grid reg_src_grid;

   struct dep_list inital_src_to_tgt;
   struct dep_list src_to_tgt;

   find_overlapping_cells(&reg_src_grid, REG2D, 
                          &reg_tgt_grid, REG2D, 
                          inital_src_to_tgt, &src_to_tgt);

   return EXIT_SUCCESS;
}