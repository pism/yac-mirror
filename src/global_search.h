#ifndef GLOBAL_SEARCH_H
#define GLOBAL_SEARCH_H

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

struct global_search {

   struct domain * local_domain;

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
   unsigned * search_ids;
   struct dep_list ** cell_search_results;

   struct grid * src_grids;
   int ** src_grids_global_ids;

   // data of source domains
   int ** matching_global_cell_ids; // contains for all ranks in comm an array with
                                    // the global ids of the cells that have an
                                    // overlap with cells on the remote process
   unsigned * num_matching_cells; // contains for each rank the number of matching cells
};

void init_global_search(struct global_search * search,
                        struct domain * local_domain, char * remote_domain_name,
                        struct communicator * comm,
                        unsigned local_domain_is_source,
                        unsigned local_domain_is_target);

void enddef_global_search(struct global_search * search);

unsigned get_search_id(struct global_search const search,
                       unsigned subdomain_idx); // returns the search id for a
                                                // given subdomain (only
                                                // available on domains that
                                                // are targets)

struct const_dep_list * get_search_results(struct global_search const search,
                                           unsigned subdomain_idx,
                                           unsigned rank);
                                                // returns for a given subdomain
                                                // and rank the search results,
                                                // which contains for each local
                                                // cell the global ids of
                                                // overlaping cells of the
                                                // remote grid (only available on
                                                // domains that are targets)

unsigned get_num_matching_cells(struct global_search const search,
                                unsigned rank); // returns for a given rank the
                                                // number of local cells that
                                                // overlap with any cell on the
                                                // remote domain
int const * get_matching_global_cell_ids(struct global_search const search,
                                         unsigned rank);
                                           // returns for a given rank the
                                           // global ids of the local cells
                                           // that overlap with ony cell
                                           // on the remote domain

struct communicator * get_communicator(struct global_search search);

unsigned get_lowest_same_domain_rank(struct global_search search);
unsigned get_lowest_other_domain_rank(struct global_search search);

void free_global_search(struct global_search * search);

#endif // GLOBAL_SEARCH_H
