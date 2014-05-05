/**
 * @file domain.h
 * @brief Structs and interfaces to handle domains and subdomains 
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

#ifndef DOMAIN_H
#define DOMAIN_H

/** \example test_domain.c
 * This contains some examples on how to use struct domain and struct subdomain.
 */

#include "grid.h"
#include "communicator.h"
#include "points.h"
#include "dep_list.h"
#include "data_exchange.h"
#include "geometry.h"

/**
 * contains information global mapping of the local points, which points are part of the
 * halo, and on which processes these are located on
 */
struct global_mapping {

   //! contains for each point in the subdomain the global id
   int * global_ids;
   //! contains for each point in the subdomain the rank
   unsigned * global_ranks;
   //! contains a sorted list of local indices of all halo points
   unsigned * all_halo_points;
   //! contains the halo points that are required from each rank
   struct dep_list halo_points;
};

/**
 * subdomain(block) containing a local part of the global grid and its mapping into the
 * global domain
 */
struct subdomain {

   //! local grid (contains halo data)
   struct grid * grid;
   //! contains mapping information for corners
   struct global_mapping corner;
   //! contains mapping information for cells
   struct global_mapping cell;
   //! contains mapping information for edges
   struct global_mapping edge;

   //! are the global id arrays provided by the user or automatically generated (e.g. by \ref unpack_subdomain)
   unsigned global_ids_by_user;
   //! is the grid provided by the user or automatically generated (e.g. by \ref unpack_subdomain)
   unsigned grid_by_user;
};

/**
 * contains information for updating halo defined for the local grid
 */
struct halo_exchange_data {

   //! information on how to update the halos for the corners
   struct data_exchange corners;
   //! information on how to update the halos for the cells
   struct data_exchange cells;
   //! information on how to update the halos for the edges
   struct data_exchange edges;
};

/**
 * contains information on the part of the global data %domain that is processed by the
 * local process
 */
struct domain {

   //! name of the global %domain (all processes that are part of the same global %domain have to provide the same name)
   char * name;

   //! communicator containing all processes that have a part of the global %domain
   struct communicator * comm;

   //! array with pointers to the %subdomains(blocks) of the local data of the global %domain
   struct subdomain ** subdomains;
   //! number of %subdomains
   unsigned num_subdomains;
   //! are the subdomain provided by the user or automatically generate (e.g. by \ref unpack_domain)
   unsigned subdomains_by_user;

   //! information on how to update halo data
   struct halo_exchange_data halo_exchange;
   //! is the halo exchange data available
   unsigned halo_exchange_available;
};

/**
 * initiates a subdomain making no assumption on the underlying grid data
 * @param[out] subdomain %subdomain to be initialised
 * @param[in] grid pointer to valid %grid structure
 * @param[in] comm communicator containing all processes that are part of the same global %domain
 * @param[in] global_corner_ids global ids for all corners in %grid
 * @param[in] corner_is_on_rank contains a the rank of the process in comm on which the respective point can be found on (local points have a rank == -1)
 * @param[in] global_cell_ids global ids for all cells in %grid
 * @param[in] cell_is_on_rank contains a the rank of the process in comm on which the respective point can be found on (local points have a rank == -1)
 * @param[in] global_edge_ids global ids for all edges in %grid
 * @param[in] edge_is_on_rank contains a the rank of the process in comm on which the respective point can be found on (local points have a rank == -1)
 *
 * \remark the position of each point in the global_*_ids and *_is_on_rank array matches its respective local id
 * \remark if not needed that user can provide NULL for global_*_ids and its matching *_is_on_rank array
 * \remark the routine makes no copy of the arrays associated with the global_*_ids and *_is_on_rank arrays, pointers to global_*_ids are stored internally for later use
 */
void init_subdomain_unstruct(struct subdomain * subdomain,
                             struct grid * grid,
                             struct communicator * comm,
                             int * global_corner_ids,
                             unsigned * corner_is_on_rank,
                             int * global_cell_ids,
                             unsigned * cell_is_on_rank,
                             int * global_edge_ids,
                             unsigned * edge_is_on_rank);

