#include "grid.h"
#include <stdlib.h>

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
