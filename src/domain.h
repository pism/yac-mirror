#ifndef DOMAIN_H
#define DOMAIN_H

#include "utils.h"
#include "grid.h"
#include "communicator.h"
#include "points.h"
#include "utils.h"
#include "data_exchange.h"
#include "geometry.h"

struct global_mapping {

   int * global_ids;        // contains for each point in the subdomain
                            // the global id
   unsigned * global_ranks; // contains for each point in the subdomain
                                  // the rank
   struct dep_list halo_points;   // contains the halo points that are required
                                  // from each rank
};

struct subdomain {

   struct grid * grid; // contains halo

   struct global_mapping corner, cell, edge; // contains mapping information
};

struct halo_exchange_data {

   struct data_exchange corners, cells, edges;
};

struct domain {

   char * name;

   struct communicator * comm;

   struct subdomain ** subdomains;
   unsigned num_subdomains;

   struct halo_exchange_data halo_exchange;
};

void init_subdomain_unstruct(struct subdomain * subdomain,
                             struct grid * grid,
                             struct communicator comm,
                             int * global_corner_ids, // global ids of all corners
                             unsigned * corner_is_on_rank, // non-halo points are marked by -1
                             int * global_cell_ids,   // global ids of all cells
                             unsigned * cell_is_on_rank,   // non-halo points are marked by -1
                             int * global_edge_ids,   // global ids of all edges
                             unsigned * edge_is_on_rank);  // non-halo points are marked by -1

//void init_subdomain_reg2d(struct subdomain * subdomain,
//                          struct grid * grid;
//                          unsigned global_offsets[2]);

void init_domain(struct domain * somain, struct communicator * comm,
                 struct subdomain ** subdomains, unsigned num_subdomains,
                 char * domain_name); // initialises a domain
                                      // every process in comm must have a part of
                                      // this domain
                                      // all processes initialising this domain
                                      // must provide the same communicator

unsigned get_num_subdomains(struct domain * domain); // returns the number of
                                                     // subdomains in the given
                                                     // domain

void get_global_id_ranges(struct domain * domain, unsigned * ranges,
                          enum location data_location);
                          // returns the min and max of the global ids for each
                          // subdomain in the given domain
                          // the array associated with ranges needs to be at
                          // least a size of 2*num_subdomains

unsigned get_subdomain_data_size(struct domain * domain, unsigned subdomain_idx,
                                 enum location data_location);
                                 // returns the number of points for a given
                                 // subdomain

unsigned const * get_global_ids(struct domain * domain, unsigned subdomain_idx,
                                enum location data_location);
                                // returns the global ids of a given subdomain

void get_matching_global_ids(struct domain * domain, unsigned subdomain_idx,
                             enum location data_location, unsigned * index_range,
                             unsigned ** buffer, unsigned buffer_offset,
                             unsigned * data_size, unsigned * buffer_size,
                             unsigned include_remote_points);
                             // searches for points in the given subdomain that
                             // a global ids, which is within the given index range
                             // (index_rank[0] <= global_id <= index_range[1])
                             // the matching global ids are written to buffer
                             // with the provided offset
                             // the size of buffer is automatically adjusted if
                             // needed

void match_global_ids(struct domain * domain, unsigned subdomain_idx,
                      enum location data_location, unsigned const * global_ids,
                      unsigned num_global_ids, unsigned * matching_ids,
                      unsigned * matching_ids_idx, unsigned * num_matching_ids,
                      unsigned * local_ids, unsigned include_remote_points);
                     // matches global ids of the provided subdomain with the
                     // given array of global ids ("global_ids")
                     // returns the local ids of the matching points
                     // ("local_ids"), the matching global indices
                     // ("matching_ids"), and the position of the matching ids
                     // in the global_ids array ("matching_ids_idx")

void enddef_domain(struct domain * domain); // blocks until all initialisation
                                            // processes initiated by
                                            // init_domain are completed

unsigned get_num_halo_points(struct subdomain subdomain, enum location data_location,
                             unsigned rank); // returns the number of halo
                                             // points for the given subdomain
                                             // and given rank

void get_halo_points(struct subdomain subdomain, enum location data_location,
                     unsigned * global_ids, unsigned * local_ids, unsigned rank);
                                             // returns the local and global
                                             // ids of all halo points of the
                                             // given subdomain for the given
                                             // rank

void update_halo_data(struct domain domain, double ** data,
                      enum location data_location); // performs a synchronous halo update
                                                    // operation
                                                    // "data" contains pointers to the
                                                    // data arrays of each block
                                                    // associated with the given domain
                                                    // halo data for other processes is
                                                    // read and halo data from other
                                                    // processes is written from/to
                                                    // the respective positions in the
                                                    // arrays pointed to by "data"

void update_halo_data_async(struct domain domain, double ** data,
                            enum location data_location); // initiates a halo update but
                                                          // returns instantly
                                                          // the memory associated with data
                                                          // is no be accessed until
                                                          // update_halo_data_sync is called
void update_halo_data_sync(struct domain domain, enum location data_location);
                                                          // blocks until a previously
                                                          // initiated asynchronous halo
                                                          // update operation with the same
                                                          // data location is completed

void get_subdomain_extents(struct domain domain,
                           struct bounding_circle * extents);

void get_matching_domain_cells(struct domain domain,
                               struct bounding_circle extent,
                               struct grid_cell ** matching_cells,
                               unsigned * curr_matching_cells_array_size,
                               unsigned ** global_ids,
                               unsigned * curr_global_ids_array_size,
                               unsigned * num_matching_cells);

void free_domain(struct domain * domain);

#endif // DOMAIN_H
