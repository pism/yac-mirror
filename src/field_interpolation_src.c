#include <stdlib.h>
#include <string.h>

#include "field_interpolation.h"
#include "field_interpolation_src.h"
#include "interpolation_method.h"
#include "interpolation_plan.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "global_search.h"

static void
field_interpolation_src_enddef(struct field_interpolation * interpolation);
static void
field_interpolation_src_put(struct field_interpolation * interpolation,
                            double *** data);
static void
field_interpolation_src_get(struct field_interpolation * interpolation,
                            double ** data);
static void
field_interpolation_src_delete(struct field_interpolation * interpolation);

static struct field_interpolation_vtable field_interpolation_src_vtable = {
                                       field_interpolation_src_enddef,
                                       field_interpolation_src_put,
                                       field_interpolation_src_get,
                                       field_interpolation_src_delete};

struct field_interpolation_src_tags {

   unsigned interpolation_results_send;
   unsigned interpolation_point_data_recv;
   unsigned interpolation_point_data_header_recv;
   unsigned interpolation_halo_send;
   unsigned interpolation_halo_recv;
   unsigned interpolation_halo_data_send;
   unsigned interpolation_halo_data_recv;
   unsigned interpolation_halo_exchange_send;
   unsigned interpolation_halo_exchange_recv;
   unsigned interpolation_put;
};

/**
 * request from target processes for data that needs to be interpolated
 */
struct field_interpolation_request {

   double * x_coordinates;
   double * y_coordinates;
   int * global_ids;
   unsigned num_points;

   enum location point_location;

   unsigned rank;
};

struct field_interpolation_src {

   // basic field interpolation data
   struct field_interpolation_vtable * vtable;
   struct communicator * comm;
   struct coupling_field * field;
   struct global_search * search;
   char * other_field_name;

   // source field interpolation data
   struct field_interpolation_src_tags tags;

   struct interpolation_method ** methods;
   struct interpolation_plan_element ** plans;
   unsigned num_interpolation_methods;
   unsigned * num_interpolated_points_per_method;
   unsigned total_num_interpolated_points;

   struct field_interpolation_request * target_requests;
   unsigned num_target_requests;
   unsigned num_open_target_requests;

   int * collected_global_ids;       //!< global ids of all target points that are to be
                                     //!< interpolated
   double * collected_x_coordinates; //!< x coordinates of all target points that are to
                                     //!< be interpolated
   double * collected_y_coordinates; //!< y coordinates of all target points that are to
                                     //!< be interpolated
   unsigned total_num_points;        //!< total number of target points that are to be
                                     //!< interpolated

   struct {
      unsigned subdomain_idx;
      unsigned points_set_idx;
      unsigned local_id;
   } * halo_send_points;
   struct {
      unsigned position;
      unsigned points_set_idx;
   } * halo_recv_points;
   unsigned * num_halo_send_points_per_msg,
            * num_halo_recv_points_per_msg,
            * num_halo_recv_points_per_points_set;
   unsigned * halo_send_ranks, * halo_recv_ranks;
   unsigned num_halo_send_messages, num_halo_recv_messages;

   struct dep_list send_list; //!< contains for each target process, that gets interpolated
                              //!< points from this process, the points from the array, 
                              //!< that is returned by
                              //!< \ref execute_interpolation_plan_element, that need to
                              //!< be sent in the put operation
                              //!<
                              //!< \todo this should be replace by a better communication scheme/library (e.g. yaxt)
   unsigned * send_ranks;     //!< target process ranks for the messages in send_list
   unsigned max_send_buffer_size;
};

static void generate_tag_string(char * buf, char const * tag_base_str,
                                char const * local_domain_name,
                                char const * remote_domain_name,
                                char const * local_field_name,
                                char const * remote_field_name,
                                char const * tag_str) {

   strcpy(buf, tag_base_str);
   strcat(buf, local_domain_name);
   strcat(buf, remote_domain_name);
   strcat(buf, local_field_name);
   strcat(buf, remote_field_name);
   strcat(buf, tag_str);
}

