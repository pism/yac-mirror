/**
 * @file test_point_in_cell.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 *
 */

#include "tests.h"
#include "search.h"

int main (void) {

   struct point point;
   struct grid_cell cell;

   { // simple inside test

      double x_coords[] = {-1,1,1,-1};
      double y_coords[] = {-1,-1,1,1};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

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

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 0, point.lat = 1.5*rad;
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

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 0, point.lat = 1*rad;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (!point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (test point on edge)\n")
   }

   { // test near the pole

      double x_coords[] = {0,45,45,0};
      double y_coords[] = {85,85,88,88};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE};

      point.lon = 22.5*rad, point.lat = 85.1*rad;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (!point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (lon-lat cell near the pole)\n")
   }

   { // test near the pole

      double x_coords[] = {0,45,45,0};
      double y_coords[] = {85,85,88,88};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 22.5*rad, point.lat = 85.1*rad;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (great circle cell near the pole)\n")
   }

   { // simple test at the pole

      double x_coords[] = {0,90,180,270};
      double y_coords[] = {88,88,88,88};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {LAT_CIRCLE, LAT_CIRCLE, LAT_CIRCLE, LAT_CIRCLE};

      point.lon = 45*rad, point.lat = 88.3*rad;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (!point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (lon-lat cell on the pole)\n")
   }

   { // simple test at the pole

      double x_coords[] = {0,90,180,270};
      double y_coords[] = {88,88,88,88};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 45*rad, point.lat = 88.3*rad;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (great circle cell on the pole)\n")
   }

   { // test point on cell corner and edge

      double x_coords[] = {0,1,1,0};
      double y_coords[] = {0,0,1,1};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE};

      point.lon = 1*rad, point.lat = 1*rad;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (!point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (point on corner of lon-lat cell)\n")

      point.lon = 0.5*rad, point.lat = 0;

      if (!point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (point on edge of lon-lat cell)\n")
   }

   { // test point on cell corner

      double x_coords[] = {0,1,0,-1};
      double y_coords[] = {0,1,2,1};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      point.lon = 1*rad, point.lat = 1*rad;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (!point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (point on corner of great circle cell)\n")

      point.lon = 0, point.lat = 2*rad;

      if (!point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (point on corner of great circle cell)\n")

      point.lon = 0, point.lat = 1*rad;

      if (!point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (point in cell)\n")

      point.lon = 0, point.lat = 3*rad;

      if (point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell (point in cell)\n")
   }

   { // test point outside of cell

      double x_coords[] = {0,1,1,0};
      double y_coords[] = {0,0,1,1};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE};

      point.lon = 1.5*rad, point.lat = 0.5*rad;
      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      if (point_in_cell(point, cell))
         PUT_ERR("error in point_in_cell\n")
   }

   { // from Renes clipping tests

      double x_coords[] = { 0.0, 0.5, 0.0,-0.5};
      double y_coords[] = {-0.5, 0.0, 0.5, 0.0};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      unsigned i;

      for (i = 0; i < 4; ++i) {

         point.lon = x_coords[i], point.lat = y_coords[i];
         if (!point_in_cell(point, cell))
            PUT_ERR("error in point_in_cell\n")
      }
   }

   { // from Renes clipping tests

      double x_coords[] = { 0.0, 0.6, 0.0,-0.6};
      double y_coords[] = {-0.6, 0.0, 0.6, 0.0};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_coords[i] *= rad;
         y_coords[i] *= rad;
      }

      enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

      cell.coordinates_x = x_coords;
      cell.coordinates_y = y_coords;
      cell.edge_type = edge_type;
      cell.num_corners = 4;

      double x_point_coords[] = { 0.0, 0.5, 0.0,-0.5};
      double y_point_coords[] = {-0.5, 0.0, 0.5, 0.0};

      for ( unsigned i = 0; i < 4; ++i ) {
         x_point_coords[i] *= rad;
         y_point_coords[i] *= rad;
      }

      unsigned i;

      for (i = 0; i < 4; ++i) {

         point.lon = x_point_coords[i], point.lat = y_point_coords[i];
         if (!point_in_cell(point, cell))
            PUT_ERR("error in point_in_cell\n")
      }
   }

   return TEST_EXIT_CODE;
}
