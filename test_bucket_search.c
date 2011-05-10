#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   unsigned num_corners_per_cell[4] = {4,4,4,4};
   unsigned cell_vertices[16] = {0,1,4,3, 1,2,5,4, 3,4,7,6, 4,5,8,7}; 
   double vertex_coordinates_x[2][9] = {{0,1,2, 0,1,2, 0,1,2}, {0,1,2, 0,1,2, 0,1,2}};
   double vertex_coordinates_y[2][9] = {{0,0,0, 1,1,1, 2,2,2}, {0,0,0, 1,1,1, 2,2,2}};

   struct unstruct_grid grid_data_a, grid_data_b;

   unsigned search_id;
   struct dep_list deps;

   unsigned i;

   // set up grid data
   init_dep_list(&(grid_data_a.cell_to_vertex));

   set_dependencies(&(grid_data_a.cell_to_vertex), 4,
                    num_corners_per_cell, cell_vertices);
   grid_data_a.num_vertices         = 9;
   grid_data_a.vertex_coordinates_x = vertex_coordinates_x[0];
   grid_data_a.vertex_coordinates_y = vertex_coordinates_y[0];

   init_dep_list(&(grid_data_b.cell_to_vertex));

   set_dependencies(&(grid_data_b.cell_to_vertex), 4,
                    num_corners_per_cell, cell_vertices);
   grid_data_a.num_vertices         = 9;
   grid_data_b.vertex_coordinates_x = vertex_coordinates_x[1];
   grid_data_b.vertex_coordinates_y = vertex_coordinates_y[1];

   for (i = 0; i < sizeof (vertex_coordinates_x) / sizeof(vertex_coordinates_x[0]); ++i) {
      vertex_coordinates_x[1][i] = vertex_coordinates_x[1][i] + 0.5;
      vertex_coordinates_y[1][i] = vertex_coordinates_y[1][i] + 0.5;
   }

   search_id = search_init(grid_data_a);

   deps.num_elements = 0;
   deps.num_deps_per_element = NULL;
   deps.dependencies = NULL;
   deps.prescan = NULL;

   do_search(grid_data_b, search_id, &deps);

   // test whether the search returned something in deps
   if (deps.num_elements == 0 || deps.num_deps_per_element == NULL || 
       deps.dependencies == NULL)
      puts("do_search returned no result\n");

   return (EXIT_SUCCESS);
}