static void
generate_field_interpolation_tag(struct field_interpolation_src * inter_src) {

   char const * str_base_str          = "field interpolation";
   char const * str_results           = "results";
   char const * str_point_data_header = "point data header";
   char const * str_halo              = "halo init header";
   char const * str_halo_data         = "halo init data";
   char const * str_halo_exchange     = "halo exchange data";
   char const * str_point_data        = "point data";
   char const * str_point_put_get     = "point put get";

   struct global_search const * search;

   search = inter_src->search;

   struct communicator * search_comm, * domain_comm;

   search_comm = get_communicator(*search);
   domain_comm = get_domain_comm(inter_src->field->domain);

   char const * local_domain_name;
   char const * remote_domain_name;

   local_domain_name  = get_local_domain_name(*search);
   remote_domain_name = get_remote_domain_name(*search);

   char const * local_field_name;
   char const * remote_field_name;

   local_field_name  = inter_src->field->name;
   remote_field_name = inter_src->other_field_name;

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_halo_exchange);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(local_domain_name) +
                      strlen(remote_domain_name) +
                      strlen(local_field_name) +
                      strlen(remote_field_name) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_results);
   inter_src->tags.interpolation_results_send = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_point_data);
   inter_src->tags.interpolation_point_data_recv = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_point_data_header);
   inter_src->tags.interpolation_point_data_header_recv = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_halo);
   inter_src->tags.interpolation_halo_send = get_unique_comm_tag(*domain_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_halo);
   inter_src->tags.interpolation_halo_recv = get_unique_comm_tag(*domain_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_data);
   inter_src->tags.interpolation_halo_data_send = get_unique_comm_tag(*domain_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_data);
   inter_src->tags.interpolation_halo_data_recv = get_unique_comm_tag(*domain_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_exchange);
   inter_src->tags.interpolation_halo_exchange_send = get_unique_comm_tag(*domain_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_exchange);
   inter_src->tags.interpolation_halo_exchange_recv = get_unique_comm_tag(*domain_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_point_put_get);
   inter_src->tags.interpolation_put = get_unique_comm_tag(*search_comm, str_buf);

   free(str_buf);
}

/**
 * merges all collected target requests (coordinates and global ids) and
 * applies the intepolation method stack to this information
 */
static void
process_collected_target_requests(struct field_interpolation_src * inter_src) {

   unsigned i;

   inter_src->total_num_points = 0;

   for (i = 0; i < inter_src->num_target_requests; ++i)
      inter_src->total_num_points += inter_src->target_requests[i].num_points;

   inter_src->collected_global_ids = malloc(inter_src->total_num_points *
      sizeof(*(inter_src->collected_global_ids)));
   inter_src->collected_x_coordinates = malloc(inter_src->total_num_points *
      sizeof(*(inter_src->collected_x_coordinates)));
   inter_src->collected_y_coordinates = malloc(inter_src->total_num_points *
      sizeof(*(inter_src->collected_y_coordinates)));

   unsigned offset = 0;

   // merge information of all target requests
   for (i = 0; i < inter_src->num_target_requests; ++i) {

      memcpy(inter_src->collected_global_ids+offset,
             inter_src->target_requests[i].global_ids,
             inter_src->target_requests[i].num_points *
             sizeof(*(inter_src->collected_global_ids)));
      memcpy(inter_src->collected_x_coordinates+offset,
             inter_src->target_requests[i].x_coordinates,
             inter_src->target_requests[i].num_points *
             sizeof(*(inter_src->collected_x_coordinates)));
      memcpy(inter_src->collected_y_coordinates+offset,
             inter_src->target_requests[i].y_coordinates,
             inter_src->target_requests[i].num_points *
             sizeof(*(inter_src->collected_y_coordinates)));

      offset += inter_src->target_requests[i].num_points;
   }

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(inter_src->field));

   // apply method stack to collected target information
   do_search_interpolation_method(inter_src->methods, inter_src->plans,
                                  inter_src->collected_global_ids,
                                  inter_src->collected_x_coordinates,
                                  inter_src->collected_y_coordinates,
                                  inter_src->total_num_points,
                                  inter_src->num_interpolated_points_per_method,
                                  num_points_per_subdomain);
}

