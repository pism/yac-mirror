#include "coupham.h"
#include <stdlib.h>

void check_array_size(unsigned ** array, unsigned * curr_array_size, unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

void find_overlapping_cells (struct grid const src_grid, struct grid const tgt_grid,
                             struct dep_list initial_src_to_tgt_dep, 
                             struct dep_list * src_to_tgt_dep) {

   unsigned const array_inc_size = 1024; // 1 KiB
   unsigned i;

   unsigned tgt_index, src_index;
   unsigned num_tgt_cells, num_src_cells;
   struct grid_cell tgt_grid_cell, src_grid_cell;
   unsigned num_total_deps;

   unsigned curr_dependency_size;

   unsigned * stack = NULL;
   unsigned * top_of_stack;
   unsigned curr_stack_size = 0;

   num_tgt_cells = get_num_grid_cells (tgt_grid);
   num_src_cells = get_num_grid_cells (src_grid);

   // initialise src_to_tgt_dep
   src_to_tgt_dep->num_elements = num_src_cells;
   src_to_tgt_dep->num_deps_per_element = calloc (num_src_cells, 
      sizeof (src_to_tgt_dep->num_deps_per_element[0])); // allocates memory and initialises it with 0
   src_to_tgt_dep->prescan = malloc (num_src_cells *
      sizeof (src_to_tgt_dep->num_deps_per_element[0]));
   curr_dependency_size = array_inc_size / sizeof (src_to_tgt_dep->dependencies[0]);
   src_to_tgt_dep->dependencies = malloc (array_inc_size);
   
   num_total_deps = 0;

   init_grid_cell (&tgt_grid_cell);
   init_grid_cell (&src_grid_cell);

   struct const_dep_list tgt_cell_neigh_dep = get_cell_neigh_dep_list(tgt_grid);

   // for all src cells
   for (src_index = 0; src_index < num_src_cells; ++src_index) {

      get_grid_cell (src_grid, src_index, &src_grid_cell);

      //check whether the current stack can hold the inital number of tgt cells
      check_array_size (&stack, &curr_stack_size, 
                        initial_src_to_tgt_dep.num_deps_per_element[src_index]);
      // add inital results to stack
      top_of_stack = stack;
      for (i = 0; i < initial_src_to_tgt_dep.num_deps_per_element[src_index]; ++i) {
         *top_of_stack = initial_src_to_tgt_dep.dependencies[
                                 initial_src_to_tgt_dep.prescan[src_index]+i];
         ++top_of_stack;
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

            check_array_size (&(src_to_tgt_dep->dependencies), 
                              &num_total_deps, num_total_deps+1);

            src_to_tgt_dep->dependencies[num_total_deps++] = tgt_index;
            ++src_to_tgt_dep->num_deps_per_element[src_index];

            // check size of stack
            // add neighbours to stack
         }
      }
   }

   // compute prescan
   
   src_to_tgt_dep->dependencies = realloc (src_to_tgt_dep->dependencies,
      num_total_deps * sizeof (src_to_tgt_dep->dependencies[0]));

   free (stack);
}