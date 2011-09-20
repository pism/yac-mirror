#include <stdlib.h>
#include <string.h>

#include "data_exchange.h"
#include "domain.h"
#include "communicator.h"
#include "utils.h"

void generate_tag_string(char * buf, char const * domain_a,
                         char const * domain_b, char const * type,
                         char const * location, char const * tag_str) {

   strcpy(buf, domain_a);
   strcat(buf, domain_b);
   strcat(buf, type);
   strcat(buf, location);
   strcat(buf, tag_str);
}

void generate_exchange_tags(struct data_exchange * exchange) {

   char const * str_global_ids_exchange_init_tag        = "global ids exchange init tag";
   char const * str_global_ids_exchange_ranges_tag      = "global ids exchange ranges tag";
   char const * str_global_ids_exchange_data_header_tag = "global ids exchange data header tag";
   char const * str_global_ids_exchange_data_tag        = "global ids exchange data tag";
   char const * str_global_ids_exchange_results_tag     = "global ids exchange results tag";
   char const * str_data_exchange                       = "data exchange";

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_global_ids_exchange_data_header_tag);

   char const * str_direct = "direct";

   char const * type;

   if (exchange->type == DIRECT) {

      type = str_direct;
   } else {
      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   char const * str_location_corner = "corn";
   char const * str_location_cell   = "cell";
   char const * str_location_edge   = "edge";

   char const * location;

   switch (exchange->data_location) {
      case CORNER:
         location = str_location_corner;
         break;
      case CELL:
         location = str_location_cell;
         break;
      case EDGE:
         location = str_location_edge;
         break;
   };

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(exchange->local_domain->name) +
                      strlen(exchange->remote_domain_name) + strlen(str_direct) +
                      strlen(str_location_corner) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   if (exchange->local_domain_is_master)
      generate_tag_string(str_buf, exchange->local_domain->name, exchange->remote_domain_name,
                          type, location, str_global_ids_exchange_init_tag);
   else 
      generate_tag_string(str_buf, exchange->remote_domain_name, exchange->local_domain->name,
                          type, location, str_global_ids_exchange_init_tag);
   exchange->tags.global_ids_exchange_init = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->local_domain->name, exchange->remote_domain_name,
                       type, location, str_global_ids_exchange_ranges_tag);
   exchange->tags.global_ids_exchange_ranges_send = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->remote_domain_name, exchange->local_domain->name,
                       type, location, str_global_ids_exchange_ranges_tag);
   exchange->tags.global_ids_exchange_ranges_recv = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->local_domain->name, exchange->remote_domain_name,
                       type, location, str_global_ids_exchange_data_header_tag);
   exchange->tags.global_ids_exchange_data_header_send = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->remote_domain_name, exchange->local_domain->name,
                       type, location, str_global_ids_exchange_data_header_tag);
   exchange->tags.global_ids_exchange_data_header_recv = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->local_domain->name, exchange->remote_domain_name,
                       type, location, str_global_ids_exchange_data_tag);
   exchange->tags.global_ids_exchange_data_send = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->remote_domain_name, exchange->local_domain->name,
                       type, location, str_global_ids_exchange_data_tag);
   exchange->tags.global_ids_exchange_data_recv = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->local_domain->name, exchange->remote_domain_name,
                       type, location, str_global_ids_exchange_results_tag);
   exchange->tags.global_ids_exchange_results_send = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->remote_domain_name, exchange->local_domain->name,
                       type, location, str_global_ids_exchange_results_tag);
   exchange->tags.global_ids_exchange_results_recv = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->local_domain->name, exchange->remote_domain_name,
                       type, location, str_data_exchange);
   exchange->tags.send_data = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, exchange->remote_domain_name, exchange->local_domain->name,
                       type, location, str_data_exchange);
   exchange->tags.recv_data = get_unique_comm_tag(*(exchange->comm), str_buf);

   free(str_buf);
}

