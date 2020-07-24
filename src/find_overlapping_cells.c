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
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdlib.h>
#include "search.h"
#include "ensure_array_size.h"
#include "utils.h"

void yac_find_overlapping_cells_s (struct grid_cell src_cell,
                                   struct bounding_circle src_bnd_circle,
                                   struct grid * tgt_grid,
                                   unsigned const * initial_dep,
                                   unsigned num_initial_deps, size_t ** deps,
                                   size_t * deps_size, size_t * num_deps,
                                   unsigned src_index,
                                   unsigned * tgts_already_touched,
                                   unsigned ** stack, unsigned * stack_size) {

   struct bounding_circle tgt_bnd_circle;

   struct grid_cell tgt_grid_cell;

   unsigned num_elements_on_stack;

   // allocates memory and initialises it with 0
   *num_deps = 0;

   yac_init_grid_cell (&tgt_grid_cell);

   struct dep_list * tgt_cell_neigh_dep = yac_get_cell_neigh_dep_list(tgt_grid);

   //check whether the current stack can hold the initial number of tgt cells
   ENSURE_ARRAY_SIZE(*stack, *stack_size, num_initial_deps);
   // add initial results to stack
   num_elements_on_stack = 0;
   for (unsigned i = 0; i < num_initial_deps; ++i) {

      if (tgts_already_touched[initial_dep[i]] != src_index + 1) {
         (*stack)[num_elements_on_stack++] = initial_dep[i];
         tgts_already_touched[initial_dep[i]] = src_index + 1;
      }
   }

   // while there are still elements on the stack
   while (num_elements_on_stack > 0) {

      // pop top element of stack
      unsigned tgt_index = (*stack)[--num_elements_on_stack];

      yac_get_grid_cell2 (tgt_grid, tgt_index, &tgt_grid_cell, &tgt_bnd_circle);

      // check overlap between src and tgt cell
      // TODO: this check needs to be revisited because it has problems at the
      //       poles and does not take different properties of regular and
      //       unstructured grids into account
      if (yac_check_overlap_cells2(src_cell, src_bnd_circle,
                                   tgt_grid_cell, tgt_bnd_circle)) {

         //check whether the current dependency list can hold another dependency
         ENSURE_ARRAY_SIZE(*deps, *deps_size, *num_deps+1);

         // set dependency
         (*deps)[*num_deps] = (size_t)tgt_index;
         ++*num_deps;

         // add neighbours to stack
         unsigned const * curr_tgt_neighs =
            yac_get_dependencies_of_element(
               tgt_cell_neigh_dep, (size_t)tgt_index);
         size_t curr_num_tgt_neighs =
            yac_get_num_dependencies_of_element(
               tgt_cell_neigh_dep, (size_t)tgt_index);

         // check size of stack
         ENSURE_ARRAY_SIZE(
            *stack, *stack_size, num_elements_on_stack +  curr_num_tgt_neighs);

         for (size_t i = 0; i < curr_num_tgt_neighs; ++i) {

            if (tgts_already_touched[curr_tgt_neighs[i]] != src_index + 1) {
               (*stack)[num_elements_on_stack++] = curr_tgt_neighs[i];
               tgts_already_touched[curr_tgt_neighs[i]] = src_index + 1;
            }
         }
      } // if (check_overlap_cells(src_grid_cell, tgt_grid_cell))
   } // while (num_elements_on_stack > 0)

   *deps = xrealloc (*deps, *num_deps * sizeof (**deps));
   *deps_size = *num_deps;

   yac_free_grid_cell(&tgt_grid_cell);
}

struct dep_list * yac_find_overlapping_cells(
   struct grid * src_grid, struct grid * tgt_grid,
   struct dep_list * initial_src_to_tgt_dep) {

   unsigned num_tgt_cells;
   struct grid_cell src_grid_cell;
   unsigned num_total_deps;

   unsigned * stack = NULL;
   unsigned stack_size = 0;

   size_t * curr_src_tgt_dependencies = NULL;
   size_t curr_src_tgt_dependencies_size = 0;

   unsigned * src_tgt_dependencies = NULL;
   unsigned curr_dependency_size = 0;

   unsigned * tgts_already_touched;

   num_tgt_cells = yac_get_num_grid_cells (tgt_grid);
   size_t num_src_cells = (size_t)yac_get_num_grid_cells (src_grid);

   // allocates memory and initialises it with 0
   size_t * num_tgt_per_src_cell =
      xcalloc(num_src_cells, sizeof (*num_tgt_per_src_cell));

   tgts_already_touched = xcalloc (num_tgt_cells, sizeof (tgts_already_touched[0]));

   num_total_deps = 0;

   yac_init_grid_cell (&src_grid_cell);

   // for all src cells
   for (size_t src_index = 0; src_index < num_src_cells; ++src_index) {

      struct bounding_circle src_bnd_circle;
      yac_get_grid_cell2(
        src_grid, (unsigned)src_index, &src_grid_cell, &src_bnd_circle);
      size_t num_tgt_per_src_cell_ = 0;

      unsigned const * curr_src_to_tgt_dep =
         yac_get_dependencies_of_element(initial_src_to_tgt_dep, src_index);
      size_t curr_num_src_to_tgt_dep =
         yac_get_num_dependencies_of_element(initial_src_to_tgt_dep, src_index);

      // search for overlapping cells
      yac_find_overlapping_cells_s(src_grid_cell, src_bnd_circle, tgt_grid,
         curr_src_to_tgt_dep, (unsigned)curr_num_src_to_tgt_dep,
         &curr_src_tgt_dependencies, &curr_src_tgt_dependencies_size,
         &num_tgt_per_src_cell_, (unsigned)src_index, tgts_already_touched,
         &stack, &stack_size);
      num_tgt_per_src_cell[src_index] = num_tgt_per_src_cell_;

      //check whether the current dependency list can hold the dependencies of
      // the current source cell
      ENSURE_ARRAY_SIZE(src_tgt_dependencies, curr_dependency_size,
                        num_total_deps + num_tgt_per_src_cell[src_index]);

      for (size_t i = 0; i < num_tgt_per_src_cell[src_index]; ++i)
         src_tgt_dependencies[num_total_deps++] =
            (unsigned)(curr_src_tgt_dependencies[i]);

   } // for (src_index = 0; src_index < num_src_cells; ++src_index)

   src_tgt_dependencies =
     xrealloc (src_tgt_dependencies, num_total_deps * 
               sizeof (src_tgt_dependencies[0]));

   struct dep_list * src_to_tgt_dep =
      yac_dep_list_new(
         num_src_cells, num_tgt_per_src_cell, src_tgt_dependencies);

   yac_free_grid_cell(&src_grid_cell);
   free(curr_src_tgt_dependencies);
   free(stack);
   free(tgts_already_touched);

   return src_to_tgt_dep;
}

