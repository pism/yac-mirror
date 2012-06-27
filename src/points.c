#include <stdlib.h>

#include "points.h"
#include "utils.h"

void init_points(struct points * points, struct grid * base_grid, enum location location,
                 double * coordinates_x, double * coordinates_y) {

   points->location = location;
   points->coordinates_x = coordinates_x;
   points->coordinates_y = coordinates_y;
   points->base_grid = base_grid;
   init_grid(&(points->point_grid));
}

struct grid * get_base_grid(struct points * points) {

   return points->base_grid;
}

struct grid * get_point_grid(struct points * points) {

   if (points->point_grid.status == UNDECLARED) {

      switch (points->location) {
      
         case (CELL):
         {
            generate_cell_grid(points->base_grid, points->coordinates_x,
                               points->coordinates_y, &(points->point_grid));
            break;
         }
         case (CORNER):
         {
            copy_grid(*(points->base_grid), &(points->point_grid));
            points->point_grid.cell_corners_x = points->coordinates_x;
            points->point_grid.cell_corners_y = points->coordinates_y;

            break;;
         }
         case (EDGE):

         default:

            abort_message ( "ERROR: init_points: location must be one of CORNER/EDGE/CELL.", __FILE__, __LINE__ );

      };
   }

   return &(points->point_grid);
}

void get_coordinate_array_sizes (struct grid grid, enum location location, unsigned * sizes) {

   switch (location) {

      case (CELL):
      {
         sizes[0] = get_size_cell_grid_x_coords(grid);
         sizes[1] = get_size_cell_grid_y_coords(grid);

         break;
      }
      case (CORNER):
      {
         sizes[0] = get_size_x_coords(grid);
         sizes[1] = get_size_y_coords(grid);

         break;
      }
      case (EDGE):

      default:

         abort_message ( "ERROR: get_coordinate_array_sizes: location must be one of CORNER/EDGE/CELL.", __FILE__, __LINE__ );

   };
}

unsigned get_data_size(struct points points) {

   switch (points.location) {

      case (CELL):
         return get_num_grid_cells(*(points.base_grid));
      case (CORNER):
         return get_num_grid_corners(*(points.base_grid));
      case (EDGE):
         return get_num_grid_edges(points.base_grid);
      default:
         abort_message ( "ERROR: get_data_size: location must be one of CORNER/EDGE/CELL.", __FILE__, __LINE__ );
   };

   // routine will never reach this points
   return -1;
}

void free_points(struct points * points) {

   free_grid(&(points->point_grid));
}

enum location get_location(int const location) {

  switch (location) {
  case (CELL):
  case (CORNER):
  case (EDGE):
    return (enum location) location;
  default:
    abort_message ( "ERROR: get_location: location must be one of CORNER/EDGE/CELL.", __FILE__, __LINE__ );
  };

  // routine will never reach this point
  return CORNER;
}
