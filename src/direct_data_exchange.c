/**
 * @file direct_data_exchange.c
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

#include "data_exchange.h"
#include "direct_data_exchange.h"
#include "domain.h"
#include "points.h"
#include "communicator.h"
#include "utils.h"
#include "dep_list.h"

// tags used for setting up the data_exchange structure for a direct exchange between
// identical grids
struct direct_exchange_tags {

   unsigned global_ids_exchange_init;
   unsigned global_ids_exchange_ranges_send;
   unsigned global_ids_exchange_ranges_recv;
   unsigned global_ids_exchange_data_header_send;
   unsigned global_ids_exchange_data_header_recv;   
   unsigned global_ids_exchange_data_send;
   unsigned global_ids_exchange_data_recv;
   unsigned global_ids_exchange_results_send;
   unsigned global_ids_exchange_results_recv;
};

// additional data stored for each data_exchange object
struct direct_data_exchange {

   enum location data_location;

   struct domain * local_domain;
   char * remote_domain_name;

   unsigned local_domain_is_master;

   struct direct_exchange_tags tags;
};

static void generate_tag_string(char * buf, char const * domain_a,
                                char const * domain_b, char const * type,
                                char const * location, char const * tag_str) {

   strcpy(buf, domain_a);
   strcat(buf, domain_b);
   strcat(buf, type);
   strcat(buf, location);
   strcat(buf, tag_str);
}

// local routine:
// generates unique tags for the direct exchange initialisation process
// via function call get_unique_comm_tag which delivers a hash value
// based on the (hopefully) unique tag string ( str_global_ids_exchange_*_tag ).
void generate_direct_exchange_tags(struct data_exchange * exchange) {

   struct direct_data_exchange * direct_exchange;

   direct_exchange = exchange->child.child_data;

   char const * str_global_ids_exchange_init_tag        = "global ids exchange init tag";
   char const * str_global_ids_exchange_ranges_tag      = "global ids exchange ranges tag";
   char const * str_global_ids_exchange_data_header_tag = "global ids exchange data header tag";
   char const * str_global_ids_exchange_data_tag        = "global ids exchange data tag";
   char const * str_global_ids_exchange_results_tag     = "global ids exchange results tag";

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_global_ids_exchange_data_header_tag);

   char const * str_direct = "direct";

   char const * str_location_corner = "corn";
   char const * str_location_cell   = "cell";
   char const * str_location_edge   = "edge";

   char const * location;

   switch (direct_exchange->data_location) {
      case CORNER:
         location = str_location_corner;
         break;
      case CELL:
         location = str_location_cell;
         break;
      case EDGE:
         location = str_location_edge;
         break;
      default:
         abort_message("ERROR: invalid data location (generate_direct_exchange_tags)\n",
                       __FILE__, __LINE__);
         exit(EXIT_FAILURE);
   };

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(direct_exchange->local_domain->name) +
                      strlen(direct_exchange->remote_domain_name) + strlen(str_direct) +
                      strlen(str_location_corner) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   if (direct_exchange->local_domain_is_master)
      generate_tag_string(str_buf, direct_exchange->local_domain->name, direct_exchange->remote_domain_name,
                          str_direct, location, str_global_ids_exchange_init_tag);
   else 
      generate_tag_string(str_buf, direct_exchange->remote_domain_name, direct_exchange->local_domain->name,
                          str_direct, location, str_global_ids_exchange_init_tag);

   direct_exchange->tags.global_ids_exchange_init = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, direct_exchange->local_domain->name, direct_exchange->remote_domain_name,
                       str_direct, location, str_global_ids_exchange_ranges_tag);
   direct_exchange->tags.global_ids_exchange_ranges_send = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, direct_exchange->remote_domain_name, direct_exchange->local_domain->name,
                       str_direct, location, str_global_ids_exchange_ranges_tag);
   direct_exchange->tags.global_ids_exchange_ranges_recv = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, direct_exchange->local_domain->name, direct_exchange->remote_domain_name,
                       str_direct, location, str_global_ids_exchange_data_header_tag);
   direct_exchange->tags.global_ids_exchange_data_header_send = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, direct_exchange->remote_domain_name, direct_exchange->local_domain->name,
                       str_direct, location, str_global_ids_exchange_data_header_tag);
   direct_exchange->tags.global_ids_exchange_data_header_recv = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, direct_exchange->local_domain->name, direct_exchange->remote_domain_name,
                       str_direct, location, str_global_ids_exchange_data_tag);
   direct_exchange->tags.global_ids_exchange_data_send = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, direct_exchange->remote_domain_name, direct_exchange->local_domain->name,
                       str_direct, location, str_global_ids_exchange_data_tag);
   direct_exchange->tags.global_ids_exchange_data_recv = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, direct_exchange->local_domain->name, direct_exchange->remote_domain_name,
                       str_direct, location, str_global_ids_exchange_results_tag);
   direct_exchange->tags.global_ids_exchange_results_send = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, direct_exchange->remote_domain_name, direct_exchange->local_domain->name,
                       str_direct, location, str_global_ids_exchange_results_tag);
   direct_exchange->tags.global_ids_exchange_results_recv = get_unique_comm_tag(exchange->comm, str_buf);

   free(str_buf);
}

// local routine:
// is automatically called by the communication layer once a message containing
// global ids of points that are available on source and target is received.
// the respective message is sent by extent_exchange_recv_indices_callback.
void results_exchange_recv_callback(struct communicator * comm,
                                    struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;
   struct direct_data_exchange * direct_exchange;

   exchange = user_data;
   direct_exchange = exchange->child.child_data;

   int * global_ids;
   unsigned num_total_matching_global_ids;
   int * old_global_id_idx;

   global_ids = msg.buffer;
   num_total_matching_global_ids = msg.count;

   old_global_id_idx = malloc(num_total_matching_global_ids * sizeof(*old_global_id_idx));

   unsigned i;

   for (i = 0; i < num_total_matching_global_ids; ++i)
      old_global_id_idx[i] = i;

   // sort global ids (required by match_global_ids)
   quicksort_index(global_ids, num_total_matching_global_ids, old_global_id_idx);

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(direct_exchange->local_domain);

   unsigned * num_matching_global_ids_per_subdomain;
   unsigned * local_ids;
   unsigned * recv_buffer_position;
   unsigned offset;

   num_matching_global_ids_per_subdomain = malloc(num_subdomains * sizeof(*num_matching_global_ids_per_subdomain));
   local_ids = malloc(num_total_matching_global_ids * sizeof(*local_ids));
   recv_buffer_position = malloc(num_total_matching_global_ids * sizeof(*recv_buffer_position));

   offset = 0;

   for (i = 0; i < num_subdomains; ++i) {

      // get local_ids
      match_global_ids(direct_exchange->local_domain, i, direct_exchange->data_location,
                       global_ids, num_total_matching_global_ids, NULL,
                       recv_buffer_position + offset,
                       num_matching_global_ids_per_subdomain + i,
                       local_ids + offset, 0);

      offset += num_matching_global_ids_per_subdomain[i];
   }

   // check whether we got everything
   if (offset != num_total_matching_global_ids) {

      abort_message ( "ERROR: Subdomains are incomplete.", __FILE__, __LINE__ );

   }

   // since we have sorted the global ids before, we now have to adjust the
   // recv_buffer_position according to the order in which the respective points are
   // actually sent
   for (i = 0; i < num_total_matching_global_ids; ++i)
      recv_buffer_position[i] = old_global_id_idx[recv_buffer_position[i]];

   free(old_global_id_idx);

   // generate send and receive lists
   set_dependencies(&(exchange->data[msg.src_rank].send_points_per_subdomain),
                    num_subdomains, num_matching_global_ids_per_subdomain,
                    local_ids);
   copy_dep_list(exchange->data[msg.src_rank].send_points_per_subdomain,
                 &(exchange->data[msg.src_rank].recv_points_per_subdomain));

   exchange->data[msg.src_rank].send_buffer_position = recv_buffer_position;
   exchange->data[msg.src_rank].recv_buffer_position = recv_buffer_position;
}

// local routine:
// is called on the slave grid side
// it receives the ranges of the global indices for all subdomains
// of a process that has a part of the master grid
// it searches for points matching this range and sends them to the master
void extent_exchange_recv_slave(struct communicator * comm, 
                                struct comm_message msg,
                                struct data_exchange * exchange) {

   struct direct_data_exchange * direct_exchange;

   direct_exchange = exchange->child.child_data;

   unsigned num_index_ranges;

   num_index_ranges = ((unsigned*)msg.buffer)[1];

   int * ranges;

   unsigned recv_buffer_size;

   recv_buffer_size = 2 * num_index_ranges;

   ranges = malloc(recv_buffer_size * sizeof(*ranges));

   // receive actual ranges (one for each subdomain)
   comm_recv(ranges, &recv_buffer_size, COMM_INT, msg.src_rank,
             direct_exchange->tags.global_ids_exchange_ranges_recv, comm);

   unsigned i, j;
   unsigned buffer_size, data_size, offset;
   int * buffer;

   buffer = NULL;
   buffer_size = 0;
   data_size = 0;
   offset = 0;

   unsigned * num_matching_global_ids_per_remote_range;

   num_matching_global_ids_per_remote_range = calloc(num_index_ranges, sizeof(*num_matching_global_ids_per_remote_range));

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(direct_exchange->local_domain);

   // match the received index ranges with the global ids of the local subdomains
   for (i = 0; i < num_index_ranges; ++i) {

      for (j = 0; j < num_subdomains; ++j) {

         get_matching_global_ids(direct_exchange->local_domain, j,
                                 direct_exchange->data_location,
                                 ranges + i * 2, &buffer, offset,
                                 &data_size, &buffer_size, 0);

         num_matching_global_ids_per_remote_range[i] += data_size;
         offset += data_size;
      }
   }

   // send matching global indices
   if (offset > 0)
      comm_bsend(buffer, offset, COMM_INT, msg.src_rank,
                 direct_exchange->tags.global_ids_exchange_data_send, comm);

   // send header
   comm_bsend(num_matching_global_ids_per_remote_range, num_index_ranges,
              COMM_UINT, msg.src_rank,
              direct_exchange->tags.global_ids_exchange_data_header_send, comm);

   free(num_matching_global_ids_per_remote_range);
   free(buffer);
   free(ranges);

   // set up receive for result data (data has a maximum size of "offset")
   if (offset > 0)
      comm_recv_callback(offset, COMM_UINT, msg.src_rank,
                         direct_exchange->tags.global_ids_exchange_results_recv,
                         comm, exchange, results_exchange_recv_callback, NULL,
                         MSG_PRIO_HIGH);
}

// local routine:
// is automatically called by the communication layer once a message containing
// global indices that matched the index ranges previously send by this
// process is received
// the respective message is sent by extent_exchange_recv_slave
// this routine matches the received indices with the ones locally available and sends
// the matching ones to the other process
void extent_exchange_recv_indices_callback(struct communicator * comm, 
                                           struct comm_message msg,
                                           void * user_data) {

   struct data_exchange * exchange;
   struct direct_data_exchange * direct_exchange;

   exchange = user_data;
   direct_exchange = exchange->child.child_data;

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(direct_exchange->local_domain);

   unsigned const * num_global_ids_per_subdomain;

   num_global_ids_per_subdomain = (unsigned const *)(msg.buffer);

   unsigned i, num_total_global_ids;

   num_total_global_ids = 0;

   // count the number of global ids that were sent by the slave
   for (i = 0; i < num_subdomains; ++i)
      num_total_global_ids += num_global_ids_per_subdomain[i];

   if (num_total_global_ids > 0) {

      int * global_ids;

      global_ids = malloc(num_total_global_ids * sizeof(*global_ids));

      // receive detailed index data from slave
      comm_recv(global_ids, &num_total_global_ids, COMM_INT,
                msg.src_rank, direct_exchange->tags.global_ids_exchange_data_recv,
                comm);

      int * matching_global_ids;
      unsigned * local_ids, * num_matching_global_ids_per_subdomain;
      unsigned offset_global_ids, offset_local_ids;

      offset_global_ids = offset_local_ids = 0;

      matching_global_ids = malloc(num_total_global_ids * sizeof(*matching_global_ids));
      local_ids = malloc(num_total_global_ids * sizeof(*local_ids));
      num_matching_global_ids_per_subdomain = malloc(num_subdomains * sizeof(*num_matching_global_ids_per_subdomain));

      // matches the received indices with the onces locally available
      for (i = 0; i < num_subdomains; ++i) {

         quicksort_index(global_ids + offset_global_ids, num_global_ids_per_subdomain[i], NULL);

         // match with local data
         match_global_ids(direct_exchange->local_domain, i, direct_exchange->data_location,
                          global_ids + offset_global_ids,
                          num_global_ids_per_subdomain[i],
                          matching_global_ids + offset_local_ids, NULL,
                          num_matching_global_ids_per_subdomain + i,
                          local_ids + offset_local_ids, 0);

         offset_global_ids += num_global_ids_per_subdomain[i];
         offset_local_ids  += num_matching_global_ids_per_subdomain[i];
      }

      local_ids = realloc(local_ids, offset_local_ids * sizeof(*local_ids));

      // generate send and receive lists (are actually identically)
      set_dependencies(&(exchange->data[msg.src_rank].send_points_per_subdomain),
                       num_subdomains, num_matching_global_ids_per_subdomain,
                       local_ids);
      copy_dep_list(exchange->data[msg.src_rank].send_points_per_subdomain,
                    &(exchange->data[msg.src_rank].recv_points_per_subdomain));

      exchange->data[msg.src_rank].send_buffer_position = malloc(offset_local_ids * sizeof(unsigned));
      for (i = 0; i < offset_local_ids; ++i)
         exchange->data[msg.src_rank].send_buffer_position[i] = i;
      exchange->data[msg.src_rank].recv_buffer_position =
         exchange->data[msg.src_rank].send_buffer_position;
                       
      // send matching indices to slave
      comm_bsend(matching_global_ids, offset_local_ids, COMM_INT, msg.src_rank,
                 direct_exchange->tags.global_ids_exchange_results_send, comm);

      free(matching_global_ids);
      free(global_ids);

   } else {

      // there is nothing to be done
   }
}

void extent_exchange_recv_master(struct communicator * comm, 
                                 struct comm_message msg,
                                 struct data_exchange * exchange) {

   struct direct_data_exchange * direct_exchange;

   direct_exchange = exchange->child.child_data;

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(direct_exchange->local_domain);

   // set up receive for header of detailed global index data
   comm_recv_callback(num_subdomains, COMM_UINT, msg.src_rank,
                      direct_exchange->tags.global_ids_exchange_data_header_recv, comm,
                      exchange, extent_exchange_recv_indices_callback, NULL,
                      MSG_PRIO_HIGH);
}

// local routine:
// is automatically called by the communication layer once a message containing 
// an initial header contain the number of subdomains and the hash of the domain
// name of another process is received
void extent_exchange_recv_callback(struct communicator * comm,
                                   struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;
   struct direct_data_exchange * direct_exchange;

   exchange = user_data;
   direct_exchange = exchange->child.child_data;

   unsigned grid_name_hash;

   grid_name_hash = ((unsigned*)msg.buffer)[0];

   // if the message contains the extent of process that has a part of a grid,
   // which is not part of the local global grid
   if (grid_name_hash == hash(direct_exchange->remote_domain_name)) {

      if (direct_exchange->local_domain_is_master)

         extent_exchange_recv_master(comm, msg, exchange);
      else
         extent_exchange_recv_slave(comm, msg, exchange);

   } else {

      // if the process is a master then the other process is a master as well
      // and has send out its index ranges, which need to be received but can
      // be ignored
      // if the other process is a slave, it can be ignored
      if (direct_exchange->local_domain_is_master) {

         unsigned recv_buffer_size;

         recv_buffer_size = ((unsigned*)msg.buffer)[1] * 2;

         int * ranges;

         ranges = malloc(2 * recv_buffer_size * sizeof(*ranges));

         // receive actual ranges (one for each subdomain)
         comm_recv(ranges, &recv_buffer_size, COMM_INT, msg.src_rank,
                   direct_exchange->tags.global_ids_exchange_ranges_send, comm);

         free(ranges);
      }
   }
}

// local routine:
// waits until all messages have been processed
// is called by enddef_data_exchange
void enddef_direct_data_exchange(void * p_exchange) {

   struct data_exchange * exchange;
   struct direct_data_exchange * direct_exchange;

   exchange = p_exchange;
   direct_exchange = exchange->child.child_data;

   // wait until everything is finished
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_init);
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_ranges_send);
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_ranges_recv);
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_data_header_send);
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_data_header_recv);   
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_data_send);
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_data_recv);
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_results_send);
   comm_wait(exchange->comm, direct_exchange->tags.global_ids_exchange_results_recv);
}

// local routine:
// is called by free_data_exchange
void free_direct_data_exchange(void * p_exchange) {

   struct data_exchange * exchange;

   exchange = p_exchange;

   free(exchange->child.child_data);
}

void init_direct_data_exchange(struct data_exchange * exchange,
                               struct domain * local_domain,
                               char * remote_domain_name,
                               struct communicator * comm,
                               enum location data_location) {

   unsigned i, comm_size, comm_rank;

   comm_size = get_comm_size(*comm);
   comm_rank = get_comm_rank(*comm);

   struct direct_data_exchange * direct_exchange;

   direct_exchange = malloc (1 * sizeof(*direct_exchange));

   direct_exchange->local_domain = local_domain;
   direct_exchange->remote_domain_name = remote_domain_name;
   direct_exchange->local_domain_is_master = hash(local_domain->name) <
                                             hash(remote_domain_name);
   direct_exchange->data_location = data_location;

   init_data_exchange(exchange, comm, local_domain->name, remote_domain_name,
                      enddef_direct_data_exchange, free_direct_data_exchange,
                      direct_exchange);

   generate_direct_exchange_tags(exchange);

   // set up request for the index ranges of all processes that have the remote
   // grid
   unsigned local_domain_name_hash, num_subdomains;

   local_domain_name_hash = hash(local_domain->name);
   num_subdomains = get_num_subdomains(local_domain);

   unsigned send_header_buffer[2];

   send_header_buffer[0] = local_domain_name_hash;
   send_header_buffer[1] = num_subdomains;

   if (!direct_exchange->local_domain_is_master) {

      for (i = 0; i < comm_size; ++i) {

         if (i != comm_rank) {

            // send header
            comm_bsend(send_header_buffer, 2, COMM_UINT, i,
                       direct_exchange->tags.global_ids_exchange_init, comm);

            // since this is a slave it does not need to send any index range

            // set up receive request for the header of index ranges
            comm_recv_callback(2, COMM_UINT, i,
                               direct_exchange->tags.global_ids_exchange_init, comm,
                               exchange, extent_exchange_recv_callback, NULL,
                               MSG_PRIO_HIGH);
         }
      }

   } else {

      int * send_ranges_buffer;

      send_ranges_buffer = malloc(num_subdomains * 2 * sizeof (*send_ranges_buffer));

      get_global_id_ranges(local_domain, send_ranges_buffer, data_location);

      for (i = 0; i < comm_size; ++i) {

         if (i != comm_rank) {

            // send ranges to a possible slave
            comm_bsend(send_ranges_buffer, 2 * num_subdomains, COMM_INT, i,
                       direct_exchange->tags.global_ids_exchange_ranges_send, comm);

            // send header
            comm_bsend(send_header_buffer, 2, COMM_UINT, i,
                       direct_exchange->tags.global_ids_exchange_init, comm);

            // set up receive request for the header of index ranges
            comm_recv_callback(2, COMM_UINT, i,
                               direct_exchange->tags.global_ids_exchange_init, comm,
                               exchange, extent_exchange_recv_callback, NULL,
                               MSG_PRIO_HIGH);
         }
      }

      free(send_ranges_buffer);
   }
}