/**
 * receives and collectes the points that have to be interpolated
 * by the target processes
 *
 * once all points are collected an interpolation method stack
 * is applied to the collected data
 */
static void
receive_interpolation_init_header_callback(struct communicator * comm,
                                           struct comm_message msg,
                                           void * user_data) {

   struct field_interpolation_src * inter_src;

   inter_src = user_data;

   unsigned num_points;
   enum location point_location;

   num_points = ((unsigned*)(msg.buffer))[0];
   point_location = ((unsigned*)(msg.buffer))[1];

   // set up buffers for receiving points data and global ids
   double * dble_buffer;
   int * int_buffer;
   unsigned dble_buffer_size;
   dble_buffer_size = 2 * num_points;
   dble_buffer = malloc(2 * num_points * sizeof(*dble_buffer));
   int_buffer  = malloc(num_points * sizeof(*int_buffer));

   // receive point coordinates and global ids
   comm_recv(dble_buffer, &dble_buffer_size, COMM_DBLE, msg.src_rank,
             inter_src->tags.interpolation_point_data_recv, comm);
   comm_recv(int_buffer, &num_points, COMM_INT, msg.src_rank,
             inter_src->tags.interpolation_point_data_recv, comm);

   // unpack coordinate data into x_coordinates and y_coordinates
   double * x_coordinates, * y_coordinates;
   x_coordinates = dble_buffer;
   y_coordinates = malloc(num_points * sizeof(*y_coordinates));

   unsigned i;

   for (i = 0; i < num_points; ++i) {

      x_coordinates[i] = dble_buffer[i*2];
      y_coordinates[i] = dble_buffer[i*2+1];
   }

   x_coordinates = realloc(x_coordinates, num_points * sizeof(*y_coordinates));

   // set up target request
   struct field_interpolation_request * request;
   request = inter_src->target_requests + inter_src->num_target_requests++;
   request->x_coordinates = x_coordinates;
   request->y_coordinates = y_coordinates;
   request->global_ids = int_buffer;
   request->num_points = num_points;
   request->point_location = point_location;
   request->rank = msg.src_rank;

   // if the last message was received
   //! \todo make this operation atomic
   if (!--(inter_src->num_open_target_requests))
      process_collected_target_requests(inter_src);
}

/**
 * returns to the target processes the global ids of the points that are interpolated
 * by the local source process
 *
 * in addition the send_list for the put operation is generated
 */
