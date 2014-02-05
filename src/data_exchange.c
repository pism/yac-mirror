/**
 * @file data_exchange.c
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
#include "domain.h"
#include "communicator.h"
#include "dep_list.h"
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
   exchange->tags.send_header = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, remote_domain_name, local_domain_name, str_type,
                       str_header);
   exchange->tags.recv_header = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, local_domain_name, remote_domain_name, str_type,
                       str_data);
   exchange->tags.send_data = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, remote_domain_name, local_domain_name, str_type,
                       str_data);
   exchange->tags.recv_data = get_unique_comm_tag(exchange->comm, str_buf);

   free(str_buf);
}

void enddef_data_exchange(struct data_exchange * exchange) {

   if (exchange->child.child_enddef_callback != NULL)
      exchange->child.child_enddef_callback(exchange);
}

void exchange_data_put_(struct data_exchange exchange, unsigned bundle_size,
                        double *** data, unsigned send_header) {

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

   send_buffer = malloc(max_buffer_size * bundle_size * sizeof(*send_buffer));

   unsigned j, k, l, offset;
   unsigned curr_subdomain_num_points;
   unsigned const * curr_subdomain_local_ids;
   unsigned num_points;

   for (i = 0; i < comm_size; ++i) {

      num_points = get_total_num_dependencies(exchange.data[i].send_points_per_subdomain);

      if (num_points == 0)
         continue;

      offset = 0;

      unsigned num_subdomains;

      num_subdomains = exchange.data[i].send_points_per_subdomain.num_elements;

      for (j = 0; j < num_subdomains; ++j) {

         curr_subdomain_num_points = exchange.data[i].send_points_per_subdomain.num_deps_per_element[j];
         curr_subdomain_local_ids = get_dependencies_of_element(exchange.data[i].send_points_per_subdomain, j);

         for (k = 0; k < curr_subdomain_num_points; ++k) {

            for (l = 0; l < bundle_size; ++l)
               send_buffer[exchange.data[i].send_buffer_position[offset+k]+l*num_points] =
                  data[l][j][curr_subdomain_local_ids[k]];
         }

         offset += curr_subdomain_num_points;
      }

      comm_bsend(send_buffer, offset * bundle_size, COMM_DBLE, i,
                 exchange.tags.send_data, exchange.comm);
      if (send_header) {
         unsigned header [2];

         header[0] = offset;
         header[1] = bundle_size;
         comm_bsend(header, 2, COMM_UINT, i, exchange.tags.send_header,
                    exchange.comm);
      }
   }

   free(send_buffer);
}

void exchange_data_put(struct data_exchange exchange,
                       double ** data) {

   double *** dummy_bundle;

   dummy_bundle = &data;

   exchange_data_put_(exchange, 1, dummy_bundle, 0);
}

void exchange_data_bundle_put(struct data_exchange exchange, unsigned bundle_size,
                              double *** data) {

   exchange_data_put_(exchange, bundle_size, data, 1);
}

void unpack_exchange_data(double * recv_buffer, double *** data, unsigned bundle_size,
                          struct exchange_data exchange_data) {

   unsigned num_subdomains;

   num_subdomains = exchange_data.recv_points_per_subdomain.num_elements;

   unsigned j, k, l, offset;
   unsigned curr_subdomain_num_points;
   unsigned const * curr_subdomain_local_ids;
   unsigned num_points;

   num_points = get_total_num_dependencies(exchange_data.recv_points_per_subdomain);

   offset = 0;

   for (j = 0; j < num_subdomains; ++j) {

      curr_subdomain_num_points = exchange_data.recv_points_per_subdomain.num_deps_per_element[j];
      curr_subdomain_local_ids = get_dependencies_of_element(exchange_data.recv_points_per_subdomain, j);

      for (k = 0; k < curr_subdomain_num_points; ++k) {

         for (l = 0; l < bundle_size; ++l)
            data[l][j][curr_subdomain_local_ids[k]] =
               recv_buffer[exchange_data.recv_buffer_position[offset+k]+l*num_points];
      }

      offset += curr_subdomain_num_points;
   }
}

void exchange_data_get_(struct data_exchange exchange, unsigned bundle_size,
                        double *** data, unsigned recv_header) {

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

   recv_buffer = malloc(max_buffer_size * bundle_size * sizeof(*recv_buffer));

   unsigned curr_num_points_to_recv;

   for (i = 0; i < comm_size; ++i) {

      curr_num_points_to_recv = get_total_num_dependencies(exchange.data[i].recv_points_per_subdomain);

      if (curr_num_points_to_recv == 0) continue;

      if (recv_header) {

         unsigned header[2];
         unsigned header_size;

         header_size = 2;

         comm_recv(header, &header_size, COMM_UINT, i,
                   exchange.tags.recv_header, exchange.comm);

         if (header[0] != curr_num_points_to_recv || header[1] != bundle_size) {

            abort_message ( "ERROR: Wrong header messages",  __FILE__, __LINE__ );

         }
      }

      curr_num_points_to_recv *=  bundle_size;

      comm_recv(recv_buffer, &curr_num_points_to_recv, COMM_DBLE, i,
                exchange.tags.recv_data, exchange.comm);

      unpack_exchange_data(recv_buffer, data, bundle_size, exchange.data[i]);
   }

   free(recv_buffer);
}

void exchange_data_get(struct data_exchange exchange,
                       double ** data) {

   double *** dummy_bundle;

   dummy_bundle = &data;

   exchange_data_get_(exchange, 1, dummy_bundle, 0);
}

void exchange_data_bundle_get(struct data_exchange exchange, unsigned bundle_size,
                              double *** data) {

   exchange_data_get_(exchange, bundle_size, data, 1);
}

struct exchange_recv_callback_data {

   struct data_exchange exchange;
   unsigned bundle_size;
   double *** data;
   unsigned free_data_pointer;
};

static void exchange_header_recv_callback(struct communicator * comm,
                                          struct comm_message msg, void * user_data) {

   struct data_exchange exchange;
   unsigned bundle_size;
   double *** data;
   unsigned data_size;

   exchange = ((struct exchange_recv_callback_data*)user_data)->exchange;
   bundle_size = ((struct exchange_recv_callback_data*)user_data)->bundle_size;
   data = ((struct exchange_recv_callback_data*)user_data)->data;
   data_size = get_total_num_dependencies(exchange.data[msg.src_rank].recv_points_per_subdomain);

   unsigned * header;

   header = msg.buffer;

   if (header[0] != data_size || header[1] != bundle_size) {

      abort_message ( "ERROR: Wrong header messages",  __FILE__, __LINE__ );
   }

   double * recv_buffer;
   unsigned recv_size;

   recv_size = data_size * bundle_size;

   recv_buffer = malloc(recv_size * sizeof(*recv_buffer));

   comm_recv(recv_buffer, &recv_size, COMM_DBLE, msg.src_rank, exchange.tags.recv_data,
             comm);

   unpack_exchange_data(recv_buffer, data, bundle_size, exchange.data[msg.src_rank]);

   free(recv_buffer);
   if (((struct exchange_recv_callback_data*)user_data)->free_data_pointer)
      free(((struct exchange_recv_callback_data*)user_data)->data);
   free(user_data);
}

static void exchange_data_recv_callback(struct communicator * comm,
                                        struct comm_message msg, void * user_data) {

   struct data_exchange exchange;
   unsigned bundle_size;
   double *** data;

   exchange = ((struct exchange_recv_callback_data*)user_data)->exchange;
   bundle_size = ((struct exchange_recv_callback_data*)user_data)->bundle_size;
   data = ((struct exchange_recv_callback_data*)user_data)->data;

   unpack_exchange_data(msg.buffer, data, bundle_size, exchange.data[msg.src_rank]);

   if (((struct exchange_recv_callback_data*)user_data)->free_data_pointer)
      free(((struct exchange_recv_callback_data*)user_data)->data);
   free(user_data);
}

static void exchange_data_recv_callback_cancel(struct communicator * comm,
                                               void * user_data) {

   if (((struct exchange_recv_callback_data*)user_data)->free_data_pointer)
      free(((struct exchange_recv_callback_data*)user_data)->data);
   free(user_data);
}


void exchange_data_get_async_(struct data_exchange exchange, unsigned bundle_size, 
                              double *** data, unsigned recv_header,
                              unsigned data_pointer_is_no_stack) {

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*(exchange.comm));
   comm_rank = get_comm_rank(*(exchange.comm));

   unsigned i;
   unsigned curr_num_points_to_recv;
   struct exchange_recv_callback_data * user_data;

   for (i = 0; i < comm_size; ++i) {

      curr_num_points_to_recv = get_total_num_dependencies(exchange.data[i].recv_points_per_subdomain);

      if (curr_num_points_to_recv == 0) continue;

      curr_num_points_to_recv *= bundle_size;

      user_data = malloc(1 * sizeof(*user_data));

      user_data->exchange = exchange;
      user_data->bundle_size = bundle_size;
      if (data_pointer_is_no_stack) {
         user_data->data = malloc(1 * sizeof(*(user_data->data)));
         *(user_data->data) = *data;
         user_data->free_data_pointer = 1==1;
      } else {
         user_data->data = data;
         user_data->free_data_pointer = 1==0;
      }

      if (recv_header) {
         comm_recv_callback(2, COMM_UINT, i, exchange.tags.recv_header, exchange.comm,
                            user_data, exchange_header_recv_callback,
                            exchange_data_recv_callback_cancel, MSG_PRIO_HIGH);
      } else {
         comm_recv_callback(curr_num_points_to_recv, COMM_DBLE, i,
                            exchange.tags.recv_data, exchange.comm,
                            user_data, exchange_data_recv_callback,
                            exchange_data_recv_callback_cancel, MSG_PRIO_HIGH);
      }
   }
}

void exchange_data_get_async(struct data_exchange exchange,
                             double ** data) {

   exchange_data_get_async_(exchange, 1, &data, 0, 1);
}

void exchange_data_bundle_get_async(struct data_exchange exchange, unsigned bundle_size,
                                    double *** data) {

   exchange_data_get_async_(exchange, bundle_size, data, 1, 0);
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

   if (exchange->child.child_free_callback != NULL)
      exchange->child.child_free_callback(exchange);

   unsigned i, comm_size;

   comm_size = get_comm_size(*(exchange->comm));

   // for all
   for (i = 0; i < comm_size; ++i)
      free_exchange_data(exchange->data + i);
   free(exchange->data);
}
