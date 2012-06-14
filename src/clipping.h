#ifndef CLIPPING_H
#define CLIPPING_H

#include "points.h"

/** \example test_clipping.c
 * This contains some examples on how to use the polygon_clipping routine.
 */

/** \file clipping.h
 * \brief Structs and interfaces for polygon clipping
 *
 **/

enum cell_type {
  SOURCE = 1,
  TARGET = 0,
};

void add_to_polygon ( enum cell_type trail, int intersect, struct point point );

void polygon_clipping ( struct grid_cell source_cell, struct grid_cell target_cell );

#endif // DOMAIN_H