static void
return_interpolation_points(struct field_interpolation_src * inter_src) {

   unsigned i, j, k;
   unsigned total_num_interpolated_points = 0;

   for (i = 0; i < inter_src->num_interpolation_methods; ++i)
      total_num_interpolated_points +=
         inter_src->num_interpolated_points_per_method[i];

   int * interpolated_points = NULL; // global ids of interpolated points that were
                                     // requested by the current target process
   unsigned interpolated_points_array_size = 0;

   unsigned * send_points = NULL;
   unsigned send_points_array_size = 0;
   unsigned num_send_points = 0;

   unsigned * num_send_points_per_target;

   num_send_points_per_target = malloc(inter_src->num_target_requests *
                                       sizeof(*num_send_points_per_target));

   //---------------------------------------------------------------------
   // return to the target processes the global ids of the points that are
   // interpolated by the local source process
   //---------------------------------------------------------------------

   for (i = 0; i < inter_src->num_target_requests; ++i) {

      unsigned curr_num_interpolated_points = 0;

      ENSURE_ARRAY_SIZE(interpolated_points, interpolated_points_array_size,
                        inter_src->target_requests[i].num_points);

      ENSURE_ARRAY_SIZE(send_points, send_points_array_size, num_send_points +
                        inter_src->target_requests[i].num_points);

      for (j = 0; j < inter_src->target_requests[i].num_points; ++j) {

         for (k = 0; k < total_num_interpolated_points; ++k)
            if (inter_src->collected_global_ids[k] ==
                inter_src->target_requests[i].global_ids[j]) {

               interpolated_points[curr_num_interpolated_points++] =
                  inter_src->collected_global_ids[k];

               send_points[num_send_points++] = k;

               break;
            }
      }

      // return global ids of interpolation points to targets
      comm_bsend(interpolated_points, curr_num_interpolated_points, COMM_INT,
                 inter_src->target_requests[i].rank,
                 inter_src->tags.interpolation_results_send,
                 inter_src->comm);

      num_send_points_per_target[i] = curr_num_interpolated_points;
   }

   //---------------------------------------
   // set up send_list for the put operation
   //---------------------------------------

   inter_src->total_num_interpolated_points = total_num_interpolated_points;

   free(interpolated_points);

   send_points = realloc(send_points, num_send_points * sizeof(*send_points));
   set_dependencies(&(inter_src->send_list), inter_src->num_target_requests,
                    num_send_points_per_target, send_points);
   inter_src->send_ranks = malloc(inter_src->num_target_requests *
                                  sizeof(*(inter_src->send_ranks)));
   for (i = 0; i < inter_src->num_target_requests; ++i) {
      if (num_send_points_per_target[i] > inter_src->max_send_buffer_size)
         inter_src->max_send_buffer_size = num_send_points_per_target[i];
      inter_src->send_ranks[i] = inter_src->target_requests[i].rank;
   }
}

/**
 * send halo requests to other source processes and set up local halo receive list
 */
static void
send_halo_requests(struct field_interpolation_src * inter_src) {

   unsigned i, j, k;

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(inter_src->field));

   unsigned total_num_halo_points = 0;

   struct interpolation_method_data_request * data_request;

   // get the data_requests of the interpolation methods
   data_request = malloc(num_points_per_subdomain * sizeof(*data_request));
   get_source_exchance_data_interpolation_method(inter_src->methods, &data_request,
                                                 num_points_per_subdomain);

   // get the total number of requested points from all interpolation methods on the
   // interpolation method stack
   for (i = 0; i < num_points_per_subdomain; ++i) {
      total_num_halo_points += data_request[i].num_points;
      inter_src->num_halo_recv_points_per_points_set[i] = data_request[i].num_points;
   }

   struct communicator * domain_comm;
   unsigned domain_comm_size, domain_comm_rank;

   domain_comm = get_domain_comm(inter_src->field->domain);
   domain_comm_size = get_comm_size(*domain_comm);
   domain_comm_rank = get_comm_rank(*domain_comm);

   int * send_buffer = NULL;
   unsigned send_buffer_array_size = 0;
   unsigned num_points_to_send;
   unsigned * num_points_to_send_per_point_set;

   num_points_to_send_per_point_set = malloc(num_points_per_subdomain *
                                             sizeof(*num_points_to_send_per_point_set));

   inter_src->halo_recv_points = malloc(total_num_halo_points *
                                        sizeof(*(inter_src->halo_recv_points)));

   unsigned halo_recv_point_id = 0;

   // extract, for each other source process, from the total number of
   // required points the ones that can be supplied by the respective
   // other source process and send a request to this process
   for (i = 0; i < domain_comm_size; ++i) {

      if (i == domain_comm_rank) continue;

      num_points_to_send = 0;

      for (j = 0; j < num_points_per_subdomain; ++j) {

         num_points_to_send_per_point_set[j] = 0;

         for (k = 0; k < data_request[j].num_points; ++k) {

            if (data_request[j].ranks[k] != (int)i) continue;

            ENSURE_ARRAY_SIZE(send_buffer, send_buffer_array_size, num_points_to_send + 1);
            send_buffer[num_points_to_send++] = data_request[j].global_ids[k];
            num_points_to_send_per_point_set[j]++;

            inter_src->halo_recv_points[halo_recv_point_id].position = k;
            inter_src->halo_recv_points[halo_recv_point_id].points_set_idx = j;
            halo_recv_point_id++;
         }
      }

      inter_src->halo_recv_ranks[inter_src->num_halo_recv_messages] = i;
      inter_src->num_halo_recv_points_per_msg[inter_src->num_halo_recv_messages] =
         num_points_to_send;

      inter_src->num_halo_recv_messages++;

      if (num_points_to_send > 0)
         comm_bsend(send_buffer, num_points_to_send, COMM_INT, i,
                    inter_src->tags.interpolation_halo_data_send, domain_comm);

      comm_bsend(num_points_to_send_per_point_set, num_points_per_subdomain,
                 COMM_UINT, i, inter_src->tags.interpolation_halo_send,
                 domain_comm);
   }

   free(num_points_to_send_per_point_set);
   free_interpolation_method_data_request(data_request, num_points_per_subdomain);
   free(send_buffer);
}

