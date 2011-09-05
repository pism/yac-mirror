#include "tests.h"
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
         PUT_ERR("error in point_in_cell (simple inside test)\n")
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
         PUT_ERR("error in point_in_cell (simple outside test)\n")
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
         PUT_ERR("error in point_in_cell (test point on edge)\n")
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
         PUT_ERR("error in point_in_cell (test point on corner)\n")
   }

   return TEST_EXIT_CODE;
}
