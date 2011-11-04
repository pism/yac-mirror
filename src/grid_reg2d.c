#include <stdlib.h>
#include <math.h>

#include "grid.h"
#include "grid_reg2d.h"
#include "utils.h"
#include "geometry.h"

struct reg2d_grid {
   unsigned num_cells[2];
   unsigned cyclic[2];
};

static unsigned get_num_cell_corners_reg2d(struct grid const grid, unsigned cell_index) {

   return 4;
}

static unsigned const * get_cell_x_coords_reg2d(struct grid const grid,
                                                unsigned cell_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   static unsigned cell_corners[4];
   unsigned x_index, y_index;

   y_index = cell_index / reg2d_grid->num_cells[0];
   x_index = cell_index - y_index * reg2d_grid->num_cells[0];

   cell_corners[0] = x_index;
   
   if (reg2d_grid->cyclic[0] &&
       x_index+1 == reg2d_grid->num_cells[0]) {
       
      cell_corners[1] = 0;
      cell_corners[2] = 0;
   } else {
      cell_corners[1] = x_index + 1;
      cell_corners[2] = x_index + 1;
   }
   cell_corners[3] = x_index;

   return cell_corners;
}

static unsigned const * get_cell_y_coords_reg2d(struct grid const grid,
                                                unsigned cell_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   static unsigned cell_corners[4];
   unsigned y_index;

   y_index = cell_index / reg2d_grid->num_cells[0];

   cell_corners[0] = y_index;
   cell_corners[1] = y_index;
   cell_corners[2] = y_index + 1;
   cell_corners[3] = y_index + 1;

   return cell_corners;
}

static unsigned get_corner_x_coord_reg2d(struct grid const grid, unsigned corner_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   unsigned y_index;

   if (!reg2d_grid->cyclic[0]) {
      y_index = corner_index / (reg2d_grid->num_cells[0] + 1);
      return corner_index - y_index * (reg2d_grid->num_cells[0] + 1);
   } else {
      y_index = corner_index / reg2d_grid->num_cells[0];
      return corner_index - y_index * reg2d_grid->num_cells[0];
   }
}

static unsigned get_corner_y_coord_reg2d(struct grid const grid, unsigned corner_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   if (!reg2d_grid->cyclic[0]) {
      return corner_index / (reg2d_grid->num_cells[0] + 1);
   } else {
      return corner_index / reg2d_grid->num_cells[0];
   }
}

static unsigned get_size_x_coords_reg2d(struct grid const grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   return reg2d_grid->num_cells[0] + ((reg2d_grid->cyclic[0])?0:1); 
}

static unsigned get_size_y_coords_reg2d(struct grid const grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   return reg2d_grid->num_cells[1] + 1;
}

static unsigned get_size_cell_grid_x_coords_reg2d(struct grid const grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   return reg2d_grid->num_cells[0] - ((reg2d_grid->cyclic[0])?1:0); 
}

static unsigned get_size_cell_grid_y_coords_reg2d(struct grid const grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   return reg2d_grid->num_cells[1];
}

static unsigned get_num_grid_cells_reg2d(struct grid const grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   return reg2d_grid->num_cells[0] * reg2d_grid->num_cells[1];
}

static unsigned get_num_grid_corners_reg2d(struct grid const grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   return (reg2d_grid->num_cells[0]+ ((reg2d_grid->cyclic[0])?0:1)) *
          (reg2d_grid->num_cells[1]+1);
}

static unsigned get_num_grid_edges_reg2d(struct grid * grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid->child_data;

   return (reg2d_grid->num_cells[0] + ((reg2d_grid->cyclic[0])?0:1)) *
          reg2d_grid->num_cells[1] + reg2d_grid->num_cells[0] *
          (reg2d_grid->num_cells[1] + 1);
}

static unsigned get_num_corner_edges_reg2d(struct grid * grid, unsigned corner_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid->child_data;

   unsigned num_edges = 4;

   unsigned temp;

   if (!reg2d_grid->cyclic[0]) {

      temp = corner_index / (reg2d_grid->num_cells[0] + 1);
      if (temp == 0 || temp == reg2d_grid->num_cells[1])
         --num_edges;

      temp = corner_index - (reg2d_grid->num_cells[0] + 1) * temp;
      if (temp == 0 || temp == reg2d_grid->num_cells[0])
         --num_edges;
   } else {

      temp = corner_index / reg2d_grid->num_cells[0];
      if (temp == 0 || temp == reg2d_grid->num_cells[1])
         --num_edges;
   }

   return num_edges;
}

