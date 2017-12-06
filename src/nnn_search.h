/**
 * @file nnn_search.h
 * @brief Parallel n-nearest-neighbour search
 *
 * Structs and interfaces to do a parallel n-nearest-neighbour search on a
 * domain
 *
 * @copyright Copyright  (C)  2017 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 *         Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 *             Thomas Jahns <jahns@dkrz.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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

#ifndef NNN_SEARCH_H
#define NNN_SEARCH_H

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "communicator.h"
#include "domain.h"
#include "points.h"
#include "mask.h"

/**
 * contain the information for one point that was found for a request point
 */
struct result_point {
  double cos_angle; //!< cosine of angle between the request and result point
  int global_id;    //!< global id of the point

  int is_local;    //!< true if the point is available in the local domain

  union {

     struct {
        unsigned local_id;
        unsigned subdomain_id;
     } local;

     struct {
        int rank;
     } remote;
  } data;          //!< specific information on the source point (depends on
                   //!< whether the point is locally available or not)
};

/**
 * contains all temporary search specific data for one request point
 */
struct request_point {

   int global_id;            //!< global id of the request point
   double coordinate_xyz[3]; //!< coordinates of request point

   double cos_angle; //!< cosine of angle between the request point and the
                     //!< furthest result point

   struct result_point * results;   //!< the points found for the request point
   unsigned num_found_points;       //!< number of found points
};

struct nnn_search;

/**
 * constructs a search object that allows a parallel n-nearest-neighbour search
 * within the provided domain
 * @param[in] domain
 * @param[in] unique_string string that is unique for this search object
 * @param[in] points        points containing the locations
 * @param[in] masks         mask for the points (if no mask is to be used, pass
 *                          NULL)
 * @param[in] num_pointsets number of point sets
 * @param[in] points_idx    which points set of the domain is to be used for the
 *                          search
 * @returns nnn_search object
 *
 * \remark the call to this routine is collective
 * \remark unique_string needs to be identical on all processes collectively
 *         calling this routine
 */
struct nnn_search * yac_nnn_search_new(
  struct domain * domain, const char * unique_string, struct points *** points,
  struct mask *** masks, unsigned num_pointsets, unsigned points_idx);

/**
 * initiated a parallel n-nearest-neighbour search
 * @param[in] search
 * @param[in] n                 number of nearest neighbours
 * @param[in] num_points        number of points
 * @param[in] coordinates_x     longitude coordinates of all points
 * @param[in] coordinates_y     latitude coordinates of all points
 * @param[in] global_ids        global_ids for each point
 * @param[in] user_data         a pointer that is passed to callback
 * @param[in] callback          pointer to a routine that is called once the
 *                              n-nearest-neighbour search is completed, it
 *                              receives as an argument the result from the
 *                              search
 *
 * \remark the user has to ensure that no search is active for this search
 *         object
 * \remark a call \ref yac_nnn_search_wait blocks until the search is complete
 * \remark the user is responsible for freeing the results passed to the
 *         callback routine (see \ref yac_nnn_search_free_request_points)
 */
void yac_nnn_search_do_search(struct nnn_search * search, unsigned n,
  size_t num_points, double * coordinates_x, double * coordinates_y,
  int * global_ids, void * user_data,
  void (*callback)(void * user_data, struct request_point*));

/**
 * frees all memory associated to an array of request_point's
 * @param[in] request_points request_points to be freed
 * @param[in] num_point      number of request points
 *
 * \remark the user still needs to free the request_points pointer after calling
 * this routine
 */
void yac_nnn_search_free_request_points(
  struct request_point * request_points, size_t num_points);

/**
 * blocks until active search is finished, returns immediately if there was no
 * active search
 * @param[in] search
 * @return 1 if yac_nnn_search_wait actually had to wait for a message
 *         0 if no search was active or the search was already completed
 */
unsigned yac_nnn_search_wait(struct nnn_search * search);

/**
 * frees all memory associated to the n-nearest-neighbour search objext
 * @param[in] search
 *
 * \remark the user has to ensure that there are no actives searches and search
 *         results that are not yet retreived for this search object
 */
void yac_nnn_search_delete(struct nnn_search * search);

#endif // NNN_SEARCH_H
