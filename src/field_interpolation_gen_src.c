/**
 * @file field_interpolation_gen_src.c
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

#include "field_interpolation_gen.h"
#include "field_interpolation_gen_src.h"
#include "interpolation_method.h"
#include "interpolation_plan.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "global_search.h"

static void
field_interpolation_gen_src_enddef(struct field_interpolation_gen * interpolation_gen);
static struct field_interpolation *
field_interpolation_gen_src_get_field_interpolation
  (struct field_interpolation_gen * interpolation_gen,
   char const * local_field_name,
   char const * remote_field_name);
static void
field_interpolation_gen_src_delete(struct field_interpolation_gen * interpolation_gen);

static struct field_interpolation_gen_vtable field_interpolation_gen_src_vtable = {
                                       field_interpolation_gen_src_enddef,
                                       field_interpolation_gen_src_get_field_interpolation,
                                       field_interpolation_gen_src_delete};

struct field_interpolation_gen_src_tags {

   unsigned results_send;
   unsigned point_data_recv;
   unsigned point_data_header_recv;
   unsigned halo_send;
   unsigned halo_recv;
   unsigned halo_data_send;
   unsigned halo_data_recv;
   unsigned tgt_point_location_recv;
};

static void
field_interpolation_src_put(struct field_interpolation * interpolation,
                            double *** data);
static void
field_interpolation_src_get(struct field_interpolation * interpolation,
                            double ** data);
static void
field_interpolation_src_delete(struct field_interpolation * interpolation);

static struct field_interpolation_vtable field_interpolation_src_vtable = {
                                       field_interpolation_src_put,
                                       field_interpolation_src_get,
                                       field_interpolation_src_delete};

//! \todo check which tags are acutually needed
struct field_interpolation_src_tags {

   unsigned halo_exchange_send;
   unsigned halo_exchange_recv;
   unsigned put;
};

/**
 * request from target processes for data that needs to be interpolated
 */
struct field_interpolation_gen_request {

   double * x_coordinates;
   double * y_coordinates;
   int * global_ids;
   unsigned num_points;

   enum yac_location point_location;

   unsigned rank;
};

struct field_interpolation_data_src {

   struct communicator * comm;

   struct interpolation_plan_element ** plans;

   struct communicator * halo_comm;

   unsigned total_num_interpolated_points;
   unsigned num_subdomains;
   unsigned num_pointsets;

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
                              //!< \ref yac_execute_interpolation_plan_element, that need to
                              //!< be sent in the put operation
                              //!<
                              //!< \todo this should be replace by a better communication scheme/library (e.g. yaxt)
   unsigned * send_ranks;     //!< target process ranks for the messages in send_list
   unsigned max_send_buffer_size;

   unsigned reference_counter; //!< number of active references if the data in
                               //!< this field interpolation
};

struct field_interpolation_gen_src {

   struct field_interpolation_gen_vtable * vtable;
   struct global_search * search;
   struct interpolation_method ** methods;

   struct field_interpolation_gen_src_tags tags;

   struct field_interpolation_data_src * interp_data;
};

struct field_interpolation_src {

   struct field_interpolation_vtable * vtable;

   struct field_interpolation_src_tags tags;

   struct field_interpolation_data_src * interp_data;
   
};

struct temp_halo_search_data {

   enum yac_location * locations; //!< point locations (dimension [point set idx])
   struct domain * local_domain;
   struct field_interpolation_gen_src * interp_src;
};

struct temp_point_search_data {

   struct interpolation_method ** methods;
   struct field_interpolation_gen_src * interp_src;
   unsigned num_interpolation_methods;
   unsigned * num_interpolated_points_per_method;

   struct field_interpolation_gen_request * target_requests;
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
generate_field_interpolation_gen_tag(struct field_interpolation_gen_src * interp_src,
                                     char const * local_field_name,
                                     char const * other_field_name) {

   char const * str_base_str                   = "field interpolation gen";
   char const * str_results                    = "results";
   char const * str_point_data_header          = "point data header";
   char const * str_halo                       = "halo init header";
   char const * str_halo_data                  = "halo init data";
   char const * str_point_data                 = "point data";
   char const * str_tgt_point_location_recv    = "tgt point location";

   struct global_search * search;

   search = interp_src->search;

   struct communicator * search_comm, * halo_comm;

   search_comm = yac_get_communicator(search);
   halo_comm = interp_src->interp_data->halo_comm;

   char const * local_domain_name;
   char const * remote_domain_name;

   local_domain_name  = yac_get_local_domain_name(search);
   remote_domain_name = yac_get_remote_domain_name(search);

   char const * remote_field_name;

   remote_field_name = other_field_name;

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_tgt_point_location_recv);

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
   interp_src->tags.results_send = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_point_data);
   interp_src->tags.point_data_recv = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_point_data_header);
   interp_src->tags.point_data_header_recv = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_halo);
   interp_src->tags.halo_send = yac_get_unique_comm_tag(halo_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_halo);
   interp_src->tags.halo_recv = yac_get_unique_comm_tag(halo_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_data);
   interp_src->tags.halo_data_send = yac_get_unique_comm_tag(halo_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_data);
   interp_src->tags.halo_data_recv = yac_get_unique_comm_tag(halo_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_tgt_point_location_recv);
   interp_src->tags.tgt_point_location_recv = yac_get_unique_comm_tag(search_comm, str_buf);

   free(str_buf);
}