//void init_subdomain_reg2d(struct subdomain * subdomain,
//                          struct grid * grid;
//                          unsigned global_offsets[2]);

/**
 * initiates a domain (a call to enddef_domain is required to finialise the setting up of the %domain)
 * @param[out] domain %domain to be initialised
 * @param[in] comm communicator containing all processes that are part of the same global %domain (the other processes must provide the same communicator)
 * @param[in] subdomains array containing pointers to all subdomains that the %domain is comprised of
 * @param[in] num_subdomains number of subdomains
 * @param[in] domain_name name of the global %domain (all other processes being part of the same %domain need to provide the same name)
 * @see enddef_domain
 */
void init_domain(struct domain * domain, struct communicator * comm,
                 struct subdomain ** subdomains, unsigned num_subdomains,
                 char * domain_name);

/**
 * gets the number of subdomains
 * @param[in] domain
 * @return number of subdomains in %domain
 */
unsigned get_num_subdomains(struct domain * domain);

/**
 * gets the communicator of the given domain
 * @param[in] domain
 * @return communicator of the domain
 */
struct communicator * get_domain_comm(struct domain * domain);

/**
 * gets the range of the global ids of a domain
 * @param[in] domain
 * @param[out] ranges lower and upper bound of global ids for all subdomains
 * @param[in] data_location indicates whether the user wants the global id ranges of the corners, cells, or edges
 *
 * \remark the user must ensure that the array associated with ranges has at least a size of 2*num_subdomains
 */
void get_global_id_ranges(struct domain * domain, int * ranges,
                          enum location data_location);

/**
 * gets the number of points of a subdomain
 * @param[in] domain
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] data_location indicates whether the user wants the number of corners, cells, or edges
 * @return number of points
 */
unsigned get_subdomain_data_size(struct domain * domain, unsigned subdomain_idx,
                                 enum location data_location);

/**
 * gets the grid data structure of a subdomain
 * @param[in] domain
 * @param[in] subdomain_idx index of the respective %subdomain
 * @return grid of the specified subdomain
 */
struct grid * get_subdomain_grid(struct domain domain, unsigned subdomain_idx);

/**
 * gets a array containing all global ids of a subdomain
 * @param[in] domain
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] data_location indicates whether the user wants the global ids of the corners, cells, or edges
 * @return array containing global ids
 */
int const * get_global_ids(struct domain * domain, unsigned subdomain_idx,
                           enum location data_location);

/**
 * gets a array containing the ranks for all points of a subdomain
 * @param[in] domain
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] data_location indicates whether the user wants the ranks of the corners, cells, or edges
 * @return array containing ranks
 */
unsigned const * get_global_ranks(struct domain * domain,
                                  unsigned subdomain_idx,
                                  enum location data_location);

/**
 * checks whether a point is part of a halo
 * @param[in] domain
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] location location of the point
 * @param[in] local_id local id of the point to be checked
 * @param[out] rank rank of process on which the point is located
 * @return 0 if the point is no halo point
 *
 * \remark rank == NULL is valid, in this case no rank is returned
 */
unsigned is_halo_value(struct domain * domain, unsigned subdomain_idx,
                       enum location location, unsigned local_id, unsigned * rank);

/**
 * searches for values (on points or cells) in a subdomain that have global ids matching a given index range
 * @param[in] domain
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] data_location indicates whether the user want the points of the corners, cell, or edges
 * @param[in] index_range array containing the global id range (index_rank[0] <= global_id <= index_range[1])
 * @param[in,out] buffer matching global ids are written to this buffer (if required the buffer is reallocated)
 * @param[in] buffer_offset number of elements already in the buffer (this data is not overwritten by this routine)
 * @param[out] data_size number of elements added to the buffer by this routine
 * @param[in,out] buffer_size size of buffer (this is adjusted in case this routine reallocates buffer)
 * @param[in] include_remote_points indicates whether this routine is supposed to take halo points into account
 *
 * \remark *buffer == NULL and *buffer_size = 0 are valid values
 */
