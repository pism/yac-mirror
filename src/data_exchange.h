#ifndef DATA_EXCHANGE_H
#define DATA_EXCHANGE_H

#include "communicator.h"
#include "global_grid.h"
#include "points.h"

enum data_exchange_type {

   DIRECT,
};

struct exchange_tags {

   unsigned global_ids_exchange_init;
   unsigned global_ids_exchange_ranges_send;
   unsigned global_ids_exchange_ranges_recv;
   unsigned global_ids_exchange_data_header_send;
   unsigned global_ids_exchange_data_header_recv;   
   unsigned global_ids_exchange_data_send;
   unsigned global_ids_exchange_data_recv;
   unsigned global_ids_exchange_results_send;
   unsigned global_ids_exchange_results_recv;
   unsigned send_data;
   unsigned recv_data;
};

struct data_exchange {

   enum data_exchange_type type;

   enum location data_location;

   struct exchange_data * data;

   struct communicator * comm;

   struct global_grid * local_grid;
   struct global_grid * remote_grid;

   unsigned local_grid_is_master;

   struct exchange_tags tags;
};

void init_direct_data_exchange(struct data_exchange * exchange,
                               struct global_grid * ggrid_local,
                               struct global_grid * ggrid_remote,
                               struct communicator * comm,
                               enum location data_location);
                        // this routine initialises a data exchange between two
                        // global grids which have the global index range
                        // this routine is collective and assumes:
                        //   - all process in comm have one of the two global
                        //     grids defined locally
                        //   - there are no parts of any of the two grids defined on a
                        //     process not contained in comm

void enddef_data_exchange(struct data_exchange * exchange);

void exchange_data_put(struct data_exchange exchange, double ** data);
void exchange_data_get(struct data_exchange exchange, double ** data);
void exchange_data_get_async(struct data_exchange exchange, double ** data);
void exchange_data_sync(struct data_exchange exchange);

void free_data_exchange(struct data_exchange * exchange);

#endif