static void
generate_field_interpolation_tag(struct field_interpolation_src * interp_src,
                                 struct global_search * search,
                                 char const * local_field_name,
                                 char const * other_field_name) {

   char const * str_base_str                   = "field interpolation";
   char const * str_halo_exchange              = "halo exchange data";
   char const * str_point_put_get              = "point put get";

   struct communicator * search_comm, * halo_comm;

   search_comm = yac_get_communicator(search);
   halo_comm = interp_src->interp_data->halo_comm;

   char const * local_domain_name;
   char const * remote_domain_name;

   local_domain_name  = yac_get_local_domain_name(search);
   remote_domain_name = yac_get_remote_domain_name(search);

   char const * remote_field_name;

   remote_field_name = other_field_name;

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

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_exchange);
   interp_src->tags.halo_exchange_send = yac_get_unique_comm_tag(halo_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_exchange);
   interp_src->tags.halo_exchange_recv = yac_get_unique_comm_tag(halo_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_point_put_get);
   interp_src->tags.put = yac_get_unique_comm_tag(search_comm, str_buf);

   free(str_buf);
}

/**
 * merges all collected target requests (coordinates and global ids) and
 * applies the interpolation method stack to this information
 */
static void
process_collected_target_requests(struct field_interpolation_gen_src * interp_src,
                                  struct temp_point_search_data * search_data) {

   unsigned i;

   search_data->total_num_points = 0;
   int point_coordinates_are_available = 1;

   for (i = 0; i < search_data->num_target_requests; ++i) {
      search_data->total_num_points += search_data->target_requests[i].num_points;
      if ( search_data->target_requests[i].num_points > 0 )
      point_coordinates_are_available &= search_data->target_requests[i].x_coordinates !=
                                         NULL;
   }

   search_data->collected_global_ids = malloc(search_data->total_num_points *
      sizeof(*(search_data->collected_global_ids)));
   if (point_coordinates_are_available) {
      search_data->collected_x_coordinates = malloc(search_data->total_num_points *
         sizeof(*(search_data->collected_x_coordinates)));
      search_data->collected_y_coordinates = malloc(search_data->total_num_points *
         sizeof(*(search_data->collected_y_coordinates)));
   } else {
      search_data->collected_x_coordinates = NULL;
      search_data->collected_y_coordinates = NULL;
   }

   unsigned offset = 0;

   enum yac_location tgt_point_location;

   tgt_point_location = search_data->target_requests[0].point_location;

   // merge information of all target requests
   for (i = 0; i < search_data->num_target_requests; ++i) {

      memcpy(search_data->collected_global_ids+offset,
             search_data->target_requests[i].global_ids,
             search_data->target_requests[i].num_points *
             sizeof(*(search_data->collected_global_ids)));
      if (point_coordinates_are_available) {
         memcpy(search_data->collected_x_coordinates+offset,
                search_data->target_requests[i].x_coordinates,
                search_data->target_requests[i].num_points *
                sizeof(*(search_data->collected_x_coordinates)));
         memcpy(search_data->collected_y_coordinates+offset,
                search_data->target_requests[i].y_coordinates,
                search_data->target_requests[i].num_points *
                sizeof(*(search_data->collected_y_coordinates)));
      }

      offset += search_data->target_requests[i].num_points;

      if (tgt_point_location != search_data->target_requests[i].point_location)
        yac_internal_abort_message("ERROR: mismatching target point location"
                                   "(process_collected_target_requests)\n",
                                   __FILE__, __LINE__);
   }

   // apply method stack to collected target information
   yac_do_search_interpolation_method(search_data->methods,
                                      interp_src->interp_data->plans,
                                      search_data->collected_global_ids,
                                      search_data->collected_x_coordinates,
                                      search_data->collected_y_coordinates,
                                      tgt_point_location, search_data->total_num_points,
                                      search_data->num_interpolated_points_per_method,
                                      interp_src->interp_data->num_pointsets);
}

/**
 * receives and collects the points that have to be interpolated
 * by the target processes
 *
 * once all points are collected an interpolation method stack
 * is applied to the collected data
 *
 * the matching comm_recv_callback can be found in the
 * field_interpolation_gen_src constructor (\ref yac_new_field_interpolation_gen_src)
 */
static void
receive_interpolation_init_header_callback(struct communicator * comm,
                                           struct comm_message msg,
                                           void * user_data) {

   struct temp_point_search_data * search_data;

   search_data = (struct temp_point_search_data *) user_data;

   struct field_interpolation_gen_src * interp_src;

   interp_src = search_data->interp_src;

   unsigned num_points;
   enum yac_location point_location;

   num_points = ((unsigned*)(msg.buffer))[0];
   point_location = (enum yac_location)(((unsigned*)(msg.buffer))[1]);

   // set up buffers for receiving points data and global ids
   double * dble_buffer;
   int * int_buffer;
   unsigned dble_buffer_size;
   dble_buffer_size = 2 * num_points;
   dble_buffer = malloc(2 * num_points * sizeof(*dble_buffer));
   int_buffer  = malloc(num_points * sizeof(*int_buffer));

   // receive point coordinates and global ids
   if ( num_points > 0 ) {
   yac_comm_recv(dble_buffer, &dble_buffer_size, COMM_DBLE, msg.src_rank,
                 interp_src->tags.point_data_recv, comm);
   yac_comm_recv(int_buffer, &num_points, COMM_INT, msg.src_rank,
                 interp_src->tags.point_data_recv, comm);
   }

   // unpack coordinate data into x_coordinates and y_coordinates
   double * x_coordinates, * y_coordinates;

   // if no point coordinates were sent
   if (dble_buffer_size == 0) {

      free(dble_buffer);
      x_coordinates = NULL;
      y_coordinates = NULL;

   } else {

      x_coordinates = dble_buffer;
      y_coordinates = malloc(num_points * sizeof(*y_coordinates));

      unsigned i;

      for (i = 0; i < num_points; ++i) {

         x_coordinates[i] = dble_buffer[i*2];
         y_coordinates[i] = dble_buffer[i*2+1];
      }

      x_coordinates = realloc(x_coordinates, num_points * sizeof(*y_coordinates));
   }

   // set up target request
   struct field_interpolation_gen_request * request;
   request = search_data->target_requests + search_data->num_target_requests++;
   request->x_coordinates = x_coordinates;
   request->y_coordinates = y_coordinates;
   request->global_ids = int_buffer;
   request->num_points = num_points;
   request->point_location = point_location;
   request->rank = msg.src_rank;

   // if the last message was received
   //! \todo make this operation atomic
   if (!--(search_data->num_open_target_requests))
      process_collected_target_requests(interp_src, search_data);
}