/**
 * routine is called automatically once the processing of the
 * interpolation method stack is finished
 *
 * (this routine is called on the source side)
 */
static void method_finish_callback(void * data) {

   struct field_interpolation_src * inter_src;

   inter_src = (struct field_interpolation_src*)data;

   // return to the target processes the points that can be interpolated by the
   // local process
   // in addition the send_list for the put operation is generated
   return_interpolation_points(inter_src);

   // send halo requests to other source processes and set up local halo receive list
   send_halo_requests(inter_src);
}

/**
 * called once a halo request from another source process is receive
 *
 * stores these points in interpolation.halo_send_points, which is
 * then used in the halo exchange before the interpolation in a put
 * operation
 */
static void
receive_interpolation_halo_callback(struct communicator * comm,
                                    struct comm_message msg, void * user_data) {

   struct field_interpolation_src * inter_src;

   inter_src = (struct field_interpolation_src *)user_data;

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(inter_src->field));

   unsigned * num_points_to_recv, total_num_points_to_recv;

   num_points_to_recv = (unsigned*)msg.buffer;

   unsigned i, j, k;

   // calculate the total number of points that are requested
   total_num_points_to_recv = 0;
   for (i = 0; i < num_points_per_subdomain; ++i)
      total_num_points_to_recv += num_points_to_recv[i];

   if (total_num_points_to_recv == 0)  return;

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(inter_src->search->local_domain);

   int * global_ids;

   global_ids = malloc(total_num_points_to_recv * sizeof(*global_ids));

   comm_recv(global_ids, &total_num_points_to_recv, COMM_INT, msg.src_rank,
             inter_src->tags.interpolation_halo_data_recv, comm);

   unsigned curr_num_send_points = 0; // number of points already stored
                                      // in inter_src.halo_send_points

   for (i = 0; i < inter_src->num_halo_send_messages; ++i)
      curr_num_send_points += inter_src->num_halo_send_points_per_msg[i];

   inter_src->halo_send_points = realloc(inter_src->halo_send_points,
      (curr_num_send_points + total_num_points_to_recv) *
      sizeof(*(inter_src->halo_send_points)));

   unsigned * matching_global_ids_idx;
   unsigned num_matching_global_ids;
   unsigned * local_ids;

   matching_global_ids_idx = malloc(total_num_points_to_recv *
                                    sizeof(*matching_global_ids_idx));
   local_ids = malloc(total_num_points_to_recv * sizeof(*local_ids));

   int * curr_global_ids;

   curr_global_ids = global_ids;

   for (j = 0; j < num_points_per_subdomain; ++j) {
      if (num_points_to_recv[j] > 0) {
         for (i = 0; i < num_subdomains; ++i) {

            enum location point_location;

            point_location = inter_src->field->points[0][j]->location;

            match_global_ids(inter_src->field->domain, i, point_location,
                             curr_global_ids, num_points_to_recv[j], NULL,
                             matching_global_ids_idx, &num_matching_global_ids,
                             local_ids, 0);

            for (k = 0; k < num_matching_global_ids; ++k) {

               unsigned point_idx;

               point_idx = curr_num_send_points +
                           matching_global_ids_idx[k];
               inter_src->halo_send_points[point_idx].subdomain_idx = i;
               inter_src->halo_send_points[point_idx].local_id = local_ids[k];
               inter_src->halo_send_points[point_idx].points_set_idx = j;
            }
         }
         curr_global_ids += num_points_to_recv[j];
      }
   }

   inter_src->num_halo_send_points_per_msg[inter_src->num_halo_send_messages] =
      total_num_points_to_recv;
   inter_src->halo_send_ranks[inter_src->num_halo_send_messages] =
      msg.src_rank;
   inter_src->num_halo_send_messages++;

   free(local_ids);
   free(matching_global_ids_idx);
   free(global_ids);
}

