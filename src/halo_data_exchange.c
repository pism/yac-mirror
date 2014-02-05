/**
 * @file halo_data_exchange.c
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

#include <stdlib.h>
#include <string.h>

#include "utils.h"
#include "domain.h"
#include "data_exchange.h"
#include "halo_data_exchange.h"

// tags used for setting up the data_exchange structure for a halo exchange
struct halo_exchange_tags {

   unsigned halo_exchange_init;
   unsigned halo_exchange_init_ack;
   unsigned halo_finish;
};

// additional data stored for each data_exchange object
struct halo_data_exchange {

   // init counter
   unsigned open_halo_acks;
   unsigned open_halo_fins;
   unsigned local_process_is_finished;

   struct halo_exchange_tags tags;

   struct domain * domain;

   enum location data_location;
};

// this routine is automatically called once the communication layer receives a message
// containing halo data that is requested by another process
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

   unsigned * num_pointsets;

   num_pointsets = malloc(domain->num_subdomains * sizeof(*num_pointsets));

   unsigned offset = 0;

   unsigned i, num_points, data_size;

   data_size = 0;

   int * old_buffer_position;

   old_buffer_position = malloc(msg.count * sizeof(*old_buffer_position));

   for (i = 0; i < msg.count; ++i)
      old_buffer_position[i] = i;

   // sort the received global ids (required by match_global_ids)
   quicksort_index(msg.buffer, msg.count, old_buffer_position);

   // for all subdomains
   for (i = 0; i < domain->num_subdomains; ++i) {

      // get the local ids of the points that have global ids matching the requested ones
      match_global_ids(domain, i, halo_exchange->data_location, msg.buffer, msg.count,
                       NULL, buffer_position + offset, &num_points, local_ids+offset, 0);

      switch (halo_exchange->data_location) {
         case (CORNER):
            data_size += get_num_grid_corners(domain->subdomains[i]->grid);
            break;
         case (CELL):
            data_size += get_num_grid_cells(domain->subdomains[i]->grid);
            break;
         case (EDGE):
            data_size += get_num_grid_edges(domain->subdomains[i]->grid);
            break;
      };
      offset += num_points;
      num_pointsets[i] = num_points;
   }

   // since we have sorted the buffer before, we now have to adjust the
   // buffer_position according to the order in which the respective points are
   // actually to be sent
   for (i = 0; i < offset; ++i)
      buffer_position[i] = old_buffer_position[buffer_position[i]];

   free(old_buffer_position);

   // set up the send lists, which contain the points the need to be sent to other
   // processes in case of a halo exchange
   exchange->data[src_rank].send_buffer_position = buffer_position;
   set_dependencies(&(exchange->data[src_rank].send_points_per_subdomain),
                    domain->num_subdomains, num_pointsets, local_ids);

   // send acknowledgement message to other process
   unsigned dummy = 0;
   comm_bsend(&dummy, 1, COMM_UINT, msg.src_rank,
              halo_exchange->tags.halo_exchange_init_ack, comm);

   // set up new request in case there are other data exchange messages
   comm_recv_callback(data_size, COMM_INT, COMM_ANYSOURCE, msg.tag,
                      comm, exchange, halo_data_exchange_recv_callback, NULL,
                      MSG_PRIO_HIGH);
}

// sends out finish messages to all other processes in the same communicator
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

// this routine is automatically called once the communication layer receives an
// acknowledgement message (sent by halo_data_exchange_recv_callback)
void halo_data_exchange_recv_callback_ack(struct communicator * comm,
                                          struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;
   struct halo_data_exchange * halo_exchange;

   exchange = user_data;
   halo_exchange = exchange->child.child_data;

   // there should be at least on open acknowledgement message
   if (halo_exchange->open_halo_acks == 0)
      abort_message ( "ERROR: no open acknowledgement messages.", __FILE__, __LINE__ );

   // decrease the number of open acknowledgement messages
   halo_exchange->open_halo_acks--;

   // if there are no more open acknowledgement messages and the local process is
   // finished with its work for the halo exchange
   if (halo_exchange->open_halo_acks == 0 &&
       halo_exchange->local_process_is_finished) {

      // send finish messages
      send_halo_finish_messages(exchange);
   }
}

// sets up an asynchronous receive of halo request from other processes
// if a request is received, the communication layer will call halo_data_exchange_recv_callback
void set_up_halo_request_handler(struct data_exchange * exchange) {

   struct halo_data_exchange * halo_exchange;

   halo_exchange = exchange->child.child_data;

   unsigned data_size;

   unsigned i;

   data_size = 0;

   for (i = 0; i < halo_exchange->domain->num_subdomains; ++i) {

      switch (halo_exchange->data_location) {
         case(CORNER):
            data_size += get_num_grid_corners(halo_exchange->domain->subdomains[i]->grid);
            break;
         case(CELL):
            data_size += get_num_grid_cells(halo_exchange->domain->subdomains[i]->grid);
            break;
         case(EDGE):
            data_size += get_num_grid_edges(halo_exchange->domain->subdomains[i]->grid);
            break;
      };
   }

   comm_recv_callback(data_size, COMM_INT, COMM_ANYSOURCE,
                      halo_exchange->tags.halo_exchange_init, exchange->comm,
                      exchange, halo_data_exchange_recv_callback, NULL,
                      MSG_PRIO_HIGH);
}

// sends out requests to other processes for halo points that are locally marked as
// halo points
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

   // set up list with number of halo points per rank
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

   // compute the maximum size of the send buffer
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

   int * buffer;

   buffer = malloc(max_buffer_size * sizeof(*buffer));

   // send the global halo indices to the respective processes
   for (i = 0; i < comm_size; ++i) {

      // if the process requires points from the current rank
      if (num_halo_points_per_rank[i] == 0) {

         free(num_halo_points_per_rank_per_subdomain[i]);
         continue;
      }

      unsigned offset = 0;

      // collect the global indices of the points required from the current rank
      for (j = 0; j < domain->num_subdomains; ++j) {

         get_halo_points(*(domain->subdomains[j]),
                         halo_exchange->data_location, buffer+offset,
                         local_halo_points_per_rank_per_subdomain[i]+offset, i);

         offset += num_halo_points_per_rank_per_subdomain[i][j];
      }

      // send global ids
      comm_bsend(buffer, num_halo_points_per_rank[i], COMM_INT, i,
                 halo_exchange->tags.halo_exchange_init, exchange->comm);

      // set up a receive to get acknowledgement
      halo_exchange->open_halo_acks++;
      comm_recv_callback(1, COMM_UINT, i, halo_exchange->tags.halo_exchange_init_ack,
                         exchange->comm, exchange,
                         halo_data_exchange_recv_callback_ack, NULL, MSG_PRIO_HIGH);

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

// this routine is automatically called by the communication layer once a finish message
// is received from another process
void halo_init_finished_callback(struct communicator * comm,
                                 struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;
   struct halo_data_exchange * halo_exchange;

   exchange = user_data;
   halo_exchange = exchange->child.child_data;

   if (halo_exchange->open_halo_fins == 0)
      abort_message ( "ERROR: One too much. Halos are already done.", __FILE__, __LINE__ );

   halo_exchange->open_halo_fins--;
}

// sets up requests for finish messages from all other processes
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
                            halo_init_finished_callback, NULL, MSG_PRIO_HIGH);
}

static void generate_tag_string(char * buf, char const * domain_name,
                                char const * type, char const * location,
                                char const * tag_str) {

   strcpy(buf, domain_name);
   strcat(buf, type);
   strcat(buf, location);
   strcat(buf, tag_str);
}

// generates unique tags for the halo initialisation process
void generate_halo_exchange_tags(struct data_exchange * exchange,
                                 char * domain_name) {

   struct halo_data_exchange * halo_exchange;

   halo_exchange = exchange->child.child_data;

   char const * str_halo_exchange_init     = "halo data exchange initialisation";
   char const * str_halo_exchange_init_ack = "halo data exchange acknowledge";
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
      default:
         abort_message("ERROR: invalid data location (generate_halo_exchange_tags)\n",
                       __FILE__, __LINE__);
         exit(EXIT_FAILURE);
   };

   unsigned max_str_buf_size;

   max_str_buf_size = strlen(domain_name) + strlen(str_halo_finish) +
                      strlen(str_halo) + strlen(str_corner) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, domain_name, str_halo, str_location, str_halo_exchange_init);
   halo_exchange->tags.halo_exchange_init = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, domain_name, str_halo, str_location, str_halo_exchange_init_ack);
   halo_exchange->tags.halo_exchange_init_ack = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, domain_name, str_halo, str_location, str_halo_finish);
   halo_exchange->tags.halo_finish = get_unique_comm_tag(exchange->comm, str_buf);

   free(str_buf);
}

// this routine is called by enddef_data_exchange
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

// this routine is called by free_data_exchange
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
      default:
         abort_message("ERROR: invalid data location (init_halo_data_exchange)\n",
                       __FILE__, __LINE__);
         exit(EXIT_FAILURE);
   };

   struct halo_data_exchange * halo_exchange;

   halo_exchange = malloc(1 * sizeof(*halo_exchange));

   init_data_exchange(exchange, domain->comm, domain->name, domain->name,
                      enddef_halo_data_exchange, free_halo_data_exchange,
                      halo_exchange);
   
   halo_exchange->open_halo_fins = comm_size - 1;
   halo_exchange->open_halo_acks = 0;
   halo_exchange->local_process_is_finished = 0;

   halo_exchange->data_location = data_location;
   halo_exchange->domain = domain;

   generate_halo_exchange_tags(exchange, domain->name);

   set_up_halo_request_handler(exchange);

   send_halo_request_to_remote(exchange);

   // indicate that all sends and receives for the halo exchange
   // initialisation are set up
   halo_exchange->local_process_is_finished = 1;

   // if the halo data receive acknowledgement handler
   // will not be able to send out finish messages
   if (halo_exchange->open_halo_acks == 0)
      send_halo_finish_messages(exchange);

   set_up_halo_finish_requests(exchange);
}
