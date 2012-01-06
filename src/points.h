#ifndef POINTS_H
#define POINTS_H

/** \example test_points.c
 * This shows how to work with struct points.
 */

/** \file points.h
  * \brief Structs and interfaces for pointss
  *
 **/

#include "grid.h"

enum location {

   CELL =   0,
   CORNER = 1,
   EDGE =   2,
};

struct points {

   enum location location;

   double * coordinates_x, * coordinates_y;

   struct grid * base_grid;

   struct grid point_grid;
};

enum location get_location(int const location);

void init_points(struct points * points, struct grid * base_grid, enum location location,
                 double * coordinates_x, double * coordinates_y);

struct grid * get_point_grid(struct points * points);
struct grid * get_base_grid(struct points * points);

void get_coordinate_array_sizes (struct grid grid, enum location location, unsigned * sizes);

unsigned get_data_size(struct points points);

void free_points(struct points * points);

#endif // POINTS_H