struct field_interpolation *
new_field_interpolation_src(struct coupling_field * field,
                            struct global_search * search,
                            char * other_field_name,
                            struct interpolation_method ** methods) {

   struct field_interpolation_src * inter_src;

   inter_src = malloc(1 * sizeof(*inter_src));

   inter_src->vtable = &field_interpolation_src_vtable;
   inter_src->search = search;
   inter_src->other_field_name = other_field_name;
   inter_src->methods = methods;
   inter_src->field = field;
   inter_src->comm = get_communicator(*search);
   generate_field_interpolation_tag(inter_src);

   unsigned i, comm_size;

   comm_size = get_comm_size(*inter_src->comm);

   for (inter_src->num_interpolation_methods = 0;
        inter_src->methods[inter_src->num_interpolation_methods] != NULL;
        inter_src->num_interpolation_methods++);
   inter_src->plans = malloc((inter_src->num_interpolation_methods + 1)*
                                 sizeof(*(inter_src->plans)));
   for (i = 0; i < inter_src->num_interpolation_methods+1; ++i)
      inter_src->plans[i] = NULL;
   inter_src->num_interpolated_points_per_method = calloc(
      inter_src->num_interpolation_methods,
      sizeof(*(inter_src->num_interpolated_points_per_method)));

   set_finish_callback_interpolation_method(inter_src->methods,
                                            method_finish_callback,
                                            inter_src);

   inter_src->num_open_target_requests = 0;
   for (i = 0; i < comm_size; ++i)
      if (source_process_has_overlap_with(*(inter_src->search), i))
         inter_src->num_open_target_requests++;

   inter_src->num_target_requests = 0;

   inter_src->target_requests = malloc(inter_src->num_open_target_requests *
                                           sizeof(*(inter_src->target_requests)));

   inter_src->max_send_buffer_size = 0;

   for (i = 0; i < comm_size; ++i) {
      if (source_process_has_overlap_with(*(inter_src->search), i)) {
         comm_recv_callback(2, COMM_UINT, i,
                            inter_src->tags.interpolation_point_data_header_recv,
                            inter_src->comm, inter_src,
                            receive_interpolation_init_header_callback, NULL);
      }
   }

   struct communicator * domain_comm;
   unsigned domain_comm_size, domain_comm_rank;

   domain_comm = get_domain_comm(inter_src->field->domain);
   domain_comm_size = get_comm_size(*domain_comm);
   domain_comm_rank = get_comm_rank(*domain_comm);

   inter_src->halo_send_points = NULL;
   inter_src->halo_recv_points = NULL;
   inter_src->num_halo_send_points_per_msg = malloc(domain_comm_size *
      sizeof(*(inter_src->num_halo_send_points_per_msg)));
   inter_src->num_halo_recv_points_per_msg = malloc(domain_comm_size *
      sizeof(*(inter_src->num_halo_recv_points_per_msg)));
   inter_src->halo_send_ranks = malloc(domain_comm_size *
      sizeof(*(inter_src->halo_send_ranks)));
   inter_src->halo_recv_ranks = malloc(domain_comm_size *
      sizeof(*(inter_src->halo_recv_ranks)));
   inter_src->num_halo_send_messages = 0;
   inter_src->num_halo_recv_messages = 0;

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(inter_src->field));

   inter_src->num_halo_recv_points_per_points_set =
      malloc(num_points_per_subdomain *
             sizeof(*(inter_src->num_halo_recv_points_per_points_set)));

   for (i = 0; i < domain_comm_size; ++i)
      if (i != domain_comm_rank)
         comm_recv_callback(num_points_per_subdomain, COMM_UINT, i,
                            inter_src->tags.interpolation_halo_recv,
                            domain_comm, inter_src,
                            receive_interpolation_halo_callback, NULL);

   return (struct field_interpolation*)inter_src;
}