static void generate_cell_neigh_dep_reg2d(struct grid * grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid->child_data;

   unsigned total_num_neighs;
   unsigned num_cells;
   unsigned * num_neigh_per_cell;
   unsigned * cell_neigh_dependencies;
   unsigned * curr_cell_neigh_dep;
   unsigned curr_cell_index;

   unsigned i, j, k;

   total_num_neighs = 0;

   num_cells = get_num_grid_cells_reg2d(*grid);
   num_neigh_per_cell = calloc (num_cells, sizeof (num_neigh_per_cell[0]));

   // compute the number of total neighbours
   total_num_neighs = 0;
   // if there are inner cells (which always have 8 neighbours)
   if (reg2d_grid->num_cells[0] > 2 &&
       reg2d_grid->num_cells[1] > 2)
      total_num_neighs = (reg2d_grid->num_cells[0]-2) *
                         (reg2d_grid->num_cells[1]-2) * 8;
   // if the right and left boundary contains cells
   if (reg2d_grid->num_cells[1] > 2) {

      // if this boundary is cyclic
      if (reg2d_grid->cyclic[0])
         total_num_neighs += 2 * 8 * (reg2d_grid->num_cells[1]-2);
      else
         total_num_neighs += 2 * 5 * (reg2d_grid->num_cells[1]-2);
   }
   // if the upper and lower boundary contains cells
   if (reg2d_grid->num_cells[0] > 2) {

      // if this boundary is cyclic
      if (reg2d_grid->cyclic[1])
         total_num_neighs += 2 * 8 * (reg2d_grid->num_cells[0]-2);
      else
         total_num_neighs += 2 * 5 * (reg2d_grid->num_cells[0]-2);
   }
   // add the number of neighbours for the four corners
   total_num_neighs += 4 * 3;
   if (reg2d_grid->cyclic[0]) total_num_neighs += 4 * 2;
   if (reg2d_grid->cyclic[1]) total_num_neighs += 4 * 2;
   if (reg2d_grid->cyclic[0] && reg2d_grid->cyclic[1])
      total_num_neighs += 4 * 1;

   //as an upper estimate we assume that there are 4 neighbours per cell
   cell_neigh_dependencies = malloc (total_num_neighs * sizeof(cell_neigh_dependencies[0]));

   enum position {
      LOW   = 1 << 0,
      LORI  = 1 << 1, // lower right
      RIGHT = 1 << 2,
      UPRI  = 1 << 3, // upper right
      UP    = 1 << 4,
      UPLE  = 1 << 5, // upper left
      LEFT  = 1 << 6, 
      LOLE  = 1 << 7, // lower left
      FULL  = 255
   };

   unsigned valid_neigh, temp_vaid_neigh;
   unsigned neigh_offset[8];

   // set the neighbours
   curr_cell_neigh_dep = cell_neigh_dependencies;
   for (i = 0; i < reg2d_grid->num_cells[1]; ++i) {

      neigh_offset[0] =     - reg2d_grid->num_cells[0];
      neigh_offset[1] =   1 - reg2d_grid->num_cells[0];
      neigh_offset[2] =   1;
      neigh_offset[3] =   1 + reg2d_grid->num_cells[0];
      neigh_offset[4] =       reg2d_grid->num_cells[0];
      neigh_offset[5] = - 1 + reg2d_grid->num_cells[0];
      neigh_offset[6] = - 1;
      neigh_offset[7] = - 1 - reg2d_grid->num_cells[0];

      temp_vaid_neigh = FULL;

      // if the grid is not cyclic in vertical direction
      if (!reg2d_grid->cyclic[1]) {
         // if we are at the lower boundary of the grid
         if (i == 0) temp_vaid_neigh &= ~(LOW + LOLE + LORI); // deactivates the 3 lower neighs
         // if we are at the upper boundary of the grid
         else if (i == reg2d_grid->num_cells[1]-1)
            temp_vaid_neigh &= ~(UP + UPRI + UPLE); // deactivates the 3 upper neighs
      } else {
         // if we are at the lower boundary of the grid
         if (i == 0) {
            neigh_offset[0] += num_cells;
            neigh_offset[1] += num_cells;
            neigh_offset[7] += num_cells;
                // if we are at the upper boundary of the grid
         } else if (i == reg2d_grid->num_cells[0]-1) {
            neigh_offset[1] -= num_cells;
            neigh_offset[2] -= num_cells;
            neigh_offset[3] -= num_cells;
         }
      }

      for (j = 0; j < reg2d_grid->num_cells[0]; ++j) {

         valid_neigh = temp_vaid_neigh;
         // if the grid is not cyclic in horizontal direction
         if (!reg2d_grid->cyclic[0]) {
            // if we are at the left boundary of the grid
            if (j == 0) valid_neigh &= ~(LEFT + LOLE + UPLE); // deactivates the 3 left neighs
            // if we are at the right boundary of the grid
            else if (j == reg2d_grid->num_cells[0]-1)
               valid_neigh &= ~(RIGHT + UPRI + LORI); // deactivates the 3 right neighs
         } else {
            // if we are at the left boundary of the grid
            if (j == 0) {
               neigh_offset[5] += reg2d_grid->num_cells[0];
               neigh_offset[6] += reg2d_grid->num_cells[0];
               neigh_offset[7] += reg2d_grid->num_cells[0];
             // if we are at the right boundary of the grid
            } else if (j == reg2d_grid->num_cells[0]-1) {
               neigh_offset[1] -= reg2d_grid->num_cells[0];
               neigh_offset[2] -= reg2d_grid->num_cells[0];
               neigh_offset[3] -= reg2d_grid->num_cells[0];
            }
         }

         curr_cell_index = j + i * reg2d_grid->num_cells[0];

         // for all neighbours
         for (k = 0; k < 8; ++k) {

            if (valid_neigh & (1 << k)) {

               ++num_neigh_per_cell[curr_cell_index];
               *(curr_cell_neigh_dep++) = curr_cell_index + neigh_offset[k];
            }
         }

         // reset neigh_offset array if necessary
         if (reg2d_grid->cyclic[0]) {
            if (j == 0) {
               neigh_offset[5] -= reg2d_grid->num_cells[0];
               neigh_offset[6] -= reg2d_grid->num_cells[0];
               neigh_offset[7] -= reg2d_grid->num_cells[0];
            } else if (j == reg2d_grid->num_cells[0]-1) {
               neigh_offset[5] += reg2d_grid->num_cells[0];
               neigh_offset[6] += reg2d_grid->num_cells[0];
               neigh_offset[7] += reg2d_grid->num_cells[0];
            }
         }
      }
   }

   set_dependencies (&(grid->cell_to_neigh), num_cells, num_neigh_per_cell,
                     cell_neigh_dependencies);
}

