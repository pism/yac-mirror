#include <stdlib.h>
#include <string.h>

#include "grid.h"
#include "utils.h"
#include "math.h"
#include "geometry.h"

void init_grid_cell(struct grid_cell * cell) {

   cell->coordinates_x = NULL;
   cell->coordinates_y = NULL;
   cell->edge_type = NULL;
   cell->num_corners = 0;
}

void copy_grid(struct grid const source, struct grid * target) {

   *target = source;

   copy_dep_list(*((struct const_dep_list*)&(source.cell_to_neigh)),
                 &(target->cell_to_neigh));

   switch (source.type) {

      case UNSTRUCT:
         copy_dep_list(*((struct const_dep_list*)&(source.type_dep_data.unstruct.corner_to_corner)),
                       &(target->type_dep_data.unstruct.corner_to_corner));
         copy_dep_list(*((struct const_dep_list*)&(source.type_dep_data.unstruct.inv_corner_to_corner)),
                       &(target->type_dep_data.unstruct.inv_corner_to_corner));

      case CURVE2D:
      case REG2D:
      case UNDEFINED:
      case PACKED_CELLS:
         break;
   };
}

void free_grid_cell(struct grid_cell * cell) {

   if (cell->coordinates_x != NULL) free(cell->coordinates_x);
   if (cell->coordinates_y != NULL) free(cell->coordinates_y);
   if (cell->edge_type != NULL) free(cell->edge_type);

   init_grid_cell(cell);
}

void init_grid(struct grid * grid) {

   init_dep_list(&grid->cell_to_neigh);
}

void init_undef_grid(struct grid * grid) {

   init_dep_list(&(grid->cell_to_neigh));

   grid->type         = UNDEFINED;
   grid->status       = UNDECLARED;

   grid->cell_corners_x = NULL;
   grid->cell_corners_y = NULL;

   init_grid(grid);
}

void init_reg2d_grid(struct grid * grid, double * coordinates_x, 
                     double * coordinates_y, unsigned const num_cells[2],
                     unsigned const cyclic[2]) {

   grid->cell_corners_x = coordinates_x;
   grid->cell_corners_y = coordinates_y;

   grid->type = REG2D;
   grid->status = DECLARED;

   grid->type_dep_data.reg2d.num_cells[0] = num_cells[0];
   grid->type_dep_data.reg2d.num_cells[1] = num_cells[1];
   grid->type_dep_data.reg2d.cyclic[0] = cyclic[0];
   grid->type_dep_data.reg2d.cyclic[1] = cyclic[1];

   init_grid(grid);
}

void init_unstruct_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, unsigned num_vertices,
                        struct dep_list cell_to_vertex) {

   grid->cell_corners_x = coordinates_x;
   grid->cell_corners_y = coordinates_y;

   grid->type = UNSTRUCT;
   grid->status = DECLARED;

   grid->type_dep_data.unstruct.cell_to_vertex = cell_to_vertex;
   grid->type_dep_data.unstruct.num_vertices = num_vertices;

   init_dep_list(&(grid->type_dep_data.unstruct.corner_to_corner));
   init_dep_list(&(grid->type_dep_data.unstruct.inv_corner_to_corner));

   grid->type_dep_data.unstruct.cell_to_vertex_by_user = 1 == 1;

   init_grid(grid);
}

void init_curve2d_grid(struct grid * grid, double * coordinates_x, 
                       double * coordinates_y, unsigned const num_cells[2],
                       unsigned const cyclic[2]) {

   grid->cell_corners_x = coordinates_x;
   grid->cell_corners_y = coordinates_y;

   grid->type = CURVE2D;
   grid->status = DECLARED;

   grid->type_dep_data.reg2d.num_cells[0] = num_cells[0];
   grid->type_dep_data.reg2d.num_cells[1] = num_cells[1];
   grid->type_dep_data.reg2d.cyclic[0] = cyclic[0];
   grid->type_dep_data.reg2d.cyclic[1] = cyclic[1];

   init_grid(grid);
}

void init_packed_cell_grid(struct grid * grid, double * dble_buf,
                           unsigned * uint_buf, unsigned num_cells) {

   grid->type = PACKED_CELLS;
   grid->status = DECLARED;

   grid->type_dep_data.packed.prescan = malloc(num_cells * sizeof(grid->type_dep_data.packed.prescan[0]));
   grid->type_dep_data.packed.num_cell_corners = malloc(num_cells * sizeof(grid->type_dep_data.packed.num_cell_corners[0]));
   grid->type_dep_data.packed.num_cells = num_cells;

   unsigned i, j, num_corners, * curr_num_corners;

   num_corners = 0;

   grid->type_dep_data.packed.prescan[0] = 0;
   curr_num_corners = uint_buf;

   for (i = 1; i < num_cells; ++i) {

      grid->type_dep_data.packed.num_cell_corners[i-1] = *curr_num_corners;
      grid->type_dep_data.packed.prescan[i] =
         grid->type_dep_data.packed.prescan[i-1] + *curr_num_corners;

      curr_num_corners += *curr_num_corners + 1;
   }

   grid->type_dep_data.packed.num_cell_corners[num_cells-1] = *curr_num_corners;

   unsigned total_num_corners;

   total_num_corners = grid->type_dep_data.packed.prescan[num_cells-1] +
                       *curr_num_corners;

   grid->type_dep_data.packed.edge_type = malloc(total_num_corners * sizeof(grid->type_dep_data.packed.edge_type[0]));
   grid->cell_corners_x = malloc(total_num_corners * sizeof(grid->cell_corners_x[0]));
   grid->cell_corners_y = malloc(total_num_corners * sizeof(grid->cell_corners_y[0]));

   enum edge_type * curr_edge_type;
   double * curr_cell_corners_x;
   double * curr_cell_corners_y;
   double * curr_dble_buf;

   curr_num_corners = uint_buf;
   curr_edge_type = grid->type_dep_data.packed.edge_type;
   curr_cell_corners_x = grid->cell_corners_x;
   curr_cell_corners_y = grid->cell_corners_y;
   curr_dble_buf = dble_buf;

   for (i = 0; i < num_cells; ++i) {

      for (j = 0; j < *curr_num_corners; ++j) {

         curr_edge_type[j] = curr_num_corners[j+1];
         curr_cell_corners_x[j] = curr_dble_buf[j];
         curr_cell_corners_y[j] = curr_dble_buf[j+*curr_num_corners];
      }

      curr_edge_type += grid->type_dep_data.packed.num_cell_corners[i];
      curr_cell_corners_x += grid->type_dep_data.packed.num_cell_corners[i];
      curr_cell_corners_y += grid->type_dep_data.packed.num_cell_corners[i];
      curr_num_corners += grid->type_dep_data.packed.num_cell_corners[i] + 1;
      curr_dble_buf += 2*grid->type_dep_data.packed.num_cell_corners[i];
   }

   init_grid(grid);
}

