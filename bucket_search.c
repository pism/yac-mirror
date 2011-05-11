#include "coupham.h"
#include <stdlib.h>

static struct {
   struct grid bucket_grid;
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
   double * coordinates_x, * coordinates_y;
   unsigned const bucket_cells[2] = {255,255};
   unsigned const cyclic[2] = {0,0};
   unsigned i;

   coordinates_x = malloc((bucket_cells[0]+1)*sizeof(double));
   coordinates_y = malloc((bucket_cells[1]+1)*sizeof(double));

   dx = (grid_extent[0][1] - grid_extent[0][0]) / (double)(bucket_cells[0]+1);
   dy = (grid_extent[1][1] - grid_extent[1][0]) / (double)(bucket_cells[1]+1);

   for (i = 0; i < bucket_cells[0]; ++i) {
      coordinates_x[i] = grid_extent[0][0] + dx * i;
   }
   coordinates_x[bucket_cells[0]] = grid_extent[0][1];

   for (i = 0; i < bucket_cells[1]; ++i) {
      coordinates_y[i] = grid_extent[1][0] + dy * i;
   }
   coordinates_y[bucket_cells[1]] = grid_extent[1][1];

   init_reg2d_grid(&search_structures[search_id].bucket_grid, coordinates_x, 
                   coordinates_y, bucket_cells, cyclic);

   init_dep_list(&search_structures[search_id].bucket_to_cell);
}

// this routine initialises the search structure for the given grid and
// returns a handle to it
// in case of an error it return -1
unsigned search_init (struct grid grid_data) {

   double grid_extent[2][2];
   struct grid_cell cell;

   unsigned const X = 0, Y = 1;
   unsigned i;


   unsigned search_id;
   unsigned num_vertices;
   int * found_x, * position_x, * found_y, * position_y;

   num_vertices = get_num_grid_corners(grid_data);
   if (num_vertices == 0)
      return -1;

   found_x = malloc (num_vertices * sizeof(*found_x));
   found_y = malloc (num_vertices * sizeof(*found_y));
   position_x = malloc (num_vertices * sizeof(*position_x));
   position_y = malloc (num_vertices * sizeof(*position_y));

   // determine the extent of the provided grid data
   grid_extent[X][0] = grid_extent[X][1] = grid_data.coordinates_x[0];
   grid_extent[Y][0] = grid_extent[Y][1] = grid_data.coordinates_y[0];

   for (i = 1; i < num_vertices; ++i) {

      if (grid_extent[X][0] > grid_data.coordinates_x[i])
            grid_extent[X][0] = grid_data.coordinates_x[i];
      if (grid_extent[X][1] < grid_data.coordinates_x[i])
            grid_extent[X][1] = grid_data.coordinates_x[i];
      if (grid_extent[Y][0] > grid_data.coordinates_y[i])
            grid_extent[Y][0] = grid_data.coordinates_y[i];
      if (grid_extent[Y][1] < grid_data.coordinates_y[i])
            grid_extent[Y][1] = grid_data.coordinates_y[i];
   }

   init_grid_cell(&cell);

   // test whether the grid data includes the pole
   for (i = 0; i < get_num_grid_cells(grid_data); ++i) {
        
      // get the current cell
      get_grid_cell(grid_data, i, &cell);

      // check the cell
      if (cell_covers_pole(cell.num_corners, cell.coordinates_x, cell.coordinates_y)) {

         if (cell.coordinates_y[0] > 0)
            grid_extent[Y][1] = 90.0;
         else
            grid_extent[Y][0] = -90.0;
      }
   } // i

   search_id = get_new_search_handle();

   init_buckets (search_id, grid_extent);

   bisection_search(grid_data.coordinates_x, num_vertices, 
            search_structures[search_id].bucket_grid.coordinates_x, 
            search_structures[search_id].bucket_grid.type_dep_data.reg2d.num_cells[0]+1, 
            position_x, found_x);

   bisection_search(grid_data.coordinates_y, num_vertices, 
            search_structures[search_id].bucket_grid.coordinates_y, 
            search_structures[search_id].bucket_grid.type_dep_data.reg2d.num_cells[1]+1, 
            position_y, found_y);

   // generate inital bucket->cell dependency list

   // generate bucket->cell dependency list

   free(found_x); free(found_y); free(position_x); free(position_y);

   return 0;
}

// this routine search the given grid data in the data associated with the search
// handle and returns a list of dependencies between the grids
void do_search (struct grid const grid_data, unsigned const search_id, 
                struct dep_list * deps) {
}
