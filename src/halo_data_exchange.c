#include <stdlib.h>
#include <string.h>

#include "domain.h"
#include "data_exchange.h"
#include "halo_data_exchange.h"

struct halo_exchange_tags {

   unsigned halo_exchange_init;
   unsigned halo_exchange_init_ack;
   unsigned halo_finish;
};

struct halo_data_exchange {

   // init counter
   unsigned open_halo_acks;
   unsigned open_halo_fins;
   unsigned local_process_is_finished;

   struct halo_exchange_tags tags;

   struct domain * domain;

   enum location data_location;
};

void halo_data_exchange_recv_callback(struct communicator * comm,
                                      struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;
   struct halo_data_exchange * halo_exchange;
   struct domain * domain;

   exchange = user_data;
   halo_exchange = exchange->child.child_data;
   domain = halo_exchange->domain;

   unsigned src_rank = msg.src_rank;

   unsigned * local_ids;

   local_ids = malloc(msg.count * sizeof(*local_ids));

   unsigned * buffer_position;

   buffer_position = malloc(msg.count * sizeof(*buffer_position));

   unsigned * num_points_per_subdomain;

   num_points_per_subdomain = malloc(domain->num_subdomains *
                                     sizeof(*num_points_per_subdomain));

   unsigned offset = 0;

   unsigned i, num_points, data_size;

   data_size = 0;

   for (i = 0; i < domain->num_subdomains; ++i) {

      get_matching_local_points(*(domain->subdomains[i]),
                                halo_exchange->data_location,
                                msg.buffer, msg.count,
                                local_ids+offset, &num_points,
                                buffer_position + offset);

      switch (halo_exchange->data_location) {
         case (CORNER):
            data_size += get_num_grid_corners(*(domain->subdomains[i]->grid));
            break;
         case (CELL):
            data_size += get_num_grid_cells(*(domain->subdomains[i]->grid));
            break;
         case (EDGE):
            data_size += get_num_grid_edges(domain->subdomains[i]->grid);
            break;
      };
      offset += num_points;
      num_points_per_subdomain[i] = num_points;
   }

   exchange->data[src_rank].send_buffer_position = buffer_position;
   set_dependencies(&(exchange->data[src_rank].send_points_per_subdomain),
                    domain->num_subdomains, num_points_per_subdomain, local_ids);

   // send acknowledgment message
   unsigned dummy = 0;
   comm_bsend(&dummy, 1, COMM_UINT, msg.src_rank,
              halo_exchange->tags.halo_exchange_init_ack, comm);

   // set up new request in case there are other data exchange messages
   comm_recv_callback(data_size, COMM_UINT, COMM_ANYSOURCE, msg.tag,
                      comm, exchange, halo_data_exchange_recv_callback, NULL);
}

void send_halo_finish_messages(struct data_exchange * exchange) {

   struct halo_data_exchange * halo_exchange;

   halo_exchange = exchange->child.child_data;

   unsigned i;
   unsigned comm_size;
   unsigned comm_rank;
   unsigned dummy = 0;

   comm_size = get_comm_size(*(exchange->comm));
   comm_rank = get_comm_rank(*(exchange->comm));

   for (i = 0; i < comm_size; ++i)
      if (i != comm_rank)
         comm_bsend(&dummy, 1, COMM_UINT, i, halo_exchange->tags.halo_finish,
                    exchange->comm);
}

void halo_data_exchange_recv_callback_ack(struct communicator * comm,
                                          struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;
   struct halo_data_exchange * halo_exchange;

   exchange = user_data;
   halo_exchange = exchange->child.child_data;

   if (halo_exchange->open_halo_acks == 0) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   halo_exchange->open_halo_acks--;

   if (halo_exchange->open_halo_acks == 0 &&
       halo_exchange->local_process_is_finished) {

      // send finish messages
      send_halo_finish_messages(exchange);
   }
}

void set_up_halo_request_handler(struct data_exchange * exchange) {

   struct halo_data_exchange * halo_exchange;

   halo_exchange = exchange->child.child_data;

   unsigned data_size;

   unsigned i;

   data_size = 0;

   for (i = 0; i < halo_exchange->domain->num_subdomains; ++i) {

      switch (halo_exchange->data_location) {
         case(CORNER):
            data_size += get_num_grid_corners(*(halo_exchange->domain->subdomains[i]->grid));
            break;
         case(CELL):
            data_size += get_num_grid_cells(*(halo_exchange->domain->subdomains[i]->grid));
            break;
         case(EDGE):
            data_size += get_num_grid_edges(halo_exchange->domain->subdomains[i]->grid);
            break;
      };
   }

   comm_recv_callback(data_size, COMM_UINT, COMM_ANYSOURCE,
                      halo_exchange->tags.halo_exchange_init, exchange->comm,
                      exchange, halo_data_exchange_recv_callback, NULL);
}
 
