/**
 * @file find_overlapping_cells.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#include "search.h"
#include <stdlib.h>
#include "ensure_array_size.h"

void find_overlapping_cells (struct grid const src_grid, struct grid const tgt_grid,
                             struct dep_list initial_src_to_tgt_dep, 
                             struct dep_list * src_to_tgt_dep) {

   unsigned i;

   unsigned tgt_index, src_index;
   unsigned num_tgt_cells, num_src_cells;
   struct grid_cell tgt_grid_cell, src_grid_cell;
   unsigned num_total_deps;

   unsigned curr_dependency_size;

   unsigned * stack = NULL;
   unsigned num_elements_on_stack;
   unsigned curr_stack_size = 0;
   unsigned const * curr_tgt_neighs;

   unsigned * num_tgt_per_src_cell;
   unsigned * src_tgt_dependencies;

   unsigned * tgts_already_touched;

   struct grid tgt_grid_copy;

   num_tgt_cells = get_num_grid_cells (tgt_grid);
   num_src_cells = get_num_grid_cells (src_grid);

   // allocates memory and initialises it with 0
   num_tgt_per_src_cell = calloc (num_src_cells, sizeof (num_tgt_per_src_cell[0]));
   curr_dependency_size = 0;
   src_tgt_dependencies = NULL;

   tgts_already_touched = calloc (num_tgt_cells, sizeof (tgts_already_touched[0]));

   num_total_deps = 0;

   init_grid_cell (&tgt_grid_cell);
   init_grid_cell (&src_grid_cell);

   copy_grid(tgt_grid, &tgt_grid_copy);
   struct dep_list tgt_cell_neigh_dep = get_cell_neigh_dep_list(&tgt_grid_copy);

   // for all src cells
   for (src_index = 0; src_index < num_src_cells; ++src_index) {

      get_grid_cell (src_grid, src_index, &src_grid_cell);

      //check whether the current stack can hold the initial number of tgt cells
      ENSURE_ARRAY_SIZE(stack, curr_stack_size,
                        initial_src_to_tgt_dep.num_deps_per_element[src_index]);
      // add initial results to stack
      num_elements_on_stack = 0;
      {
         unsigned const * initial_src_deps = 
            get_dependencies_of_element(initial_src_to_tgt_dep, src_index);

         for (i = 0; i < initial_src_to_tgt_dep.num_deps_per_element[src_index]; ++i) {

            if (tgts_already_touched[initial_src_deps[i]] != src_index + 1) {
               stack[num_elements_on_stack++] = initial_src_deps[i];
               tgts_already_touched[initial_src_deps[i]] = src_index + 1;
            }
         }
      }

      // while there are still elements on the stack
      while (num_elements_on_stack > 0) {

         // pop top element of stack
         tgt_index = stack[--num_elements_on_stack];

         get_grid_cell (tgt_grid, tgt_index, &tgt_grid_cell);

         // check overlap between src and tgt cell
         // TODO: this check needs to be revisited because it has problems at the
         //       poles and does not take different properties of regular and
         //       unstructured grids into account
         if (check_overlap_cells(src_grid_cell, tgt_grid_cell)) {

            //check whether the current dependency list can hold another dependency
            ENSURE_ARRAY_SIZE(src_tgt_dependencies, curr_dependency_size,
                              num_total_deps+1);

            // set dependency
            src_tgt_dependencies[num_total_deps++] = tgt_index;
            //increase the count of dependencies for the current source cell
            ++(num_tgt_per_src_cell[src_index]);

            // check size of stack
            ENSURE_ARRAY_SIZE(stack, curr_stack_size, num_elements_on_stack + 
                              tgt_cell_neigh_dep.num_deps_per_element[tgt_index]);
            // add neighbours to stack
            curr_tgt_neighs = get_dependencies_of_element(tgt_cell_neigh_dep, tgt_index);
            for (i = 0; i < tgt_cell_neigh_dep.num_deps_per_element[tgt_index]; ++i) {

               if (tgts_already_touched[curr_tgt_neighs[i]] != src_index + 1) {
                  stack[num_elements_on_stack++] = curr_tgt_neighs[i];
                  tgts_already_touched[curr_tgt_neighs[i]] = src_index + 1;
               }
            }
         } // if (check_overlap_cells(src_grid_cell, tgt_grid_cell))
      } // while (num_elements_on_stack > 0)
   } // for (src_index = 0; src_index < num_src_cells; ++src_index)

   src_tgt_dependencies = realloc (src_tgt_dependencies,
      num_total_deps * sizeof (src_tgt_dependencies[0]));

   init_dep_list(src_to_tgt_dep);
   set_dependencies(src_to_tgt_dep, num_src_cells, num_tgt_per_src_cell,
                    src_tgt_dependencies);

   free_grid(&tgt_grid_copy);
   free_grid_cell(&tgt_grid_cell);
   free_grid_cell(&src_grid_cell);
   free(stack);
   free(tgts_already_touched);
}