static struct const_dep_list get_cell_neigh_dep_list_reg2d(struct grid * grid) {

   if (grid->cell_to_neigh.num_elements == 0) generate_cell_neigh_dep_reg2d(grid);
   return *((struct const_dep_list *)&grid->cell_to_neigh);
}

static void get_boundary_corners_reg2d(struct grid * grid, unsigned * bnd_corners,
                                       unsigned * num_bnd_corners) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid->child_data;

   unsigned i;

   if (!reg2d_grid->cyclic[0]) {

      *num_bnd_corners = 2 * reg2d_grid->num_cells[0] +
                         2 * reg2d_grid->num_cells[1];

      for (i = 0; i <= reg2d_grid->num_cells[0]; ++i) {

         bnd_corners[2*i]   = i;
         bnd_corners[2*i+1] = i + (reg2d_grid->num_cells[0]+1) *
                              reg2d_grid->num_cells[1];
      }

      for (i = 1; i < reg2d_grid->num_cells[1]; ++i) {

         bnd_corners[2*(i+reg2d_grid->num_cells[0])]   = i * (reg2d_grid->num_cells[0]+1);
         bnd_corners[2*(i+reg2d_grid->num_cells[0])+1] =
            i * (reg2d_grid->num_cells[0]+1) + reg2d_grid->num_cells[0];
      }
   } else {

      *num_bnd_corners = 2 * reg2d_grid->num_cells[0];

      for (i = 0; i < reg2d_grid->num_cells[0]; ++i) {

         bnd_corners[i] = i;
         bnd_corners[reg2d_grid->num_cells[0]+i] =
            i + reg2d_grid->num_cells[0] * reg2d_grid->num_cells[1];
      }
   }
}

