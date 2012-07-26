#include "tests.h"
#include "grid.h"
#include "grid_reg2d.h"
#include "points.h"
#include "mask.h"

int main (void) {

   unsigned num_cells[2] = {2,2};
   unsigned cyclic[2] = {0,0};
   struct grid grid;
   struct points points_corner, points_cell;

   { // set up data structures required for the testing the mask

      init_reg2d_grid(&grid, NULL, NULL, num_cells, cyclic);
      init_points(&points_corner, &grid, CORNER, NULL, NULL);

      init_reg2d_grid(&grid, NULL, NULL, num_cells, cyclic);
      init_points(&points_cell, &grid, CELL, NULL, NULL);
   }

   {
      struct mask mask;

      unsigned mask_values[] = {0,1,0,1};

      init_mask(&mask, mask_values, &points_cell);

      free_mask(&mask);
   }

   {
      struct mask mask;

      unsigned mask_values[] = {0,0,0,1,1,1,0,0,0};

      init_mask(&mask, mask_values, &points_corner);

      free_mask(&mask);
   }

   // clean up
   free_points(&points_cell);
   free_points(&points_corner);
   free_grid(&grid);

   return TEST_EXIT_CODE;
}