static int compare_int(const void * a, const void * b) {

  return ((*(int*)a) > (*(int*)b)) - (*((int*)a) < (*(int*)b));
}

/**
 * returns to the target processes the global ids of the points that are interpolated
 * by the local source process
 *
 * in addition the send_list for the put operation is generated
 */
static void
return_interpolation_points(struct field_interpolation_gen_src * interp_src,
                            unsigned num_interpolation_methods,
                            unsigned * num_interpolated_points_per_method,
                            unsigned num_target_requests,
                            struct field_interpolation_gen_request * target_requests,
                            int * collected_global_ids) {

   unsigned i, j, k;
   unsigned total_num_interpolated_points = 0;

   for (i = 0; i < num_interpolation_methods; ++i)
      total_num_interpolated_points +=
         num_interpolated_points_per_method[i];

   int * interpolated_points = NULL; // global ids of interpolated points that were
                                     // requested by the current target process
   unsigned interpolated_points_array_size = 0;

   unsigned * send_points = NULL;
   unsigned send_points_array_size = 0;
   unsigned num_send_points = 0;

   unsigned * num_send_points_per_target;

   num_send_points_per_target = malloc(num_target_requests *
                                       sizeof(*num_send_points_per_target));

   int * global_id_idx = malloc(total_num_interpolated_points *
                                sizeof(*global_id_idx));

   for (unsigned i = 0; i< total_num_interpolated_points; ++i)
      global_id_idx[i] = i;

   yac_quicksort_index(collected_global_ids, total_num_interpolated_points,
                       global_id_idx);

   //---------------------------------------------------------------------
   // return to the target processes the global ids of the points that are
   // interpolated by the local source process
   //---------------------------------------------------------------------

   for (i = 0; i < num_target_requests; ++i) {

      unsigned curr_num_interpolated_points = 0;

      ENSURE_ARRAY_SIZE(interpolated_points, interpolated_points_array_size,
                        target_requests[i].num_points);

      ENSURE_ARRAY_SIZE(send_points, send_points_array_size, num_send_points +
                        target_requests[i].num_points);

      yac_mergesort(target_requests[i].global_ids,
                    target_requests[i].num_points,
                    sizeof(*(target_requests[i].global_ids)),
                    compare_int);

      k = 0;

      for (j = 0; j < target_requests[i].num_points; ++j) {

         while ((k < total_num_interpolated_points) &&
                (collected_global_ids[k] < target_requests[i].global_ids[j]))
            ++k;

         if ((k < total_num_interpolated_points) &&
             (collected_global_ids[k] == target_requests[i].global_ids[j])) {

            interpolated_points[curr_num_interpolated_points++] =
               collected_global_ids[k];

            send_points[num_send_points++] = global_id_idx[k];
         }
      }

      // return global ids of interpolation points to targets
      // the matching receive can be found in the field_interpolation_gen_tgt
      // routine \ref send_interpolation_data
      yac_comm_bsend(interpolated_points, curr_num_interpolated_points, COMM_INT,
                     target_requests[i].rank, interp_src->tags.results_send,
                     interp_src->interp_data->comm);

      num_send_points_per_target[i] = curr_num_interpolated_points;
   }

   //---------------------------------------
   // set up send_list for the put operation
   //---------------------------------------

   interp_src->interp_data->total_num_interpolated_points =
     total_num_interpolated_points;

   free(interpolated_points);

   send_points = realloc(send_points, num_send_points * sizeof(*send_points));
   yac_set_dependencies(&(interp_src->interp_data->send_list), num_target_requests,
                        num_send_points_per_target, send_points);
   interp_src->interp_data->send_ranks =
     malloc(num_target_requests *
            sizeof(*(interp_src->interp_data->send_ranks)));
   for (i = 0; i < num_target_requests; ++i) {
      if (num_send_points_per_target[i] >
          interp_src->interp_data->max_send_buffer_size)
         interp_src->interp_data->max_send_buffer_size =
           num_send_points_per_target[i];
      interp_src->interp_data->send_ranks[i] = target_requests[i].rank;
   }

   free(global_id_idx);
}

/**
 * send halo requests to other source processes and set up local halo receive list
 */
