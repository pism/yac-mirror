#include "coupham.h"
#include <stdlib.h>

unsigned get_num_tgt_cells (void * const grid, enum grid_type type) {
   switch (type) {
      case REG2D:
         return ((struct reg2d_grid *)grid)->num_cells[0] * 
                ((struct reg2d_grid *)grid)->num_cells[1];
      case UNSTRUCT:
         return ((struct unstruct_grid *)grid)->num_cells;
      default:
         return -1;
   }
}

void init_grid_cell(struct grid_cell * cell) {

   cell->coordintes_x = NULL;
   cell->coordintes_y = NULL;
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

         num_corners = ((struct unstruct_grid *)grid)->num_corners_per_cell;
         break;
      default:
         break;
   }

   // if the memory for the coordintes needs to be reallocated
   if (num_corners != cell->num_corners) {
      cell->coordintes_x = realloc (cell->coordintes_x, num_corners * sizeof(cell->coordintes_x[0]));
      cell->coordintes_y = realloc (cell->coordintes_y, num_corners * sizeof(cell->coordintes_y[0]));
   }

   cell->num_corners = num_corners;

   switch (type) {
      case REG2D:
      {
         unsigned x_index, y_index;

         x_index = cell_index % ((struct reg2d_grid *)grid)->num_cells[1];
         y_index = cell_index / ((struct reg2d_grid *)grid)->num_cells[1];

         cell->coordintes_x[0] = ((struct reg2d_grid *)grid)->coordintes_x[x_index];
         cell->coordintes_x[1] = ((struct reg2d_grid *)grid)->coordintes_x[x_index+1];
         cell->coordintes_x[2] = ((struct reg2d_grid *)grid)->coordintes_x[x_index+1];
         cell->coordintes_x[3] = ((struct reg2d_grid *)grid)->coordintes_x[x_index];

         cell->coordintes_y[0] = ((struct reg2d_grid *)grid)->coordintes_y[y_index];
         cell->coordintes_y[1] = ((struct reg2d_grid *)grid)->coordintes_y[y_index];
         cell->coordintes_y[2] = ((struct reg2d_grid *)grid)->coordintes_y[y_index+1];
         cell->coordintes_y[3] = ((struct reg2d_grid *)grid)->coordintes_y[y_index+1];
         break;
      }
      case UNSTRUCT:
      {
         unsigned i, curr_vertex;

         for (i = 0; i < cell->num_corners; ++i) {

            curr_vertex = ((struct unstruct_grid *)grid)->cell_vertices[cell_index * cell->num_corners + i];

            cell->coordintes_x[i] = ((struct unstruct_grid *)grid)->vertex_coordintes_x[curr_vertex];
            cell->coordintes_y[i] = ((struct unstruct_grid *)grid)->vertex_coordintes_y[curr_vertex];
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

   unsigned tgt_index;
   struct grid_cell tgt_grid_cell, src_grid_cell;

   init_grid_cell (&tgt_grid_cell);
   init_grid_cell (&src_grid_cell);

   for (tgt_index = 0; tgt_index < get_num_tgt_cells(tgt_grid, tgt_grid_type); 
        ++tgt_index) {

      get_grid_cell (tgt_grid, tgt_grid_type, tgt_index, &tgt_grid_cell);
   }
}