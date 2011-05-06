#include "coupham.h"
#include <stdlib.h>

struct {
   struct reg2d_grid bucket_grid;
   struct dep_list bucket_to_cell;
} * search_structures = NULL;

unsigned get_new_search_handle() {
   unsigned static num_search_handles = 0;
   ++num_search_handles;
   search_structures = realloc(search_structures, num_search_handles * 
                               sizeof(*search_structures));

   return num_search_handles-1;
}

void init_buckets(unsigned search_id, double grid_extent[2][2]) {

   double dx, dy;
   unsigned const bucket_cells[2] = {255,255};
   unsigned i;

   search_structures[search_id].bucket_grid.num_cells[0] = bucket_cells[0];
   search_structures[search_id].bucket_grid.num_cells[1] = bucket_cells[1];

   search_structures[search_id].bucket_grid.coordinates_x = malloc((bucket_cells[0]+1)*sizeof(double));
   search_structures[search_id].bucket_grid.coordinates_y = malloc((bucket_cells[1]+1)*sizeof(double));

   dx = (grid_extent[0][1] - grid_extent[0][0]) / (double)(bucket_cells[0]+1);
   dy = (grid_extent[1][1] - grid_extent[1][0]) / (double)(bucket_cells[1]+1);

   for (i = 0; i < bucket_cells[0]; ++i) {
      search_structures[search_id].bucket_grid.coordinates_x[i] =
         grid_extent[0][0] + dx * i;
   }
   search_structures[search_id].bucket_grid.coordinates_x[bucket_cells[0]] =
      grid_extent[0][1];

   for (i = 0; i < bucket_cells[1]; ++i) {
      search_structures[search_id].bucket_grid.coordinates_y[i] =
         grid_extent[1][0] + dy * i;
   }
   search_structures[search_id].bucket_grid.coordinates_y[bucket_cells[1]] =
      grid_extent[1][1];

   search_structures[search_id].bucket_to_cell.num_elements = 
      bucket_cells[0] * bucket_cells[1];

   search_structures[search_id].bucket_to_cell.num_deps_per_element = 
      calloc(search_structures[search_id].bucket_to_cell.num_elements, sizeof(unsigned));
}

void count_num_cells_per_bucket(unsigned search_id, struct unstruct_grid grid_data, 
                                int * restrict found_x, int * restrict position_x, 
                                int * restrict found_y, int * restrict position_y) {

   unsigned * num_cells_per_bucket;
   unsigned curr_vertex;

   unsigned i, j;

   num_cells_per_bucket = search_structures[search_id].bucket_to_cell.num_deps_per_element;

   // if we have vertices->cells this could be done much easier

   // for all cells
   for (i = 0; i < grid_data.num_cells * grid_data.num_corners_per_cell; 
        i+=grid_data.num_corners_per_cell) {

      // for all corners of the current cell
      for (j = 0; j < grid_data.num_corners_per_cell; ++j) {

         curr_vertex = grid_data.cell_vertices[i+j];
         if (found_x[curr_vertex] && found_y[curr_vertex]) {

            ++num_cells_per_bucket[position_x[curr_vertex] + position_y[curr_vertex] * 
                                   search_structures[search_id].bucket_grid.num_cells[1]];
         }
      }
   }
}

// this routine initialises the search structure for the given grid and
// returns a handle to it
// in case of an error it return -1
unsigned search_init (struct unstruct_grid grid_data) {

   double grid_extent[2][2];
   double cell_coords_x[grid_data.num_corners_per_cell];
   double cell_coords_y[grid_data.num_corners_per_cell];

   unsigned const X = 0, Y = 1;

   unsigned search_id;
   int found_x[grid_data.num_vertices], position_x[grid_data.num_vertices];
   int found_y[grid_data.num_vertices], position_y[grid_data.num_vertices];

   unsigned i, j;

   if (grid_data.num_vertices == 0)
      return -1;

   // determine the extent of the provided grid data
   grid_extent[X][0] = grid_extent[X][1] = grid_data.vertex_coordinates_x[0];
   grid_extent[Y][0] = grid_extent[Y][1] = grid_data.vertex_coordinates_y[0];

   for (i = 1; i < grid_data.num_vertices; ++i) {

      if (grid_extent[X][0] > grid_data.vertex_coordinates_x[i])
            grid_extent[X][0] = grid_data.vertex_coordinates_x[i];
      if (grid_extent[X][1] < grid_data.vertex_coordinates_x[i])
            grid_extent[X][1] = grid_data.vertex_coordinates_x[i];
      if (grid_extent[Y][0] > grid_data.vertex_coordinates_y[i])
            grid_extent[Y][0] = grid_data.vertex_coordinates_y[i];
      if (grid_extent[Y][1] < grid_data.vertex_coordinates_y[i])
            grid_extent[Y][1] = grid_data.vertex_coordinates_y[i];
   }

   // test whether the grid data includes the pole
   for (i = 0; i < grid_data.num_cells * grid_data.num_corners_per_cell; 
        i+=grid_data.num_corners_per_cell) {
        
      // get the current cell
      for (j = 0; j < grid_data.num_corners_per_cell; ++j) {
         cell_coords_x[j] = grid_data.vertex_coordinates_x[grid_data.cell_vertices[i+j]];
         cell_coords_y[j] = grid_data.vertex_coordinates_y[grid_data.cell_vertices[i+j]];
      }

      // check the cell
      if (cell_covers_pole(grid_data.num_corners_per_cell, 
                           cell_coords_x, cell_coords_y)) {

         if (cell_coords_y[0] > 0)
            grid_extent[Y][1] = 90.0;
         else
            grid_extent[Y][0] = -90.0;
      }
   } // i

   search_id = get_new_search_handle();

   init_buckets (search_id, grid_extent);

   bisection_search(grid_data.vertex_coordinates_x, grid_data.num_vertices, 
                    search_structures[search_id].bucket_grid.coordinates_x, 
                    search_structures[search_id].bucket_grid.num_cells[0]+1, 
                    position_x, found_x);

   bisection_search(grid_data.vertex_coordinates_y, grid_data.num_vertices, 
                    search_structures[search_id].bucket_grid.coordinates_y, 
                    search_structures[search_id].bucket_grid.num_cells[1]+1, 
                    position_y, found_y);

   count_num_cells_per_bucket(search_id, grid_data, found_x, position_x, 
                              found_y, position_y);
   // generate bucket->cell dependency
   return 0;
}

// this routine search the given grid data in the data associated with the search
// handle and returns a list of dependencies between the grids
void do_search (struct unstruct_grid const grid_data, unsigned const search_id, 
                struct dep_list * deps) {
}