void get_grid_cell (struct grid const grid, unsigned cell_index,
                    struct grid_cell * cell) {

   unsigned num_corners;

   double const tol = 1e-12;

   num_corners = get_num_cell_corners(grid, cell_index);

   // if the memory for the coordintes needs to be reallocated
   if (num_corners != cell->num_corners) {
      cell->coordinates_x = realloc (cell->coordinates_x, num_corners * sizeof(cell->coordinates_x[0]));
      cell->coordinates_y = realloc (cell->coordinates_y, num_corners * sizeof(cell->coordinates_y[0]));
      cell->edge_type = realloc (cell->edge_type, num_corners * sizeof(cell->edge_type[0]));
   }

   cell->num_corners = num_corners;

   // set the corners for of the cell
   switch (grid.type) {
      case REG2D:
      case CURVE2D:
      {
         unsigned const * x_indices, * y_indices;
         unsigned i;

         x_indices = get_cell_x_coords(grid, cell_index);
         y_indices = get_cell_y_coords(grid, cell_index);

         for (i = 0; i < 4; ++i) {
            cell->coordinates_x[i] = grid.cell_corners_x[x_indices[i]];
            cell->coordinates_y[i] = grid.cell_corners_y[y_indices[i]];
         }
         break;
      }
      case UNSTRUCT:
      {
         unsigned i;
         unsigned const * curr_vertex;

         curr_vertex = get_dependencies_of_element (
            *(struct const_dep_list*)&(grid.type_dep_data.unstruct.cell_to_vertex),
            cell_index);

         for (i = 0; i < cell->num_corners; ++i) {

            cell->coordinates_x[i] = grid.cell_corners_x[curr_vertex[i]];
            cell->coordinates_y[i] = grid.cell_corners_y[curr_vertex[i]];
         }
         break;
      }
      case PACKED_CELLS:
      {
         unsigned i;

         for (i = 0; i < num_corners; ++i) {

            cell->coordinates_x[i] =
               grid.cell_corners_x[grid.type_dep_data.packed.prescan[cell_index]+i];
            cell->coordinates_y[i] =
               grid.cell_corners_y[grid.type_dep_data.packed.prescan[cell_index]+i];
         }
         break;
      }
      default:
         break;
   }

   // set the edge type for the cell
   switch (grid.type) {
      case REG2D:
      {

         cell->edge_type[0] = LAT_CIRCLE;
         cell->edge_type[1] = LON_CIRCLE;
         cell->edge_type[2] = LAT_CIRCLE;
         cell->edge_type[3] = LON_CIRCLE;
         break;
      }
      case UNSTRUCT:
      case CURVE2D:
      {
         unsigned i;

         for (i = 0; i < cell->num_corners-1; ++i)
            if (fabs(get_angle_deg(cell->coordinates_x[i], cell->coordinates_x[i+1])) < tol)
               cell->edge_type[i] = LON_CIRCLE;
            else
               cell->edge_type[i] = GREAT_CIRCLE;

         if (fabs(get_angle_deg(cell->coordinates_x[i], cell->coordinates_x[0])) < tol)
            cell->edge_type[i] = LON_CIRCLE;
         else
            cell->edge_type[i] = GREAT_CIRCLE;
         break;
      }
      case PACKED_CELLS:
      {
         unsigned i;

         for (i = 0; i < num_corners; ++i) {

            cell->edge_type[i] =
               grid.type_dep_data.packed.edge_type[grid.type_dep_data.packed.prescan[cell_index]+i];
         }
         break;
      }
      default:
         break;
   }
}