void get_matching_global_ids(struct domain * domain, unsigned subdomain_idx,
                             enum location data_location, int * index_range,
                             int ** buffer, unsigned buffer_offset,
                             unsigned * data_size, unsigned * buffer_size,
                             unsigned include_remote_points);

/**
 * matches a set of given global ids with the ones available in a subdomains
 * @param[in] domain
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] data_location indicates whether the user wants the points of the corners, cells, or edges
 * @param[in] global_ids array of global ids this routine is supposed to search for in the subdomain (the routine assumes that the global ids are sorted in ascending order)
 * @param[in] num_global_ids number of global ids in global_ids
 * @param[out] matching_ids global ids of the local domain that match an id in global_ids
 * @param[out] matching_ids_idx indices in global_ids of the matching global ids
 * @param[out] num_matching_ids number of matching global ids found in the %subdomain
 * @param[out] local_ids local ids of the matching points
 * @param[in] include_remote_points indicates whether this routine is supposed to take halo points into account
 *
 * \remark the user needs to provide the arrays for matching_ids, matching_ids_idx, and local_ids (these need to be big enough)
 * \remark the user can provide NULL for matching_ids, matching_ids_idx, and local_ids, in the case the respective information is not returned
 */
void match_global_ids(struct domain * domain, unsigned subdomain_idx,
                      enum location data_location, int const * global_ids,
                      unsigned num_global_ids, int * matching_ids,
                      unsigned * matching_ids_idx, unsigned * num_matching_ids,
                      unsigned * local_ids, unsigned include_remote_points);

/**
 * finalises the setting up of a domain
 * (this routine blocks until the communication with processes having neighbour subdomains is finished)
 * @param[in] domain
 * @see init_domain
 */
void enddef_domain(struct domain * domain);

/**
 * gets the number of halo points of a subdomain for a given rank
 * @param[in] subdomain
 * @param[in] data_location indicates whether the user wants the halo points of the corners, cell, or edges
 * @param[in] rank the rank of a process in the domain communicator
 * @return number of halo points that are located on the process with the given rank
 * @see get_halo_points
 */
unsigned get_num_halo_points(struct subdomain subdomain, enum location data_location,
                             unsigned rank);

/**
 * gets the number of halo points of a subdomain
 * @param[in] domain
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] data_location indicates whether the user wants the halo points of the corners, cell, or edges
 * @return number of halo points
 */
unsigned get_num_total_halo_points(struct domain * domain,
                                   unsigned subdomain_idx,
                                   enum location data_location);

/**
 * gets the halo points of a subdomain for a given rank
 * @param[in] subdomain
 * @param[in] data_location indicates whether the user wants the halo points of the corners, cell, or edges
 * @param[out] global_ids array containing the global ids of points the are located on the process with the given rank
 * @param[out] local_ids array containing the local ids of points the are located on the process with the given rank
 * @param[in] rank the rank of a process in the domain communicator
 * @see get_num_halo_points
 *
 * \remark the user is responsible for providing arrays that are big enough for global_ids and local_ids
 * \remark the user can provide NULL for global_ids and local_ids, in that case the respective information is not returned
 */
void get_halo_points(struct subdomain subdomain, enum location data_location,
                     int * global_ids, unsigned * local_ids, unsigned rank);

/**
 * performs a synchronous halo update operation \n
 * "data" contains pointers to the data arrays of each %subdomain(block) associated with
 * the given domain \n
 * halo data for other processes is read and halo data from other processes is written
 * from/to the respective positions in the arrays pointed to by "data"
 * @param[in] domain
 * @param[in,out] data array of pointers to arrays containing the point data for each %subdomain
 * @param[in] data_location indicates whether the user provided the data of the corners, cell, or edges
 * @see update_halo_data_async
 */
void update_halo_data(struct domain domain, double ** data,
                      enum location data_location);

/**
 * performs a asynchronous halo update operation (the routine does not wait for the completion of the halo update) \n
 * "data" contains pointers to the data arrays of each %subdomain(block) associated with
 * the given domain \n
 * halo data for other processes is read and halo data from other processes is written
 * from/to the respective positions in the arrays pointed to by "data"
 * @param[in] domain
 * @param[in,out] data array of pointers to arrays containing the point data for each %subdomain
 * @param[in] data_location indicates whether the user provided the data of the corners, cell, or edges
 * @see update_halo_data_sync
 *
 * \remark a call to update_halo_data_sync finishes the update operation, until then the memory associated to data should not be accessed
 */