static void
send_halo_requests(struct field_interpolation_gen_src * interp_src,
                   struct interpolation_method ** methods) {

   unsigned i, j, k;

   unsigned total_num_halo_points = 0;

   struct interpolation_method_data_request * data_request;

   // get the data_requests of the interpolation methods
   data_request =
     malloc(interp_src->interp_data->num_pointsets * sizeof(*data_request));
   yac_get_source_exchange_data_interpolation_method(
     methods, &data_request, interp_src->interp_data->num_pointsets);

   // get the total number of requested points from all interpolation methods on the
   // interpolation method stack
   for (i = 0; i < interp_src->interp_data->num_pointsets; ++i) {
      total_num_halo_points += data_request[i].num_values;
      interp_src->interp_data->num_halo_recv_points_per_points_set[i] =
        data_request[i].num_values;
   }

   unsigned halo_comm_size, halo_comm_rank;

   halo_comm_size = yac_get_comm_size(interp_src->interp_data->halo_comm);
   halo_comm_rank = yac_get_comm_rank(interp_src->interp_data->halo_comm);

   int * send_buffer = NULL;
   unsigned send_buffer_array_size = 0;
   unsigned num_points_to_send;
   unsigned * num_points_to_send_per_point_set;

   num_points_to_send_per_point_set =
     malloc(interp_src->interp_data->num_pointsets *
            sizeof(*num_points_to_send_per_point_set));

   interp_src->interp_data->halo_recv_points =
    malloc(total_num_halo_points *
           sizeof(*(interp_src->interp_data->halo_recv_points)));

   // check for data requests from the local process (not allowed)
   for (i = 0; i < halo_comm_size; ++i)
      for (j = 0; j < interp_src->interp_data->num_pointsets; ++j)
         for (k = 0; k < data_request[j].num_values; ++k)
            if (data_request[j].ranks[k] == halo_comm_rank)
               yac_internal_abort_message("internal error (data request from local process)",
                                           __FILE__, __LINE__);

   unsigned halo_recv_point_id = 0;

   // extract, for each other source process, from the total number of
   // required points the ones that can be supplied by the respective
   // other source process and send a request to this process
   for (i = 0; i < halo_comm_size; ++i) {

      if (i == halo_comm_rank) continue;

      num_points_to_send = 0;

      for (j = 0; j < interp_src->interp_data->num_pointsets; ++j) {

         num_points_to_send_per_point_set[j] = 0;

         for (k = 0; k < data_request[j].num_values; ++k) {

            if (data_request[j].ranks[k] != (int)i) continue;

            ENSURE_ARRAY_SIZE(send_buffer, send_buffer_array_size, num_points_to_send + 1);
            send_buffer[num_points_to_send++] = data_request[j].global_ids[k];
            num_points_to_send_per_point_set[j]++;

            interp_src->interp_data->halo_recv_points[halo_recv_point_id].position = k;
            interp_src->interp_data->halo_recv_points[halo_recv_point_id].points_set_idx = j;
            halo_recv_point_id++;
         }
      }

      interp_src->interp_data->halo_recv_ranks[
        interp_src->interp_data->num_halo_recv_messages] = i;
      interp_src->interp_data->num_halo_recv_points_per_msg[
        interp_src->interp_data->num_halo_recv_messages] = num_points_to_send;

      interp_src->interp_data->num_halo_recv_messages++;

      if (num_points_to_send > 0)
         yac_comm_bsend(send_buffer, num_points_to_send, COMM_INT, i,
                        interp_src->tags.halo_data_send,
                        interp_src->interp_data->halo_comm);

      // the matching receive can be found in the field_interpolation_gen_src
      // constructor (new_field_interpolation_gen_src)
      yac_comm_bsend(num_points_to_send_per_point_set,
                     interp_src->interp_data->num_pointsets, COMM_UINT, i,
                     interp_src->tags.halo_send,
                     interp_src->interp_data->halo_comm);
   }

   free(num_points_to_send_per_point_set);
   yac_free_interpolation_method_data_request(
    data_request, interp_src->interp_data->num_pointsets);
   free(send_buffer);
}

/**
 * routine is called automatically once the processing of the
 * interpolation method stack is finished
 *
 * (this routine is called on the source side)
 *
 * the callback is set in the field_interpolation_gen_src constructor
 *(\ref yac_new_field_interpolation_gen_src)via the interpolation method
 * routine \ref yac_set_finish_callback_interpolation_method
 */
static void method_finish_callback(void * data) {

   struct temp_point_search_data * search_data;

   search_data = (struct temp_point_search_data *) data;

   // return to the target processes the points that can be interpolated by the
   // local process
   // in addition the send_list for the put operation is generated
   return_interpolation_points(search_data->interp_src,
                               search_data->num_interpolation_methods,
                               search_data->num_interpolated_points_per_method,
                               search_data->num_target_requests,
                               search_data->target_requests,
                               search_data->collected_global_ids);
   free(search_data->num_interpolated_points_per_method);

   // send halo requests to other source processes and set up local halo receive list
   send_halo_requests(search_data->interp_src, search_data->methods);

   unsigned i;
   
   // free search_data
   for (i = 0; i < search_data->num_target_requests; ++i) {
      free(search_data->target_requests[i].x_coordinates);
      free(search_data->target_requests[i].y_coordinates);
      free(search_data->target_requests[i].global_ids);
   }
   free(search_data->target_requests);
   free(search_data->collected_global_ids);
   free(search_data->collected_x_coordinates);
   free(search_data->collected_y_coordinates);
   free(search_data);
}

