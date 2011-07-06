#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   struct point point;
   struct grid_cell cell;

   { // simple inside test

      double x_coords[] = {-1,1,1,-1};
      double y_coords[] = {-1,-1,1,1};
      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 0, point.lat = 0;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (!point_in_cell(point, cell))
         fprintf(stderr,"error in line %d\n", __LINE__);
   }

   { // simple outside test

      double x_coords[] = {-1,1,1,-1};
      double y_coords[] = {-1,-1,1,1};
      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 0, point.lat = 1.5;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (point_in_cell(point, cell))
         fprintf(stderr,"error in line %d\n", __LINE__);
   }

   { // test point on edge

      double x_coords[] = {-1,1,1,-1};
      double y_coords[] = {-1,-1,1,1};
      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 0, point.lat = 1;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (!point_in_cell(point, cell))
         fprintf(stderr,"error in line %d\n", __LINE__);
   }

   { // test point on corner

      double x_coords[] = {-1,1,1,-1};
      double y_coords[] = {-1,-1,1,1};
      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 1, point.lat = 1;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (!point_in_cell(point, cell))
         fprintf(stderr,"error in line %d\n", __LINE__);
   }

   return (EXIT_SUCCESS);
}
