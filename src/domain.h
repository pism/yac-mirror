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
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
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
   int global_mapping_corner_generated;
   //! contains mapping information for cells
   struct global_mapping cell;
   int global_mapping_cell_generated;
   //! contains mapping information for edges
   struct global_mapping edge;
   int global_mapping_edge_generated;

   //! is the grid provided by the user or automatically generated (e.g. by \ref unpack_subdomain)
   unsigned grid_by_user;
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
   //! are the subdomain provided by the user or automatically generate (e.g. by \ref yac_unpack_domain)
   unsigned subdomains_by_user;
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
void yac_init_subdomain_unstruct(struct subdomain * subdomain,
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
void yac_init_domain(struct domain * domain, struct communicator * comm,
                     struct subdomain ** subdomains, unsigned num_subdomains,
                     char * domain_name);

/**
 * gets the number of subdomains
 * @param[in] domain
 * @return number of subdomains in %domain
 */
unsigned yac_get_num_subdomains(struct domain * domain);

/**
 * finalises the setting up of a domain
 * (this routine blocks until the communication with processes having neighbour subdomains is finished)
 * @param[in] domain
 * @see yac_init_domain
 */
void yac_enddef_domain(struct domain * domain);

/**
 * gets the name of the domain
 * @param[in] domain
 * @return name of the domain
 */
const char * yac_get_domain_name(struct domain * domain);

struct basic_grid_data * yac_get_basic_grid_data(struct domain * domain);

/**
 * frees memory associated the a %domain
 * @param[in] domain
 */
void yac_free_domain(struct domain * domain);

#endif // DOMAIN_H