static void get_grid_cell_reg2d(struct grid const grid, unsigned cell_index,
                                struct grid_cell * cell) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   unsigned num_corners;

   num_corners = get_num_cell_corners_reg2d(grid, cell_index);

   // if the memory for the coordintes needs to be reallocated
   if (num_corners != cell->num_corners) {
      cell->coordinates_x = realloc (cell->coordinates_x, num_corners * sizeof(cell->coordinates_x[0]));
      cell->coordinates_y = realloc (cell->coordinates_y, num_corners * sizeof(cell->coordinates_y[0]));
      cell->edge_type = realloc (cell->edge_type, num_corners * sizeof(cell->edge_type[0]));
   }

   cell->num_corners = num_corners;

   // set the corners for of the cell
   unsigned const * x_indices, * y_indices;
   unsigned i;

   x_indices = get_cell_x_coords_reg2d(grid, cell_index);
   y_indices = get_cell_y_coords_reg2d(grid, cell_index);

   for (i = 0; i < 4; ++i) {
      cell->coordinates_x[i] = grid.cell_corners_x[x_indices[i]];
      cell->coordinates_y[i] = grid.cell_corners_y[y_indices[i]];
   }


   // set the edge type for the cell
   cell->edge_type[0] = LAT_CIRCLE;
   cell->edge_type[1] = LON_CIRCLE;
   cell->edge_type[2] = LAT_CIRCLE;
   cell->edge_type[3] = LON_CIRCLE;
}

static unsigned const * get_corner_edges_reg2d(struct grid * grid, unsigned corner_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid->child_data;

   static unsigned corners[4];
   unsigned row, column;
   unsigned edge_idx;

   if (!reg2d_grid->cyclic[0]) {

      row = corner_index / (reg2d_grid->num_cells[0] + 1);
      column = corner_index - (reg2d_grid->num_cells[0] + 1) * row;

      edge_idx = 0;

      if (row != 0)
         corners[edge_idx++] = corner_index - reg2d_grid->num_cells[0] - 1;

      if (column != 0)
         corners[edge_idx++] = corner_index - 1;

      if (column != reg2d_grid->num_cells[0])
         corners[edge_idx++] = corner_index + 1;

      if (row != reg2d_grid->num_cells[1])
         corners[edge_idx] = corner_index + reg2d_grid->num_cells[0] + 1;
   } else {

      row = corner_index / reg2d_grid->num_cells[0];
      column = corner_index - reg2d_grid->num_cells[0] * row;

      edge_idx = 0;

      if (row != 0)
         corners[edge_idx++] = corner_index - reg2d_grid->num_cells[0];

      if (column == 0)
         corners[edge_idx++] = corner_index - 1 + reg2d_grid->num_cells[0];
      else
         corners[edge_idx++] = corner_index - 1;

      if (column+1 == reg2d_grid->num_cells[0])
         corners[edge_idx++] = corner_index + 1 - reg2d_grid->num_cells[0];
      else
         corners[edge_idx++] = corner_index + 1;

      if (row != reg2d_grid->num_cells[1])
         corners[edge_idx] = corner_index + reg2d_grid->num_cells[0];
   } // if (!reg2d_grid->cyclic[0])

   return corners;
}