/**
 * called once a halo request from another source process is receive
 *
 * stores these points in interpolation.halo_send_points, which is
 * then used in the halo exchange before the interpolation in a put
 * operation
 *
 * the matching comm_recv_callback can be found in the
 * field_interpolation_gen_src constructor (\ref yac_new_field_interpolation_gen_src)
 */
static void
receive_interpolation_halo_callback(struct communicator * comm,
                                    struct comm_message msg, void * user_data) {

   struct temp_halo_search_data * halo_search_data;

   halo_search_data = (struct temp_halo_search_data *)user_data;
                                    
   struct field_interpolation_gen_src * interp_src;

   interp_src = halo_search_data->interp_src;

   unsigned * num_points_to_recv, total_num_points_to_recv,
            max_num_points_to_recv;

   num_points_to_recv = (unsigned*)msg.buffer;

   unsigned i, j, k;

   // calculate the total number of points that are requested
   total_num_points_to_recv = 0;
   max_num_points_to_recv = 0;
   for (i = 0; i < interp_src->interp_data->num_pointsets; ++i) {
      total_num_points_to_recv += num_points_to_recv[i];
      if (max_num_points_to_recv < num_points_to_recv[i])
         max_num_points_to_recv = num_points_to_recv[i];
   }

   if (total_num_points_to_recv == 0) {

      free(halo_search_data->locations);
      free(halo_search_data);
      return;
   }

   int * global_ids;
   int * global_ids_sort_idx;

   global_ids = malloc(total_num_points_to_recv * sizeof(*global_ids));
   global_ids_sort_idx = malloc(max_num_points_to_recv * sizeof(*global_ids_sort_idx));

   yac_comm_recv(global_ids, &total_num_points_to_recv, COMM_INT, msg.src_rank,
                 interp_src->tags.halo_data_recv, comm);

   unsigned curr_num_send_points = 0; // number of points already stored
                                      // in interp_src.halo_send_points

   for (i = 0; i < interp_src->interp_data->num_halo_send_messages; ++i)
      curr_num_send_points +=
        interp_src->interp_data->num_halo_send_points_per_msg[i];

   interp_src->interp_data->halo_send_points =
     realloc(interp_src->interp_data->halo_send_points,
      (curr_num_send_points + total_num_points_to_recv) *
      sizeof(*(interp_src->interp_data->halo_send_points)));

   unsigned * matching_global_ids_idx;
   unsigned num_matching_global_ids;
   unsigned total_num_matching_global_ids;
   unsigned * local_ids;

   total_num_matching_global_ids = 0;

   matching_global_ids_idx = malloc(total_num_points_to_recv *
                                    sizeof(*matching_global_ids_idx));
   local_ids = malloc(total_num_points_to_recv * sizeof(*local_ids));

   int * curr_global_ids;

   curr_global_ids = global_ids;

   for (j = 0; j < interp_src->interp_data->num_pointsets; ++j) {
      if (num_points_to_recv[j] > 0) {

         for (i = 0; i < num_points_to_recv[j]; ++i)
            global_ids_sort_idx[i] = i;

         // sort the global ids (required by match_global_ids)
         yac_quicksort_index(curr_global_ids, num_points_to_recv[j], global_ids_sort_idx);

         for (i = 0; i < interp_src->interp_data->num_subdomains; ++i) {

            enum yac_location point_location;

            point_location = halo_search_data->locations[j];

            yac_match_global_ids(halo_search_data->local_domain, i, point_location,
                                 curr_global_ids, num_points_to_recv[j], NULL,
                                 matching_global_ids_idx, &num_matching_global_ids,
                                 local_ids, 0);

            total_num_matching_global_ids += num_matching_global_ids;

            for (k = 0; k < num_matching_global_ids; ++k) {

               unsigned point_idx;

               point_idx = curr_num_send_points +
                           global_ids_sort_idx[matching_global_ids_idx[k]];
               interp_src->interp_data->halo_send_points[point_idx].subdomain_idx = i;
               interp_src->interp_data->halo_send_points[point_idx].local_id = local_ids[k];
               interp_src->interp_data->halo_send_points[point_idx].points_set_idx = j;
            }
         }
         curr_global_ids += num_points_to_recv[j];
      }
   }

   if (total_num_matching_global_ids != total_num_points_to_recv)
      yac_internal_abort_message("ERROR: could not find all received global ids in local "
                                 "data (receive_interpolation_halo_callback)\n",
                                 __FILE__, __LINE__);

   interp_src->interp_data->num_halo_send_points_per_msg[
     interp_src->interp_data->num_halo_send_messages] = total_num_points_to_recv;
   interp_src->interp_data->halo_send_ranks[
     interp_src->interp_data->num_halo_send_messages] = msg.src_rank;
   interp_src->interp_data->num_halo_send_messages++;

   free(local_ids);
   free(matching_global_ids_idx);
   free(global_ids_sort_idx);
   free(global_ids);
   free(halo_search_data->locations);
   free(halo_search_data);
}

// in case the source process has no overlap with any target process, is requests
// the target point location from a target process. This is required for calling
// the interpolation method stack.
// (the matching recv_callback call for this routine can be found in
//  \ref yac_new_field_interpolation_gen_src)
// (the matching send can be found in \ref recv_target_point_location_request_callback)
static void tgt_point_location_recv_callback(struct communicator * comm,
                                             struct comm_message msg, void * user_data) {

   struct temp_point_search_data * search_data =
      (struct temp_point_search_data *)user_data;

   int target_point_location = *(int *)msg.buffer;

   // call interpolation method stack
   yac_do_search_interpolation_method(
     search_data->methods, search_data->interp_src->interp_data->plans,
     NULL, NULL, NULL, target_point_location, 0,
     search_data->num_interpolated_points_per_method,
     search_data->interp_src->interp_data->num_pointsets);
}

