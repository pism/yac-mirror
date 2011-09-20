#ifndef DOMAIN_H
#define DOMAIN_H

#include "utils.h"
#include "grid.h"
#include "communicator.h"
#include "points.h"
#include "utils.h"

struct global_mapping {

   unsigned const * global_ids; // contains for each point in the subdomain
                                // the global id
   struct dep_list halo_points; // contains the halo points that are required
                                // from each rank
};

struct subdomain {

   struct grid * grid; // contains halo

   struct global_mapping corner, cell, edge; // contains mapping information
};

struct exchange_data {

   struct dep_list recv_points_per_subdomain; // contains for each block the local indices
                                              // of the points received in a halo update
                                              // operation
   struct dep_list send_points_per_subdomain; // contains for each block the local indices
                                              // that need to be sent in a halo update
                                              // operation
   unsigned * send_buffer_position; // contains the position in the send buffer for each
                                    // halo point being send in a halo update operation
   unsigned * recv_buffer_position;
};

struct halo_exchange_data {

   struct exchange_data corners, cells, edges;
};

struct init_counter {

   unsigned open_halo_acks;
   unsigned open_halo_fins;
   unsigned local_process_is_finished;
};

struct halo_tags {

   unsigned halo_corner_exchange_init;
   unsigned halo_cell_exchange_init;
   unsigned halo_edge_exchange_init;   
   unsigned halo_corner_exchange_init_ack;
   unsigned halo_cell_exchange_init_ack;
   unsigned halo_edge_exchange_init_ack;
   unsigned halo_corner_exchange;
   unsigned halo_cell_exchange;
   unsigned halo_edge_exchange;
   unsigned halo_finish;
};


struct domain {

   char * name;

   struct communicator * comm;

   struct subdomain ** subdomains;
   unsigned num_subdomains;

   struct halo_exchange_data * halo_exchange_data; // contains information per rank on
                                                   // the points that need to be exhange
                                                   // in a halo update operation

   struct halo_tags tags;
   struct init_counter init_counter;
};

void init_subdomain_unstruct(struct subdomain * subdomain,
                             struct grid * grid,
                             struct communicator comm,
                             unsigned const * global_corner_ids,
                             unsigned const * corner_is_on_rank, // non-halo points are marked by -1
                             unsigned const * global_cell_ids,
                             unsigned const * cell_is_on_rank, // non-halo points are marked by -1
                             unsigned const * global_edge_ids,
                             unsigned const * edge_is_on_rank); // non-halo points are marked by -1

//void init_subdomain_reg2d(struct subdomain * subdomain,
//                          struct grid * grid;
//                          unsigned global_offsets[2]);

void init_domain(struct domain * somain, struct communicator * comm,
                 struct subdomain ** subdomains, unsigned num_subdomains,
                 char * domain_name); // initialises a domain
                                      // every process in comm must have a part of
                                      // this domain
                                      // all processes initialising this domain must
                                      // provide the same communicator

unsigned get_num_subdomains(struct domain * domain);

void get_global_id_ranges(struct domain * domain, unsigned * ranges,
                          enum location data_location);

unsigned get_subdomain_data_size(struct domain * domain, unsigned subdomain_idx,
                                 enum location data_location);

unsigned const * get_global_ids(struct domain * domain, unsigned subdomain_idx,
                                enum location data_location);

void get_matching_global_ids(struct domain * domain, unsigned subdomain_idx,
                             enum location data_location, unsigned * index_range,
                             unsigned ** buffer, unsigned buffer_offset,
                             unsigned * data_size, unsigned * buffer_size,
                             unsigned include_remote_points);

void match_global_ids(struct domain * domain, unsigned subdomain_idx,
                      enum location data_location, unsigned const * global_ids,
                      unsigned num_global_ids, unsigned * matching_ids,
                      unsigned * matching_ids_idx, unsigned * num_matching_ids,
                      unsigned * local_ids, unsigned include_remote_points);

void enddef_domain(struct domain domain); // blocks until all initialisation
                                          // processes initiated by
                                          // init_domain are completed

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

void free_exchange_data(struct exchange_data * data);
void free_domain(struct domain * domain);

#endif // DOMAIN_H
