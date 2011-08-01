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

   { // set up grid data
   init_dep_list(&cell_to_vertex_a);
   set_dependencies(&cell_to_vertex_a, 4, num_corners_per_cell, cell_vertices);

   init_unstruct_grid(&grid_data_a, vertex_coordinates_x[0], vertex_coordinates_y[0], 
                      9, cell_to_vertex_a);

   init_dep_list(&cell_to_vertex_b);
   set_dependencies(&cell_to_vertex_b, 4, num_corners_per_cell, cell_vertices);

   init_unstruct_grid(&grid_data_b, vertex_coordinates_x[1], vertex_coordinates_y[1], 
                      9, cell_to_vertex_b);
   }

   { // test do_point_search
      unsigned search_id;
      struct dep_list deps;

      search_id = search_init(&grid_data_a);

      do_point_search_c(grid_data_b, search_id, &deps);

      {
         unsigned ref_num_deps[9] = {1,1,0,1,1,0,0,0,0};
         unsigned ref_deps[9] = {0,1,-1,2,3,-1,-1,-1,-1};
         unsigned i;

         if (get_total_num_dependencies(deps) != 4) {
            fputs("error in do_point_search_c(get_total_num_dependencies(deps))\n", stderr);
            return EXIT_FAILURE;
         }

         for (i = 0; i < 9; ++i) {
            if (deps.num_deps_per_element[i] != ref_num_deps[i]) {
               fputs("error in do_point_search_c(deps.num_deps_per_element[i])\n", stderr);
               return EXIT_FAILURE;
            }
         }

         for (i = 0; i < 9; ++i) {

            if (deps.num_deps_per_element[i] == 0) continue;

            if (get_dependencies_of_element(*(struct const_dep_list*)&deps,i)[0] !=
                ref_deps[i]) {
               fputs("error in do_point_search_c(get_dependencies_of_element)\n", stderr);
               return EXIT_FAILURE;
            }
         }
      }

      free_dep_list(&deps);
   }

   { // test do_point_search2
      unsigned search_id;
      struct dep_list deps;

      search_id = search_init(&grid_data_a);

      do_point_search_p(grid_data_b, search_id, &deps);

      {
         unsigned ref_num_deps[9] = {4,4,0,4,4,0,0,0,0};
         unsigned ref_deps[9][4] = {{0,1,4,3}, {1,2,5,4}, {0,0,0,0},
                                    {3,4,7,6}, {4,5,8,7}, {0,0,0,0},
                                    {0,0,0,0}, {0,0,0,0}, {0,0,0,0}};
         unsigned i, j, k;

         if (get_total_num_dependencies(deps) != 16) {
            fputs("error in do_point_search_p(get_total_num_dependencies(deps))\n", stderr);
            return EXIT_FAILURE;
         }

         for (i = 0; i < 9; ++i) {
            if (deps.num_deps_per_element[i] != ref_num_deps[i]) {
               fputs("error in do_point_search_p(deps.num_deps_per_element[i])\n", stderr);
               return EXIT_FAILURE;
            }
         }

         unsigned const * curr_src_corners;
         unsigned num_matches;
         for (i = 0; i < 9; ++i) {

            curr_src_corners = get_dependencies_of_element(*(struct const_dep_list*)&deps,i);

            num_matches = 0;

            for (j = 0; j < ref_num_deps[i]; ++j)
               for (k = 0; k < ref_num_deps[i]; ++k)
                  if (ref_deps[i][j] == curr_src_corners[k])
                     ++num_matches;

            if (num_matches != ref_num_deps[i]) {
               fputs("error in do_point_search_p(get_dependencies_of_element)\n", stderr);
               return EXIT_FAILURE;
            }
         }
      }

      free_dep_list(&deps);
   }
   return EXIT_SUCCESS;
}