static void tgt_point_location_recv_callback_dummy(struct communicator * comm,
                                                   struct comm_message msg,
                                                   void * user_data) {

   return;
}

struct field_interpolation_gen *
yac_new_field_interpolation_gen_src(struct points *** points,
                                    unsigned num_pointsets,
                                    char const * field_config_name,
                                    struct global_search * search,
                                    const char * other_field_config_name,
                                    struct interpolation_method ** methods) {

   if (points == NULL)
      yac_internal_abort_message("ERROR: no point set defined", __FILE__, __LINE__);

   struct field_interpolation_gen_src * interp_src;

   interp_src = malloc(1 * sizeof(*interp_src));
   interp_src->interp_data = malloc(1 * sizeof(*(interp_src->interp_data)));

   interp_src->vtable = &field_interpolation_gen_src_vtable;
   interp_src->search = search;
   interp_src->interp_data->comm = yac_get_communicator(search);
   interp_src->interp_data->num_subdomains =
     yac_get_num_subdomains(yac_get_local_domain(search));
   interp_src->interp_data->num_pointsets = num_pointsets;
   interp_src->interp_data->halo_comm =
     yac_get_domain_comm(yac_get_local_domain(search));
   interp_src->methods = methods;
   generate_field_interpolation_gen_tag(interp_src, field_config_name,
                                        other_field_config_name);
   interp_src->interp_data->total_num_interpolated_points = 0;
   yac_init_dep_list(&interp_src->interp_data->send_list);
   interp_src->interp_data->send_ranks = NULL;
   interp_src->interp_data->reference_counter = 1;

   unsigned i, j, comm_size;

   comm_size = yac_get_comm_size(interp_src->interp_data->comm);

   unsigned num_interpolation_methods;
   
   for (num_interpolation_methods = 0;
        methods[num_interpolation_methods] != NULL;
        num_interpolation_methods++);
   interp_src->interp_data->plans = malloc((num_interpolation_methods + 1)*
                                           sizeof(*(interp_src->interp_data->plans)));
   for (i = 0; i < num_interpolation_methods+1; ++i)
      interp_src->interp_data->plans[i] = NULL;

   unsigned num_open_target_requests = 0;
   for (i = 0; i < comm_size; ++i)
      if (yac_source_process_has_overlap_with(interp_src->search, i))
         num_open_target_requests++;

   struct temp_point_search_data * search_data;
   search_data = malloc(1 * sizeof(*search_data));
   search_data->methods = methods;
   search_data->interp_src = interp_src;
   search_data->num_interpolation_methods = num_interpolation_methods;
   search_data->num_interpolated_points_per_method = calloc(
      num_interpolation_methods, sizeof(*(search_data->num_interpolated_points_per_method)));

   yac_set_finish_callback_interpolation_method(methods, method_finish_callback,
                                            search_data);

   search_data->num_open_target_requests = num_open_target_requests;
   search_data->num_target_requests = 0;
   search_data->target_requests = malloc(search_data->num_open_target_requests *
                                         sizeof(*(search_data->target_requests)));
   search_data->collected_global_ids = NULL;
   search_data->collected_x_coordinates = NULL;
   search_data->collected_y_coordinates = NULL;

   interp_src->interp_data->max_send_buffer_size = 0;

   unsigned halo_comm_size, halo_comm_rank;

   halo_comm_size = yac_get_comm_size(interp_src->interp_data->halo_comm);
   halo_comm_rank = yac_get_comm_rank(interp_src->interp_data->halo_comm);

   interp_src->interp_data->halo_send_points = NULL;
   interp_src->interp_data->halo_recv_points = NULL;
   interp_src->interp_data->num_halo_send_points_per_msg = calloc(halo_comm_size,
      sizeof(*(interp_src->interp_data->num_halo_send_points_per_msg)));
   interp_src->interp_data->num_halo_recv_points_per_msg = calloc(halo_comm_size,
      sizeof(*(interp_src->interp_data->num_halo_recv_points_per_msg)));
   interp_src->interp_data->halo_send_ranks = calloc(halo_comm_size,
      sizeof(*(interp_src->interp_data->halo_send_ranks)));
   interp_src->interp_data->halo_recv_ranks = calloc(halo_comm_size,
      sizeof(*(interp_src->interp_data->halo_recv_ranks)));
   interp_src->interp_data->num_halo_send_messages = 0;
   interp_src->interp_data->num_halo_recv_messages = 0;

   interp_src->interp_data->num_halo_recv_points_per_points_set =
     calloc(interp_src->interp_data->num_pointsets,
       sizeof(*(interp_src->interp_data->num_halo_recv_points_per_points_set)));

   if (num_open_target_requests > 0) {

      unsigned target_rank = yac_get_lowest_remote_domain_rank(interp_src->search);

      // get the target point location
      yac_comm_recv_callback(1, COMM_INT, target_rank,
                             interp_src->tags.tgt_point_location_recv,
                             interp_src->interp_data->comm, search_data,
                             tgt_point_location_recv_callback_dummy,
                             NULL, MSG_PRIO_HIGH);

      for (i = 0; i < comm_size; ++i)
         if (yac_source_process_has_overlap_with(interp_src->search, i))
            // the matching send can be found in field_interpolation_gen_tgt
            // routine send_interpolation_data
            yac_comm_recv_callback(2, COMM_UINT, i, interp_src->tags.point_data_header_recv,
                                   interp_src->interp_data->comm, search_data,
                                   receive_interpolation_init_header_callback, NULL,
                                   MSG_PRIO_HIGH);
   } else {

      unsigned target_rank = yac_get_lowest_remote_domain_rank(interp_src->search);

      // get the target point location
      yac_comm_recv_callback(1, COMM_INT, target_rank,
                             interp_src->tags.tgt_point_location_recv,
                             interp_src->interp_data->comm, search_data,
                             tgt_point_location_recv_callback,
                             NULL, MSG_PRIO_HIGH);
   }

   for (i = 0; i < halo_comm_size; ++i)
      if (i != halo_comm_rank) {

         struct temp_halo_search_data * halo_search_data;

         halo_search_data = malloc(1 * sizeof(*halo_search_data));
         halo_search_data->locations =
           malloc(interp_src->interp_data->num_pointsets *
                  sizeof(*(halo_search_data->locations)));
         for (j = 0; j < interp_src->interp_data->num_pointsets; ++j)
            halo_search_data->locations[j] = points[0][j]->location;
         halo_search_data->local_domain = yac_get_local_domain(interp_src->search);
         halo_search_data->interp_src = interp_src;

         // the matching send can be found in the routine \ref send_halo_requests
         yac_comm_recv_callback(interp_src->interp_data->num_pointsets, COMM_UINT,
                                i, interp_src->tags.halo_recv,
                                interp_src->interp_data->halo_comm,
                                halo_search_data,
                                receive_interpolation_halo_callback, NULL,
                                MSG_PRIO_HIGH);
      }

   return (struct field_interpolation_gen*)interp_src;
}

