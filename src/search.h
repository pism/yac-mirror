/**
 * @file search.h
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

#include "dep_list.h"
#include "grid.h"
#include "component.h"
#include "geometry.h"
#include "points.h"

/** \example test_bisection.c
 * These are some examples on how to use \ref bisection_search.
 */

/**
 * does a 1D bisection search for double precision data
 * @param[in]  data        data to be searched
 * @param[in]  data_length numberf of elements in data
 * @param[in]  axis_data   1D data array with continuous values in which
 *                         the elements of data are to be searched
 * @param[in]  axis_length number of points in axis_data
 * @param[out] position    position of elements of data in axis_data
 * @param[out] found       0 for elements of data that were not found in axis_data
 * @param[in]  period      if > 0 it indecates the period for cyclic behaviour
 *                         of elements in data
 */
void bisection_search (double const * data, unsigned data_length,
                       double const * axis_data, unsigned axis_length,
                       int * position, int * found, double period);

/**
 * does a 1D bisection search for integer data
 * @param[in]  data        data to be searched
 * @param[in]  data_length numberf of elements in data
 * @param[in]  axis_data   1D data array with continuous values in
 *                         which the elements of data are to be searched
 * @param[in]  axis_length number of points in axis_data
 * @param[out] position    position of elements of data in axis_data
 * @param[out] found       0 for elements of data that were not found in axis_data
 */
void bisection_search_int (int const * data, unsigned data_length,
                           int const * axis_data, unsigned axis_length,
                           int * position, int * found);

/**
 * initiates the search data for a grid
 * @param[in] grid_data
 * @return id which is used to identify the search data
 */
unsigned search_init (struct grid * grid_data);

/** \example test_cell_search.c
 * These are some examples on how to use \ref do_cell_search.
 */

/**
 * does a cell search \n determines for every target cell all overlapping source cells
 * @param[in]  grid_data        grid whose cells are searched in the grid
 *                              associated with search_id
 * @param[in]  search_id        id of search data of the grid on which the data
 *                              is to be searched
 * @param[out] tgt_to_src_cells dependency containing the mapping of target to
 *                              source cells
 */
void do_cell_search (struct grid const grid_data, unsigned const search_id,
                     struct dep_list * tgt_to_src_cells);

/** \example test_point_search.c
 * This contains examples on how to use the point search.
 */

/**
 * does a point search \n searches for source cells that match the target corners
 * @param[in]  grid_data        grid whose corners are search in the grid
 *                              associated with search_id
 * @param[in]  search_id        id of search data of the grid on which the data
 *                              is to be searched
 * @param[out] tgt_to_src_cells dependency list that contains for every target
 *                              grid corner the respective source cell index
 */
void do_point_search_c (struct grid const grid_data, unsigned const search_id,
                        struct dep_list * tgt_to_src_cells);

/**
 * does a point search \n searches for every target point the source cell into
 * which the point falls\n returns a dependency list that contains for every
 * target point the respective source cell index
 * @param[in]  x_coordinates    x coordinates of the target points
 * @param[in]  y_coordinates    y coordinates of the target points
 * @param[in]  num_points       number of target points
 * @param[in]  search_id        id of search data of the grid on which the data
 *                              is to be searched
 * @param[out] tgt_to_src_cells dependency list that contains for every target
 *                              point the respective source cell index
 */
void do_point_search_c2 (double * x_coordinates, double * y_coordinates,
                         unsigned num_points, unsigned const search_id,
                         struct dep_list * tgt_to_src_cells);
/**
 * does a point search \n searches for source cells that matches the target corners
 * @param[in]  grid_data            grid whose corners are search in the grid
 *                                  associated with search_id
 * @param[in]  search_id            id of search data of the grid on which the data
 *                                  is to be searched
 * @param[out] target_to_src_points dependency list that contains for every target
 *                                  grid corner the source grid corner indices of
 *                                  the matching cell
 */
void do_point_search_p (struct grid const grid_data, unsigned const search_id,
                        struct dep_list * target_to_src_points);

/**
 * does a point search\n searches for every target point the source cell into
 * which the point falls\n  returns a dependency list that contains for every
 * target point the indices of the corners of the respective source cell
 * @param[in]  x_coordinates        x coordinates of the target points
 * @param[in]  y_coordinates        y coordinates of the target points
 * @param[in]  num_points           number of target points
 * @param[in]  search_id            global search id associated to source grid
 * @param[out] target_to_src_points dependency list that contains for every target point
 *                                  the source points, that build the source cell into
 *                                  which the respective target point falls
 */
void do_point_search_p2 (double * x_coordinates, double * y_coordinates,
                         unsigned num_points, unsigned const search_id,
                         struct dep_list * target_to_src_points);
/**
 * does a point search\n searches for every source cell that matches the target corners\n
 * (source cells are built from the provided point set) \n
 * the results are returned in form of a dependency list that contains for every target
 * point the indices of the corners of the respective source cell
 * @param[in]  x_coordinates        x coordinates of the target points
 * @param[in]  y_coordinates        y coordinates of the target points
 * @param[in]  num_points           number of target points
 * @param[in]  search_id            global search id associated to source grid
 * @param[out] target_to_src_points dependency list that contains for every target point
 *                                  the source points, that build the source cell into
 *                                  which the respective target point falls
 * @param[in]  points               point set to be used for the search
 *                                  (points can have location type CELL or CORNER)
 * @see init_global_search
 */
void do_point_search_p3 (double * x_coordinates, double * y_coordinates,
                         unsigned num_points, unsigned const search_id,
                         struct dep_list * target_to_src_points,
                         struct points * points);

/**
 * frees all memory associated with a search_id
 * @param[in] search_id
 */
void free_search(unsigned search_id);

/**
 * End of the definition phase, invocation of the search
 *
 * @param[in] nbr_comps  number of components defined on the calling process
 * @param[in] comp_ids   list of component IDs as they are returned by yac_cdef_comp
 * @param[in] nbr_fields number of fields defined on the calling process
 * @param[in] field_ids  list of field IDs as they are returned by yac_cdef_field
 */
int start_search (int nbr_comps, int * comp_ids, int nbr_fields, int * field_ids );
