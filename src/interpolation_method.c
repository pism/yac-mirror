#include <stdlib.h>
#include <string.h>

#include "interpolation_method.h"
#include "communicator.h"
#include "global_search.h"
#include "ensure_array_size.h"

struct interpolation_method_tags {

   unsigned results_global_ids_header_send;
   unsigned results_global_ids_header_recv;
   unsigned results_global_ids_send;
   unsigned results_global_ids_recv;
};

static void generate_tag_string(char * buf, char const * tag_base_str,
                                char const * source_domain_name,
                                char const * target_domain_name,
                                char const * tag_str) {

   strcpy(buf, tag_base_str);
   strcat(buf, source_domain_name);
   strcat(buf, target_domain_name);
   strcat(buf, tag_str);
}

static void
generate_interpolation_method_tag(struct interpolation_method * method,
                                  struct interpolation_method_tags * tags) {

   char const * str_base_str          = "interpolation method";
   char const * str_global_ids_header = "exchange global ids header";
   char const * str_global_ids        = "exchange global ids";

   struct global_search const * search;

   search = method->vtable->get_global_search(method);

   struct communicator * comm;

   comm = get_communicator(*search);

   char const * source_domain_name;
   char const * target_domain_name;

   source_domain_name = get_local_domain_name(*search);
   target_domain_name = get_remote_domain_name(*search);

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_global_ids_header);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(source_domain_name) +
                      strlen(target_domain_name) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, str_base_str, source_domain_name,
                       target_domain_name, str_global_ids_header);
   tags->results_global_ids_header_send = get_unique_comm_tag(*comm, str_buf);
   tags->results_global_ids_header_recv = tags->results_global_ids_header_send;
   generate_tag_string(str_buf, str_base_str, source_domain_name,
                       target_domain_name, str_global_ids);
   tags->results_global_ids_send = get_unique_comm_tag(*comm, str_buf);
   tags->results_global_ids_recv = tags->results_global_ids_send;

   free(str_buf);
}

struct global_ids_exchange_data {
   struct interpolation_method * method;
   struct interpolation_method_tags tags;

   int * global_ids;
   unsigned num_interpolated_points;
   unsigned num_points;

   int ** global_ids_to_remove;
   unsigned * global_ids_to_remove_array_size;
   unsigned * num_global_ids_to_remove;

   unsigned num_received_global_id_messages;

   // data to continue the actual search
   void (*do_search_continue)(void * user_data, int * global_ids_to_remove,
                              unsigned num_global_ids);
   void * user_data;
};

static void insertion_sort(int element, int * a, unsigned * curr_length) {

   unsigned i, j;

   if (*curr_length > 0) {

      for (i = 0; i < *curr_length; ++i)
         if (a[i] >= element) break;

      // if the element is already in the array
      if ((i != *curr_length) && (a[i] == element)) return;

      // copy new element into array and move bigger elements one position up
      for (j = *curr_length; j > i; --j) {

         a[j] = a[j-1];
      }

      a[i] = element;

      // increase array length indicator
      ++(*curr_length);

   } else {

      a[0] = element;
      *curr_length = 1;
   }
}

