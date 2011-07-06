#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   unsigned num_corners_per_cell[4] = {4,4,4,4};
   unsigned cell_vertices[16] = {0,1,4,3, 1,2,5,4, 3,4,7,6, 4,5,8,7}; 
   double vertex_coordinates_x[2][9] = {{0,1,2, 0,1,2, 0,1,2},
                                        {0.5,1.5,2.5, 0.5,1.5,2.5, 0.5,1.5,2.5}};
   double vertex_coordinates_y[2][9] = {{0,0,0, 1,1,1, 2,2,2},
                                        {0.5,0.5,0.5, 1.5,1.5,1.5, 2.5,2.5,2.5}};

   struct grid grid_data_a, grid_data_b;
   struct dep_list cell_to_vertex_a, cell_to_vertex_b;

   unsigned search_id;
   unsigned deps[9];

   // set up grid data
   init_dep_list(&cell_to_vertex_a);
   set_dependencies(&cell_to_vertex_a, 4, num_corners_per_cell, cell_vertices);

   init_unstruct_grid(&grid_data_a, vertex_coordinates_x[0], vertex_coordinates_y[0], 
                      9, cell_to_vertex_a);

   init_dep_list(&cell_to_vertex_b);
   set_dependencies(&cell_to_vertex_b, 4, num_corners_per_cell, cell_vertices);

   init_unstruct_grid(&grid_data_b, vertex_coordinates_x[1], vertex_coordinates_y[1], 
                      9, cell_to_vertex_b);

   search_id = search_init(grid_data_a);

   do_point_search(grid_data_b, search_id, deps);

   {
      unsigned ref_deps[9] = {0,1,-1,2,3,-1,-1,-1,-1};
      unsigned i;

      for (i = 0; i < 9; ++i)
         if (deps[i] != ref_deps[i])
            fprintf(stderr,"wrong cell for corner %d\n", i);
   }

   return (EXIT_SUCCESS);
}
