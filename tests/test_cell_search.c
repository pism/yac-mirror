#include "tests.h"
#include "coupham.h"

int main (void) {

   {
      unsigned num_corners_per_cell[4] = {4,4,4,4};
      unsigned cell_vertices[16] = {0,1,4,3, 1,2,5,4, 3,4,7,6, 4,5,8,7}; 
      double vertex_coordinates_x[2][9] = {{0,1,2, 0,1,2, 0,1,2},
                                           {0.5,1.5,2.5, 0.5,1.5,2.5, 0.5,1.5,2.5}};
      double vertex_coordinates_y[2][9] = {{0,0,0, 1,1,1, 2,2,2},
                                           {0.5,0.5,0.5, 1.5,1.5,1.5, 2.5,2.5,2.5}};

      struct grid grid_data_a, grid_data_b;
      struct dep_list cell_to_vertex_a, cell_to_vertex_b;

      unsigned i, j, k;

      unsigned search_id;
      struct dep_list deps;

      // set up grid data
      init_dep_list(&cell_to_vertex_a);
      set_dependencies(&cell_to_vertex_a, 4, num_corners_per_cell, cell_vertices);

      init_unstruct_grid(&grid_data_a, vertex_coordinates_x[0], vertex_coordinates_y[0], 
                         9, cell_to_vertex_a);

      init_dep_list(&cell_to_vertex_b);
      set_dependencies(&cell_to_vertex_b, 4, num_corners_per_cell, cell_vertices);

      init_unstruct_grid(&grid_data_b, vertex_coordinates_x[1], vertex_coordinates_y[1], 
                         9, cell_to_vertex_b);

      search_id = search_init(&grid_data_a);

      do_cell_search(grid_data_b, search_id, &deps);

      // test whether the search returned something in deps
      if (deps.num_elements == 0 || deps.num_deps_per_element == NULL || 
          deps.dependencies == NULL)
         PUT_ERR("do_cell_search returned no result\n\n")

      if (deps.num_elements != 4)
         PUT_ERR("wrong number of elements in deps\n")

      {
         unsigned ref_num_deps_per_element[4] = {4,2,2,1};

         for (i = 0; i < 4; ++i)
            if (deps.num_deps_per_element[i] != ref_num_deps_per_element[i])
               PUT_ERR("wrong number of matching cells in deps.num_deps_per_element[i]\n")
      }
      {
         unsigned ref_dependencies[4][4] = {{0,1,2,3}, {1,3,-1,-1},
                                          {2,3,-1,-1}, {3,-1,-1,-1}};
         unsigned curr_num_deps;
         unsigned const * curr_deps;

         for (i = 0; i < 4; ++i) {

            curr_num_deps = 0;
            curr_deps = get_dependencies_of_element(*(struct const_dep_list*)&deps, i);

            for (j = 0; j < deps.num_deps_per_element[i]; ++j) {
               for (k = 0; k < deps.num_deps_per_element[i]; ++k) {

                  if (curr_deps[j] == ref_dependencies[i][k]) ++curr_num_deps;
               }
            }

            if (curr_num_deps != deps.num_deps_per_element[i])
               PUT_ERR("wrong dependencies in deps\n")
         }
      }

      free_grid(&grid_data_a);
      free_grid(&grid_data_b);
   }

   { // test cell search for cyclic grids
   }

   return TEST_EXIT_CODE;
}
