#ifndef CLIPPING_H
#define CLIPPING_H

#include "points.h"

/** \example test_clipping.c
 * This contains some examples on how to use the polygon_clipping routine.
 */

/** \file clipping.h
 * \brief Structs and interfaces for polygon clipping
 *
 */

struct polygon {
  unsigned M;                      //!< degree of the polynom
  struct point * vertex;           //!< M vertices in deg lon and deg lat of the polynom
};

/**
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
 **/
void polygon_init ( unsigned const N, struct grid_cell * source_cell, struct grid_cell target_cell );

/**
  * \brief allocated the memory for the polygon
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
  * \remark Valid for convex cells only!
  *
 **/
void polygon_clipping ( unsigned N, struct grid_cell * source_cell, struct grid_cell target_cell );

/**
  * \brief calculates interpolation weights for conservative remapping
  *
  * Some of the underlying concepts can be found in
  *
  * See e.g. Joseph O'Rourke, Computational Geometry in C, 2nd Ed., 1998
  *          Sec. 7.6 Intersections of Convex Polygons, page 253.
  *
  * The routine takes (a list of) source cells and a target cell. It determines the
  * clipping points of the intersection between a source and the target cells using
  * polygon_clipping internally. In a second step areas are calculated for each
  * intersection described be the polygons. Areas are converted to weights. If a
  * target cell is fully covered by N source cells the N partial weights should add
  * up to one.
  *
  * The vertices of source and target cells can be either provides in a clockwise
  * or anticlockwise sense. However, the same sense must be used for source and
  * target cells.
  *
  * @param[in]  N                 number of source cells
  * @param[in]  source_cell       list of source cells
  * @param[in]  target_cell       target cell
  * @param[out] partial_weights   list of N partial weigths, one weight for each source-target intersection 
  *
  *
  * \remark Valid for convex cells only!
  *
 **/
void polygon_partial_weights ( unsigned N, struct grid_cell * source_cell, struct grid_cell target_cell, double * partial_weights );

/**
  * \brief destroys the memory of the polygon allocated by polygon_init
  *
  * @param[in]  N                 number of source cells
  *
 **/
void polygon_destroy ( unsigned const N );

#endif // CLIPPING_H
