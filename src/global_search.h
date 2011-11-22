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
   struct domain * remote_domains;
   unsigned * remote_domain_is_initialised;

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
   unsigned * search_ids; //!< search id (see \ref search_init) for each local subdomain
   struct dep_list ** cell_search_results; //!< contains for each local target cell the global ids of overlapping source cells (dimension [remote process rank][local subdomain index]) 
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

struct communicator * get_communicator(struct global_search search);

unsigned get_lowest_same_domain_rank(struct global_search search);
unsigned get_lowest_other_domain_rank(struct global_search search);

void free_global_search(struct global_search * search);

#endif // GLOBAL_SEARCH_H
