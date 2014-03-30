/**
 * @file check_overlap.c
 * @brief Set of functions to determine an overlap between any two cells 
 *
 * Compared to \ref check_overlap.c these routine take care of how vertex
 * points of a cell are connected, either by great circles or along the loxodrome.
 *
 * very interesting literature:
 * - http://geospatialmethods.org/spheres/GCIntersect.html
 *
 * Note: Not all functions are documented by Doxygen. See the source code
 * and \ref geometry.h for further details.
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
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
 */

#include <stdlib.h>
#include <math.h>
#include "search.h"
#include "utils.h"
#include "geometry.h"

static double const tol = 1.0e-12;

// returns the direction of the given edge along the equator
// switching the points a and b of the edge give the following result:
// a->b == -(b-a)
// (exeption: if the edge is a meridian the result in always 0)
static int edge_direction(struct edge edge) {

   // check if the edge is a meridian
   if (fabs(M_PI_2 - fabs(edge.points[0].lat)) < tol ||
       fabs(M_PI_2 - fabs(edge.points[1].lat)) < tol ||
       fabs(get_angle(edge.points[0].lon, edge.points[1].lon)) < tol)
      return 0;

   return (get_angle(edge.points[0].lon, edge.points[1].lon) > 0.0) ? 1 : -1;
}

// MoHa: currently not in use
// static int edge_direction2(struct point a, struct point b) {

   // // check if the edge is a meridian
   // if (fabs(M_PI_2 - fabs(a.lat)) < tol ||
       // fabs(M_PI_2 - fabs(b.lat)) < tol ||
       // fabs(get_angle(a.lon, b.lon)) < tol)
      // return 0;

   // return (get_angle(a.lon, b.lon) > 0.0) ? 1 : -1;
// }

static inline void get_edge(struct grid_cell const cell, unsigned edge_index,
                            struct edge * edge, double ** a, double ** b) {

   edge->points[0].lon = cell.coordinates_x[edge_index];
   edge->points[0].lat = cell.coordinates_y[edge_index];
   *a = cell.coordinates_xyz + edge_index * 3;
   if (edge_index < cell.num_corners - 1) {
      edge->points[1].lon = cell.coordinates_x[edge_index+1];
      edge->points[1].lat = cell.coordinates_y[edge_index+1];
      *b = cell.coordinates_xyz + edge_index * 3 + 3;
   } else {
      edge->points[1].lon = cell.coordinates_x[0];
      edge->points[1].lat = cell.coordinates_y[0];
      *b = cell.coordinates_xyz;
   }
   edge->edge_type = cell.edge_type[edge_index];
}

// checks whether a point is within a cell
int point_in_cell (struct point point, double point_coords[3],
                   struct grid_cell cell) {

   struct bounding_circle bnd_circle;
   get_cell_bounding_circle(cell, &bnd_circle);

   return point_in_cell2(point, point_coords, cell, bnd_circle);
}