void results_exchange_recv_callback(struct communicator * comm,
                                    struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;

   exchange = user_data;

   unsigned const * global_ids;
   unsigned num_total_matching_global_ids;

   global_ids = msg.buffer;
   num_total_matching_global_ids = msg.count;

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(exchange->local_domain);

   unsigned * num_matching_global_ids_per_subdomain;
   unsigned * local_ids;
   unsigned * recv_buffer_position;
   unsigned i, offset;

   num_matching_global_ids_per_subdomain = malloc(num_subdomains * sizeof(*num_matching_global_ids_per_subdomain));
   local_ids = malloc(num_total_matching_global_ids * sizeof(*local_ids));
   recv_buffer_position = malloc(num_total_matching_global_ids * sizeof(*recv_buffer_position));

   offset = 0;

   for (i = 0; i < num_subdomains; ++i) {

      // get local_ids
      match_global_ids(exchange->local_domain, i, exchange->data_location,
                       global_ids, num_total_matching_global_ids, NULL,
                       recv_buffer_position + offset,
                       num_matching_global_ids_per_subdomain + i,
                       local_ids + offset, 0);

      offset += num_matching_global_ids_per_subdomain[i];
   }

   // check whether we got everything
   if (offset != num_total_matching_global_ids) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   // generate send and receive lists
   set_dependencies(&(exchange->data[msg.src_rank].send_points_per_subdomain),
                    num_subdomains, num_matching_global_ids_per_subdomain,
                    local_ids);
   copy_dep_list(*(struct const_dep_list*)&(exchange->data[msg.src_rank].send_points_per_subdomain),
                 &(exchange->data[msg.src_rank].recv_points_per_subdomain));

   exchange->data[msg.src_rank].send_buffer_position = recv_buffer_position;
   exchange->data[msg.src_rank].recv_buffer_position = recv_buffer_position;
}

void extent_exchange_recv_slave(struct communicator * comm, 
                                struct comm_message msg,
                                struct data_exchange * exchange) {

   unsigned num_index_ranges;

   num_index_ranges = ((unsigned*)msg.buffer)[1];

   unsigned * ranges;

   unsigned recv_buffer_size;

   recv_buffer_size = 2 * num_index_ranges;

   ranges = malloc(recv_buffer_size * sizeof(*ranges));

   // receive actual ranges (one for each subdomain)
   comm_recv(ranges, &recv_buffer_size, COMM_UINT, msg.src_rank,
             exchange->tags.global_ids_exchange_ranges_recv, comm);

   unsigned i, j;
   unsigned * buffer, buffer_size, data_size, offset;

   buffer = NULL;
   buffer_size = 0;
   data_size = 0;
   offset = 0;

   unsigned * num_matching_global_ids_per_remote_range;

   num_matching_global_ids_per_remote_range = calloc(num_index_ranges, sizeof(*num_matching_global_ids_per_remote_range));

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(exchange->local_domain);

   for (i = 0; i < num_index_ranges; ++i) {

      for (j = 0; j < num_subdomains; ++j) {

         get_matching_global_ids(exchange->local_domain, j,
                                 exchange->data_location,
                                 ranges + i * 2, &buffer, offset,
                                 &data_size, &buffer_size, 0);

         num_matching_global_ids_per_remote_range[i] += data_size;
         offset += data_size;
      }
   }

   // send matching global indices
   if (offset > 0)
      comm_bsend(buffer, offset, COMM_UINT, msg.src_rank,
                 exchange->tags.global_ids_exchange_data_send, comm);

   // send header
   comm_bsend(num_matching_global_ids_per_remote_range, num_index_ranges,
              COMM_UINT, msg.src_rank,
              exchange->tags.global_ids_exchange_data_header_send, comm);

   free(num_matching_global_ids_per_remote_range);
   free(buffer);
   free(ranges);

   // set up receive for result data (data has a maximum size of "offset")
   if (offset > 0)
      comm_recv_callback(offset, COMM_UINT, msg.src_rank,
                         exchange->tags.global_ids_exchange_results_recv,
                         comm, exchange, results_exchange_recv_callback, NULL);
}

