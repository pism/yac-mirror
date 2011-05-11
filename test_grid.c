#include <stdlib.h>
#include <stdio.h>
#include "grid.h"

// this test assumes that the underlying grid data is based on a regular
// 2d grid with x coords == {0,1,2} and y coord == {0,1,2}
void test_grid (struct grid grid, char * grid_name) {

   struct grid_cell cell, ref_cell;

   double ref_cell_coords_x[4][4] = {{0,1,1,0},{1,2,2,1},{0,1,1,0},{1,2,2,1}};
   double ref_cell_coords_y[4][4] = {{0,0,1,1},{0,0,1,1},{1,1,2,2},{1,1,2,2}};

   unsigned i, j;

   printf("testing grid: %s\n", grid_name);

   if (get_num_grid_corners(grid) != 9) puts("error in get_num_grid_corners");
   if (get_num_grid_cells(grid) != 4) puts("error in get_num_grid_cells");

   init_grid_cell(&cell);
   ref_cell.num_corners = 4;
   for (i = 0; i < 4; ++i) {

      ref_cell.coordinates_x = ref_cell_coords_x[i];
      ref_cell.coordinates_y = ref_cell_coords_y[i];

      get_grid_cell(grid, i, &cell);

      if (cell.num_corners != ref_cell.num_corners)
         puts("error in get_grid_cell (num_corners)");

      for (j = 0; j < ref_cell.num_corners; ++j) {

         if (cell.coordinates_x[j] != ref_cell.coordinates_x[j])
            puts("error in get_grid_cell (coordinates_x)");

         if (cell.coordinates_y[j] != ref_cell.coordinates_y[j])
            puts("error in get_grid_cell (coordinates_y)");
      }
   }
}

int main (void) {

   { // test 2d regular grids

      double coord_x[3] = {0,1,2};
      double coord_y[3] = {0,1,2};
      unsigned num_cells[2] = {2,2};
      unsigned cyclic[2] = {2,2};
      struct grid reg_grid;

      init_reg2d_grid(&reg_grid, coord_x, coord_y, num_cells, cyclic);

      if (get_num_grid_cells(reg_grid) != 4) puts("error in get_num_grid_cells");

      test_grid(reg_grid, "regular 2d grid");
   }

   { // test unstructured grids

      double coord_x[9] = {0,1,2,0,1,2,0,1,2};
      double coord_y[9] = {0,0,0,1,1,1,2,2,2};
      unsigned num_corners = 9;
      unsigned num_cells = 4;
      unsigned num_corners_per_cell[4] = {4,4,4,4};
      unsigned cell_to_corner_dep[16] = {0,1,4,3, 1,2,5,4, 3,4,7,6, 4,5,8,7};
      struct dep_list cell_to_vertex;
      struct grid unstruct_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      init_unstruct_grid(&unstruct_grid, coord_x, coord_y, num_corners, cell_to_vertex);

      test_grid(unstruct_grid, "unstructured grid");
   }

   return EXIT_SUCCESS;
}