// checks whether a point is within a cell
int point_in_cell2 (struct point point, double point_coords[3],
                    struct grid_cell cell, struct bounding_circle bnd_circle) {

   // check whether the point is within the bounding circle of the cell;

   if (!point_in_bounding_circle_vec(point_coords, &bnd_circle))
      return 1 == 0;

   unsigned i;

   int closer_to_north_pole;

   struct point intersection;
   struct edge cell_edge, point_edge;

   point_edge.edge_type = LON_CIRCLE;

   // determine whether the cell is closer to the north than to the south pole
   closer_to_north_pole = bnd_circle.base_point[1] > 0;

   double line_lat_extent[2];

   point_edge.points[0] = point;

   // determine a point that is outside of cell a
   // if point is not at a pole
   if (fabs(M_PI_2 - fabs(point_edge.points[0].lat)) > tol) {

      // use north or south pole as the point outside of cell a
      point_edge.points[1].lon = point_edge.points[0].lon;

      if (closer_to_north_pole) {

         point_edge.points[1].lat = -M_PI_2;
         line_lat_extent[0] = -M_PI_2, line_lat_extent[1] = point_edge.points[0].lat;

      } else {

         point_edge.points[1].lat = M_PI_2;
         line_lat_extent[0] = point_edge.points[0].lat, line_lat_extent[1] = M_PI_2;
      }

   } else { // point is at pole
   
      // use a point on the equator, which is as far away as possible from cell a,
      // as the outside point
      point_edge.points[1].lat = 0;
      point_edge.points[1].lon = M_PI + bnd_circle.base_point[0];
      point_edge.points[0].lon = point_edge.points[1].lon;

      if (point_edge.points[0].lat < 0)
         line_lat_extent[0] = -M_PI_2, line_lat_extent[1] =  0.0;
      else
         line_lat_extent[0] =   0.0, line_lat_extent[1] = M_PI_2;
   }

   int through_cell_corner;
   int edge_crossings;
   through_cell_corner = 0;
   edge_crossings = 0;

   // for all edges of cell
   for (i = 0; i < cell.num_corners; ++i) {

      double * dummy[2];

      get_edge(cell, i, &cell_edge, &dummy[0], &dummy[1]);

      // if there is no possibility for an intersection -> skip edge
      if ((cell_edge.points[0].lat > line_lat_extent[1] &&
           cell_edge.points[1].lat > line_lat_extent[1]) ||
          (cell_edge.points[0].lat < line_lat_extent[0] &&
           cell_edge.points[1].lat < line_lat_extent[0])/* ||
          (edge_direction2(cell_edge.points[0], point_edge.points[0]) != 
           edge_direction2(point_edge.points[0], cell_edge.points[1]))*/
           // MoHa: makes problems for point on cell corners
           )
         continue;

      unsigned ret_value;

      ret_value = intersect(cell_edge, point_edge, &intersection);

      // check for intersection
      if (ret_value > 0) {

         // if the intersection is the point itself

         if ((fabs(point.lat - intersection.lat) < tol) &&
             ((fabs(get_angle(point.lon, intersection.lon)) < tol) ||
              (fabs(fabs(point.lat) - M_PI_2) < tol))) {

            return 1;

         //----------
         // in case the point edge goes through a endpoint of a cell edge
         // there are three special cases that need to be taken care of:
         // 1: the cell is concave an the point edge only touched an inner corner of the cell -> does not switch in/outside
         // 2: the point edge only touched an outer corner of the cell -> does not switch in/outside
         // 3: the point edge entered/left the cell through a corner -> switch in/outside
         //-------

         } else if ((fabs(cell_edge.points[0].lat - intersection.lat) < tol &&
                     (fabs(M_PI_2 - fabs(intersection.lat)) < tol ||
                      fabs(get_angle(cell_edge.points[0].lon, intersection.lon)) < tol)) ||
                    (fabs(cell_edge.points[1].lat - intersection.lat) < tol &&
                     (fabs(M_PI_2 - fabs(intersection.lat)) < tol ||
                      fabs(get_angle(cell_edge.points[1].lon, intersection.lon)) < tol))) {

            // check the direction of the cell edge (edge can have a positive or
            // negative direction in terms of longitudes)
            // each cell endpoint is checked twice (for each adjacent edge)
            // If the direction for two adjacent edges sharing an endpoint that
            // is crossed by the point edge, then the related endpoint
            // intersection can be classified as case 3.
            // case 1 and 2 result in no change to through_cell_corner
            // case 3 result in an in/decrease of through_cell_corner by 2

            through_cell_corner += edge_direction(cell_edge);

         } else {

            //standard case -> we crossed an edge
            edge_crossings++;
         }
      } // (ret_value > 0)
   } // (j = 0; j < cell.num_corners; ++j)

   edge_crossings += through_cell_corner / 2;

   // if we have an odd number of edge crossings -> point was inside cell
   // or the point was directly on an longitude edge
   if (edge_crossings & 1 || through_cell_corner & 1) return 1;

   return 0;
}

// checks whether any point of cell b is inside of cell a
static inline int inside (struct grid_cell const cell_a,
                          struct bounding_circle circle_a,
                          struct grid_cell const cell_b,
                          struct bounding_circle circle_b) {

   unsigned i;
   struct point point;

   // for all points in cell b
   for (i = 0; i < cell_b.num_corners; ++i) {

      point.lon = cell_b.coordinates_x[i];
      point.lat = cell_b.coordinates_y[i];
   
      if (point_in_cell2(point, cell_b.coordinates_xyz + i * 3,
                         cell_a, circle_a))
         return 1;
   }

   return 0;
}

static inline int exact (struct grid_cell const cell_a, 
                         struct grid_cell const cell_b) {

   unsigned i, j, n;

   n = 0;

   for (i = 0; i < cell_a.num_corners; ++i) {
      for (j = 0; j < cell_b.num_corners; ++j) {

         if ((fabs(cell_a.coordinates_xyz[0+3*i] -
                   cell_b.coordinates_xyz[0+3*j]) < tol) &&
             (fabs(cell_a.coordinates_xyz[1+3*i] -
                   cell_b.coordinates_xyz[1+3*j]) < tol) &&
             (fabs(cell_a.coordinates_xyz[2+3*i] -
                   cell_b.coordinates_xyz[2+3*j]) < tol)) {

            if (++n > 2) return 1;
            break;
         }
      }
   }
   return 0;
}

/** \brief simple test to identify whether cells are given on a regular longitude-latitude grid 
 *
 **/