void send_halo_request_to_remote(struct data_exchange * exchange) {

   struct halo_data_exchange * halo_exchange;
   struct domain * domain;

   halo_exchange = exchange->child.child_data;
   domain = halo_exchange->domain;

   // generate a list which contains for each rank in comm the global ids of
   // local halo points

   unsigned comm_size;

   comm_size = get_comm_size(*(exchange->comm));

   unsigned * num_halo_points_per_rank;
   unsigned ** num_halo_points_per_rank_per_subdomain;
   unsigned ** local_halo_points_per_rank_per_subdomain;

   num_halo_points_per_rank = calloc(comm_size, sizeof(*num_halo_points_per_rank));
   num_halo_points_per_rank_per_subdomain = malloc(comm_size * sizeof(*num_halo_points_per_rank_per_subdomain));

   unsigned i, j;

   for (i = 0; i < comm_size; ++i) {

      num_halo_points_per_rank_per_subdomain[i] =
         malloc(domain->num_subdomains *
                sizeof(**num_halo_points_per_rank_per_subdomain));

      for (j = 0; j < domain->num_subdomains; ++j) {

         num_halo_points_per_rank_per_subdomain[i][j] =
            get_num_halo_points(*(domain->subdomains[j]),
                                halo_exchange->data_location, i);

         num_halo_points_per_rank[i] +=
            num_halo_points_per_rank_per_subdomain[i][j];
      }
   }

   unsigned max_buffer_size = 0;

   for (i = 0; i < comm_size; ++i) {

      if (num_halo_points_per_rank[i] > max_buffer_size)
         max_buffer_size = num_halo_points_per_rank[i];
   }

   if (max_buffer_size == 0) {
      free(num_halo_points_per_rank);
      for (i = 0; i < comm_size; ++i)
         free(num_halo_points_per_rank_per_subdomain[i]);
      free(num_halo_points_per_rank_per_subdomain);
      return;
   }

   local_halo_points_per_rank_per_subdomain = malloc(comm_size * sizeof(*local_halo_points_per_rank_per_subdomain));

   for (i = 0; i < comm_size; ++i) {

      if (num_halo_points_per_rank[i] == 0)
         local_halo_points_per_rank_per_subdomain[i] = NULL;
      else
         local_halo_points_per_rank_per_subdomain[i] = malloc(num_halo_points_per_rank[i] * sizeof(**local_halo_points_per_rank_per_subdomain));
   }

   unsigned * buffer;

   buffer = malloc(max_buffer_size * sizeof(*buffer));

   // send the global halo indices to the respective processes

   for (i = 0; i < comm_size; ++i) {

      if (num_halo_points_per_rank[i] == 0) {

         free(num_halo_points_per_rank_per_subdomain[i]);
         continue;
      }

      unsigned offset = 0;

      // collect the global indices

      for (j = 0; j < domain->num_subdomains; ++j) {

         get_halo_points(*(domain->subdomains[j]),
                         halo_exchange->data_location, buffer+offset,
                         local_halo_points_per_rank_per_subdomain[i]+offset, i);

         offset += num_halo_points_per_rank_per_subdomain[i][j];
      }

      // send list
      comm_bsend(buffer, num_halo_points_per_rank[i], COMM_UINT, i,
                 halo_exchange->tags.halo_exchange_init, exchange->comm);

      // set up a receive to get acknowledgment
      halo_exchange->open_halo_acks++;
      comm_recv_callback(1, COMM_UINT, i, halo_exchange->tags.halo_exchange_init_ack,
                         exchange->comm, exchange,
                         halo_data_exchange_recv_callback_ack, NULL);

      // store receive list
      set_dependencies(&(exchange->data[i].recv_points_per_subdomain),
                       domain->num_subdomains, num_halo_points_per_rank_per_subdomain[i],
                       local_halo_points_per_rank_per_subdomain[i]);
      exchange->data[i].recv_buffer_position = malloc(offset * sizeof(exchange->data[i].recv_buffer_position[0]));
      for (j = 0; j < offset; ++j)
         exchange->data[i].recv_buffer_position[j] = j;
   }

   free(buffer);
   free(num_halo_points_per_rank);
   free(num_halo_points_per_rank_per_subdomain);
   free(local_halo_points_per_rank_per_subdomain);
}

void halo_init_finished_callback(struct communicator * comm,
                                 struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;
   struct halo_data_exchange * halo_exchange;

   exchange = user_data;
   halo_exchange = exchange->child.child_data;

   if (halo_exchange->open_halo_fins == 0) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   halo_exchange->open_halo_fins--;
}

void set_up_halo_finish_requests(struct data_exchange * exchange) {

   struct halo_data_exchange * halo_exchange;

   halo_exchange = exchange->child.child_data;

   unsigned i;
   unsigned comm_size;
   unsigned comm_rank;

   comm_size = get_comm_size(*(exchange->comm));
   comm_rank = get_comm_rank(*(exchange->comm));

   // set up receives for finish messages of other processes
   for (i = 0; i < comm_size; ++i)
      if (i != comm_rank)
         comm_recv_callback(1, COMM_UINT, i, halo_exchange->tags.halo_finish,
                            exchange->comm, exchange,
                            halo_init_finished_callback, NULL);
}

