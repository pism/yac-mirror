/**
 * @file global_search.h
 * @brief Structs and interfaces for the global search between two global domains
 *
 * The global search takes into acount information of adjacent domains which
 * reside on a different process. In this sense it considers the information
 * of the global grid (in other words: the complete compute domain) rather
 * than just the information located on the local process.  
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
 * along with YAC.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef GLOBAL_SEARCH_H
#define GLOBAL_SEARCH_H

/** \example test_global_search.c
 * This contains examples on how to use global search.
 */

#include "domain.h"
#include "communicator.h"

struct global_search_tags {

   unsigned global_search_extents_header;
   unsigned global_search_extents;
   unsigned global_search_grid_data_header;
   unsigned global_search_grid_data;
   unsigned global_search_results_header;
   unsigned global_search_results;
};

struct source_search_results {

  int global_id;
  int tgt_rank;
  struct domain * tgt_domain;
  int unsigned local_cell_id; // id in the local copy of the remote tgt domain

  unsigned ** overlapping_src_cells; // local ids of overlapping source cells
                                     // [subdomain id]
  unsigned * num_overlapping_src_cells_per_subdomain; // [subdomain id]
};

struct global_search {

   struct domain * local_domain;
   struct domain * remote_domains;
   unsigned * remote_domain_is_initialised;
   char * remote_domain_name;

   struct global_search_tags tags;

   unsigned local_domain_name_hash;

   unsigned local_domain_is_source;
   unsigned local_domain_is_target;

   struct bounding_circle * local_extents;
   unsigned num_local_extents;

   struct communicator * comm;

   unsigned num_same_domain_processes;
   unsigned num_other_domain_processes;

   unsigned * same_domain_ranks;
   unsigned * other_domain_ranks;

   // data of target domains
   struct dep_list * matching_local_cell_ids;
                                   //!< contains for all ranks in comm a dependency list
                                   //!< that contains for each local subdomain the local
                                   //!< ids of cells that have an overlap with the
                                   //!< respective remote process
                                   //!< (dimension [rank])

   // data of source domains
   unsigned * search_ids;  //!< search id (see \ref search_init) for each local %subdomain
   int *** global_tgt_ids; //!< contains the global ids of target cells that have an
                           //!< overlap with the local domain
                           //!< (dimension[remote process rank][local %subdomain index])
   struct dep_list ** cell_search_results; //!< contains for each target cell the
                                           //!< local ids of overlapping source cells
                                           //!< (dimension [remote process rank][local %subdomain index]) 

  int * overlapping_tgt_ranks; // contains ranks of all target processes that have an
                               // overlap with this source domain
  unsigned num_overlapping_tgt_processes;
  struct source_search_results * search_results; // contains search results for all target cells
                                                 // is sorted by the the global tgt id
  unsigned num_search_results; // number of entries in search_results
};

/**
 * initiates the global search between two global domains \n the initialisation is
 * asynchronous, a call to \ref enddef_global_search is necessary to ensure that the
 * global search is finished
 * @param[out] search object associated to the search
 * @param[in] local_domain %domain of the local process
 * @param[in] remote_domain_name name of the remote %domain
 * @param[in] comm %communicator containing the all processes of both global domains
 * @param[in] local_domain_is_source specifies whether the local %domain acts as a source
 * @param[in] local_domain_is_target specifies whether the local %domain acts as a target
 * @see enddef_global_search
 *
 * \remark it is valid to specify that the local %domain is both source an target
 * \remark the values for local_domain_is_source and local_domain_is_target must match with the values provided on the remote %domain
 */
void init_global_search(struct global_search * search,
                        struct domain * local_domain, char * remote_domain_name,
                        struct communicator * comm,
                        unsigned local_domain_is_source,
                        unsigned local_domain_is_target);

/**
 * blocks until the global search is finished
 * @param[in] search
 */
void enddef_global_search(struct global_search * search);

/**
 * returns the search id for a given %subdomain (only available on domains that are targets)
 * @param[in] search
 * @param[in] subdomain_idx index of the respective %subdomain
 * @return search_id for the grid of the specified %subdomain
 */