unsigned is_regular_cell(struct grid_cell const cell) {

   return (cell.num_corners == 4) &&
          (cell.edge_type[0] == LAT_CIRCLE) &&
          (cell.edge_type[1] == LON_CIRCLE) &&
          (cell.edge_type[2] == LAT_CIRCLE) &&
          (cell.edge_type[3] == LON_CIRCLE);
}

/** \brief checks overlap of two cells defined on a regular longitude-latitude grid 
 *
 **/
unsigned regular_cells_intersect(struct grid_cell const cell_a, 
                                 struct grid_cell const cell_b) {

   double lon_diff_a, lon_diff_b;

   lon_diff_a = fabs(get_angle(cell_a.coordinates_x[0], cell_a.coordinates_x[1]));
   lon_diff_b = fabs(get_angle(cell_b.coordinates_x[0], cell_b.coordinates_x[1]));

   double lon_diff_ab[4];

   lon_diff_ab[0] = fabs(get_angle(cell_a.coordinates_x[0], cell_b.coordinates_x[0]));
   lon_diff_ab[1] = fabs(get_angle(cell_a.coordinates_x[0], cell_b.coordinates_x[1]));
   lon_diff_ab[2] = fabs(get_angle(cell_a.coordinates_x[1], cell_b.coordinates_x[0]));
   lon_diff_ab[3] = fabs(get_angle(cell_a.coordinates_x[1], cell_b.coordinates_x[1]));

   double min_lat_a, max_lat_a, min_lat_b, max_lat_b;

   if (cell_a.coordinates_y[0] > cell_a.coordinates_y[2]) {
      max_lat_a = cell_a.coordinates_y[0];
      min_lat_a = cell_a.coordinates_y[2];
   } else {
      max_lat_a = cell_a.coordinates_y[2];
      min_lat_a = cell_a.coordinates_y[0];
   }

   if (cell_b.coordinates_y[0] > cell_b.coordinates_y[2]) {
      max_lat_b = cell_b.coordinates_y[0];
      min_lat_b = cell_b.coordinates_y[2];
   } else {
      max_lat_b = cell_b.coordinates_y[2];
      min_lat_b = cell_b.coordinates_y[0];
   }

   return ((min_lat_a < max_lat_b && min_lat_b < max_lat_a) &&
           ((lon_diff_a + tol >= lon_diff_ab[0] + lon_diff_ab[2]) ||
            (lon_diff_a + tol >= lon_diff_ab[1] + lon_diff_ab[3]) ||
            (lon_diff_b + tol >= lon_diff_ab[0] + lon_diff_ab[1]) ||
            (lon_diff_b + tol >= lon_diff_ab[2] + lon_diff_ab[3])));
}

/** \brief checks whether two cells overlap
 *
 * the cells can be concave but the extents of the cells
 * should be below PI/2 in lon and lat direction
 *
 **/
int check_overlap_cells (struct grid_cell const cell_a,
                         struct grid_cell const cell_b) {

   struct bounding_circle circle_a, circle_b;

   // get the bounding circles of both cells
   get_cell_bounding_circle(cell_a, &circle_a);
   get_cell_bounding_circle(cell_b, &circle_b);

   return check_overlap_cells2(cell_a, circle_a, cell_b, circle_b);
}

/** \brief checks whether two cells overlap
 *
 * the cells can be concave but the extents of the cells
 * should be below PI/2 in lon and lat direction
 *
 **/
int check_overlap_cells2 (struct grid_cell const cell_a,
                          struct bounding_circle circle_a,
                          struct grid_cell const cell_b,
                          struct bounding_circle circle_b) {

   unsigned i, j;

   // check whether the cells have the potential to overlap
   if (!extents_overlap(&circle_a, &circle_b)) return 0;

   // Test for exact matches
   if (exact (cell_a, cell_b)) return 1;

   // check for the special case of two regular cells
   if (is_regular_cell(cell_a) && is_regular_cell(cell_b)) {

      return regular_cells_intersect(cell_a, cell_b);

   } else {

      // Test whether one point is inside the cell
      if (inside (cell_a, circle_a, cell_b, circle_b)) return 1;
      if (inside (cell_b, circle_b, cell_a, circle_a)) return 1;

      struct edge edge_a, edge_b;
      double * a, * b, * c, * d;

      // Test intersection of two edges
      for (i = 0; i < cell_a.num_corners; ++i) {
         for (j = 0; j < cell_b.num_corners; ++j) {

            get_edge(cell_a, i, &edge_a, &a, &b);
            get_edge(cell_b, j, &edge_b, &c, &d);

            if (do_intersect (edge_a, a, b, edge_b, c, d)) return 1;
         }
      }
   }

   return 0;
}
