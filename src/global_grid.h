#ifndef GLOBAL_GRID_H
#define GLOBAL_GRID_H

#include "utils.h"
#include "grid.h"
#include "communicator.h"
#include "points.h"
#include "utils.h"

struct global_mapping {

   unsigned const * global_ids; // contains for each point in the grid block
                                // the global id
   struct dep_list halo_points; // contains the halo points that are required
                                // from each rank
};

struct local_grid_block {

   struct grid * grid; // contains halo

   struct global_mapping corner, cell, edge; // contains mapping information
};

struct exchange_data {

   struct dep_list recv_points_per_block; // contains for each block the local indices
                                          // of the points received in a halo update
                                          // operation
   struct dep_list send_points_per_block; // contains for each block the local indices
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

enum global_grid_type {
   LOCAL_GRID,
   REMOTE_GRID,
};

struct local_global_grid {

   struct local_grid_block ** local_blocks;
   unsigned num_local_blocks;

   struct halo_exchange_data * halo_exchange_data; // contains information per rank on
                                                   // the points that need to be exhange
                                                   // in a halo update operation

   struct halo_tags tags;
   struct init_counter init_counter;
};

struct remote_global_grid {
};

struct global_grid {

   char * name;

   struct communicator * comm;

   enum global_grid_type type;

   union {
      struct local_global_grid local;
      struct remote_global_grid remote;
   } type_dep_data;
};

void init_local_grid_block_unstruct(struct local_grid_block * block,
                                    struct grid * grid,
                                    struct communicator comm,
                                    unsigned const * global_corner_ids,
                                    unsigned const * corner_is_on_rank, // non-halo points are marked by -1
                                    unsigned const * global_cell_ids,
                                    unsigned const * cell_is_on_rank, // non-halo points are marked by -1
                                    unsigned const * global_edge_ids,
                                    unsigned const * edge_is_on_rank); // non-halo points are marked by -1

//void init_grid_block_reg2d(struct local_grid_block * block,
//                             struct grid * grid;
//                             unsigned global_offsets[2]);

void init_global_grid(struct global_grid * ggrid, struct communicator * comm,
                      struct local_grid_block ** blocks, unsigned num_local_blocks,
                      char * grid_name); // initialises a global grid
                                         // every process in comm must have a part of
                                         // this global grid
                                         // all processes initialising this grid must
                                         // provide the same communicator

unsigned get_num_blocks(struct global_grid * ggrid);

void get_global_id_ranges(struct global_grid * ggrid, unsigned * ranges,
                          enum location data_location);

unsigned get_block_data_size(struct global_grid * ggrid, unsigned block_idx,
                             enum location data_location);

unsigned const * get_global_ids(struct global_grid * ggrid, unsigned block_idx,
                                enum location data_location);

void get_matching_global_ids(struct global_grid * ggrid, unsigned block_idx,
                             enum location data_location, unsigned * index_range,
                             unsigned ** buffer, unsigned buffer_offset,
                             unsigned * data_size, unsigned * buffer_size,
                             unsigned include_remote_points);

void match_global_ids(struct global_grid * ggrid, unsigned block_idx,
                      enum location data_location, unsigned const * global_ids,
                      unsigned num_global_ids, unsigned * matching_ids,
                      unsigned * matching_ids_idx, unsigned * num_matching_ids,
                      unsigned * local_ids, unsigned include_remote_points);

void init_remote_global_grid(struct global_grid * ggrid, char * grid_name);
                                                // initialises a remote global_grid
                                                // this grid is not allowed to be defined
                                                // locally

void enddef_global_grid(struct global_grid ggrid); // blocks until all initialisation
                                                   // processes initiated by
                                                   // init_global_grid are completed

void update_halo_data(struct global_grid ggrid, double ** data,
                      enum location data_location); // performs a synchronous halo update
                                                    // operation
                                                    // "data" contains pointers to the
                                                    // data arrays of each block
                                                    // associated with the given global
                                                    // grid
                                                    // halo data for other processes is
                                                    // read and halo data from other
                                                    // processes is written from/to
                                                    // the respective positions in the
                                                    // arrays pointed to by "data"

void update_halo_data_async(struct global_grid ggrid, double ** data,
                            enum location data_location); // initiates a halo update but
                                                          // returns instantly
                                                          // the memory associated with data
                                                          // is no be accessed until
                                                          // update_halo_data_sync is called
void update_halo_data_sync(struct global_grid ggrid, enum location data_location);
                                                          // blocks until a previously
                                                          // initiated asynchronous halo
                                                          // update operation with the same
                                                          // data location is completed

void free_exchange_data(struct exchange_data * data);
void free_global_grid(struct global_grid * ggrid);

#endif // GLOBAL_GRID_H