static void
field_interpolation_src_enddef(struct field_interpolation * interpolation) {

   struct field_interpolation_src * inter_src;

   inter_src = (struct field_interpolation_src *)interpolation;

   comm_wait(inter_src->comm,
             inter_src->tags.interpolation_point_data_header_recv);

   enddef_interpolation_method(inter_src->methods);

   comm_wait(get_domain_comm(inter_src->field->domain),
             inter_src->tags.interpolation_halo_recv);
}

/**
 * exchanges required halo data between source processes in the put operation
 */
void exchange_halo_data(struct field_interpolation_src * inter_src,
                        double *** extended_data) {

   unsigned i, j;

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(inter_src->field));

   double * send_buffer;
   unsigned max_send_buffer_size = 0;
   double * recv_buffer;
   unsigned max_recv_buffer_size = 0;

   for (i = 0; i < inter_src->num_halo_send_messages; ++i)
      if (inter_src->num_halo_send_points_per_msg[i] > max_send_buffer_size)
         max_send_buffer_size = inter_src->num_halo_send_points_per_msg[i];

   for (i = 0; i < inter_src->num_halo_recv_messages; ++i)
      if (inter_src->num_halo_recv_points_per_msg[i] > max_recv_buffer_size)
         max_recv_buffer_size = inter_src->num_halo_recv_points_per_msg[i];

   send_buffer = malloc(max_send_buffer_size * sizeof(*send_buffer));
   recv_buffer = malloc(max_recv_buffer_size * sizeof(*recv_buffer));

   unsigned halo_send_point_id = 0;

   struct communicator * domain_comm;

   domain_comm = get_domain_comm(inter_src->field->domain);

   // send halo data

   for (i = 0; i < inter_src->num_halo_send_messages; ++i) {

      for (j = 0; j < inter_src->num_halo_send_points_per_msg[i]; ++j) {

         unsigned subdomain_idx = inter_src->halo_send_points[halo_send_point_id].subdomain_idx;
         unsigned local_id = inter_src->halo_send_points[halo_send_point_id].local_id;
         unsigned points_set_idx = inter_src->halo_send_points[halo_send_point_id].points_set_idx;
         halo_send_point_id++;

         send_buffer[j] = extended_data[1 + subdomain_idx][points_set_idx][local_id];
      }

      comm_bsend(send_buffer, inter_src->num_halo_send_points_per_msg[i], COMM_DBLE,
                 inter_src->halo_send_ranks[i],
                 inter_src->tags.interpolation_halo_exchange_send,
                 domain_comm);
   }

   unsigned halo_recv_point_id = 0;

   // recv halo data

   for (i = 0; i < inter_src->num_halo_recv_messages; ++i) {

      unsigned num_points_to_recv = inter_src->num_halo_recv_points_per_msg[i];

      comm_recv(recv_buffer, &num_points_to_recv, COMM_DBLE,
                inter_src->halo_recv_ranks[i],
                inter_src->tags.interpolation_halo_exchange_recv,
                domain_comm);

      for (j = 0; j < inter_src->num_halo_recv_points_per_msg[i]; ++j) {

         unsigned position = inter_src->halo_recv_points[halo_recv_point_id].position;
         unsigned points_set_idx = inter_src->halo_recv_points[halo_recv_point_id].points_set_idx;
         halo_recv_point_id++;

         extended_data[0][points_set_idx][position] = recv_buffer[j];
      }
   }

   free(send_buffer);
   free(recv_buffer);
}

