#include <stdlib.h>
#include <string.h>

#include "data_exchange.h"
#include "domain.h"
#include "communicator.h"
#include "utils.h"

static void generate_tag_string(char * buf, char const * domain_a,
                                char const * domain_b, char const * type,
                                char const * tag_str) {

   strcpy(buf, domain_a);
   strcat(buf, domain_b);
   strcat(buf, type);
   strcat(buf, tag_str);
}

// generates unique tags for the direct exchange initialisation process
void generate_data_exchange_tags(struct data_exchange * exchange,
                                 char * local_domain_name,
                                 char * remote_domain_name) {

   char const * str_header = "header";
   char const * str_data   = "data";

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_header);

   char const * str_type = "general";

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(local_domain_name) +
                      strlen(remote_domain_name) + strlen(str_type) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, local_domain_name, remote_domain_name, str_type,
                       str_header);
   exchange->tags.send_header = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, remote_domain_name, local_domain_name, str_type,
                       str_header);
   exchange->tags.recv_header = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, local_domain_name, remote_domain_name, str_type,
                       str_data);
   exchange->tags.send_data = get_unique_comm_tag(*(exchange->comm), str_buf);

   generate_tag_string(str_buf, remote_domain_name, local_domain_name, str_type,
                       str_data);
   exchange->tags.recv_data = get_unique_comm_tag(*(exchange->comm), str_buf);

   free(str_buf);
}

void enddef_data_exchange(struct data_exchange * exchange) {

   exchange->child.child_enddef_callback(exchange);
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

   unsigned j, k, offset;
   unsigned curr_subdomain_num_points;
   unsigned const * curr_subdomain_local_ids;

   for (i = 0; i < comm_size; ++i) {

      if (get_total_num_dependencies(exchange.data[i].send_points_per_subdomain) == 0)
         continue;

      offset = 0;

      unsigned num_subdomains;

      num_subdomains = exchange.data[i].send_points_per_subdomain.num_elements;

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

   unsigned j, k, offset;
   unsigned curr_num_points_to_recv;
   unsigned curr_subdomain_num_points;
   unsigned const * curr_subdomain_local_ids;

   for (i = 0; i < comm_size; ++i) {

      curr_num_points_to_recv = get_total_num_dependencies(exchange.data[i].recv_points_per_subdomain);

      if (curr_num_points_to_recv == 0) continue;

      comm_recv(recv_buffer, &curr_num_points_to_recv, COMM_DBLE, i,
                exchange.tags.recv_data, exchange.comm);

      offset = 0;

      unsigned num_subdomains;

      num_subdomains = exchange.data[i].recv_points_per_subdomain.num_elements;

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

   num_subdomains = exchange->data[msg.src_rank].recv_points_per_subdomain.num_elements;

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

void init_exchange_data(struct exchange_data * data) {

   init_dep_list(&(data->recv_points_per_subdomain));
   init_dep_list(&(data->send_points_per_subdomain));
   data->send_buffer_position = NULL;
   data->recv_buffer_position = NULL;
}

void free_exchange_data(struct exchange_data * data) {

   free_dep_list(&(data->recv_points_per_subdomain));
   free_dep_list(&(data->send_points_per_subdomain));
   if (data->send_buffer_position != data->recv_buffer_position)
      free(data->recv_buffer_position);
   free(data->send_buffer_position);
}

void init_data_exchange(struct data_exchange * exchange, struct communicator * comm,
                        char * local_domain_name, char * remote_domain_name,
                        void (*child_enddef_callback)(void * data_exchange),
                        void (*child_free_callback)(void * data_exchange),
                        void * child_data) {

   unsigned comm_size;

   comm_size = get_comm_size(*comm);

   exchange->comm = comm;
   exchange->data = malloc(comm_size * sizeof(*(exchange->data)));

   unsigned i;

   for (i = 0; i < comm_size; ++i)
      init_exchange_data(exchange->data+i);

   exchange->child.child_enddef_callback = child_enddef_callback;
   exchange->child.child_free_callback = child_free_callback;
   exchange->child.child_data = child_data;

   generate_data_exchange_tags(exchange, local_domain_name, remote_domain_name);
}

void free_data_exchange(struct data_exchange * exchange) {

   exchange->child.child_free_callback(exchange);

   unsigned i, comm_size;

   comm_size = get_comm_size(*(exchange->comm));

   // for al
   for (i = 0; i < comm_size; ++i)
      free_exchange_data(exchange->data + i);
   free(exchange->data);
}
