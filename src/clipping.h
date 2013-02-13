/**
 * @file clipping.h
 * @brief Structs and interfaces for polygon clipping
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

#ifndef CLIPPING_H
#define CLIPPING_H

#include "points.h"

/** \example test_clipping.c
 * This contains some examples on how to use the polygon_clipping routine.
 */

struct polygon {
  unsigned M;                      //!< degree of the polynom
  struct point * vertex;           //!< M vertices in deg lon and deg lat of the polynom
};

struct polygons {
  unsigned maxTCv;                 //!< maximum number of target cell vertices
  unsigned maxPC;                  //!< already allocated memory for partial cells
  unsigned maxPCv;                 //!< maximum number of partial cell vertices
  unsigned initialised;            //!< number of initialised partial cells
  struct polygon * partial_cell;
  struct polygon target;
};

/**
  * \brief allocates the memory for the polygon
  *
  * Temporary memory for the polygon is allocated. The maximum size of the polygon is
  * determined by the number of edges of the source and target cells.
  *
  * @param[in] N            number of source cells
  * @param[in] source_cell  list of source cells
  * @param[in] target_cell  target cell
  * @param[in] polygons     struct containing polygons for target and partial area
  *
 **/
void polygon_init ( unsigned const N, struct grid_cell * source_cell, struct grid_cell target_cell, struct polygons *polygons );

/**
  * \brief cell clipping to get the polygon describing the intersections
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
  * @param[in] polygons     struct containing polygons for target and partial area
  *
  * \remark Valid for convex cells only!
  *
 **/
void polygon_clipping ( unsigned N,
                        struct grid_cell * source_cell,
                        struct grid_cell target_cell,
                        struct polygons *polygons );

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
  * @param[out] partial_weights   list of N partial weights, one weight for each source-target intersection
  * @param[in] polygons     struct containing polygons for target and partial area
  *
  *
  * \remark Valid for convex cells only!
  *
 **/
void polygon_partial_weights ( unsigned N,
                               struct grid_cell * source_cell,
                               struct grid_cell target_cell,
                               double * partial_weights,
                               struct polygons * polygons );

/**
  * \brief creates basic struct for the polygons
  *
  * @param[in] polygons     struct containing polygons for target and partial area
  *
 **/
void polygon_create ( struct polygons *polygons );

/**
  * \brief destroys the memory of the polygon allocated by polygon_init
  *
  * @param[in] polygons     struct containing polygons for target and partial area
  *
 **/
void polygon_destroy ( struct polygons *polygons );

/**
  * \brief correct interpolation weights
  *
  * Returns weights with a sum close to 1.0
  *
  * @param[in]  N                 number of source cells
  * @param[out] weight            list of N partial weights
  *
 **/
void correct_weights ( unsigned N, double * weight );

#endif // CLIPPING_H