static void recv_global_ids_callback(struct communicator * comm,
                                     struct comm_message msg,
                                     void * user_data) {

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*comm);
   comm_rank = get_comm_rank(*comm);

   struct global_ids_exchange_data * data = user_data;

   unsigned num_remote_points = *(unsigned *)(msg.buffer);

   // receive the global ids of the points that can be interpolated by the
   // current other source process
   int * remote_global_ids;

   remote_global_ids = malloc(num_remote_points * sizeof(*remote_global_ids));

   comm_recv(remote_global_ids, &num_remote_points, COMM_INT, msg.src_rank,
             data->tags.results_global_ids_recv, comm);

   // determine which process will take care of points that can be
   // handled by the local and the remote process
   unsigned local_process_keeps_points;
   {
      unsigned temp;

      if (msg.src_rank < comm_rank)
         temp = (((comm_size+1)/2)*2 + msg.src_rank) - comm_rank;
      else
         temp = msg.src_rank - comm_rank;

      if (temp == comm_size / 2)
         local_process_keeps_points = msg.src_rank < comm_rank;
      else
         local_process_keeps_points = temp < ((comm_size+1)/2);
   }

   unsigned i, j;
   // match local data with remote data
   for (i = (local_process_keeps_points)?data->num_interpolated_points:0;
        i < data->num_points; ++i) {
      for (j = 0; j < num_remote_points; ++j) {

         if (data->global_ids[i] == remote_global_ids[j]) {

            ENSURE_ARRAY_SIZE(data->global_ids_to_remove[msg.src_rank],
                              data->global_ids_to_remove_array_size[msg.src_rank],
                              data->num_global_ids_to_remove[msg.src_rank]+1);

            data->global_ids_to_remove[msg.src_rank][data->num_global_ids_to_remove[msg.src_rank]++] =
               data->global_ids[i];
            break;
         }
      }
   }

   free(remote_global_ids);

   unsigned num_received_msgs;

   // make this atomic
   num_received_msgs = ++data->num_received_global_id_messages;

   if (num_received_msgs == comm_size - 1) {

      int * global_ids_to_remove;
      unsigned global_ids_to_remove_array_size;
      unsigned num_global_ids_to_remove;

      global_ids_to_remove = data->global_ids_to_remove[0];
      global_ids_to_remove_array_size = data->global_ids_to_remove_array_size[0];
      num_global_ids_to_remove = data->num_global_ids_to_remove[0];

      // merge the list of points that need to be removed
      for (i = 1; i < comm_size; ++i) {
         for (j = 0; j < data->num_global_ids_to_remove[i]; ++j) {
            ENSURE_ARRAY_SIZE(global_ids_to_remove,
                              global_ids_to_remove_array_size,
                              num_global_ids_to_remove + 1);

            insertion_sort(data->global_ids_to_remove[i][j],
                           global_ids_to_remove, &num_global_ids_to_remove);
         }
      }

      global_ids_to_remove = realloc(global_ids_to_remove,
                                     num_global_ids_to_remove *
                                     sizeof(*global_ids_to_remove));

      for (i = 1; i < comm_size; ++i)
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

void exchange_results_init(struct interpolation_method * method,
                           int * global_ids,
                           unsigned num_interpolated_points,
                           unsigned num_points,
                           struct communicator * comm,
                           void (*do_search_continue)(
                              void * user_data,
                              int * global_ids_to_remove,
                              unsigned num_global_ids),
                           void * user_data) {

   unsigned i;

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*comm);
   comm_rank = get_comm_rank(*comm);

   if (comm_size == 1) {
      do_search_continue(user_data, NULL, 0);
      return;
   }

   struct interpolation_method_tags tags;

   generate_interpolation_method_tag(method, &tags);

   // send the global ids of the points that can be interpolated locally to the
   // other source processes
   for (i = 0; i < comm_size; ++i)
      if (i != comm_rank) {
         comm_bsend(global_ids, num_interpolated_points, COMM_INT, i,
                    tags.results_global_ids_send, comm);
         comm_bsend(&num_interpolated_points, 1, COMM_UINT, i,
                    tags.results_global_ids_header_send, comm);
      }

   struct global_ids_exchange_data * exchange_data;

   exchange_data = malloc(1 * sizeof(*exchange_data));

   exchange_data->method = method;
   exchange_data->tags = tags;

   exchange_data->global_ids = global_ids;
   exchange_data->num_interpolated_points = num_interpolated_points;
   exchange_data->num_points = num_points;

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
         comm_recv_callback(1, COMM_UINT, i, tags.results_global_ids_header_recv,
                            comm, exchange_data, recv_global_ids_callback, NULL);
}

