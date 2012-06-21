#ifndef CLIPPING_H
#define CLIPPING_H

#include "points.h"

/** \example test_clipping.c
 * This contains some examples on how to use the polygon_clipping routine.
 */

/** \file clipping.h
 * \brief Structs and interfaces for polygon clipping
 *
  * The routine takes (a list of) source cells and a target cell. It determines the
  * clipping points of the intersection between a source and the target cells and
  * stores/prints the resulting polygon.
  *
  * The vertices of source and target cells can be either provides in a clockwise
  * or anticlockwise sense. However, the same sense must be used for source and
  * target cells.
  *
  * @param[in] N            number of source cells
  * @param[in] source_cell  list of source cells
  * @param[in] target_cell  target cell
  *
  *
  * \remark Valid for convex cells only!
  *
 **/

struct polygon {
  unsigned M;                      //!< degree of the polynom
  struct point * vertex;           //!< M vertices in deg lon and deg lat of the polynom
};

void polygon_init ( unsigned const N, struct grid_cell * source_cell, struct grid_cell target_cell );

void polygon_clipping ( unsigned N, struct grid_cell * source_cell, struct grid_cell target_cell );

void polygon_partial_weights ( unsigned N, struct grid_cell * source_cell, struct grid_cell target_cell, double * partial_weights );

void polygon_destroy ( unsigned const N );

#endif // CLIPPING_H
