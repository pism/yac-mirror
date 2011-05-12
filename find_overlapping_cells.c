#include "coupham.h"
#include <stdlib.h>

void check_array_size(unsigned ** array, unsigned * curr_array_size, unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

void find_overlapping_cells (struct grid src_grid, struct grid tgt_grid,
                             struct const_dep_list initial_src_to_tgt_dep, 
                             struct dep_list * src_to_tgt_dep) {

   unsigned i;

   unsigned tgt_index, src_index;
   unsigned num_tgt_cells, num_src_cells;
   struct grid_cell tgt_grid_cell, src_grid_cell;
   unsigned num_total_deps;

   unsigned curr_dependency_size;

   unsigned * stack = NULL;
   unsigned * top_of_stack;
   unsigned curr_stack_size = 0;

   unsigned * num_tgt_per_src_cell;
   unsigned * src_tgt_dependencies;

   num_tgt_cells = get_num_grid_cells (tgt_grid);
   num_src_cells = get_num_grid_cells (src_grid);

   // allocates memory and initialises it with 0
   num_tgt_per_src_cell = calloc (num_src_cells, sizeof (num_tgt_per_src_cell[0]));
   curr_dependency_size = 0;
   src_tgt_dependencies = NULL;

   num_total_deps = 0;

   init_grid_cell (&tgt_grid_cell);
   init_grid_cell (&src_grid_cell);

   struct const_dep_list tgt_cell_neigh_dep = get_cell_neigh_dep_list(&tgt_grid);

   // for all src cells
   for (src_index = 0; src_index < num_src_cells; ++src_index) {

      get_grid_cell (src_grid, src_index, &src_grid_cell);

      //check whether the current stack can hold the inital number of tgt cells
      check_array_size (&stack, &curr_stack_size,
                        initial_src_to_tgt_dep.num_deps_per_element[src_index]);
      // add inital results to stack
      top_of_stack = stack;
      {
         unsigned const * initial_src_deps = 
            get_dependencies_of_element(initial_src_to_tgt_dep, src_index);

         for (i = 0; i < initial_src_to_tgt_dep.num_deps_per_element[src_index]; ++i) {

            *top_of_stack = initial_src_deps[i];
            ++top_of_stack;
         }
      }

      // while there are still elements on the stack
      while (top_of_stack != stack) {

         // pop top element of stack
         tgt_index = *(--top_of_stack);

         get_grid_cell (tgt_grid, tgt_index, &tgt_grid_cell);

         // check overlap between src and tgt cell
         // TODO: this check needs to be revisited because it has problems at the
         //       poles and does not take different properties of regular and
         //       unstructured grids into accout
         if (check_overlap_cells(src_grid_cell, tgt_grid_cell)) {

            //check whether the current dependency list can hold another dependency
            check_array_size (&src_tgt_dependencies, &curr_dependency_size,
                              num_total_deps+1);

            // set dependency
            src_tgt_dependencies[num_total_deps++] = tgt_index;
            //increase the count of dependencies for the current source cell
            ++(num_tgt_per_src_cell[src_index]);

            // check size of stack
            // add neighbours to stack
         }
      }
   }

   // compute prescan
   
   src_tgt_dependencies = realloc (src_tgt_dependencies,
      num_total_deps * sizeof (src_tgt_dependencies[0]));

   init_dep_list(src_to_tgt_dep);
   set_dependencies(src_to_tgt_dep, num_src_cells, num_tgt_per_src_cell,
                    src_tgt_dependencies);

   free (stack);
}