void extent_exchange_recv_indices_callback(struct communicator * comm, 
                                           struct comm_message msg,
                                           void * user_data) {

   struct data_exchange * exchange;

   exchange = user_data;

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(exchange->local_domain);

   unsigned const * num_global_ids_per_subdomain;

   num_global_ids_per_subdomain = (unsigned const *)(msg.buffer);

   unsigned i, num_total_global_ids;

   num_total_global_ids = 0;

   // count the number of global ids that were sent by the slave
   for (i = 0; i < num_subdomains; ++i)
      num_total_global_ids += num_global_ids_per_subdomain[i];

   if (num_total_global_ids > 0) {

      unsigned * global_ids;

      global_ids = malloc(num_total_global_ids * sizeof(*global_ids));

      // receive detailed index data from slave
      comm_recv(global_ids, &num_total_global_ids, COMM_UINT,
                msg.src_rank, exchange->tags.global_ids_exchange_data_recv,
                comm);

      unsigned * matching_global_ids, * local_ids, * num_matching_global_ids_per_subdomain;
      unsigned offset_global_ids, offset_local_ids;

      offset_global_ids = offset_local_ids = 0;

      matching_global_ids = malloc(num_total_global_ids * sizeof(*matching_global_ids));
      local_ids = malloc(num_total_global_ids * sizeof(*local_ids));
      num_matching_global_ids_per_subdomain = malloc(num_subdomains * sizeof(*num_matching_global_ids_per_subdomain));

      for (i = 0; i < num_subdomains; ++i) {

         // match with local data
         match_global_ids(exchange->local_domain, i, exchange->data_location,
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
      copy_dep_list(*(struct const_dep_list*)&(exchange->data[msg.src_rank].send_points_per_subdomain),
                    &(exchange->data[msg.src_rank].recv_points_per_subdomain));

      exchange->data[msg.src_rank].send_buffer_position = malloc(offset_local_ids * sizeof(unsigned));
      for (i = 0; i < offset_local_ids; ++i)
         exchange->data[msg.src_rank].send_buffer_position[i] = i;
      exchange->data[msg.src_rank].recv_buffer_position =
         exchange->data[msg.src_rank].send_buffer_position;
                       
      // send matching indices to slave
      comm_bsend(matching_global_ids, offset_local_ids, COMM_UINT, msg.src_rank,
                 exchange->tags.global_ids_exchange_results_send, comm);

      free(matching_global_ids);
      free(global_ids);

   } else {

      // there is nothing to be done
   }
}

void extent_exchange_recv_master(struct communicator * comm, 
                                 struct comm_message msg,
                                 struct data_exchange * exchange) {

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(exchange->local_domain);

   // set up receive for header of detailed global index data
   comm_recv_callback(num_subdomains, COMM_UINT, msg.src_rank,
                      exchange->tags.global_ids_exchange_data_header_recv, comm,
                      exchange, extent_exchange_recv_indices_callback, NULL);
}

void extent_exchange_recv_callback(struct communicator * comm,
                                   struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;

   exchange = user_data;

   unsigned grid_name_hash;

   grid_name_hash = ((unsigned*)msg.buffer)[0];

   // if the message contains the extent of process that has a part of a grid,
   // which is not part of the local global grid
   if (grid_name_hash == hash(exchange->remote_domain_name)) {

      if (exchange->local_domain_is_master)

         extent_exchange_recv_master(comm, msg, exchange);
      else
         extent_exchange_recv_slave(comm, msg, exchange);

   } else {

      // if the process is a master then the other process is a master as well
      // and has send out its index ranges, which need to be received but can
      // be ignored
      // if the other process is a slave, it can be ignored
      if (exchange->local_domain_is_master) {

         unsigned recv_buffer_size;

         recv_buffer_size = ((unsigned*)msg.buffer)[1] * 2;

         unsigned * ranges;

         ranges = malloc(2 * recv_buffer_size * sizeof(*ranges));

         // receive actual ranges (one for each subdomain)
         comm_recv(ranges, &recv_buffer_size, COMM_UINT, msg.src_rank,
                   exchange->tags.global_ids_exchange_ranges_send, comm);

         free(ranges);
      }
   }
}

static void init_exchange_data(struct exchange_data * data) {

   init_dep_list(&(data->recv_points_per_subdomain));
   init_dep_list(&(data->send_points_per_subdomain));
   data->send_buffer_position = NULL;
   data->recv_buffer_position = NULL;
}

void init_direct_data_exchange(struct data_exchange * exchange,
                               struct domain * local_domain,
                               char * remote_domain_name,
                               struct communicator * comm,
                               enum location data_location) {

   unsigned i, comm_size, comm_rank;

   comm_size = get_comm_size(*comm);
   comm_rank = get_comm_rank(*comm);

   exchange->type = DIRECT;
   exchange->local_domain = local_domain;
   exchange->remote_domain_name = remote_domain_name;
   exchange->local_domain_is_master = hash(local_domain->name) <
                                      hash(remote_domain_name);
   exchange->data_location = data_location;
   exchange->data = malloc(comm_size * sizeof(*(exchange->data)));
   exchange->comm = comm;

   for (i = 0; i < comm_size; ++i)
      init_exchange_data(exchange->data+i);

   generate_exchange_tags(exchange);

   // set up request for the index ranges of all processes that have the remote
   // grid
   unsigned local_domain_name_hash, num_subdomains;

   local_domain_name_hash = hash(local_domain->name);
   num_subdomains = get_num_subdomains(local_domain);

   unsigned send_header_buffer[2];

   send_header_buffer[0] = local_domain_name_hash;
   send_header_buffer[1] = num_subdomains;

   if (!exchange->local_domain_is_master) {

      for (i = 0; i < comm_size; ++i) {

         if (i != comm_rank) {

            // send header
            comm_bsend(send_header_buffer, 2, COMM_UINT, i,
                       exchange->tags.global_ids_exchange_init, comm);

            // since this is a slave it does not need to send any index range

            // set up receive request for the header of index ranges
            comm_recv_callback(2, COMM_UINT, i,
                               exchange->tags.global_ids_exchange_init, comm,
                               exchange, extent_exchange_recv_callback, NULL);
         }
      }

   } else {

      unsigned * send_ranges_buffer;

      send_ranges_buffer = malloc(num_subdomains * 2 * sizeof (*send_ranges_buffer));

      get_global_id_ranges(local_domain, send_ranges_buffer, data_location);

      for (i = 0; i < comm_size; ++i) {

         if (i != comm_rank) {

            // send ranges to a possible slave
            comm_bsend(send_ranges_buffer, 2 * num_subdomains, COMM_UINT, i,
                       exchange->tags.global_ids_exchange_ranges_send, comm);

            // send header
            comm_bsend(send_header_buffer, 2, COMM_UINT, i,
                       exchange->tags.global_ids_exchange_init, comm);

            // set up receive request for the header of index ranges
            comm_recv_callback(2, COMM_UINT, i,
                               exchange->tags.global_ids_exchange_init, comm,
                               exchange, extent_exchange_recv_callback, NULL);
         }
      }

      free(send_ranges_buffer);
   }
}

void enddef_direct_data_exchange(struct data_exchange * exchange) {

   // wait until everything is finished
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_init);
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_ranges_send);
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_ranges_recv);
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_data_header_send);
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_data_header_recv);   
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_data_send);
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_data_recv);
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_results_send);
   comm_wait(exchange->comm, exchange->tags.global_ids_exchange_results_recv);
}

