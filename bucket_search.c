#include "coupham.h"
#include <stdlib.h>

static struct {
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

   search_structures[search_id].bucket_grid.cyclic[0] = 0;
   search_structures[search_id].bucket_grid.cyclic[1] = 0;
   search_structures[search_id].bucket_to_cell.num_elements = 
      bucket_cells[0] * bucket_cells[1];

   search_structures[search_id].bucket_to_cell.num_deps_per_element = 
      calloc(search_structures[search_id].bucket_to_cell.num_elements, sizeof(unsigned));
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

// this routine initialises the search structure for the given grid and
// returns a handle to it
// in case of an error it return -1
unsigned search_init (struct unstruct_grid grid_data) {

   double grid_extent[2][2];
   struct grid_cell cell;

   unsigned const X = 0, Y = 1;

   unsigned search_id;
   int found_x[grid_data.num_vertices], position_x[grid_data.num_vertices];
   int found_y[grid_data.num_vertices], position_y[grid_data.num_vertices];

   unsigned i;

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

   init_grid_cell(&cell);

   // test whether the grid data includes the pole
   for (i = 0; i < grid_data.cell_to_vertex.num_elements; ++i) {
        
      // get the current cell
      get_grid_cell(&grid_data, UNSTRUCT, i, &cell);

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

   bisection_search(grid_data.vertex_coordinates_x, grid_data.num_vertices, 
                    search_structures[search_id].bucket_grid.coordinates_x, 
                    search_structures[search_id].bucket_grid.num_cells[0]+1, 
                    position_x, found_x);

   bisection_search(grid_data.vertex_coordinates_y, grid_data.num_vertices, 
                    search_structures[search_id].bucket_grid.coordinates_y, 
                    search_structures[search_id].bucket_grid.num_cells[1]+1, 
                    position_y, found_y);

   // generate inital bucket->cell dependency list

   // generate bucket->cell dependency list
   return 0;
}

// this routine search the given grid data in the data associated with the search
// handle and returns a list of dependencies between the grids
void do_search (struct unstruct_grid const grid_data, unsigned const search_id, 
                struct dep_list * deps) {
}