static unsigned const * get_cell_edge_indices_reg2d(struct grid * grid,
                                                    unsigned cell_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid->child_data;

   static unsigned edges[4];
   unsigned row, column;

   if (!reg2d_grid->cyclic[0]) {

      row = cell_index / reg2d_grid->num_cells[0];
      column = cell_index - reg2d_grid->num_cells[0] * row;

      edges[0] = (2 * reg2d_grid->num_cells[0] + 1) * row + 2 * column;
      if (column+1 == reg2d_grid->num_cells[0])
         edges[1] = edges[0] + 2;
      else
         edges[1] = edges[0] + 3;
      if (row+1 == reg2d_grid->num_cells[1])
         edges[2] = (2 * reg2d_grid->num_cells[0] + 1) * (row + 1) + column;
      else
         edges[2] = edges[0] + 2 * reg2d_grid->num_cells[0] + 1;
      edges[3] = edges[0] + 1;
   } else {

      row = cell_index / reg2d_grid->num_cells[0];
      column = cell_index - reg2d_grid->num_cells[0] * row;

      // left edge
      if (column+1 == reg2d_grid->num_cells[0])
         edges[0] = 1 + 2 * reg2d_grid->num_cells[0] * row + 2 * column;
      else
         edges[0] = 2 + 2 * reg2d_grid->num_cells[0] * row + 2 * column;

      // lower edge
      if (column+1 == reg2d_grid->num_cells[0])
         edges[1] = 1 + 2 * reg2d_grid->num_cells[0] * row;
      else if (column == 0)
         edges[1] = edges[0] - 2;
      else
         edges[1] = edges[0] - 1;

      // right edge
      if (column+1 == reg2d_grid->num_cells[0])
         edges[2] = 2 + 2 * reg2d_grid->num_cells[0] * row;
      else if (column+2 == reg2d_grid->num_cells[0])
         edges[2] = edges[0] + 1;
      else
         edges[2] = edges[0] + 2;

      // upper edge
      if (row+1 == reg2d_grid->num_cells[1]) {
         if (column == 0 || column+1 == reg2d_grid->num_cells[0])
            edges[3] = edges[1] + 2 * reg2d_grid->num_cells[0];
         else
            edges[3] = 2 * reg2d_grid->num_cells[0] * reg2d_grid->num_cells[1] +
                       1 + column;
      } else
         edges[3] = edges[1] + 2 * reg2d_grid->num_cells[0];

   } // if (!reg2d_grid->cyclic[0])

   return edges;
}

static enum edge_type get_edge_type_reg2d(struct grid const grid, unsigned edge_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   if (!reg2d_grid->cyclic[0]) {

      unsigned row_index;

      row_index = edge_index / (2*reg2d_grid->num_cells[0]+1);

      if (row_index == reg2d_grid->num_cells[1])
         return LAT_CIRCLE;

      unsigned temp;

      temp = edge_index - row_index * (2*reg2d_grid->num_cells[0]+1);

      if (temp == 2*reg2d_grid->num_cells[0])
         return LON_CIRCLE;

      return (temp&1)?LON_CIRCLE:LAT_CIRCLE;

   } else {

      unsigned row_index;

      row_index = edge_index / (2*reg2d_grid->num_cells[0]);

      if (row_index == reg2d_grid->num_cells[1])
         return LAT_CIRCLE;

      unsigned temp;

      temp = edge_index - row_index * 2*reg2d_grid->num_cells[0];

      if (temp == 0)
         return LAT_CIRCLE;

      if (temp == 2*reg2d_grid->num_cells[0] - 1)
         return LON_CIRCLE;

      return (edge_index&1)?LAT_CIRCLE:LON_CIRCLE;
   }
}

static unsigned const * get_cell_corner_indices_reg2d(struct grid const grid,
                                                      unsigned cell_index) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid.child_data;

   static unsigned cell_corners[4];
   unsigned x_index, y_index;

   y_index = cell_index / reg2d_grid->num_cells[0];
   x_index = cell_index - y_index * reg2d_grid->num_cells[0];

   if (!reg2d_grid->cyclic[0]) {

      cell_corners[0] =  y_index      * (reg2d_grid->num_cells[0] + 1) + x_index;
      cell_corners[1] =  y_index      * (reg2d_grid->num_cells[0] + 1) + x_index + 1;
      cell_corners[2] = (y_index + 1) * (reg2d_grid->num_cells[0] + 1) + x_index + 1;
      cell_corners[3] = (y_index + 1) * (reg2d_grid->num_cells[0] + 1) + x_index;
   } else {

      cell_corners[0] =  y_index      * reg2d_grid->num_cells[0] + x_index;
      if (x_index + 1 != reg2d_grid->num_cells[0]) {
         cell_corners[1] =  y_index      * reg2d_grid->num_cells[0] + x_index + 1;
         cell_corners[2] = (y_index + 1) * reg2d_grid->num_cells[0] + x_index + 1;
      } else {
         cell_corners[1] =  y_index      * reg2d_grid->num_cells[0];
         cell_corners[2] = (y_index + 1) * reg2d_grid->num_cells[0];
      }
      cell_corners[3] = (y_index + 1) * reg2d_grid->num_cells[0] + x_index;
   }

   return cell_corners;
}