void enddef_data_exchange(struct data_exchange * exchange) {

   if (exchange->type == DIRECT) {

      enddef_direct_data_exchange(exchange);
   } else {
      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }
}

void exchange_data_put(struct data_exchange exchange,
                   double ** data) {

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*(exchange.comm));
   comm_rank = get_comm_rank(*(exchange.comm));

   unsigned i, max_buffer_size;

   max_buffer_size = get_total_num_dependencies(exchange.data[0].send_points_per_subdomain);

   // get the maximum send buffer size
   for (i = 1; i < comm_size; ++i) {

      unsigned curr_num_deps;

      curr_num_deps = get_total_num_dependencies(exchange.data[i].send_points_per_subdomain);

      if (curr_num_deps > max_buffer_size)
         max_buffer_size = curr_num_deps;
   }

   double * send_buffer;

   send_buffer = malloc(max_buffer_size * sizeof(*send_buffer));

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(exchange.local_domain);

   unsigned j, k, offset;
   unsigned curr_subdomain_num_points;
   unsigned const * curr_subdomain_local_ids;

   for (i = 0; i < comm_size; ++i) {

      if (i == comm_rank) continue;

      if (get_total_num_dependencies(exchange.data[i].send_points_per_subdomain) == 0)
         continue;

      offset = 0;

      for (j = 0; j < num_subdomains; ++j) {

         curr_subdomain_num_points = exchange.data[i].send_points_per_subdomain.num_deps_per_element[j];
         curr_subdomain_local_ids = get_dependencies_of_element(*(struct const_dep_list*)&(exchange.data[i].send_points_per_subdomain), j);

         for (k = 0; k < curr_subdomain_num_points; ++k) {

            send_buffer[exchange.data[i].send_buffer_position[offset+k]] =
               data[j][curr_subdomain_local_ids[k]];
         }

         offset += curr_subdomain_num_points;
      }

      comm_bsend(send_buffer, offset, COMM_DBLE, i, exchange.tags.send_data,
                 exchange.comm);
   }

   free(send_buffer);
}