unsigned get_search_id(struct global_search const search,
                       unsigned subdomain_idx);

/**
 * determines whether the local source process has an overlap with a potential
 * target process
 * @param[in] search
 * @param[in] rank   rank of the potential target process
 * @return 0 if the other process is no target or has no overlap with the
 *         local process
 */
int source_process_has_overlap_with(struct global_search search,
                                    int rank);

/**
 * determines whether the local target process has an overlap with a potential
 * source process
 * @param[in] search
 * @param[in] rank   rank of the potential source process
 * @return 0 if the other process is no source or has no overlap with the
 *         local process
 */
int target_process_has_overlap_with(struct global_search search,
                                    int rank);

/**
 * returns the search results for a given %subdomain and rank
 * @param[in] search
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] rank of a process in the search %communicator
 * @return dependency list containing for all target cells that
 *         have an overlap with the local subdomain the matching
 *         local cell ids(only available on domains that are source)
 */
struct dep_list * get_search_results(struct global_search const search,
                                     unsigned subdomain_idx,
                                     unsigned rank);

/**
 * returns the global ids of the target cell that have an overlap with the given %subdomain
 * @param[in] search
 * @param[in] subdomain_idx index of the respective %subdomain
 * @param[in] rank of a process in the search %communicator
 * @return array containing the global ids of target cells that have an overlap with the
 *         local %subdomain (to be used together with the results returned by
 *         \ref get_search_results )
 */
int const * get_matching_global_tgt_ids(struct global_search const search,
                                        unsigned subdomain_idx,
                                        unsigned rank);

/**
 * returns a dependency list that contains for each local subdomain the local cell
 * ids that overlap with a source domain on the given rank (this routine is only
 * valid for target domains)
 * @param[in] search
 * @param[in] rank   rank of a process
 * @return           dependency list containing the overlapping local cell ids of each subdomain
 */
struct dep_list * get_matching_local_cell_ids(struct global_search const search,
                                              unsigned rank);

/**
 * results the search results for a given target cell
 * @param[in] search
 * @param[in] global_cell_id global id of target cell
 * @param[in] search results for the given target cell\n
 *            NULL if there matching local source cells were found
 */
struct source_search_results const * get_search_results_for_tgt_cell (
   struct global_search search, int global_cell_id);

/**
 * gets the search %communicator
 * @param[in] search
 * @return %communicator associated to search
 */
struct communicator * get_communicator(struct global_search search);

/**
 * gets the lowest rank of a process in the search %communicator that is part of the same global %domain as the local process
 * @param[in] search
 * @return lowest rank of a process in the search %communicator that is part of the same global %domain as the local process
 */
unsigned get_lowest_same_domain_rank(struct global_search search);

/**
 * gets the lowest rank of a process in the search %communicator that is part of the remote global %domain
 * @param[in] search
 * @return lowest rank of a process in the search %communicator that is part of the remote global %domain
 */
unsigned get_lowest_other_domain_rank(struct global_search search);

/**
 * get the name of the local domain
 * @param[in] search
 * @return name of the local domain
 */
char const * get_local_domain_name(struct global_search search);

/**
 * returns the local domain
 * @param[in] search
 * @return local domain
 */
struct domain * get_local_domain(struct global_search search);

/**
 * get the name of the remote domain
 * @param[in] search
 * @return name of the remote domain
 */
char const * get_remote_domain_name(struct global_search search);

/**
 * after enddef_global_search was called for the given global search object,
 * this routine returns a remote domain that for a given rank.
 * @param[in] search
 * @param[in] remote_domain_rank rank of the remote process
 * @return copy of domain from remote process\n
 *         NULL if the remote domain does not overlap with the local one
 * @remarks the returned domain may only contain the cells of the remote domain
 *          that overlap with the local data
 */
struct domain * get_remote_domain(struct global_search search,
                                  unsigned remote_domain_rank);

/**
 * frees all memory associated to the global search structure
 * @param[in] search
 */
void free_global_search(struct global_search * search);

#endif // GLOBAL_SEARCH_H