void update_halo_data_async(struct domain domain, double ** data,
                            enum location data_location);

/**
 * blocks until a previously initiated asynchronous halo update operation with the same
 * data location is completed
 * @param[in] domain
 * @param[in] data_location indicates whether a halo update for corners, cells, or edges is supposed to be completed
 */
void update_halo_data_sync(struct domain domain, enum location data_location);

/**
 * gets the extents of a subdomain
 * @param[in] domain
 * @param[out] extents extents of all subdomains (the user should provide an array big enough for all subdomains)
 */
void get_subdomain_extents(struct domain domain,
                           struct bounding_circle * extents);

/**
 * gets all cells of a domain that have an overlap with the given extent
 * @param[in] domain
 * @param[in] extent extent against which the cells of the domain are being tested
 * @param[in,out] matching_cells array containing the matching cells (if required the array will be reallocated)
 * @param[in,out] curr_matching_cells_array_size size of matching_cells array (if the matching_cells array is reallocated the size will be updated as well)
 * @param[in,out] global_ids global ids of the cells being found (if required the array will be reallocated)
 * @param[in,out] curr_global_ids_array_size size of global_ids array (if the global_ids array is reallocated the size will be updated as well)
 * @param[out] num_matching_cells number of found cells
 * @param[in] offset number of elements already in matching_cells and global_ids (these elements will not be overwritten)
 *
 * \remark *matching_cells == NULL and *curr_matching_cells_array_size == 0 are valid inputs
 * \remark *global_ids == NULL and *curr_global_ids_array_size are valid inputs
 * \remark if matching_cells == NULL or global_ids == NULL the respective data will not be returned by this routine
 */
void get_matching_domain_cells(struct domain domain,
                               struct bounding_circle extent,
                               struct grid_cell ** matching_cells,
                               unsigned * curr_matching_cells_array_size,
                               int ** global_ids,
                               unsigned * curr_global_ids_array_size,
                               unsigned * num_matching_cells,
                               unsigned offset);

/**
 * packs a domain into a double and int buffer
 * @param[in] domain
 * @param[in] global_cell_ids global ids of cells that are to be packed (packed domain might contain more cells)
 * @param[in] num_global_cell_ids size of global_cell_ids array
 * @param[out] dble_buf contains double data of the %domain (is allocated by this routine)
 * @param[out] dble_buf_size number of elements packed into dble_buf (dble_buf might be bigger)
 * @param[out] int_buf contains integer data of the %domain (is allocated by this routine)
 * @param[out] int_buf_size number of elements packed into int_buf (int_buf might be bigger)
 * @see unpack_domain
 */
void pack_domain(struct domain * domain, int * global_cell_ids,
                 unsigned num_global_cell_ids, double ** dble_buf,
                 unsigned * dble_buf_size, int ** int_buf,
                 unsigned * int_buf_size);

/**
 * unpacks a domain that was previously packed by \ref pack_domain
 * @param[out] domain
 * @param[in] comm communicator that contains all processes that have a part of the same global %domain
 * @param[in] domain_name name of the respective global %domain
 * @param[in] dble_buf buffer containing double data of the packed %domain
 * @param[out] dble_buf_data_size number of elements the %domain occupied in dble_buf
 * @param[in] int_buf buffer containing integer data of the packed %domain
 * @param[out] int_buf_data_size number of elements the %domain occupied in int_buf
 *
 */
void unpack_domain(struct domain * domain, struct communicator * comm, char * domain_name,
                   double * dble_buf, unsigned * dble_buf_data_size, int * int_buf,
                   unsigned * int_buf_data_size);

/**
 * gets the name of the domain
 * @param[in] domain
 * @return name of the domain
 */
const char * get_domain_name(struct domain * domain);

/**
 * frees memory associated the a %domain
 * @param[in] domain
 */
void free_domain(struct domain * domain);

#endif // DOMAIN_H