void exchange_data_get(struct data_exchange exchange,
                   double ** data) {

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*(exchange.comm));
   comm_rank = get_comm_rank(*(exchange.comm));

   unsigned i, max_buffer_size;

   max_buffer_size = get_total_num_dependencies(exchange.data[0].recv_points_per_subdomain);

   // get the maximum recv buffer size
   for (i = 1; i < comm_size; ++i) {

      unsigned curr_num_deps;

      curr_num_deps = get_total_num_dependencies(exchange.data[i].recv_points_per_subdomain);

      if (curr_num_deps > max_buffer_size)
         max_buffer_size = curr_num_deps;
   }

   double * recv_buffer;

   recv_buffer = malloc(max_buffer_size * sizeof(*recv_buffer));

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(exchange.local_domain);

   unsigned j, k, offset;
   unsigned curr_num_points_to_recv;
   unsigned curr_subdomain_num_points;
   unsigned const * curr_subdomain_local_ids;

   for (i = 0; i < comm_size; ++i) {

      if (i == comm_rank) continue;

      curr_num_points_to_recv = get_total_num_dependencies(exchange.data[i].recv_points_per_subdomain);

      if (curr_num_points_to_recv == 0) continue;

      comm_recv(recv_buffer, &curr_num_points_to_recv, COMM_DBLE, i,
                exchange.tags.recv_data, exchange.comm);

      offset = 0;

      for (j = 0; j < num_subdomains; ++j) {

         curr_subdomain_num_points = exchange.data[i].recv_points_per_subdomain.num_deps_per_element[j];
         curr_subdomain_local_ids = get_dependencies_of_element(*(struct const_dep_list*)&(exchange.data[i].recv_points_per_subdomain), j);

         for (k = 0; k < curr_subdomain_num_points; ++k) {

            data[j][curr_subdomain_local_ids[k]] =
               recv_buffer[exchange.data[i].recv_buffer_position[offset+k]];
         }

         offset += curr_subdomain_num_points;
      }
   }

   free(recv_buffer);
}

struct exchange_recv_callback_data {

   struct data_exchange exchange;
   double ** data;
};

static void exchange_data_recv_callback(struct communicator * comm,
                                        struct comm_message msg, void * user_data) {

   struct data_exchange * exchange;

   exchange = &(((struct exchange_recv_callback_data*)user_data)->exchange);

   double ** data;

   data = ((struct exchange_recv_callback_data*)user_data)->data;

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(exchange->local_domain);

   unsigned j, k, offset;
   unsigned curr_subdomain_num_points;
   unsigned const * curr_subdomain_local_ids;

   double * recv_buffer;

   recv_buffer = msg.buffer;

   offset = 0;

   for (j = 0; j < num_subdomains; ++j) {

      curr_subdomain_num_points = exchange->data[msg.src_rank].recv_points_per_subdomain.num_deps_per_element[j];
      curr_subdomain_local_ids = get_dependencies_of_element(*(struct const_dep_list*)&(exchange->data[msg.src_rank].recv_points_per_subdomain), j);

      for (k = 0; k < curr_subdomain_num_points; ++k) {

         data[j][curr_subdomain_local_ids[k]] =
            recv_buffer[exchange->data[msg.src_rank].recv_buffer_position[offset+k]];
      }

      offset += curr_subdomain_num_points;
   }

   free(user_data);
}

static void exchange_data_recv_callback_cancel(struct communicator * comm,
                                        void * user_data) {

   free(user_data);
}

void exchange_data_get_async(struct data_exchange exchange,
                             double ** data) {

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*(exchange.comm));
   comm_rank = get_comm_rank(*(exchange.comm));

   unsigned i;
   unsigned curr_num_points_to_recv;
   struct exchange_recv_callback_data * user_data;

   for (i = 0; i < comm_size; ++i) {

      if (i == comm_rank) continue;

      curr_num_points_to_recv = get_total_num_dependencies(exchange.data[i].recv_points_per_subdomain);

      if (curr_num_points_to_recv == 0) continue;

      user_data = malloc(1 * sizeof(*user_data));

      user_data->exchange = exchange;
      user_data->data = data;

      comm_recv_callback(curr_num_points_to_recv, COMM_DBLE, i,
                         exchange.tags.recv_data, exchange.comm,
                         user_data, exchange_data_recv_callback,
                         exchange_data_recv_callback_cancel);
   }
}

void exchange_data_sync(struct data_exchange exchange) {

   comm_wait(exchange.comm, exchange.tags.send_data);
   comm_wait(exchange.comm, exchange.tags.recv_data);
}

void free_data_exchange(struct data_exchange * exchange) {

   unsigned i, comm_size;

   comm_size = get_comm_size(*(exchange->comm));

   // for al
   for (i = 0; i < comm_size; ++i)
      free_exchange_data(exchange->data + i);
   free(exchange->data);
}