static void get_2d_grid_extent_reg2d(struct grid * grid, double (* extent)[2]) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid->child_data;

   unsigned i;

   double const tol = 1e-12;

   //--------------------------------
   // compute the extent of the grid
   //--------------------------------

   if (get_num_grid_corners_reg2d(*grid) == 0) return;
   if (extent == NULL) return;

   extent[1][0] = extent[1][1] = grid->cell_corners_y[0];

   for (i = 1; i < get_size_y_coords(*grid); ++i) {

      if (extent[1][0] > grid->cell_corners_y[i]) extent[1][0] = grid->cell_corners_y[i];
      if (extent[1][1] < grid->cell_corners_y[i]) extent[1][1] = grid->cell_corners_y[i];
   }

   if (reg2d_grid->cyclic[0]) {

      extent[0][0] = 0;
      extent[0][1] = 360;
   } else {

      unsigned num_edges;

      num_edges = get_num_grid_edges_reg2d(grid);

      unsigned * checked_corners;
      unsigned num_checked_corners;

      num_checked_corners = 0;
      checked_corners = calloc(get_num_grid_corners_reg2d(*grid), sizeof (checked_corners[0]));

      unsigned * corner_stack;
      unsigned corner_stack_size;
      
      corner_stack_size = 0;
      corner_stack = malloc(get_num_grid_corners(*grid) * sizeof(corner_stack[0]));

      corner_stack[corner_stack_size++] = 0;
      extent[0][0] = extent[0][1] = grid->cell_corners_x[get_corner_x_coord(*grid, 0)];

      unsigned curr_corner;
      unsigned const * curr_neigh_corners;
      unsigned curr_num_neigh_corners;

      while (corner_stack_size > 0) {

         curr_corner = corner_stack[--corner_stack_size];
         curr_num_neigh_corners = get_num_corner_edges_reg2d(grid, curr_corner);
         curr_neigh_corners = get_corner_edges_reg2d(grid, curr_corner);

         double edge_angle;
         double edge_x_coord[2];

         edge_x_coord[0] =grid->cell_corners_x[get_corner_x_coord(*grid, curr_corner)];

         for (i = 0; i < curr_num_neigh_corners; ++i) {

            // process every edge only once
            if (curr_corner > curr_neigh_corners[i]) continue;
            else if (!checked_corners[curr_neigh_corners[i]]) {
               corner_stack[corner_stack_size++] = curr_neigh_corners[i];
               checked_corners[curr_neigh_corners[i]] = 1 == 1;
            }

            edge_x_coord[1] = grid->cell_corners_x[get_corner_x_coord_reg2d(*grid, curr_neigh_corners[i])];
            edge_angle = fabs(get_angle_deg(edge_x_coord[0], edge_x_coord[1]));

            // if the current edge crosses the up boundary of the current extent
            if (fabs(get_angle_deg(edge_x_coord[0], extent[0][1])) <= edge_angle + tol &&
                fabs(get_angle_deg(edge_x_coord[1], extent[0][1])) <= edge_angle + tol &&
                get_angle_deg(extent[0][1], edge_x_coord[1]) <= 0)
               extent[0][1] = edge_x_coord[1];

            // if the current edge crosses the up boundary of the current extent
            if (fabs(get_angle_deg(edge_x_coord[0], extent[0][0])) <= edge_angle + tol &&
                fabs(get_angle_deg(edge_x_coord[1], extent[0][0])) <= edge_angle + tol &&
                get_angle_deg(extent[0][0], edge_x_coord[1]) >= 0)
               extent[0][0] = edge_x_coord[1];

            // if we already have 360 degree
            if (get_angle_deg(extent[0][1], extent[0][0]) <= tol) {
               extent[0][0] = 0;
               extent[0][1] = 360;
               corner_stack_size = 0;
               break;
            }
         }
      }

      free(corner_stack);
      free(checked_corners);
   }

   //----------------------
   // check for pole cells
   //----------------------

   struct grid_cell cell;

   init_grid_cell(&cell);

   // test whether the grid data includes the pole
   for (i = 0; i < get_num_grid_cells_reg2d(*grid); ++i) {
        
      // get the current cell
      get_grid_cell_reg2d(*grid, i, &cell);

      // check the cell
      if (cell_covers_pole(cell.num_corners, cell.coordinates_x, cell.coordinates_y)) {

         if (cell.coordinates_y[0] > 0)
            extent[1][1] = 90.0;
         else
            extent[1][0] = -90.0;
      }
   } // i

   free_grid_cell(&cell);
}

