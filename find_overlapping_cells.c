#include "coupham.h"
#include <stdlib.h>

unsigned get_num_grid_cells (void * const grid, enum grid_type type) {
   switch (type) {
      case REG2D:
         return ((struct reg2d_grid *)grid)->num_cells[0] * 
                ((struct reg2d_grid *)grid)->num_cells[1];
      case UNSTRUCT:
         return ((struct unstruct_grid *)grid)->cell_to_vertex.num_elements;
      default:
         return -1;
   }
}

void check_array_size(unsigned ** array, unsigned * curr_array_size, unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

void generate_cell_neigh_dep (void * const grid, enum grid_type type, 
                              struct dep_list * cell_neigh_dep) {

   unsigned total_num_neighs = 0;
   unsigned i;

   cell_neigh_dep->num_elements = get_num_grid_cells(grid, type);
   cell_neigh_dep->num_deps_per_element = calloc (cell_neigh_dep->num_elements, 
      sizeof (cell_neigh_dep->num_deps_per_element[0]));
   cell_neigh_dep->dependencies = NULL;
   cell_neigh_dep->prescan = malloc (cell_neigh_dep->num_elements *
      sizeof (cell_neigh_dep->prescan[0]));

   // generate num_deps_per_element and prescan
   switch (type) {

      case UNSTRUCT :


      case REG2D :

         for (i = 0; i < cell_neigh_dep->num_elements; ++i) {
            cell_neigh_dep->num_deps_per_element[i] = 4;
            cell_neigh_dep->prescan[i] = total_num_neighs;
            total_num_neighs += 4;
         }
         break;
   }

   // set up neighbour dependencies
   switch (type) {

      case UNSTRUCT :

         break;

      case REG2D :

         break;
   }
}

void init_grid_cell(struct grid_cell * cell) {

   cell->coordinates_x = NULL;
   cell->coordinates_y = NULL;
   cell->num_corners = 0;
}

void get_grid_cell (void * const grid, enum grid_type type,
                    unsigned cell_index, struct grid_cell * cell) {

   unsigned num_corners;

   // get the number of corners per cell for the current cell index
   switch (type) {
      case REG2D:

         num_corners = 4;
         break;
      case UNSTRUCT:

         num_corners = ((struct unstruct_grid *)grid)->cell_to_vertex.num_deps_per_element[cell_index];
         break;
      default:
         break;
   }

   // if the memory for the coordintes needs to be reallocated
   if (num_corners != cell->num_corners) {
      cell->coordinates_x = realloc (cell->coordinates_x, num_corners * sizeof(cell->coordinates_x[0]));
      cell->coordinates_y = realloc (cell->coordinates_y, num_corners * sizeof(cell->coordinates_y[0]));
   }

   cell->num_corners = num_corners;

   switch (type) {
      case REG2D:
      {
         unsigned x_index, y_index;

         x_index = cell_index % ((struct reg2d_grid *)grid)->num_cells[1];
         y_index = cell_index / ((struct reg2d_grid *)grid)->num_cells[1];

         cell->coordinates_x[0] = ((struct reg2d_grid *)grid)->coordinates_x[x_index];
         cell->coordinates_x[1] = ((struct reg2d_grid *)grid)->coordinates_x[x_index+1];
         cell->coordinates_x[2] = ((struct reg2d_grid *)grid)->coordinates_x[x_index+1];
         cell->coordinates_x[3] = ((struct reg2d_grid *)grid)->coordinates_x[x_index];

         cell->coordinates_y[0] = ((struct reg2d_grid *)grid)->coordinates_y[y_index];
         cell->coordinates_y[1] = ((struct reg2d_grid *)grid)->coordinates_y[y_index];
         cell->coordinates_y[2] = ((struct reg2d_grid *)grid)->coordinates_y[y_index+1];
         cell->coordinates_y[3] = ((struct reg2d_grid *)grid)->coordinates_y[y_index+1];
         break;
      }
      case UNSTRUCT:
      {
         unsigned i, curr_vertex;

         if (((struct unstruct_grid *)grid)->cell_to_vertex.prescan == NULL)
            generate_prescan(&(((struct unstruct_grid *)grid)->cell_to_vertex));
         
         for (i = 0; i < cell->num_corners; ++i) {

            curr_vertex = ((struct unstruct_grid *)grid)->cell_to_vertex.dependencies[
               ((struct unstruct_grid *)grid)->cell_to_vertex.prescan[cell_index]+ i];

            cell->coordinates_x[i] = ((struct unstruct_grid *)grid)->vertex_coordinates_x[curr_vertex];
            cell->coordinates_y[i] = ((struct unstruct_grid *)grid)->vertex_coordinates_y[curr_vertex];
         }
         break;
      }
      default:
         break;
   }
}

void find_overlapping_cells (void * const src_grid, enum grid_type src_grid_type, 
                             void * const tgt_grid, enum grid_type tgt_grid_type,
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

   struct dep_list tgt_cell_neigh_dep;

   num_tgt_cells = get_num_grid_cells (tgt_grid, tgt_grid_type);
   num_src_cells = get_num_grid_cells (src_grid, src_grid_type);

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

   generate_cell_neigh_dep(tgt_grid, tgt_grid_type, &tgt_cell_neigh_dep);

   // for all src cells
   for (src_index = 0; src_index < num_src_cells; ++src_index) {

      get_grid_cell (src_grid, src_grid_type, src_index, &src_grid_cell);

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

         get_grid_cell (tgt_grid, tgt_grid_type, tgt_index, &tgt_grid_cell);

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