static void
field_interpolation_src_put(struct field_interpolation * interpolation,
                            double *** data) {

   struct field_interpolation_src * inter_src;

   inter_src = (struct field_interpolation_src *)interpolation;

   double * interpolated_data;

   interpolated_data = malloc(inter_src->total_num_interpolated_points *
                              sizeof(*interpolated_data));

   unsigned i, j;
   unsigned num_subdomains;
   unsigned num_points_per_subdomain;
   double *** extended_data; // data array extended by additional data from
                             // other source processes

   num_points_per_subdomain = get_num_points_per_subdomain(*(inter_src->field));
   num_subdomains = get_num_subdomains(inter_src->search->local_domain);

   extended_data = malloc((num_subdomains + 1) * sizeof(*extended_data));
   extended_data[0] = malloc(num_points_per_subdomain * sizeof(**extended_data));
   for (i = 0; i < num_points_per_subdomain; ++i)
      if (inter_src->num_halo_recv_points_per_points_set[i])
         extended_data[0][i] = malloc(inter_src->num_halo_recv_points_per_points_set[i] *
                                      sizeof(***extended_data));
      else
         extended_data[0][i] = NULL;

   for (i = 0; i < num_subdomains; ++i)
      extended_data[i+1] = data[i];

   // do pre interpolation communication
   exchange_halo_data(inter_src, extended_data);

   // execute interpolation plan
   execute_interpolation_plan_element(inter_src->plans, extended_data,
                                      interpolated_data);

   //-------------------
   // distribute results
   //-------------------

   double * send_buffer;

   send_buffer = malloc(inter_src->max_send_buffer_size * sizeof(*send_buffer));

   for (i = 0; i < inter_src->send_list.num_elements; ++i) {

      if (inter_src->send_list.num_deps_per_element[i] == 0)
         continue;

      unsigned const * send_points;
      unsigned num_points_to_send;

      send_points = get_dependencies_of_element(*(struct const_dep_list*)&(inter_src->send_list), i);
      num_points_to_send = inter_src->send_list.num_deps_per_element[i];

      for (j = 0; j < num_points_to_send; ++j)
         send_buffer[j] = interpolated_data[send_points[j]];

      comm_bsend(send_buffer, num_points_to_send, COMM_DBLE, inter_src->send_ranks[i],
                 inter_src->tags.interpolation_put, inter_src->comm);
   }

   free(send_buffer);
   for (i = 0; i < num_points_per_subdomain; ++i)
      free(extended_data[0][i]);
   free(extended_data[0]);
   free(extended_data);
   free(interpolated_data);
}

static void
field_interpolation_src_get(struct field_interpolation * interpolation,
                            double ** data) {

   abort_message("ERROR: get operation is not defined for a source field interpolation\n",
                 __FILE__, __LINE__);
}

static void
field_interpolation_src_delete(struct field_interpolation * interpolation) {

   struct field_interpolation_src * inter_src;

   inter_src = (struct field_interpolation_src *)interpolation;

   unsigned i;

   struct interpolation_plan_element ** plan;
   plan = inter_src->plans;
   while(*plan != NULL) {
      free_interpolation_plan_element(*plan);
      free(*(plan++));
   }
   free(inter_src->plans);

   free(inter_src->num_interpolated_points_per_method);

   for (i = 0; i < inter_src->num_target_requests; ++i) {
      free(inter_src->target_requests[i].x_coordinates);
      free(inter_src->target_requests[i].y_coordinates);
      free(inter_src->target_requests[i].global_ids);
   }
   free(inter_src->target_requests);

   free(inter_src->collected_global_ids);
   free(inter_src->collected_x_coordinates);
   free(inter_src->collected_y_coordinates);

   free_dep_list(&(inter_src->send_list));
   free(inter_src->send_ranks);

   free(inter_src->halo_send_points);
   free(inter_src->halo_recv_points);
   free(inter_src->num_halo_send_points_per_msg);
   free(inter_src->num_halo_recv_points_per_msg);
   free(inter_src->halo_send_ranks);
   free(inter_src->halo_recv_ranks);
   free(inter_src->num_halo_recv_points_per_points_set);

   free(interpolation);
}