void exchange_results_finish(struct interpolation_method * method,
                             struct communicator * comm) {

   struct interpolation_method_tags tags;

   generate_interpolation_method_tag(method, &tags);

   comm_wait(comm, tags.results_global_ids_header_recv);
   comm_wait(comm, tags.results_global_ids_recv);
}

void do_search_interpolation_method(struct interpolation_method ** method,
                                    struct interpolation_plan_element ** plan_stack,
                                    int * global_ids,
                                    double * x_coordinates,
                                    double * y_coordinates,
                                    unsigned num_points,
                                    unsigned * num_interpolated_points,
                                    unsigned num_points_per_subdomain) {

   struct interpolation_method_data_request ** data_request;

   unsigned num_interpolation_methods = 0;

   while (method[num_interpolation_methods] != NULL) ++num_interpolation_methods;

   data_request = calloc(num_interpolation_methods, sizeof(*data_request));

   // execute method stack
   method[0]->vtable->do_search( method, plan_stack, global_ids, x_coordinates,
                                 y_coordinates, num_points, num_interpolated_points,
                                 data_request);
}

void enddef_interpolation_method(struct interpolation_method ** method) {

   method[0]->vtable->enddef(method);
}

void get_source_exchange_data_interpolation_method(
   struct interpolation_method ** method,
   struct interpolation_method_data_request ** data_request,
   unsigned num_points_per_subdomain) {

   struct interpolation_method_data_request ** method_data_request;

   method[0]->vtable->get_source_exchange_data(method, &method_data_request);

   unsigned i, j;

   for (i = 0; i < num_points_per_subdomain; ++i) {
      (*data_request)[i].num_points = 0;
      (*data_request)[i].global_ids = NULL;
      (*data_request)[i].ranks = NULL;
   }

   for (i = 0; method[i] != NULL; ++i) {
      if (method_data_request[i] != NULL) {
         for (j = 0; j < num_points_per_subdomain; ++j) {
            if (method_data_request[i][j].num_points){

               (*data_request)[j].num_points += method_data_request[i][j].num_points;
               (*data_request)[j].global_ids = realloc((*data_request)[j].global_ids,
                                                       (*data_request)[j].num_points *
                                                       sizeof(*((*data_request)[j].global_ids)));
               (*data_request)[j].ranks = realloc((*data_request)[j].ranks,
                                                  (*data_request)[j].num_points *
                                                  sizeof(*((*data_request)[j].ranks)));

               memcpy((*data_request)[j].global_ids + (*data_request)[j].num_points -
                      method_data_request[i][j].num_points,
                      method_data_request[i][j].global_ids,
                      method_data_request[i][j].num_points *
                      sizeof(*((*data_request)[j].global_ids)));
               memcpy((*data_request)[j].ranks + (*data_request)[j].num_points -
                      method_data_request[i][j].num_points,
                      method_data_request[i][j].ranks,
                      method_data_request[i][j].num_points *
                      sizeof(*((*data_request)[j].ranks)));
            }
         }
         free_interpolation_method_data_request(method_data_request[i],
                                                num_points_per_subdomain);
      }
   }
   free(method_data_request);
}

void set_finish_callback_interpolation_method(struct interpolation_method ** method,
                                              void (*callback)(void * user_data),
                                              void * user_data) {

   while (method[1] != NULL) ++method;

   method[0]->vtable->set_finish_callback(method[0], callback, user_data);
}

void
free_interpolation_method_data_request(struct interpolation_method_data_request * request,
                                       unsigned num_points_per_subdomain) {

   if (request != NULL) {

      unsigned i;

      for (i = 0; i < num_points_per_subdomain; ++i) {
         free(request[i].global_ids);
         free(request[i].ranks);
      }

      free(request);
   }
}

void delete_interpolation_method(struct interpolation_method * method) {

   method->vtable->delete(method);
}
