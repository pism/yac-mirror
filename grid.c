#include "grid.h"
#include "utils.h"
#include <stdlib.h>

void init_grid_cell(struct grid_cell * cell) {

   cell->coordinates_x = NULL;
   cell->coordinates_y = NULL;
   cell->num_corners = 0;
}

void init_grid(struct grid * grid) {

   init_dep_list(&grid->cell_to_neigh);
}

void init_reg2d_grid(struct grid * grid, double * coordinates_x, 
                     double * coordinates_y, unsigned const num_cells[2],
                     unsigned const cyclic[2]) {

   grid->coordinates_x = coordinates_x;
   grid->coordinates_y = coordinates_y;

   grid->type = REG2D;

   grid->type_dep_data.reg2d.num_cells[0] = num_cells[0];
   grid->type_dep_data.reg2d.num_cells[1] = num_cells[1];
   grid->type_dep_data.reg2d.cyclic[0] = cyclic[0];
   grid->type_dep_data.reg2d.cyclic[1] = cyclic[1];

   init_grid(grid);
}

void init_unstruct_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, unsigned num_vertices,
                        struct dep_list cell_to_vertex) {

   grid->coordinates_x = coordinates_x;
   grid->coordinates_y = coordinates_y;

   grid->type = UNSTRUCT;

   grid->type_dep_data.unstruct.cell_to_vertex = cell_to_vertex;
   grid->type_dep_data.unstruct.num_vertices = num_vertices;

   init_grid(grid);
}

void get_grid_cell (struct grid const grid, unsigned cell_index,
                    struct grid_cell * cell) {

   unsigned num_corners;

   // get the number of corners per cell for the current cell index
   switch (grid.type) {
      case REG2D:

         num_corners = 4;
         break;
      case UNSTRUCT:

         num_corners = grid.type_dep_data.unstruct.cell_to_vertex.num_deps_per_element[cell_index];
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

   switch (grid.type) {
      case REG2D:
      {
         unsigned x_index, y_index;

         x_index = cell_index % grid.type_dep_data.reg2d.num_cells[1];
         y_index = cell_index / grid.type_dep_data.reg2d.num_cells[1];

         cell->coordinates_x[0] = grid.coordinates_x[x_index];
         cell->coordinates_x[1] = grid.coordinates_x[x_index+1];
         cell->coordinates_x[2] = grid.coordinates_x[x_index+1];
         cell->coordinates_x[3] = grid.coordinates_x[x_index];

         cell->coordinates_y[0] = grid.coordinates_y[y_index];
         cell->coordinates_y[1] = grid.coordinates_y[y_index];
         cell->coordinates_y[2] = grid.coordinates_y[y_index+1];
         cell->coordinates_y[3] = grid.coordinates_y[y_index+1];
         break;
      }
      case UNSTRUCT:
      {
         unsigned i, * curr_vertex;
         struct dep_list const * cell_to_vertex;

         cell_to_vertex = &(grid.type_dep_data.unstruct.cell_to_vertex);

         // TODO: it needs to be ensured that prescan is always available

         curr_vertex = grid.type_dep_data.unstruct.cell_to_vertex.dependencies +
            grid.type_dep_data.unstruct.cell_to_vertex.prescan[cell_index];

         for (i = 0; i < cell->num_corners; ++i) {

            cell->coordinates_x[i] = grid.coordinates_x[*curr_vertex];
            cell->coordinates_y[i] = grid.coordinates_y[*curr_vertex];
            ++curr_vertex;
         }
         break;
      }
      default:
         break;
   }
}

unsigned get_num_grid_cells (struct grid const grid) {
   switch (grid.type) {
      case REG2D:
         return grid.type_dep_data.reg2d.num_cells[0] * 
                grid.type_dep_data.reg2d.num_cells[1];
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.cell_to_vertex.num_elements;
      default:
         return -1;
   }
}

unsigned get_num_grid_corners (struct grid const grid) {
   switch (grid.type) {
      case REG2D:
         return (grid.type_dep_data.reg2d.num_cells[0]+1) * 
                (grid.type_dep_data.reg2d.num_cells[1]+1);
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.num_vertices;
      default:
         return -1;
   }
}

void generate_cell_neigh_dep (struct grid const grid,
                              struct dep_list * cell_neigh_dep) {

   unsigned total_num_neighs = 0;
   unsigned i;

   cell_neigh_dep->num_elements = get_num_grid_cells(grid);
   cell_neigh_dep->num_deps_per_element = calloc (cell_neigh_dep->num_elements, 
      sizeof (cell_neigh_dep->num_deps_per_element[0]));
   cell_neigh_dep->dependencies = NULL;
   cell_neigh_dep->prescan = malloc (cell_neigh_dep->num_elements *
      sizeof (cell_neigh_dep->prescan[0]));

   // generate num_deps_per_element and prescan
   switch (grid.type) {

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
   switch (grid.type) {

      case UNSTRUCT :

         break;

      case REG2D :

         break;
   }
}

struct const_dep_list get_cell_neigh_dep_list(struct grid const grid) {

   return *((struct const_dep_list *)&grid.cell_to_neigh);
}