static void
field_interpolation_gen_src_enddef(
   struct field_interpolation_gen * interpolation_gen) {

   struct field_interpolation_gen_src * interp_src;

   interp_src = (struct field_interpolation_gen_src *)interpolation_gen;

   yac_comm_wait(interp_src->interp_data->comm,
                 interp_src->tags.tgt_point_location_recv);
   yac_comm_wait(interp_src->interp_data->comm,
                 interp_src->tags.point_data_header_recv);
   yac_comm_wait(interp_src->interp_data->halo_comm, interp_src->tags.halo_recv);
   yac_enddef_interpolation_method(interp_src->methods);
   interp_src->methods = NULL;
}

static struct field_interpolation *
field_interpolation_gen_src_get_field_interpolation
  (struct field_interpolation_gen * interpolation_gen,
   char const * local_field_name,
   char const * remote_field_name) {

  //! \todo check that field_interpolation_gen_src_enddef has been called
  //!       before

  struct field_interpolation_gen_src * interp_gen_src;
  struct field_interpolation_src * interp_src;

  interp_gen_src = (struct field_interpolation_gen_src *)interpolation_gen;
  interp_src = malloc(1 * sizeof(*interp_src));

  interp_src->vtable = &field_interpolation_src_vtable;
  interp_src->interp_data = interp_gen_src->interp_data;
  interp_src->interp_data->reference_counter++;

  generate_field_interpolation_tag(interp_src, interp_gen_src->search,
                                   local_field_name, remote_field_name);

  return (struct field_interpolation *)interp_src;
}

/**
 * exchanges required halo data between source processes in the put operation
 */
static
void exchange_halo_data(struct field_interpolation_src * interp_src,
                        double *** extended_data) {

   unsigned i, j;

   double * send_buffer;
   unsigned max_send_buffer_size = 0;
   double * recv_buffer;
   unsigned max_recv_buffer_size = 0;

   for (i = 0; i < interp_src->interp_data->num_halo_send_messages; ++i)
      if (interp_src->interp_data->num_halo_send_points_per_msg[i] >
          max_send_buffer_size)
         max_send_buffer_size = interp_src->interp_data->num_halo_send_points_per_msg[i];

   for (i = 0; i < interp_src->interp_data->num_halo_recv_messages; ++i)
      if (interp_src->interp_data->num_halo_recv_points_per_msg[i] >
          max_recv_buffer_size)
         max_recv_buffer_size =
           interp_src->interp_data->num_halo_recv_points_per_msg[i];

   send_buffer = malloc(max_send_buffer_size * sizeof(*send_buffer));
   recv_buffer = malloc(max_recv_buffer_size * sizeof(*recv_buffer));

   unsigned halo_send_point_id = 0;

   // send halo data

   for (i = 0; i < interp_src->interp_data->num_halo_send_messages; ++i) {

      if (interp_src->interp_data->num_halo_send_points_per_msg[i] > 0) {
   
         for (j = 0; j < interp_src->interp_data->num_halo_send_points_per_msg[i]; ++j) {

            unsigned subdomain_idx =
              interp_src->interp_data->halo_send_points[halo_send_point_id].subdomain_idx;
            unsigned local_id =
              interp_src->interp_data->halo_send_points[halo_send_point_id].local_id;
            unsigned points_set_idx =
              interp_src->interp_data->halo_send_points[halo_send_point_id].points_set_idx;
            halo_send_point_id++;

            send_buffer[j] = extended_data[1 + subdomain_idx][points_set_idx][local_id];
         }

         yac_comm_bsend(send_buffer,
                        interp_src->interp_data->num_halo_send_points_per_msg[i],
                        COMM_DBLE,
                        interp_src->interp_data->halo_send_ranks[i],
                        interp_src->tags.halo_exchange_send,
                        interp_src->interp_data->halo_comm);
      }
   }

   unsigned halo_recv_point_id = 0;

   // recv halo data

   for (i = 0; i < interp_src->interp_data->num_halo_recv_messages; ++i) {

      unsigned num_points_to_recv =
        interp_src->interp_data->num_halo_recv_points_per_msg[i];

      if (num_points_to_recv > 0) {

         yac_comm_recv(recv_buffer, &num_points_to_recv, COMM_DBLE,
                       interp_src->interp_data->halo_recv_ranks[i],
                       interp_src->tags.halo_exchange_recv,
                       interp_src->interp_data->halo_comm);

         for (j = 0;
              j < interp_src->interp_data->num_halo_recv_points_per_msg[i];
              ++j) {

            unsigned position =
              interp_src->interp_data->halo_recv_points[halo_recv_point_id].position;
            unsigned points_set_idx =
              interp_src->interp_data->halo_recv_points[halo_recv_point_id].points_set_idx;
            halo_recv_point_id++;

            extended_data[0][points_set_idx][position] = recv_buffer[j];
         }
      }
   }

   free(send_buffer);
   free(recv_buffer);
}