void get_2d_grid_extent(struct grid * grid, double (* extent)[2]) {

   unsigned i;

   double const tol = 1e-12;

   //--------------------------------
   // compute the extent of the grid
   //--------------------------------

   if (get_num_grid_corners(*grid) == 0) return;
   if (extent == NULL) return;

   extent[1][0] = extent[1][1] = grid->cell_corners_y[0];

   for (i = 1; i < get_size_y_coords(*grid); ++i) {

      if (extent[1][0] > grid->cell_corners_y[i]) extent[1][0] = grid->cell_corners_y[i];
      if (extent[1][1] < grid->cell_corners_y[i]) extent[1][1] = grid->cell_corners_y[i];
   }

   if ((grid->type == REG2D || grid->type == CURVE2D) &&
       grid->type_dep_data.reg2d.cyclic[0]) {

      extent[0][0] = 0;
      extent[0][1] = 360;
   } else {

      unsigned num_edges;

      num_edges = get_num_grid_edges(grid);

      unsigned * checked_corners;
      unsigned num_checked_corners;

      num_checked_corners = 0;
      checked_corners = calloc(get_num_grid_corners(*grid), sizeof (checked_corners[0]));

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
         curr_num_neigh_corners = get_num_corner_edges(grid, curr_corner);
         curr_neigh_corners = get_corner_edges(grid, curr_corner);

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

            edge_x_coord[1] = grid->cell_corners_x[get_corner_x_coord(*grid, curr_neigh_corners[i])];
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
   for (i = 0; i < get_num_grid_cells(*grid); ++i) {
        
      // get the current cell
      get_grid_cell(*grid, i, &cell);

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

unsigned get_size_x_coords(struct grid const grid) {

   switch (grid.type) {
      case REG2D:
         return grid.type_dep_data.reg2d.num_cells[0] +
                ((grid.type_dep_data.reg2d.cyclic[0])?0:1); 
      case CURVE2D:
         return (grid.type_dep_data.reg2d.num_cells[0] + 
                 ((grid.type_dep_data.reg2d.cyclic[0])?0:1)) *
                (grid.type_dep_data.reg2d.num_cells[1] + 1);
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.num_vertices;
      case PACKED_CELLS:
         return grid.type_dep_data.packed.prescan[grid.type_dep_data.packed.num_cells-1] +
                grid.type_dep_data.packed.num_cell_corners[grid.type_dep_data.packed.num_cells-1];
      default:
         return -1;
   }
}

unsigned get_size_y_coords(struct grid const grid) {

   switch (grid.type) {
      case REG2D:
         return grid.type_dep_data.reg2d.num_cells[1] + 1;
      case CURVE2D:
         return (grid.type_dep_data.reg2d.num_cells[0] + 
                 ((grid.type_dep_data.reg2d.cyclic[0])?0:1)) *
                (grid.type_dep_data.reg2d.num_cells[1] + 1);
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.num_vertices;
      case PACKED_CELLS:
         return get_size_x_coords(grid);
      default:
         return -1;
   }
}

unsigned get_size_cell_grid_x_coords(struct grid const grid) {

   switch (grid.type) {
      case REG2D:
         return grid.type_dep_data.reg2d.num_cells[0] -
                ((grid.type_dep_data.reg2d.cyclic[0])?1:0); 
      case CURVE2D:
         return (grid.type_dep_data.reg2d.num_cells[0] -
                ((grid.type_dep_data.reg2d.cyclic[0])?1:0)) *
                grid.type_dep_data.reg2d.num_cells[1];
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.cell_to_vertex.num_elements;
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return -1;
   }
}

unsigned get_size_cell_grid_y_coords(struct grid const grid) {

   switch (grid.type) {
      case REG2D:
         return grid.type_dep_data.reg2d.num_cells[1];
      case CURVE2D:
         return (grid.type_dep_data.reg2d.num_cells[0] -
                ((grid.type_dep_data.reg2d.cyclic[0])?1:0)) *
                grid.type_dep_data.reg2d.num_cells[1];
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.cell_to_vertex.num_elements;
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return -1;
   }
}

unsigned get_num_grid_cells (struct grid const grid) {
   switch (grid.type) {
      case REG2D:
      case CURVE2D:
         return grid.type_dep_data.reg2d.num_cells[0] * 
                grid.type_dep_data.reg2d.num_cells[1];
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.cell_to_vertex.num_elements;
      case PACKED_CELLS:
         return grid.type_dep_data.packed.num_cells;
      default:
         return -1;
   }
}

unsigned get_num_grid_corners (struct grid const grid) {
   switch (grid.type) {
      case REG2D:
      case CURVE2D:
         return (grid.type_dep_data.reg2d.num_cells[0]+
                 ((grid.type_dep_data.reg2d.cyclic[0])?0:1)) * 
                (grid.type_dep_data.reg2d.num_cells[1]+1);
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.num_vertices;
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return -1;
   }
}

unsigned get_num_cell_corners (struct grid const grid, unsigned cell_index) {
   switch (grid.type) {
      case REG2D:
      case CURVE2D:
         return 4;
      case UNSTRUCT:
         return grid.type_dep_data.unstruct.cell_to_vertex.num_deps_per_element[cell_index];
      case PACKED_CELLS:
         return grid.type_dep_data.packed.num_cell_corners[cell_index];
      default:
         return -1;
   }
}

unsigned get_num_cell_edges (struct grid const grid, unsigned cell_index) {
   return get_num_cell_corners(grid, cell_index);
}

void generate_unstruct_edges (struct grid * grid);

unsigned get_num_grid_edges (struct grid * grid) {

   switch (grid->type) {
      case REG2D:
      case CURVE2D:
      {
         return (grid->type_dep_data.reg2d.num_cells[0] + 
                 ((grid->type_dep_data.reg2d.cyclic[0])?0:1)) *
                grid->type_dep_data.reg2d.num_cells[1] +
                grid->type_dep_data.reg2d.num_cells[0] *
                (grid->type_dep_data.reg2d.num_cells[1] + 1);
      }
      case UNSTRUCT:
      {
       if (grid->type_dep_data.unstruct.corner_to_corner.num_elements == 0)
         generate_unstruct_edges (grid);

         return get_total_num_dependencies(grid->type_dep_data.unstruct.corner_to_corner);
      }
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return -1;
   }
}

unsigned get_num_corner_edges (struct grid * grid, unsigned corner_index) {

   switch (grid->type) {
      case REG2D:
      case CURVE2D:
      {
         unsigned num_edges = 4;

         unsigned temp;

         if (!grid->type_dep_data.reg2d.cyclic[0]) {

            temp = corner_index / (grid->type_dep_data.reg2d.num_cells[0] + 1);
            if (temp == 0 || temp == grid->type_dep_data.reg2d.num_cells[1])
               --num_edges;

            temp = corner_index - (grid->type_dep_data.reg2d.num_cells[0] + 1) * temp;
            if (temp == 0 || temp == grid->type_dep_data.reg2d.num_cells[0])
               --num_edges;
         } else {

            temp = corner_index / grid->type_dep_data.reg2d.num_cells[0];
            if (temp == 0 || temp == grid->type_dep_data.reg2d.num_cells[1])
               --num_edges;
         }

         return num_edges;
      }
      case UNSTRUCT:
      {
       if (grid->type_dep_data.unstruct.corner_to_corner.num_elements == 0)
         generate_unstruct_edges (grid);

         return grid->type_dep_data.unstruct.corner_to_corner.num_deps_per_element[corner_index] +
                grid->type_dep_data.unstruct.inv_corner_to_corner.num_deps_per_element[corner_index];
      }
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return -1;
   }
}

unsigned const * get_corner_edges (struct grid * grid, unsigned corner_index) {

   switch (grid->type) {
      case REG2D:
      case CURVE2D:
      {
         static unsigned corners[4];
         unsigned row, column;
         unsigned edge_idx;

         if (!grid->type_dep_data.reg2d.cyclic[0]) {

            row = corner_index / (grid->type_dep_data.reg2d.num_cells[0] + 1);
            column = corner_index - (grid->type_dep_data.reg2d.num_cells[0] + 1) * row;

            edge_idx = 0;

            if (row != 0)
               corners[edge_idx++] = corner_index - grid->type_dep_data.reg2d.num_cells[0] - 1;

            if (column != 0)
               corners[edge_idx++] = corner_index - 1;

            if (column != grid->type_dep_data.reg2d.num_cells[0])
               corners[edge_idx++] = corner_index + 1;

            if (row != grid->type_dep_data.reg2d.num_cells[1])
               corners[edge_idx] = corner_index + grid->type_dep_data.reg2d.num_cells[0] + 1;
         } else {

            row = corner_index / grid->type_dep_data.reg2d.num_cells[0];
            column = corner_index - grid->type_dep_data.reg2d.num_cells[0] * row;

            edge_idx = 0;

            if (row != 0)
               corners[edge_idx++] = corner_index - grid->type_dep_data.reg2d.num_cells[0];

            if (column == 0)
               corners[edge_idx++] = corner_index - 1 + grid->type_dep_data.reg2d.num_cells[0];
            else
               corners[edge_idx++] = corner_index - 1;

            if (column+1 == grid->type_dep_data.reg2d.num_cells[0])
               corners[edge_idx++] = corner_index + 1 - grid->type_dep_data.reg2d.num_cells[0];
            else
               corners[edge_idx++] = corner_index + 1;

            if (row != grid->type_dep_data.reg2d.num_cells[1])
               corners[edge_idx] = corner_index + grid->type_dep_data.reg2d.num_cells[0];
         } // if (!grid->type_dep_data.reg2d.cyclic[0])

         return corners;
      }
      case UNSTRUCT:
      {
         static unsigned * corners = NULL;
         static unsigned size_corners = 0;

         if (grid->type_dep_data.unstruct.corner_to_corner.num_elements == 0)
            generate_unstruct_edges (grid);

         unsigned num_edges = grid->type_dep_data.unstruct.corner_to_corner.num_deps_per_element[corner_index] +
                              grid->type_dep_data.unstruct.inv_corner_to_corner.num_deps_per_element[corner_index];

         if (num_edges > size_corners) {

            corners = realloc (corners, num_edges * sizeof (corners[0]));
            size_corners = num_edges;
         }

         unsigned i, j;
         unsigned const * curr_edges;
         unsigned curr_num_edges;

         curr_num_edges = grid->type_dep_data.unstruct.inv_corner_to_corner.num_deps_per_element[corner_index];
         curr_edges = get_dependencies_of_element(*(struct const_dep_list*)&(grid->type_dep_data.unstruct.inv_corner_to_corner), corner_index);

         for (i = 0; i < curr_num_edges; ++i)
            corners[i] = curr_edges[i];

         curr_num_edges = grid->type_dep_data.unstruct.corner_to_corner.num_deps_per_element[corner_index];
         curr_edges = get_dependencies_of_element(*(struct const_dep_list*)&(grid->type_dep_data.unstruct.corner_to_corner), corner_index);

         for (j = 0; j < curr_num_edges; ++j)
            corners[i+j] = curr_edges[j];

         return corners;
      }
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return NULL;
   }
}

unsigned const * get_cell_edge_indices (struct grid * grid, unsigned cell_index) {

   switch (grid->type) {
      case REG2D:
      case CURVE2D:
      {
         static unsigned edges[4];
         unsigned row, column;

         if (!grid->type_dep_data.reg2d.cyclic[0]) {

            row = cell_index / grid->type_dep_data.reg2d.num_cells[0];
            column = cell_index - grid->type_dep_data.reg2d.num_cells[0] * row;

            edges[0] = (2 * grid->type_dep_data.reg2d.num_cells[0] + 1) * row + 2 * column;
            if (column+1 == grid->type_dep_data.reg2d.num_cells[0])
               edges[1] = edges[0] + 2;
            else
               edges[1] = edges[0] + 3;
            if (row+1 == grid->type_dep_data.reg2d.num_cells[1])
               edges[2] = (2 * grid->type_dep_data.reg2d.num_cells[0] + 1) * (row + 1) +
                          column;
            else
               edges[2] = edges[0] + 2 * grid->type_dep_data.reg2d.num_cells[0] + 1;
            edges[3] = edges[0] + 1;
         } else {

            row = cell_index / grid->type_dep_data.reg2d.num_cells[0];
            column = cell_index - grid->type_dep_data.reg2d.num_cells[0] * row;

            // left edge
            if (column+1 == grid->type_dep_data.reg2d.num_cells[0])
               edges[0] = 1 + 2 * grid->type_dep_data.reg2d.num_cells[0] * row + 2 * column;
            else
               edges[0] = 2 + 2 * grid->type_dep_data.reg2d.num_cells[0] * row + 2 * column;

            // lower edge
            if (column+1 == grid->type_dep_data.reg2d.num_cells[0])
               edges[1] = 1 + 2 * grid->type_dep_data.reg2d.num_cells[0] * row;
            else if (column == 0)
               edges[1] = edges[0] - 2;
            else
               edges[1] = edges[0] - 1;

            // right edge
            if (column+1 == grid->type_dep_data.reg2d.num_cells[0])
               edges[2] = 2 + 2 * grid->type_dep_data.reg2d.num_cells[0] * row;
            else if (column+2 == grid->type_dep_data.reg2d.num_cells[0])
               edges[2] = edges[0] + 1;
            else
               edges[2] = edges[0] + 2;

            // upper edge
            if (row+1 == grid->type_dep_data.reg2d.num_cells[1]) {
               if (column == 0 || column+1 == grid->type_dep_data.reg2d.num_cells[0])
                  edges[3] = edges[1] + 2 * grid->type_dep_data.reg2d.num_cells[0];
               else
                  edges[3] = 2 * grid->type_dep_data.reg2d.num_cells[0] *
                             grid->type_dep_data.reg2d.num_cells[1] +
                             1 + column;
            } else
               edges[3] = edges[1] + 2 * grid->type_dep_data.reg2d.num_cells[0];

         } // if (!grid->type_dep_data.reg2d.cyclic[0])

         return edges;
      }
      case UNSTRUCT:
      {
         static unsigned * edges = NULL;
         static unsigned size_edges = 0;

         if (grid->type_dep_data.unstruct.corner_to_corner.num_elements == 0)
            generate_unstruct_edges (grid);

         unsigned num_edges;

         num_edges = get_num_cell_edges(*grid, cell_index);

         if (size_edges < num_edges) {

            edges = realloc (edges, num_edges * sizeof (edges[0]));
            size_edges = num_edges;
         }

         unsigned const * curr_cell_corners;

         curr_cell_corners = get_cell_corner_indices(*grid, cell_index);

         unsigned i;

         for (i = 0; i < num_edges-1; ++i) {

            if (curr_cell_corners[i] > curr_cell_corners[i+1])
               edges[i] = get_dependency_index(grid->type_dep_data.unstruct.corner_to_corner,
                                               curr_cell_corners[i+1],
                                               curr_cell_corners[i]);
            else
               edges[i] = get_dependency_index(grid->type_dep_data.unstruct.corner_to_corner,
                                               curr_cell_corners[i],
                                               curr_cell_corners[i+1]);
         }

         if (curr_cell_corners[num_edges-1] > curr_cell_corners[0])
            edges[num_edges-1] = get_dependency_index(grid->type_dep_data.unstruct.corner_to_corner,
                                                      curr_cell_corners[0],
                                                      curr_cell_corners[num_edges-1]);
         else
            edges[num_edges-1] = get_dependency_index(grid->type_dep_data.unstruct.corner_to_corner,
                                                      curr_cell_corners[num_edges-1],
                                                      curr_cell_corners[0]);

         return edges;
      }
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return NULL;
   }
}

enum edge_type get_edge_type(struct grid const grid, unsigned edge_index) {

   switch (grid.type) {
      case REG2D:
         {
            if (!grid.type_dep_data.reg2d.cyclic[0]) {

               unsigned row_index;

               row_index = edge_index / (2*grid.type_dep_data.reg2d.num_cells[0]+1);

               if (row_index == grid.type_dep_data.reg2d.num_cells[1])
                  return LAT_CIRCLE;

               unsigned temp;

               temp = edge_index - row_index * (2*grid.type_dep_data.reg2d.num_cells[0]+1);

               if (temp == 2*grid.type_dep_data.reg2d.num_cells[0])
                  return LON_CIRCLE;

               return (temp&1)?LON_CIRCLE:LAT_CIRCLE;

            } else {

               unsigned row_index;

               row_index = edge_index / (2*grid.type_dep_data.reg2d.num_cells[0]);

               if (row_index == grid.type_dep_data.reg2d.num_cells[1])
                  return LAT_CIRCLE;

               unsigned temp;

               temp = edge_index - row_index * 2*grid.type_dep_data.reg2d.num_cells[0];

               if (temp == 0)
                  return LAT_CIRCLE;

               if (temp == 2*grid.type_dep_data.reg2d.num_cells[0] - 1)
                  return LON_CIRCLE;

               return (edge_index&1)?LAT_CIRCLE:LON_CIRCLE;
            }
         }
      case CURVE2D:
      case UNSTRUCT:
         return GREAT_CIRCLE;
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
   }
}

unsigned const * get_cell_corner_indices (struct grid const grid, unsigned cell_index) {

   switch (grid.type) {
      case REG2D:
      case CURVE2D:
         {
            static unsigned cell_corners[4];
            unsigned x_index, y_index;

            y_index = cell_index / grid.type_dep_data.reg2d.num_cells[0];
            x_index = cell_index - y_index * grid.type_dep_data.reg2d.num_cells[0];

            if (!grid.type_dep_data.reg2d.cyclic[0]) {

               cell_corners[0] =  y_index      * (grid.type_dep_data.reg2d.num_cells[0] + 1) + x_index;
               cell_corners[1] =  y_index      * (grid.type_dep_data.reg2d.num_cells[0] + 1) + x_index + 1;
               cell_corners[2] = (y_index + 1) * (grid.type_dep_data.reg2d.num_cells[0] + 1) + x_index + 1;
               cell_corners[3] = (y_index + 1) * (grid.type_dep_data.reg2d.num_cells[0] + 1) + x_index;
            } else {

               cell_corners[0] =  y_index      * grid.type_dep_data.reg2d.num_cells[0] + x_index;
               if (x_index + 1 != grid.type_dep_data.reg2d.num_cells[0]) {
                  cell_corners[1] =  y_index      * grid.type_dep_data.reg2d.num_cells[0] + x_index + 1;
                  cell_corners[2] = (y_index + 1) * grid.type_dep_data.reg2d.num_cells[0] + x_index + 1;
               } else {
                  cell_corners[1] =  y_index      * grid.type_dep_data.reg2d.num_cells[0];
                  cell_corners[2] = (y_index + 1) * grid.type_dep_data.reg2d.num_cells[0];
               }
               cell_corners[3] = (y_index + 1) * grid.type_dep_data.reg2d.num_cells[0] + x_index;
            }

            return cell_corners;
         }
      case UNSTRUCT:

         return get_dependencies_of_element(
            *(struct const_dep_list*)&grid.type_dep_data.unstruct.cell_to_vertex,
            cell_index);
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return NULL;
   }
}

unsigned const * get_cell_x_coords (struct grid const grid, unsigned cell_index) {

   switch (grid.type) {
      case REG2D:
         {
            static unsigned cell_corners[4];
            unsigned x_index, y_index;

            y_index = cell_index / grid.type_dep_data.reg2d.num_cells[0];
            x_index = cell_index - y_index * grid.type_dep_data.reg2d.num_cells[0];

            cell_corners[0] = x_index;
            
            if (grid.type_dep_data.reg2d.cyclic[0] &&
                x_index+1 == grid.type_dep_data.reg2d.num_cells[0]) {
                
               cell_corners[1] = 0;
               cell_corners[2] = 0;
            } else {
               cell_corners[1] = x_index + 1;
               cell_corners[2] = x_index + 1;
            }
            cell_corners[3] = x_index;

            return cell_corners;
         }
      case CURVE2D:
         {
            static unsigned cell_corners[4];
            unsigned cell_x_index, cell_y_index;
            unsigned num_coords_in_x;
            unsigned offset;

            cell_y_index = cell_index / grid.type_dep_data.reg2d.num_cells[0];
            cell_x_index = cell_index - cell_y_index * grid.type_dep_data.reg2d.num_cells[0];
            num_coords_in_x = grid.type_dep_data.reg2d.num_cells[0] +
                              ((grid.type_dep_data.reg2d.cyclic[0])?0:1);

            offset = cell_x_index + cell_y_index * num_coords_in_x;

            cell_corners[0] = offset;
            if (grid.type_dep_data.reg2d.cyclic[0] &&
                cell_x_index + 1 == grid.type_dep_data.reg2d.num_cells[0]) {
               cell_corners[1] = offset + 1 - num_coords_in_x;
               cell_corners[2] = offset + 1;
            } else {
               cell_corners[1] = offset + 1;
               cell_corners[2] = offset + 1 +num_coords_in_x;
            }
            cell_corners[3] = offset     +num_coords_in_x;

            return cell_corners;
         }
      case UNSTRUCT:

         return get_dependencies_of_element(
            *(struct const_dep_list*)&grid.type_dep_data.unstruct.cell_to_vertex,
            cell_index);
      case PACKED_CELLS:
         {
            static unsigned * cell_corners = NULL;
            static unsigned curr_cell_corners_size = 0;

            if (grid.type_dep_data.packed.num_cell_corners[cell_index] >
                curr_cell_corners_size) {

               curr_cell_corners_size = grid.type_dep_data.packed.num_cell_corners[cell_index];
               cell_corners = realloc(cell_corners, curr_cell_corners_size * sizeof(*cell_corners));
            }

            unsigned i;

            cell_corners[0] = grid.type_dep_data.packed.prescan[cell_index];

            for (i = 1; i < grid.type_dep_data.packed.num_cell_corners[cell_index]; ++i) {

               cell_corners[i] = cell_corners[i-1];
            }

            return cell_corners;
         }
      default:
         return NULL;
   }
}

unsigned const * get_cell_y_coords (struct grid const grid, unsigned cell_index) {

   switch (grid.type) {
      case REG2D:
         {
            static unsigned cell_corners[4];
            unsigned y_index;

            y_index = cell_index / grid.type_dep_data.reg2d.num_cells[0];

            cell_corners[0] = y_index;
            cell_corners[1] = y_index;
            cell_corners[2] = y_index + 1;
            cell_corners[3] = y_index + 1;

            return cell_corners;
         }
      case CURVE2D:
      case UNSTRUCT:
      case PACKED_CELLS:

         return get_cell_x_coords(grid, cell_index);

      default:
         return NULL;
   }
}

unsigned get_corner_x_coord (struct grid const grid, unsigned corner_index) {

   switch (grid.type) {
      case REG2D:
         {
            unsigned y_index;

            if (!grid.type_dep_data.reg2d.cyclic[0]) {
               y_index = corner_index / (grid.type_dep_data.reg2d.num_cells[0] + 1);
               return corner_index - y_index * (grid.type_dep_data.reg2d.num_cells[0] + 1);
            } else {
               y_index = corner_index / grid.type_dep_data.reg2d.num_cells[0];
               return corner_index - y_index * grid.type_dep_data.reg2d.num_cells[0];
            }
         }
      case CURVE2D:
      case UNSTRUCT:

         return corner_index;

      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return -1;
   }
}

unsigned get_corner_y_coord (struct grid const grid, unsigned corner_index) {

   switch (grid.type) {
      case REG2D:

            if (!grid.type_dep_data.reg2d.cyclic[0]) {
               return corner_index / (grid.type_dep_data.reg2d.num_cells[0] + 1);
            } else {
               return corner_index / grid.type_dep_data.reg2d.num_cells[0];
            }

      case CURVE2D:
      case UNSTRUCT:

         return corner_index;

      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
         return -1;
   }
}

// inserts an element into an array and increases the corresponding size
// if the element already exists in the array nothing is done
static void insertion_sort(unsigned element, unsigned * a, unsigned * curr_length) {

   unsigned i, j;

   if (*curr_length > 0) {

      for (i = 0; i < *curr_length; ++i)
         if (a[i] >= element) break;

      // if the element is already in the array
      if ((i != *curr_length) && (a[i] == element)) return;

      // copy new element into array and move bigger elements one position up
      for (j = *curr_length; j > i; --j) {

         a[j] = a[j-1];
      }

      a[i] = element;

      // increase array length indicator
      ++(*curr_length);

   } else {

      a[0] = element;
      *curr_length = 1;
   }
}

void generate_unstruct_edges(struct grid * grid) {

   unsigned num_corners;
   unsigned num_edges;
   unsigned * num_edges_per_corner;
   unsigned * edge_list;

   init_dep_list(&(grid->type_dep_data.unstruct.corner_to_corner));

   num_corners = get_num_grid_corners(*grid);
   num_edges_per_corner = calloc (num_corners, sizeof (num_edges_per_corner[0]));

   unsigned i, j;
   unsigned const * curr_cell_corners;
   unsigned * temp_num_edges_per_corner;
   unsigned max_num_edges_per_corner;

   temp_num_edges_per_corner = calloc (num_corners, sizeof (temp_num_edges_per_corner[0]));

   //----------------------------------------------
   // count the maximum amount of edges per corner
   // (edges are only counted for the corner with
   //  the lower index)
   //----------------------------------------------

   // for all cells
   for (i = 0; i < grid->type_dep_data.unstruct.cell_to_vertex.num_elements; ++i) {

      // get the corners of the current cell
      curr_cell_corners =
         get_dependencies_of_element(*(struct const_dep_list *)&(grid->type_dep_data.unstruct.cell_to_vertex), i);

      // for all corners of the current cell
      for (j = 0; j < grid->type_dep_data.unstruct.cell_to_vertex.num_deps_per_element[i] - 1; ++j) {

         if (curr_cell_corners[j] < curr_cell_corners[j+1])
            ++temp_num_edges_per_corner[curr_cell_corners[j]];
         else
            ++temp_num_edges_per_corner[curr_cell_corners[j+1]];
      }

      if (curr_cell_corners[0] < curr_cell_corners[j])
         ++temp_num_edges_per_corner[curr_cell_corners[0]];
      else
         ++temp_num_edges_per_corner[curr_cell_corners[j]];
   }

   max_num_edges_per_corner = 0;
   for (i = 0; i < num_corners; ++i) {
   
      if (temp_num_edges_per_corner[i] > max_num_edges_per_corner)
         max_num_edges_per_corner = temp_num_edges_per_corner[i];
   }
   
   free(temp_num_edges_per_corner);

   //--------------------------------------------------------------
   // get all the actual edges (array is too big, because we do not
   // know yet the actual number of edges per corner)
   //--------------------------------------------------------------
   
   unsigned * temp_edge_list;
   
   temp_edge_list = malloc (num_corners * max_num_edges_per_corner *
                            sizeof (temp_edge_list[0]));

   // for all cells
   for (i = 0; i < grid->type_dep_data.unstruct.cell_to_vertex.num_elements; ++i) {

      // get the corners of the current cell
      curr_cell_corners =
         get_dependencies_of_element(*(struct const_dep_list *)&(grid->type_dep_data.unstruct.cell_to_vertex), i);

      // for all corners of the current cell
      for (j = 0; j < grid->type_dep_data.unstruct.cell_to_vertex.num_deps_per_element[i] - 1; ++j) {

         if (curr_cell_corners[j] < curr_cell_corners[j+1])
            insertion_sort(curr_cell_corners[j+1], temp_edge_list +
                           curr_cell_corners[j] * max_num_edges_per_corner,
                           num_edges_per_corner + curr_cell_corners[j]);
         else
            insertion_sort(curr_cell_corners[j], temp_edge_list +
                           curr_cell_corners[j+1] * max_num_edges_per_corner,
                           num_edges_per_corner + curr_cell_corners[j+1]);
      }

      if (curr_cell_corners[0] < curr_cell_corners[j])
         insertion_sort(curr_cell_corners[j], temp_edge_list +
                        curr_cell_corners[0] * max_num_edges_per_corner,
                        num_edges_per_corner + curr_cell_corners[0]);
      else
         insertion_sort(curr_cell_corners[0], temp_edge_list +
                        curr_cell_corners[j] * max_num_edges_per_corner,
                        num_edges_per_corner + curr_cell_corners[j]);
   }

   //---------------------------------
   // count the acutal number of edges
   //---------------------------------

   num_edges = 0;

   for (i = 0; i < num_corners; ++i)
      num_edges += num_edges_per_corner[i];

   edge_list = malloc (num_edges * sizeof (edge_list[0]));

   //-------------------------------------------------------------
   // copy the edges from the temporary edge list to the final one
   //-------------------------------------------------------------

   unsigned * curr_edge, * curr_temp_edge;

   curr_edge = edge_list;

   for (i = 0; i < num_corners; ++i) {

      curr_temp_edge = temp_edge_list + i * max_num_edges_per_corner;

      for (j = 0; j < num_edges_per_corner[i]; ++j) {

         *curr_edge = curr_temp_edge[j];
         ++curr_edge;
      }
   }

   free(temp_edge_list);

   set_dependencies(&(grid->type_dep_data.unstruct.corner_to_corner), num_corners, num_edges_per_corner, edge_list);
   invert_dep_list(*(struct const_dep_list*)&(grid->type_dep_data.unstruct.corner_to_corner),
                   &(grid->type_dep_data.unstruct.inv_corner_to_corner));
}

void generate_cell_neigh_dep (struct grid * grid) {

   unsigned total_num_neighs;
   unsigned num_cells;
   unsigned * num_neigh_per_cell;
   unsigned * cell_neigh_dependencies;
   unsigned * curr_cell_neigh_dep;
   unsigned curr_cell_index;

   unsigned i, j, k;

   total_num_neighs = 0;

   num_cells = get_num_grid_cells(*grid);
   num_neigh_per_cell = calloc (num_cells, sizeof (num_neigh_per_cell[0]));

   switch (grid->type) {

      case UNSTRUCT:

         {
            char * cell_neigh_matrix;
            char * curr_neigh_vector;
            unsigned curr_neigh_index;
         
            struct dep_list vertex_to_cell;
            unsigned const * curr_vertex_to_cell;

            // generate a vertex to cell mapping
            invert_dep_list(*((struct const_dep_list *)&grid->type_dep_data.unstruct.cell_to_vertex),
                            &vertex_to_cell);

            cell_neigh_matrix = calloc (num_cells * num_cells, sizeof(cell_neigh_matrix[0]));

            // fill cell neigh matrix and count the number of neighbours per cell
            for (i = 0; i < vertex_to_cell.num_elements; ++i) {

               curr_vertex_to_cell = get_dependencies_of_element(
                  *(struct const_dep_list*)&vertex_to_cell, i);

               for (j = 0; j < vertex_to_cell.num_deps_per_element[i]; ++j) {

                  curr_cell_index = curr_vertex_to_cell[j];

                  for (k = 0; k < vertex_to_cell.num_deps_per_element[i]; ++k) {

                     if (k == j) continue;

                     curr_neigh_index = curr_vertex_to_cell[k];

                     if (cell_neigh_matrix[curr_cell_index +
                                           curr_neigh_index*num_cells] == 0) {

                        ++num_neigh_per_cell[curr_cell_index];
                        ++num_neigh_per_cell[curr_neigh_index];
                        total_num_neighs += 2;

                        cell_neigh_matrix[curr_cell_index +
                                          curr_neigh_index*num_cells] = 1;
                        cell_neigh_matrix[curr_neigh_index +
                                          curr_cell_index*num_cells] = 1;
                     }
                  }
               }
            }

            cell_neigh_dependencies = malloc (total_num_neighs * 
                                              sizeof(cell_neigh_dependencies[0]));

            // set cell_neigh_dependencies
            curr_neigh_vector = cell_neigh_matrix;
            curr_cell_neigh_dep = cell_neigh_dependencies;
            for (i = 0; i < num_cells; ++i) {

               for (j = 0; j < num_cells; ++j) {

                  if (curr_neigh_vector[j]) {

                     *(curr_cell_neigh_dep++) = j;
                  }
               }
               curr_neigh_vector += num_cells;
            }
            free_dep_list(&vertex_to_cell);
            free(cell_neigh_matrix);
         }
         break;

      case CURVE2D:
      case REG2D:

         // compute the number of total neighbours
         total_num_neighs = 0;
         // if there are inner cells (which always have 8 neighbours)
         if (grid->type_dep_data.reg2d.num_cells[0] > 2 &&
             grid->type_dep_data.reg2d.num_cells[1] > 2)
            total_num_neighs = (grid->type_dep_data.reg2d.num_cells[0]-2) *
                               (grid->type_dep_data.reg2d.num_cells[1]-2) * 8;
         // if the right and left boundary contains cells
         if (grid->type_dep_data.reg2d.num_cells[1] > 2) {

            // if this boundary is cyclic
            if (grid->type_dep_data.reg2d.cyclic[0])
               total_num_neighs += 2 * 8 * (grid->type_dep_data.reg2d.num_cells[1]-2);
            else
               total_num_neighs += 2 * 5 * (grid->type_dep_data.reg2d.num_cells[1]-2);
         }
         // if the upper and lower boundary contains cells
         if (grid->type_dep_data.reg2d.num_cells[0] > 2) {

            // if this boundary is cyclic
            if (grid->type_dep_data.reg2d.cyclic[1])
               total_num_neighs += 2 * 8 * (grid->type_dep_data.reg2d.num_cells[0]-2);
            else
               total_num_neighs += 2 * 5 * (grid->type_dep_data.reg2d.num_cells[0]-2);
         }
         // add the number of neighbours for the four corners
         total_num_neighs += 4 * 3;
         if (grid->type_dep_data.reg2d.cyclic[0]) total_num_neighs += 4 * 2;
         if (grid->type_dep_data.reg2d.cyclic[1]) total_num_neighs += 4 * 2;
         if (grid->type_dep_data.reg2d.cyclic[0] && grid->type_dep_data.reg2d.cyclic[1])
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
         for (i = 0; i < grid->type_dep_data.reg2d.num_cells[1]; ++i) {

            neigh_offset[0] =     - grid->type_dep_data.reg2d.num_cells[0];
            neigh_offset[1] =   1 - grid->type_dep_data.reg2d.num_cells[0];
            neigh_offset[2] =   1;
            neigh_offset[3] =   1 + grid->type_dep_data.reg2d.num_cells[0];
            neigh_offset[4] =       grid->type_dep_data.reg2d.num_cells[0];
            neigh_offset[5] = - 1 + grid->type_dep_data.reg2d.num_cells[0];
            neigh_offset[6] = - 1;
            neigh_offset[7] = - 1 - grid->type_dep_data.reg2d.num_cells[0];

            temp_vaid_neigh = FULL;

            // if the grid is not cyclic in vertical direction
            if (!grid->type_dep_data.reg2d.cyclic[1]) {
               // if we are at the lower boundary of the grid
               if (i == 0) temp_vaid_neigh &= ~(LOW + LOLE + LORI); // deactivates the 3 lower neighs
               // if we are at the upper boundary of the grid
               else if (i == grid->type_dep_data.reg2d.num_cells[1]-1)
                  temp_vaid_neigh &= ~(UP + UPRI + UPLE); // deactivates the 3 upper neighs
            } else {
               // if we are at the lower boundary of the grid
               if (i == 0) {
                  neigh_offset[0] += num_cells;
                  neigh_offset[1] += num_cells;
                  neigh_offset[7] += num_cells;
                      // if we are at the upper boundary of the grid
               } else if (i == grid->type_dep_data.reg2d.num_cells[0]-1) {
                  neigh_offset[1] -= num_cells;
                  neigh_offset[2] -= num_cells;
                  neigh_offset[3] -= num_cells;
               }
            }

            for (j = 0; j < grid->type_dep_data.reg2d.num_cells[0]; ++j) {

               valid_neigh = temp_vaid_neigh;
               // if the grid is not cyclic in horizontal direction
               if (!grid->type_dep_data.reg2d.cyclic[0]) {
                  // if we are at the left boundary of the grid
                  if (j == 0) valid_neigh &= ~(LEFT + LOLE + UPLE); // deactivates the 3 left neighs
                  // if we are at the right boundary of the grid
                  else if (j == grid->type_dep_data.reg2d.num_cells[0]-1)
                     valid_neigh &= ~(RIGHT + UPRI + LORI); // deactivates the 3 right neighs
               } else {
                  // if we are at the left boundary of the grid
                  if (j == 0) {
                     neigh_offset[5] += grid->type_dep_data.reg2d.num_cells[0];
                     neigh_offset[6] += grid->type_dep_data.reg2d.num_cells[0];
                     neigh_offset[7] += grid->type_dep_data.reg2d.num_cells[0];
                   // if we are at the right boundary of the grid
                  } else if (j == grid->type_dep_data.reg2d.num_cells[0]-1) {
                     neigh_offset[1] -= grid->type_dep_data.reg2d.num_cells[0];
                     neigh_offset[2] -= grid->type_dep_data.reg2d.num_cells[0];
                     neigh_offset[3] -= grid->type_dep_data.reg2d.num_cells[0];
                  }
               }

               curr_cell_index = j + i * grid->type_dep_data.reg2d.num_cells[0];

               // for all neighbours
               for (k = 0; k < 8; ++k) {

                  if (valid_neigh & (1 << k)) {

                     ++num_neigh_per_cell[curr_cell_index];
                     *(curr_cell_neigh_dep++) = curr_cell_index + neigh_offset[k];
                  }
               }

               // reset neigh_offset array if necessary
               if (grid->type_dep_data.reg2d.cyclic[0]) {
                  if (j == 0) {
                     neigh_offset[5] -= grid->type_dep_data.reg2d.num_cells[0];
                     neigh_offset[6] -= grid->type_dep_data.reg2d.num_cells[0];
                     neigh_offset[7] -= grid->type_dep_data.reg2d.num_cells[0];
                  } else if (j == grid->type_dep_data.reg2d.num_cells[0]-1) {
                     neigh_offset[5] += grid->type_dep_data.reg2d.num_cells[0];
                     neigh_offset[6] += grid->type_dep_data.reg2d.num_cells[0];
                     neigh_offset[7] += grid->type_dep_data.reg2d.num_cells[0];
                  }
               }
            }
         }
         break;

      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default :

         // TODO: we need some error handling here
         return;
   }

   set_dependencies (&(grid->cell_to_neigh), num_cells, num_neigh_per_cell,
                     cell_neigh_dependencies);
}

struct const_dep_list get_cell_neigh_dep_list(struct grid * grid) {

   if (grid->cell_to_neigh.num_elements == 0) generate_cell_neigh_dep(grid);
   return *((struct const_dep_list *)&grid->cell_to_neigh);
}

unsigned cell_covers_pole (unsigned num_corners, double * const corners_lon, 
                                                 double * const corners_lat) {

   unsigned i;

   int sense;

   // test if any corner is directly on the pole
   for (i = 0; i < num_corners; ++i)
      if (fabs(corners_lat[i]) == 90.0) return 1;

   sense = 0;

   // for all edges

   for (i = 0; i < num_corners-1; ++i) {

      if (get_angle_deg(corners_lon[i+1], corners_lon[i]) >= 0.0)
         ++sense;
      else 
         --sense;
   }

   if (get_angle_deg(corners_lon[0], corners_lon[num_corners-1]) >= 0.0)
      ++sense;
   else 
      --sense;

   return abs(sense) == num_corners;
}

void get_boundary_corners (struct grid * grid, unsigned * bnd_corners,
                           unsigned * num_bnd_corners) {

   unsigned i, j, k;

   switch (grid->type) {

      case REG2D:
      case CURVE2D:
      {

         if (!grid->type_dep_data.reg2d.cyclic[0]) {

            *num_bnd_corners = 2 * grid->type_dep_data.reg2d.num_cells[0] +
                               2 * grid->type_dep_data.reg2d.num_cells[1];

            for (i = 0; i <= grid->type_dep_data.reg2d.num_cells[0]; ++i) {

               bnd_corners[2*i]   = i;
               bnd_corners[2*i+1] = i + (grid->type_dep_data.reg2d.num_cells[0]+1) *
                                    grid->type_dep_data.reg2d.num_cells[1];
            }

            for (i = 1; i < grid->type_dep_data.reg2d.num_cells[1]; ++i) {

               bnd_corners[2*(i+grid->type_dep_data.reg2d.num_cells[0])]   =
                  i * (grid->type_dep_data.reg2d.num_cells[0]+1);
               bnd_corners[2*(i+grid->type_dep_data.reg2d.num_cells[0])+1] =
                  i * (grid->type_dep_data.reg2d.num_cells[0]+1) +
                  grid->type_dep_data.reg2d.num_cells[0];
            }
         } else {

            *num_bnd_corners = 2 * grid->type_dep_data.reg2d.num_cells[0];

            for (i = 0; i < grid->type_dep_data.reg2d.num_cells[0]; ++i) {

               bnd_corners[i] = i;
               bnd_corners[grid->type_dep_data.reg2d.num_cells[0]+i] =
                  i + grid->type_dep_data.reg2d.num_cells[0] *
                  grid->type_dep_data.reg2d.num_cells[1];
            }
         }
         break;
      }
      case UNSTRUCT:
      {

         unsigned * num_cells_per_edge; // contains the number cell associated with each edge

         num_cells_per_edge = calloc (get_num_grid_edges(grid),
                                      sizeof (num_cells_per_edge[0]));

         //---------------------------------------------
         // each inner edges belongs to two edges
         // outer edges belong to only on local cell ->
         // corners of outer edges are boundary corners
         //---------------------------------------------

         unsigned const * curr_cell_corners;
         
         // for all cells
         for (i = 0; i < get_num_grid_cells(*grid); ++i) {

            curr_cell_corners = get_dependencies_of_element(*(struct const_dep_list *)&(grid->type_dep_data.unstruct.cell_to_vertex), i);

            k = grid->type_dep_data.unstruct.cell_to_vertex.num_deps_per_element[i] - 1;
            // for all corners of the current cell
            for (j = 0; j < grid->type_dep_data.unstruct.cell_to_vertex.num_deps_per_element[i]; k = j++) {

               if (curr_cell_corners[k] < curr_cell_corners[j]) {

                  ++num_cells_per_edge[get_dependency_index (grid->type_dep_data.unstruct.corner_to_corner,
                                                             curr_cell_corners[k], curr_cell_corners[j])];
               } else {

                  ++num_cells_per_edge[get_dependency_index (grid->type_dep_data.unstruct.corner_to_corner,
                                                             curr_cell_corners[j], curr_cell_corners[k])];
               }
            }
         }

         unsigned temp_num_bnd_corners, corner_a, corner_b;

         temp_num_bnd_corners = 0;
         // for all edges
         for (i = 0; i < get_num_grid_edges(grid); ++i) {

            if (num_cells_per_edge[i] == 1) {

               get_dependency(grid->type_dep_data.unstruct.corner_to_corner, i,
                              &corner_a, &corner_b);

               insertion_sort(corner_a, bnd_corners, &temp_num_bnd_corners);
               insertion_sort(corner_b, bnd_corners, &temp_num_bnd_corners);
            }
         }

         *num_bnd_corners = temp_num_bnd_corners;

         free (num_cells_per_edge);

         break;
      }
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
   
         *num_bnd_corners = -1;
   }
}

void generate_cell_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, struct grid * cell_grid) {

   init_undef_grid(cell_grid);

   switch (grid->type) {

      case REG2D:
      {
         unsigned num_cells[2] = {grid->type_dep_data.reg2d.num_cells[0]-1,
                                  grid->type_dep_data.reg2d.num_cells[1]-1};

         if (grid->type_dep_data.reg2d.cyclic[0])
            num_cells[0]++;

         init_reg2d_grid(cell_grid, coordinates_x, coordinates_y, num_cells,
                         grid->type_dep_data.reg2d.cyclic);

         break;
      }
      case CURVE2D:
      {
         unsigned num_cells[2] = {grid->type_dep_data.reg2d.num_cells[0]-1,
                                  grid->type_dep_data.reg2d.num_cells[1]-1};

         if (grid->type_dep_data.reg2d.cyclic[0])
            num_cells[0]++;

         init_curve2d_grid(cell_grid, coordinates_x, coordinates_y, num_cells,
                           grid->type_dep_data.reg2d.cyclic);

         break;
      }
      case UNSTRUCT:
      {

         // construct corner to cell dependency list
         struct dep_list corner_to_cell;

         init_dep_list(&corner_to_cell);
         invert_dep_list(*(struct const_dep_list*)&(grid->type_dep_data.unstruct.cell_to_vertex),
                         &corner_to_cell);

         // generate neighbour dependency list if it does no yet exist
         struct dep_list * cell_to_neigh;
         if (grid->cell_to_neigh.num_elements == 0) generate_cell_neigh_dep(grid);
         cell_to_neigh = &(grid->cell_to_neigh);

         unsigned i, j, k;

         unsigned * num_corners_per_cell;
         unsigned num_total_cells;
         unsigned * cell_corner_dependencies;
         unsigned size_cell_corner_dependencies;
         unsigned num_total_cell_corner_dependencies;
         unsigned const * curr_adjacent_cells;
         unsigned num_curr_adjacent_cells;
         unsigned const * adjacent_corners;
         unsigned num_adjacent_corners;
         unsigned * edge_to_cell;
         unsigned * num_cell_per_edge;
         unsigned size_num_cell_per_edge;

         size_num_cell_per_edge = 0;
         edge_to_cell = NULL;
         num_cell_per_edge = NULL;

         num_corners_per_cell = malloc (get_num_grid_corners(*grid) *
                                        sizeof (num_corners_per_cell[0]));
         num_total_cells = 0;
         cell_corner_dependencies = NULL;
         size_cell_corner_dependencies = 0;
         num_total_cell_corner_dependencies = 0;

         // for all corners of the original grid (possible centers of cells of the cell grid)
         for (i = 0; i < get_num_grid_corners(*grid); ++i) {

            // check wether the current corner is the center of a cell of the cell grid

            // if the current corner has not enough adjacent cell to form the center
            // of a new cell of the cell grid
            if (corner_to_cell.num_deps_per_element[i] <= 2)
               continue;

            // gets the corners that are directly connected to the current corner (i) by
            // an edge
            num_adjacent_corners = get_num_corner_edges(grid, i);
            adjacent_corners = get_corner_edges(grid, i);

            // check whether num_cell_per_edge is big enough
            if (size_num_cell_per_edge < num_adjacent_corners) {

               size_num_cell_per_edge = num_adjacent_corners;
               free(num_cell_per_edge);
               free(edge_to_cell);
               num_cell_per_edge = malloc (size_num_cell_per_edge * sizeof (num_cell_per_edge[0]));
               edge_to_cell = malloc (2 * size_num_cell_per_edge * sizeof (edge_to_cell[0]));
            }

            // initialise num_cell_per_edge
            for (j = 0; j < num_adjacent_corners; ++j)
               num_cell_per_edge[j] = 0;

            // gets all cells that have the current corner (i) on their boundary definition
            num_curr_adjacent_cells = corner_to_cell.num_deps_per_element[i];
            curr_adjacent_cells = get_dependencies_of_element(*(struct const_dep_list*)&corner_to_cell, i);
               
            // for all cell adjacent to the current corner
            for (j = 0; j < num_curr_adjacent_cells; ++j) {

               unsigned const * curr_corners_of_cell;
               unsigned num_curr_corners_of_cell;

               // gets the corners of the current cell (curr_adjacent_cells[j])
               num_curr_corners_of_cell = grid->type_dep_data.unstruct.cell_to_vertex.num_deps_per_element[curr_adjacent_cells[j]];
               curr_corners_of_cell = get_dependencies_of_element (
                  *(struct const_dep_list*)&(grid->type_dep_data.unstruct.cell_to_vertex),
                  curr_adjacent_cells[j]);

               // for all corners of the current cell
               // find the current corner (i) in the boundary definition of the
               // curren cell (curr_adjacent_cells[j])
               for (k = 0; k < num_curr_corners_of_cell; ++k)
                  if (curr_corners_of_cell[k] == i) break;

               unsigned curr_adjacent_corners[2];

               // get the two associated edges
               if (k == 0) {
                  curr_adjacent_corners[0] = curr_corners_of_cell[num_curr_corners_of_cell-1];
                  curr_adjacent_corners[1] = curr_corners_of_cell[k+1];
               } else if (k == num_curr_corners_of_cell - 1){
                  curr_adjacent_corners[0] = curr_corners_of_cell[k-1];
                  curr_adjacent_corners[1] = curr_corners_of_cell[0];
               } else {
                  curr_adjacent_corners[0] = curr_corners_of_cell[k-1];
                  curr_adjacent_corners[1] = curr_corners_of_cell[k+1];
               }

               // for all adjacent corners of the current corner (i)
               for (k = 0; k < num_adjacent_corners; ++k) {

                  if (adjacent_corners[k] == curr_adjacent_corners[0]) {

                     edge_to_cell[k + num_cell_per_edge[k] * num_adjacent_corners] =
                        curr_adjacent_cells[j];
                     num_cell_per_edge[k]++;

                  } else if (adjacent_corners[k] == curr_adjacent_corners[1]) {

                     edge_to_cell[k + num_cell_per_edge[k] * num_adjacent_corners] =
                        curr_adjacent_cells[j];
                     num_cell_per_edge[k]++;
                  }
               }
            } // (j = 0; j < num_curr_adjacent_cells; ++j)

            // check whether we found two cells for each edge
            for (j = 0; j < num_adjacent_corners; ++j)
               if (num_cell_per_edge[j] != 2) break;

            // if the current corner is the center of a cell grid cell
            if (j == num_adjacent_corners) {

               // check whether we have not enough space to store the new cell
               if (size_cell_corner_dependencies < num_total_cell_corner_dependencies +
                   num_adjacent_corners) {

                  size_cell_corner_dependencies = num_total_cell_corner_dependencies +
                                                  50 * num_adjacent_corners;
                  cell_corner_dependencies = realloc (cell_corner_dependencies,
                                                      size_cell_corner_dependencies *
                                                      sizeof (cell_corner_dependencies[0]));
               }

               unsigned curr_corner;
               unsigned curr_cell;

               curr_corner = adjacent_corners[0];
               curr_cell = edge_to_cell[0];

               cell_corner_dependencies[num_total_cell_corner_dependencies] = curr_cell;

               // bring the corners into the correct order to form a cell
               for (j = 1; j < num_adjacent_corners; ++ j) {

                  for (k = 0; k < num_adjacent_corners; ++k)
                     if ((edge_to_cell[k] == curr_cell) && (adjacent_corners[k] != curr_corner)) {

                        curr_corner = adjacent_corners[k];
                        curr_cell = edge_to_cell[k + num_adjacent_corners];
                        break;
                     }

                  if (k == num_adjacent_corners) {
                     for (; k < 2*num_adjacent_corners; ++k)
                        if ((edge_to_cell[k] == curr_cell) && (k != curr_corner +
                                                               num_adjacent_corners)) {
                              k -= num_adjacent_corners;
                              curr_corner = adjacent_corners[k];
                              curr_cell = edge_to_cell[k];
                              break;
                           }
                  }

                  cell_corner_dependencies[num_total_cell_corner_dependencies + j] = curr_cell;
               }

               num_corners_per_cell[num_total_cells++] = num_adjacent_corners;
               num_total_cell_corner_dependencies += num_adjacent_corners;
            }
         } // (i = 0; i < get_num_grid_corners(*grid); ++i)

         free(num_cell_per_edge);
         free(edge_to_cell);

         struct dep_list cell_to_vertex;

         num_corners_per_cell = realloc(num_corners_per_cell, num_total_cells *
                                        sizeof (num_corners_per_cell[0]));
         cell_corner_dependencies = realloc(cell_corner_dependencies,
                                            num_total_cell_corner_dependencies *
                                            sizeof (cell_corner_dependencies[0]));

         init_dep_list(&cell_to_vertex);
         set_dependencies(&cell_to_vertex, num_total_cells, num_corners_per_cell,
                          cell_corner_dependencies);

         init_unstruct_grid(cell_grid, coordinates_x, coordinates_y,
                            get_num_grid_cells(*grid), cell_to_vertex);

         cell_grid->type_dep_data.unstruct.cell_to_vertex_by_user = 1 == 0;

         free_dep_list(&corner_to_cell);

         break;
      }
      case PACKED_CELLS:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
      default:
      break;
   };
}

static void check_array_size_dble(double ** array, unsigned * curr_array_size, unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

static void check_array_size_uint(unsigned ** array, unsigned * curr_array_size, unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

void pack_grid_cell(struct grid_cell cell, double ** dble_buf,
                    unsigned dble_buf_offset, unsigned * dble_buf_data_size,
                    unsigned * dble_buf_size, unsigned ** uint_buf,
                    unsigned uint_buf_offset, unsigned * uint_buf_data_size,
                    unsigned * uint_buf_size) {

   unsigned required_dble_buf_size, required_uint_buf_size;

   required_dble_buf_size = 2 * cell.num_corners;
   required_uint_buf_size = cell.num_corners + 1;

   check_array_size_dble(dble_buf, dble_buf_size, dble_buf_offset+required_dble_buf_size);
   check_array_size_uint(uint_buf, uint_buf_size, uint_buf_offset+required_uint_buf_size);

   memcpy((*dble_buf)+dble_buf_offset, cell.coordinates_x, cell.num_corners * sizeof(double));
   memcpy((*dble_buf)+dble_buf_offset+cell.num_corners, cell.coordinates_y,
          cell.num_corners * sizeof(double));

   *dble_buf_data_size = required_dble_buf_size;

   (*uint_buf)[uint_buf_offset] = cell.num_corners;

   unsigned i;
   for (i = 1; i <= cell.num_corners; ++i)
      (*uint_buf)[uint_buf_offset+i] = cell.edge_type[i-1];

   *uint_buf_data_size = required_uint_buf_size;
}

void unpack_grid_cell(struct grid_cell * cell, double * dble_buf,
                      unsigned * dble_buf_data_size, unsigned * uint_buf,
                      unsigned * uint_buf_data_size) {

   unsigned num_corners;

   num_corners = uint_buf[0];

   *dble_buf_data_size = 2 * num_corners;
   *uint_buf_data_size = num_corners + 1;

   if (num_corners != cell->num_corners) {
      cell->coordinates_x = realloc (cell->coordinates_x, num_corners * sizeof(cell->coordinates_x[0]));
      cell->coordinates_y = realloc (cell->coordinates_y, num_corners * sizeof(cell->coordinates_y[0]));
      cell->edge_type = realloc (cell->edge_type, num_corners * sizeof(cell->edge_type[0]));
   }

   cell->num_corners = num_corners;
   memcpy(cell->coordinates_x, dble_buf, num_corners * sizeof(double));
   memcpy(cell->coordinates_y, dble_buf+num_corners, num_corners * sizeof(double));

   unsigned i;
   for (i = 1; i <= num_corners; ++i)
      cell->edge_type[i-1] = uint_buf[i];
}

void free_grid(struct grid * grid) {

   if (grid->status == UNDECLARED)
      return;

   switch (grid->type) {
      case REG2D:
      case CURVE2D:
      case UNDEFINED:
         break;
      case UNSTRUCT:
      {
         if (!grid->type_dep_data.unstruct.cell_to_vertex_by_user)
            free_dep_list(&(grid->type_dep_data.unstruct.cell_to_vertex));
         init_dep_list(&(grid->type_dep_data.unstruct.cell_to_vertex));
         free_dep_list(&(grid->type_dep_data.unstruct.corner_to_corner));
         free_dep_list(&(grid->type_dep_data.unstruct.inv_corner_to_corner));
         init_dep_list(&(grid->type_dep_data.unstruct.corner_to_corner));
         init_dep_list(&(grid->type_dep_data.unstruct.inv_corner_to_corner));
         grid->type_dep_data.unstruct.num_vertices = 0;
         break;
      }
      case PACKED_CELLS:
      {
         free(grid->cell_corners_x);
         free(grid->cell_corners_y);
         free(grid->type_dep_data.packed.edge_type);
         free(grid->type_dep_data.packed.num_cell_corners);
         free(grid->type_dep_data.packed.prescan);
      }
   }

   free_dep_list(&(grid->cell_to_neigh));
   grid->type = UNDEFINED;
   grid->status = UNDECLARED;
}