static void generate_tag_string(char * buf, char const * domain_name,
                                char const * type, char const * location,
                                char const * tag_str) {

   strcpy(buf, domain_name);
   strcat(buf, type);
   strcat(buf, location);
   strcat(buf, tag_str);
}

void generate_halo_exchange_tags(struct data_exchange * exchange,
                                 char * domain_name) {

   struct halo_data_exchange * halo_exchange;

   halo_exchange = exchange->child.child_data;

   char const * str_halo_exchange_init     = "halo data exchange initialisation";
   char const * str_halo_exchange_init_ack = "halo data exchange acknowledge";
   char const * str_halo_exchange          = "halo data exchange";
   char const * str_halo_finish            = "global grid halo initialisation finished";

   char const * str_corner = "corner";
   char const * str_cell   = "cell";
   char const * str_edge   = "edge";

   char const * str_halo = "halo";

   char const * str_location;

   switch (halo_exchange->data_location) {
      case CORNER:
         str_location = str_corner;
         break;
      case CELL:
         str_location = str_cell;
         break;
      case EDGE:
         str_location = str_edge;
         break;
   };

   unsigned max_str_buf_size;

   max_str_buf_size = strlen(domain_name) + strlen(str_halo_finish) +
                      strlen(str_halo) + strlen(str_corner) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, domain_name, str_halo, str_location, str_halo_exchange_init);
   halo_exchange->tags.halo_exchange_init = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, domain_name, str_halo, str_location, str_halo_exchange_init_ack);
   halo_exchange->tags.halo_exchange_init_ack = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, domain_name, str_halo, str_location, str_halo_finish);
   halo_exchange->tags.halo_finish = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, domain_name, str_halo, str_location, str_halo_exchange);
   exchange->tags.send_data = get_unique_comm_tag(*(exchange->comm), str_buf);
   exchange->tags.recv_data = exchange->tags.send_data;

   free(str_buf);
}

void enddef_halo_data_exchange(void * p_exchange) {

   struct data_exchange * exchange;
   struct halo_data_exchange * halo_exchange;

   exchange = p_exchange;
   halo_exchange = exchange->child.child_data;

   // wait until all local initialisation processes are finished
   comm_wait(exchange->comm, halo_exchange->tags.halo_exchange_init_ack);
   
   // wait until all processes are finished
   comm_wait(exchange->comm, halo_exchange->tags.halo_finish);

   // cancel request set up by "set_up_halo_request_handler"
   comm_cancel_recv(exchange->comm, halo_exchange->tags.halo_exchange_init);
}

void free_halo_data_exchange(void * p_exchange) {

   struct data_exchange * exchange;
   struct halo_data_exchange * halo_exchange;

   exchange = p_exchange;
   halo_exchange = exchange->child.child_data;

   free(halo_exchange);
}

void init_halo_data_exchange(struct domain * domain,
                             enum location data_location) {

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*(domain->comm));
   comm_rank = get_comm_rank(*(domain->comm));

   struct data_exchange * exchange;
   
   switch (data_location) {

      case (CORNER):
         exchange = &(domain->halo_exchange.corners);
         break;
      case (CELL):
         exchange = &(domain->halo_exchange.cells);
         break;
      case (EDGE):
         exchange = &(domain->halo_exchange.edges);
         break;
   };

   struct halo_data_exchange * halo_exchange;

   halo_exchange = malloc(1 * sizeof(*halo_exchange));

   exchange->child.child_data = halo_exchange;
   exchange->child.child_enddef_callback = enddef_halo_data_exchange;
   exchange->child.child_free_callback = free_halo_data_exchange;
   
   halo_exchange->open_halo_fins = comm_size - 1;
   halo_exchange->open_halo_acks = 0;
   halo_exchange->local_process_is_finished = 0;

   halo_exchange->data_location = data_location;
   halo_exchange->domain = domain;

   exchange->data = malloc(comm_size * sizeof(*(exchange->data)));
   exchange->comm = domain->comm;

   unsigned i;

   for (i = 0; i < comm_size; ++i)
      init_exchange_data(exchange->data+i);

   generate_halo_exchange_tags(exchange, domain->name);

   set_up_halo_request_handler(exchange);

   send_halo_request_to_remote(exchange);

   // indicate that all sends and receives for the halo exchange
   // initialisation are set up
   halo_exchange->local_process_is_finished = 1;

   // if the halo data receive acknowledgment handler
   // will not be able to send out finish messages
   if (halo_exchange->open_halo_acks == 0)
      send_halo_finish_messages(exchange);

   set_up_halo_finish_requests(exchange);
}