static void generate_cell_grid_reg2d(struct grid * grid, double * coordinates_x, 
                                     double * coordinates_y, struct grid * cell_grid) {

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = grid->child_data;

   unsigned num_cells[2] = {reg2d_grid->num_cells[0]-1,
                            reg2d_grid->num_cells[1]-1};

   if (reg2d_grid->cyclic[0])
      num_cells[0]++;

   init_reg2d_grid(cell_grid, coordinates_x, coordinates_y, num_cells,
                   reg2d_grid->cyclic);
}

static void copy_grid_reg2d(struct grid const source, struct grid * target) {

   struct reg2d_grid * tgt_reg2d_grid, * src_reg2d_grid;

   tgt_reg2d_grid = malloc(1 * sizeof(*tgt_reg2d_grid));

   target->child_data = tgt_reg2d_grid;

   src_reg2d_grid = source.child_data;

   *tgt_reg2d_grid = *src_reg2d_grid;
}

static void free_grid_reg2d(struct grid * grid) {

   free(grid->child_data);
   free(grid->child_callback);
}

void set_child_callback(struct child_grid_data * child) {

   child->copy_grid                   = copy_grid_reg2d;
   child->get_2d_grid_extent          = get_2d_grid_extent_reg2d;
   child->get_grid_cell               = get_grid_cell_reg2d;
   child->get_size_x_coords           = get_size_x_coords_reg2d;
   child->get_size_y_coords           = get_size_y_coords_reg2d;
   child->get_size_cell_grid_x_coords = get_size_cell_grid_x_coords_reg2d;
   child->get_size_cell_grid_y_coords = get_size_cell_grid_y_coords_reg2d;
   child->get_num_grid_cells          = get_num_grid_cells_reg2d;
   child->get_num_grid_corners        = get_num_grid_corners_reg2d;
   child->get_num_cell_corners        = get_num_cell_corners_reg2d;
   child->get_num_grid_edges          = get_num_grid_edges_reg2d;
   child->get_num_corner_edges        = get_num_corner_edges_reg2d;
   child->get_corner_edges            = get_corner_edges_reg2d;
   child->get_cell_edge_indices       = get_cell_edge_indices_reg2d;
   child->get_edge_type               = get_edge_type_reg2d;
   child->get_cell_corner_indices     = get_cell_corner_indices_reg2d;
   child->get_cell_x_coords           = get_cell_x_coords_reg2d;
   child->get_cell_y_coords           = get_cell_y_coords_reg2d;
   child->get_corner_x_coord          = get_corner_x_coord_reg2d;
   child->get_corner_y_coord          = get_corner_y_coord_reg2d;
   child->get_cell_neigh_dep_list     = get_cell_neigh_dep_list_reg2d;
   child->get_boundary_corners        = get_boundary_corners_reg2d;
   child->generate_cell_grid          = generate_cell_grid_reg2d;
   child->generate_subgrid            = NULL; // not implemented
   child->pack_grid                   = NULL; // not implemented
   child->unpack_grid                 = NULL; // not implemented
   child->free_grid                   = free_grid_reg2d;
}

void init_reg2d_grid(struct grid * grid, double * coordinates_x, 
                     double * coordinates_y, unsigned const num_cells[2],
                     unsigned const cyclic[2]) {

   init_grid(grid);

   grid->child_callback = malloc(1 * sizeof(struct child_grid_data));

   set_child_callback(grid->child_callback);

   grid->cell_corners_x = coordinates_x;
   grid->cell_corners_y = coordinates_y;

   grid->status = DECLARED;

   struct reg2d_grid * reg2d_grid;

   reg2d_grid = malloc(1 * sizeof(*reg2d_grid)); 

   grid->child_data = reg2d_grid;

   reg2d_grid->num_cells[0] = num_cells[0];
   reg2d_grid->num_cells[1] = num_cells[1];
   reg2d_grid->cyclic[0] = cyclic[0];
   reg2d_grid->cyclic[1] = cyclic[1];
}
