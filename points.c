#include <stdlib.h>

#include "points.h"

void init_points(struct points * points, struct grid * base_grid, enum location location,
                 double * coordinates_x, double * coordinates_y) {

   points->location = location;
   points->coordinates_x = coordinates_x;
   points->coordinates_y = coordinates_y;
   points->base_grid = base_grid;
   init_undef_grid(&(points->point_grid));
}

struct grid * get_base_grid(struct points * points) {

   return points->base_grid;
}

struct grid * get_point_grid(struct points * points) {

   if (points->point_grid.type == UNDEFINED) {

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
            //TODO: proper error handling
            exit(-1);
      };
   }

   return &(points->point_grid);
}