static void
field_interpolation_src_put(struct field_interpolation * interpolation,
                            double *** data) {

   struct field_interpolation_src * interp_src;

   interp_src = (struct field_interpolation_src *)interpolation;

   double * interpolated_data;

   interpolated_data =
    malloc(interp_src->interp_data->total_num_interpolated_points *
           sizeof(*interpolated_data));

   unsigned i, j;
   double *** extended_data; // data array extended by additional data from
                             // other source processes

   extended_data = malloc((interp_src->interp_data->num_subdomains + 1) *
                          sizeof(*extended_data));
   extended_data[0] = malloc(interp_src->interp_data->num_pointsets *
                             sizeof(**extended_data));
   for (i = 0; i < interp_src->interp_data->num_pointsets; ++i)
      if (interp_src->interp_data->num_halo_recv_points_per_points_set[i])
         extended_data[0][i] =
           malloc(
            interp_src->interp_data->num_halo_recv_points_per_points_set[i] *
            sizeof(***extended_data));
      else
         extended_data[0][i] = NULL;

   for (i = 0; i < interp_src->interp_data->num_subdomains; ++i)
      extended_data[i+1] = data[i];

   // do pre interpolation communication
   exchange_halo_data(interp_src, extended_data);

   // execute interpolation plan
   yac_execute_interpolation_plan_element(interp_src->interp_data->plans,
                                          extended_data, interpolated_data);

   //-------------------
   // distribute results
   //-------------------

   double * send_buffer;

   send_buffer = malloc(interp_src->interp_data->max_send_buffer_size *
                        sizeof(*send_buffer));

   for (i = 0; i < interp_src->interp_data->send_list.num_elements; ++i) {

      if (interp_src->interp_data->send_list.num_deps_per_element[i] == 0)
         continue;

      unsigned const * send_points;
      unsigned num_points_to_send;

      send_points =
        yac_get_dependencies_of_element(interp_src->interp_data->send_list, i);
      num_points_to_send =
        interp_src->interp_data->send_list.num_deps_per_element[i];

      for (j = 0; j < num_points_to_send; ++j)
         send_buffer[j] = interpolated_data[send_points[j]];

      yac_comm_bsend(send_buffer, num_points_to_send, COMM_DBLE,
                     interp_src->interp_data->send_ranks[i],
                     interp_src->tags.put, interp_src->interp_data->comm);
   }

   free(send_buffer);
   for (i = 0; i < interp_src->interp_data->num_pointsets; ++i)
      free(extended_data[0][i]);
   free(extended_data[0]);
   free(extended_data);
   free(interpolated_data);
}

static void
field_interpolation_src_get(struct field_interpolation * interpolation,
                            double ** data) {

   yac_internal_abort_message("ERROR: get operation is not defined for a source field "
                              "interpolation\n", __FILE__, __LINE__);
}

static void
field_interpolation_data_src_delete(struct field_interpolation_data_src * data) {

  data->reference_counter--;

  if (!data->reference_counter) {

    struct interpolation_plan_element ** plan;
    plan = data->plans;
    while(*plan != NULL) {
      yac_free_interpolation_plan_element(*plan);
      free(*(plan++));
    }
    free(data->plans);

    yac_free_dep_list(&(data->send_list));
    free(data->send_ranks);

    free(data->halo_send_points);
    free(data->halo_recv_points);
    free(data->num_halo_send_points_per_msg);
    free(data->num_halo_recv_points_per_msg);
    free(data->halo_send_ranks);
    free(data->halo_recv_ranks);
    free(data->num_halo_recv_points_per_points_set);

    free(data);
  }
}

static void
field_interpolation_gen_src_delete
  (struct field_interpolation_gen * interpolation_gen) {

   struct field_interpolation_gen_src * interp_src;

   interp_src = (struct field_interpolation_gen_src *)interpolation_gen;

   field_interpolation_data_src_delete(interp_src->interp_data);

   free(interpolation_gen);
}

static void
field_interpolation_src_delete(struct field_interpolation * interpolation) {

   struct field_interpolation_src * interp_src;

   interp_src = (struct field_interpolation_src *)interpolation;

   field_interpolation_data_src_delete(interp_src->interp_data);

   free(interpolation);
}
