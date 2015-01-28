/**
 * @file interpolation_method.c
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
#include <stdio.h>
#include <string.h>

#include "interpolation_method.h"
#include "communicator.h"
#include "global_search.h"
#include "ensure_array_size.h"
#include "utils.h"

struct interpolation_method_tags {

   // header tags are given by the calling interpolation method
   unsigned results_global_ids_header; // attach unique send tag to header
   unsigned results_global_ids_send; // unique send tag
   // unsigned results_global_ids_recv; // is received by sender
};

static struct {

   struct global_search * search_pointer;
   struct interpolation_method * method_pointer;
   int id;
} * id_lookup = NULL;

static unsigned num_ids_in_lookup = 0;

static void
generate_interpolation_method_tag(struct communicator * comm,
                                  unsigned tag,
                                  struct interpolation_method_tags * tags) {

   tags->results_global_ids_header = tag;
   tags->results_global_ids_send = yac_get_unique_comm_tag(comm, NULL);
}

struct global_ids_exchange_data {
   struct interpolation_method * method;
   struct interpolation_method_tags tags;

   struct {
      int * global_ids;
      unsigned num_values;
   } interpolated, not_interpolated;

   int ** global_ids_to_remove;
   unsigned * global_ids_to_remove_array_size;
   unsigned * num_global_ids_to_remove;

   unsigned num_received_global_id_messages;

   // data to continue the actual search
   void (*do_search_continue)(void * user_data, int * global_ids_to_remove,
                              unsigned num_global_ids);
   void * user_data;
};

static int compare_int(const void * a, const void * b) {

  return ((*(int*)a) > (*(int*)b)) - (*((int*)a) < (*(int*)b));
}

//! this routine is called by the communication layer via a call to
//! comm_recv_callback in \ref yac_exchange_results_init
static void recv_global_ids_callback(struct communicator * comm,
                                     struct comm_message msg,
                                     void * user_data) {

   unsigned comm_size, comm_rank;

   comm_size = yac_get_comm_size(comm);
   comm_rank = yac_get_comm_rank(comm);

   struct global_ids_exchange_data * data = user_data;

   unsigned num_remote_points = ((unsigned *)(msg.buffer))[0];
   unsigned recv_tag = ((unsigned *)(msg.buffer))[1];

   // receive the global ids of the points that can be interpolated by the
   // current other source process
   int * remote_global_ids;

   remote_global_ids = malloc(num_remote_points * sizeof(*remote_global_ids));

   if (num_remote_points > 0)
      yac_comm_recv(remote_global_ids, &num_remote_points, COMM_INT, msg.src_rank,
                recv_tag, comm);

   // if the remote keeps the points that can be interpolated by the local and
   // the remote process
   if (comm_rank < msg.src_rank) {

      unsigned j = 0;

      // match local data with remote data
      for (unsigned i = 0; i < data->interpolated.num_values; ++i) {

         while (j < num_remote_points &&
                data->interpolated.global_ids[i] > remote_global_ids[j]) ++j;

         if (j == num_remote_points) break;

         if (data->interpolated.global_ids[i] == remote_global_ids[j]) {
            ENSURE_ARRAY_SIZE(data->global_ids_to_remove[msg.src_rank],
                              data->global_ids_to_remove_array_size[msg.src_rank],
                              data->num_global_ids_to_remove[msg.src_rank]+1);

            data->global_ids_to_remove[msg.src_rank][data->num_global_ids_to_remove[msg.src_rank]++] =
               remote_global_ids[j];
         }
      }
   }

   unsigned j = 0;

   // match local data with remote data
   for (unsigned i = 0; i < data->not_interpolated.num_values; ++i) {

      while (j < num_remote_points &&
             data->not_interpolated.global_ids[i] > remote_global_ids[j]) ++j;

      if (j == num_remote_points) break;

      if (data->not_interpolated.global_ids[i] == remote_global_ids[j]) {
         ENSURE_ARRAY_SIZE(data->global_ids_to_remove[msg.src_rank],
                           data->global_ids_to_remove_array_size[msg.src_rank],
                           data->num_global_ids_to_remove[msg.src_rank]+1);

         data->global_ids_to_remove[msg.src_rank][data->num_global_ids_to_remove[msg.src_rank]++] =
            remote_global_ids[j];
      }
   }

   free(remote_global_ids);

   unsigned num_received_msgs;

   // make this atomic
   num_received_msgs = ++data->num_received_global_id_messages;

   if (num_received_msgs == comm_size - 1) {

      unsigned num_global_ids_to_remove = 0;
      int * global_ids_to_remove;

      for (unsigned i = 0; i < comm_size; ++i)
         num_global_ids_to_remove += data->num_global_ids_to_remove[i];

      global_ids_to_remove = malloc(num_global_ids_to_remove *
                                    sizeof(*global_ids_to_remove));

      // merge the lists of points that need to be removed
      num_global_ids_to_remove = 0;
      for (unsigned i = 0; i < comm_size; ++i) {
         memcpy(global_ids_to_remove + num_global_ids_to_remove,
                data->global_ids_to_remove[i],
                data->num_global_ids_to_remove[i] *
                sizeof(*global_ids_to_remove));
         num_global_ids_to_remove += data->num_global_ids_to_remove[i];
      }

      // sort the list
      yac_mergesort(global_ids_to_remove, num_global_ids_to_remove,
                    sizeof(*global_ids_to_remove), compare_int);

      // remove duplicated ids
      yac_remove_duplicates_int(global_ids_to_remove,
                                &num_global_ids_to_remove);

      free(data->interpolated.global_ids);
      free(data->not_interpolated.global_ids);
      for (unsigned i = 0; i < comm_size; ++i)
         free(data->global_ids_to_remove[i]);
      free(data->global_ids_to_remove);
      free(data->global_ids_to_remove_array_size);
      free(data->num_global_ids_to_remove);

      // pass list of points to actual search of interpolation method
      data->do_search_continue(data->user_data, global_ids_to_remove,
                               num_global_ids_to_remove);

      free(global_ids_to_remove);
      free(data);
   }
}

void yac_exchange_results_init(struct interpolation_method * method,
                               int * global_ids,
                               unsigned num_interpolated_values,
                               unsigned num_values,
                               unsigned tag,
                               struct communicator * comm,
                               void (*do_search_continue)(
                                  void * user_data,
                                  int * global_ids_to_remove,
                                  unsigned num_global_ids),
                               void * user_data) {

   unsigned i;

   unsigned comm_size, comm_rank;

   comm_size = yac_get_comm_size(comm);
   comm_rank = yac_get_comm_rank(comm);

   if (comm_size == 1) {
      do_search_continue(user_data, NULL, 0);
      return;
   }

   struct interpolation_method_tags tags;

   generate_interpolation_method_tag(comm, tag, &tags);

   struct global_ids_exchange_data * exchange_data;

   exchange_data = malloc(1 * sizeof(*exchange_data));

   exchange_data->method = method;
   exchange_data->tags = tags;

   exchange_data->interpolated.num_values = num_interpolated_values;
   exchange_data->interpolated.global_ids =
      malloc(num_interpolated_values *
             sizeof(*exchange_data->interpolated.global_ids));
   memcpy(exchange_data->interpolated.global_ids, global_ids,
          num_interpolated_values *
          sizeof(*exchange_data->interpolated.global_ids));
   yac_mergesort(exchange_data->interpolated.global_ids,
                 num_interpolated_values,
                 sizeof(*exchange_data->interpolated.global_ids),
                 compare_int);

   // send the global ids of the values that can be interpolated locally to the
   // other source processes
   for (i = 0; i < comm_size; ++i)
      if (i != comm_rank) {
         unsigned header[2] = {num_interpolated_values, tags.results_global_ids_send};

         if (num_interpolated_values > 0)
            yac_comm_bsend(exchange_data->interpolated.global_ids,
                           num_interpolated_values, COMM_INT, i,
                           tags.results_global_ids_send, comm);
         yac_comm_bsend(header, 2, COMM_UINT, i, tags.results_global_ids_header, comm);
      }

   exchange_data->not_interpolated.num_values =
      num_values - num_interpolated_values;
   exchange_data->not_interpolated.global_ids =
      malloc(exchange_data->not_interpolated.num_values *
             sizeof(*exchange_data->not_interpolated.global_ids));
   memcpy(exchange_data->not_interpolated.global_ids,
          global_ids + num_interpolated_values,
          exchange_data->not_interpolated.num_values *
          sizeof(*exchange_data->not_interpolated.global_ids));
   yac_mergesort(exchange_data->not_interpolated.global_ids,
                 exchange_data->not_interpolated.num_values,
                 sizeof(*exchange_data->not_interpolated.global_ids),
                 compare_int);

   exchange_data->global_ids_to_remove = malloc(comm_size * sizeof(*(exchange_data->global_ids_to_remove)));
   for (i = 0; i < comm_size; ++i)
      exchange_data->global_ids_to_remove[i] = NULL;
   exchange_data->global_ids_to_remove_array_size = calloc(comm_size, sizeof(*(exchange_data->global_ids_to_remove_array_size)));
   exchange_data->num_global_ids_to_remove = calloc(comm_size, sizeof(*(exchange_data->num_global_ids_to_remove)));

   exchange_data->num_received_global_id_messages = 0;

   exchange_data->do_search_continue = do_search_continue;
   exchange_data->user_data = user_data;

   // receive the global ids that can be interpolated by the other processes
   for (i = 0; i < comm_size; ++i)
      if (i != comm_rank)
         // the matching send can be found a few lines above in this routine
         yac_comm_recv_callback(2, COMM_UINT, i, tags.results_global_ids_header,
                                comm, exchange_data, recv_global_ids_callback,
                                NULL, MSG_PRIO_HIGH);
}

void yac_exchange_results_finish(struct interpolation_method * method,
                                 unsigned tag,
                                 struct communicator * comm) {

   yac_comm_wait(comm, tag);
   yac_comm_wait(comm, tag);
}

void yac_reset_interpolation_method(void) {

   free(id_lookup);
   id_lookup = NULL;
   num_ids_in_lookup = 0;
}

void yac_do_search_interpolation_method_deg(struct interpolation_method ** method,
                                            struct interpolation_plan_element ** plan_stack,
                                            int * global_ids,
                                            double * x_coordinates,
                                            double * y_coordinates,
                                            enum yac_location location,
                                            unsigned num_values,
                                            unsigned * num_interpolated_values,
                                            unsigned num_pointsets) {

   if ( x_coordinates != NULL )
      for ( unsigned i = 0 ; i < num_values; ++i )
         x_coordinates[i] *= rad;

   if ( y_coordinates != NULL )
      for ( unsigned i = 0 ; i < num_values; ++i )
         y_coordinates[i] *= rad;

   struct interpolation_method_data_request ** data_request;

   unsigned num_interpolation_methods = 0;

   while (method[num_interpolation_methods] != NULL) ++num_interpolation_methods;

   data_request = calloc(num_interpolation_methods, sizeof(*data_request));

   // execute method stack
   method[0]->vtable->do_search( method, plan_stack, global_ids, x_coordinates,
                                 y_coordinates, num_values, num_interpolated_values,
                                 data_request);
}

void yac_do_search_interpolation_method(struct interpolation_method ** method,
                                        struct interpolation_plan_element ** plan_stack,
                                        int * global_ids,
                                        double * x_coordinates,
                                        double * y_coordinates,
                                        enum yac_location location,
                                        unsigned num_values,
                                        unsigned * num_interpolated_values,
                                        unsigned num_pointsets) {

   struct interpolation_method_data_request ** data_request;

   unsigned num_interpolation_methods = 0;

   while (method[num_interpolation_methods] != NULL) ++num_interpolation_methods;

   data_request = calloc(num_interpolation_methods, sizeof(*data_request));

   // execute method stack
   method[0]->vtable->do_search( method, plan_stack, global_ids, x_coordinates,
                                 y_coordinates, num_values, num_interpolated_values,
                                 data_request);
}

void yac_enddef_interpolation_method(struct interpolation_method ** method) {

   method[0]->vtable->enddef(method);
}

void yac_get_source_exchange_data_interpolation_method(
   struct interpolation_method ** method,
   struct interpolation_method_data_request ** data_request,
   unsigned num_pointsets) {

   struct interpolation_method_data_request ** method_data_request;

   method[0]->vtable->get_source_exchange_data(method, &method_data_request);

   unsigned i, j;

   for (i = 0; i < num_pointsets; ++i) {
      (*data_request)[i].num_values = 0;
      (*data_request)[i].global_ids = NULL;
      (*data_request)[i].ranks = NULL;
   }

   for (i = 0; method[i] != NULL; ++i) {
      if (method_data_request[i] != NULL) {
         for (j = 0; j < num_pointsets; ++j) {
            if (method_data_request[i][j].num_values){

               (*data_request)[j].num_values += method_data_request[i][j].num_values;
               (*data_request)[j].global_ids = realloc((*data_request)[j].global_ids,
                                                       (*data_request)[j].num_values *
                                                       sizeof(*((*data_request)[j].global_ids)));
               (*data_request)[j].ranks = realloc((*data_request)[j].ranks,
                                                  (*data_request)[j].num_values *
                                                  sizeof(*((*data_request)[j].ranks)));

               memcpy((*data_request)[j].global_ids + (*data_request)[j].num_values -
                      method_data_request[i][j].num_values,
                      method_data_request[i][j].global_ids,
                      method_data_request[i][j].num_values *
                      sizeof(*((*data_request)[j].global_ids)));
               memcpy((*data_request)[j].ranks + (*data_request)[j].num_values -
                      method_data_request[i][j].num_values,
                      method_data_request[i][j].ranks,
                      method_data_request[i][j].num_values *
                      sizeof(*((*data_request)[j].ranks)));
            }
         }
         yac_free_interpolation_method_data_request(method_data_request[i],
                                                num_pointsets);
      }
   }
   free(method_data_request);
}

void yac_set_finish_callback_interpolation_method(struct interpolation_method ** method,
                                                  void (*callback)(void * user_data),
                                                  void * user_data) {

   while (method[1] != NULL) ++method;

   method[0]->vtable->set_finish_callback(method[0], callback, user_data);
}

void yac_init_interpolation_method(struct interpolation_method * method,
                               struct global_search * search) {

   int id = 0;
   int i;

   if (method == NULL || search == NULL)
      yac_internal_abort_message("ERROR(init_interpolation_method): invalid input data",
                                  __FILE__, __LINE__);

   for (i = 0; i < num_ids_in_lookup; ++i) {
      if (search == id_lookup[i].search_pointer) ++id;
      if (method == id_lookup[i].method_pointer)
         yac_internal_abort_message("ERROR(init_interpolation_method): method was already initialised",
                                    __FILE__, __LINE__);
   }

   id_lookup = realloc(id_lookup, (num_ids_in_lookup+1) * sizeof(*id_lookup));

   id_lookup[num_ids_in_lookup].search_pointer = search;
   id_lookup[num_ids_in_lookup].method_pointer = method;
   id_lookup[num_ids_in_lookup].id = id;
   num_ids_in_lookup++;
}

int yac_get_unique_id_interpolation_method(struct interpolation_method * method) {

   int i;

   if (method == NULL)
      yac_internal_abort_message("ERROR(get_unique_id_interpolation_method): invalid input data",
                                 __FILE__, __LINE__);

   for (i = 0; i < num_ids_in_lookup; ++i)
      if (id_lookup[i].method_pointer == method)
         return id_lookup[i].id;

   yac_internal_abort_message("ERROR(get_unique_id_interpolation_method): method was not initialised",
                              __FILE__, __LINE__);
   return -1;
}

void
yac_free_interpolation_method_data_request(struct interpolation_method_data_request * request,
                                           unsigned num_pointsets) {

   if (request != NULL) {

      unsigned i;

      for (i = 0; i < num_pointsets; ++i) {
         free(request[i].global_ids);
         free(request[i].ranks);
      }

      free(request);
   }
}

void yac_delete_interpolation_method(struct interpolation_method * method) {

   if (method == NULL)
      yac_internal_abort_message("ERROR(delete_interpolation_method): invalid input data",
                                 __FILE__, __LINE__);

   for (int i = 0; i < num_ids_in_lookup; ++i)
      if (id_lookup[i].method_pointer == method)
         id_lookup[i].method_pointer = NULL;

   method->vtable->delete(method);
}
