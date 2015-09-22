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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef HAVE_C_NETCDF
#include <netcdf.h>
#endif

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
   unsigned halo_exchange_send;
   unsigned halo_exchange_recv;
   unsigned tgt_point_location_recv;
};

static void
field_interpolation_src_put(struct field_interpolation * interpolation,
                            double **** data, int collection_size);
static void
field_interpolation_src_get(struct field_interpolation * interpolation,
                            double *** data, int collection_size);
static void
field_interpolation_src_delete(struct field_interpolation * interpolation);

static struct field_interpolation_vtable field_interpolation_src_vtable = {
                                       field_interpolation_src_put,
                                       field_interpolation_src_get,
                                       field_interpolation_src_delete};

//! \todo check which tags are actually needed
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

struct link {

  int src_index;
  int tgt_index;
  double * weights;
};

struct temp_link_data_tags {

  unsigned link_reorder;
  unsigned link_reorder_header;
  unsigned link_gather;
  unsigned link_gather_header;
  unsigned min_max;
};

struct temp_link_data {

  struct temp_link_data_tags tags;

  char * weight_file_name;

  unsigned num_open_msgs;

  unsigned num_io_procs;
  unsigned io_proc_step;

  unsigned total_num_links;
  unsigned max_num_weights_per_link;

  int min_tgt_index;
  int max_tgt_index;

  unsigned * num_links_per_proc;
  int ** src_indices_per_proc;
  int ** tgt_indices_per_proc;
  double ** weights_per_proc;
  unsigned * max_num_weights_per_link_per_proc;

  unsigned * total_num_links_per_io_proc;
  unsigned * num_links_per_io_proc;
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

   char * weight_file_name;
   unsigned * num_interpolated_points_per_method;
   int * collected_global_ids;
   enum yac_location * locations;
   unsigned num_interpolation_methods;

   struct field_interpolation_gen_src_tags tags;
   struct temp_link_data_tags link_data_tags;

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

struct temp_recv_init_head_data {

   struct temp_point_search_data * search_data;
   unsigned num_points;
   enum yac_location point_location;
   unsigned contains_point_data_coords;
};

struct temp_reorder_link_data {

  struct temp_link_data * temp_link_data;
  unsigned num_links;
};

struct temp_gather_link_data {
  struct temp_link_data * temp_link_data;
  unsigned num_links;
  unsigned max_num_weights_per_link;
};

struct temp_receive_interpolation_halo_data {


   struct temp_halo_search_data * halo_search_data;
   unsigned * num_points_to_recv, max_num_points_to_recv;
};

struct temp_tgt_point_location_data {

  func_recv_callback callback;
  struct communicator * comm;
  struct temp_point_search_data * search_data;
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
   char const * str_halo_exchange              = "halo init data exchange";
   char const * str_point_data                 = "point data";
   char const * str_tgt_point_location_recv    = "tgt point location";

   char const * str_link_reorder               = "link reorder";
   char const * str_link_reorder_header        = "link reorder header";
   char const * str_link_gather                = "link gather";
   char const * str_link_gather_header         = "link gather header";
   char const * str_min_max                    = "min max";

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

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_exchange);
   interp_src->tags.halo_exchange_send = yac_get_unique_comm_tag(halo_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_exchange);
   interp_src->tags.halo_exchange_recv = yac_get_unique_comm_tag(halo_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_tgt_point_location_recv);
   interp_src->tags.tgt_point_location_recv = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_link_reorder);
   interp_src->link_data_tags.link_reorder = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_link_reorder_header);
   interp_src->link_data_tags.link_reorder_header = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_link_gather);
   interp_src->link_data_tags.link_gather = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_link_gather_header);
   interp_src->link_data_tags.link_gather_header = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_min_max);
   interp_src->link_data_tags.min_max = yac_get_unique_comm_tag(search_comm, str_buf);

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
   search_data->interp_src->collected_global_ids =
      search_data->collected_global_ids;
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
 * \ref receive_interpolation_init_header_callback
 */
static void
receive_interpolation_point_data_callback(struct communicator * comm,
                                          struct comm_message msg,
                                          void * user_data) {

   struct temp_recv_init_head_data * temp_data =
     (struct temp_recv_init_head_data *)user_data;

   int * global_ids = malloc(temp_data->num_points * sizeof(*global_ids));
   double * x_coordinates = NULL, * y_coordinates = NULL;

   // receive point coordinates and global ids and unpack them
   if (temp_data-> num_points > 0 ) {

      int position = 0;

      if (temp_data->contains_point_data_coords) {

         x_coordinates = malloc(temp_data->num_points * sizeof(*x_coordinates));
         y_coordinates = malloc(temp_data->num_points * sizeof(*y_coordinates));

         for (unsigned i = 0; i < temp_data->num_points; ++i) {

            yac_comm_unpack(msg.buffer, msg.count, &position, global_ids + i,
                            1, COMM_INT, comm);
            yac_comm_unpack(msg.buffer, msg.count, &position,
                            x_coordinates + i, 1, COMM_DBLE, comm);
            yac_comm_unpack(msg.buffer, msg.count, &position,
                            y_coordinates + i, 1, COMM_DBLE, comm);
         }

      } else
         yac_comm_unpack(msg.buffer, msg.count, &position, global_ids,
                         temp_data->num_points, COMM_INT, comm);
   }

   // set up target request
   struct field_interpolation_gen_request * request;
   request = temp_data->search_data->target_requests +
      temp_data->search_data->num_target_requests++;
   request->x_coordinates = x_coordinates;
   request->y_coordinates = y_coordinates;
   request->global_ids = global_ids;
   request->num_points = temp_data->num_points;
   request->point_location = temp_data->point_location;
   request->rank = msg.src_rank;

   // if the last message was received
   //! \todo make this operation atomic
   if (!--(temp_data->search_data->num_open_target_requests))
      process_collected_target_requests(temp_data->search_data->interp_src,
                                        temp_data->search_data);

   free(temp_data);
}

/**
 * receives header information about points that have to be interpolated
 * by the target processes
 *
 * sets up receive for the target point data if necessary
 *
 * the matching comm_recv_callback can be found in the
 * field_interpolation_gen_src constructor (\ref yac_new_field_interpolation_gen_src)
 */
static void
receive_interpolation_init_header_callback(struct communicator * comm,
                                           struct comm_message msg,
                                           void * user_data) {

   struct temp_recv_init_head_data * temp_data = malloc(1 * sizeof(*temp_data));

   temp_data->search_data = (struct temp_point_search_data *) user_data;

   temp_data->num_points = ((unsigned*)(msg.buffer))[0];
   temp_data->point_location =
     (enum yac_location)(((unsigned*)(msg.buffer))[1]);
   temp_data->contains_point_data_coords = ((unsigned*)(msg.buffer))[2];

   // receive point coordinates and global ids
   if (temp_data->num_points > 0) {
      yac_comm_recv_callback(((unsigned*)(msg.buffer))[3], COMM_PACKED,
                             msg.src_rank,
                             temp_data->search_data->interp_src->tags.point_data_recv,
                             comm, temp_data,
                             receive_interpolation_point_data_callback, NULL,
                             MSG_PRIO_HIGH);
   } else {
     struct comm_message temp_msg = msg;

     temp_msg.buffer = NULL;
     temp_msg.type = COMM_PACKED;
     temp_msg.count = 0;
     temp_msg.tag = temp_data->search_data->interp_src->tags.point_data_recv;
     receive_interpolation_point_data_callback(comm, temp_msg, temp_data);
   }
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

   // bring collected_global_ids into original order
   yac_quicksort_index(global_id_idx, total_num_interpolated_points,
                       collected_global_ids);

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

static void
cleanup_search_data(struct temp_point_search_data * search_data) {

   // free search_data
   for (unsigned i = 0; i < search_data->num_target_requests; ++i) {
      free(search_data->target_requests[i].x_coordinates);
      free(search_data->target_requests[i].y_coordinates);
      free(search_data->target_requests[i].global_ids);
   }
   free(search_data->target_requests);
   free(search_data->collected_x_coordinates);
   free(search_data->collected_y_coordinates);
   free(search_data);
}

#ifdef HAVE_C_NETCDF
static void handle_error(int status) {
  const char *err_string;
  err_string = nc_strerror(status);
  printf ("%s \n", err_string);
  if (status != NC_NOERR) {
    exit(EXIT_FAILURE);
  }
}

/**
 * write link data to file
 */
static void
write_links_to_file(char const * file_name, struct link * links,
                    unsigned num_links, unsigned num_weights_per_link,
                    unsigned file_link_offset) {

  int ncid, status;

  // create file
  status = nc_open(file_name, NC_WRITE | NC_SHARE, &ncid);
  if (status != NC_NOERR) handle_error(status);

  // inquire variable ids

  int var_src_add_id, var_dst_add_id, var_weight_id;
  status = nc_inq_varid(ncid, "src_address", &var_src_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_varid(ncid, "dst_address", &var_dst_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_varid(ncid, "remap_matrix", &var_weight_id);
  if (status != NC_NOERR) handle_error(status);

  // write mapping data

  int * src_address = malloc(num_links * sizeof(*src_address));
  int * tgt_address = malloc(num_links * sizeof(*tgt_address));
  double * weights =
    malloc(num_links * num_weights_per_link * sizeof(*weights));

  for (unsigned i = 0; i < num_links; i++) {
    src_address[i] = links[i].src_index + 1;
    tgt_address[i] = links[i].tgt_index + 1;
    memcpy(weights + i * num_weights_per_link, links[i].weights,
           num_weights_per_link * sizeof(*weights));
  }

  size_t start[2] = {file_link_offset, 0};
  size_t count[2] = {num_links, num_weights_per_link};
  status = nc_put_vara_int(ncid, var_src_add_id, start, count, src_address);
  if (status != NC_NOERR) handle_error(status);
  status = nc_put_vara_int(ncid, var_dst_add_id, start, count, tgt_address);
  if (status != NC_NOERR) handle_error(status);
  status = nc_put_vara_double(ncid, var_weight_id, start, count, weights);
  if (status != NC_NOERR) handle_error(status);

  free(src_address);
  free(tgt_address);
  free(weights);

  // close file
  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);
}
#else
static void
write_links_to_file(char const * file_name, struct link * links,
                    unsigned num_links, unsigned num_weights_per_link,
                    unsigned file_link_offset) {

  yac_internal_abort_message("ERROR(write_links_to_file): NETCDF not available",
                             __FILE__, __LINE__);
}
#endif // HAVE_C_NETCDF

static int compare_links (const void * a, const void * b)
{
  struct link * link_a = (struct link*)a;
  struct link * link_b = (struct link*)b;

  if (link_a->tgt_index != link_b->tgt_index)
    return ( link_a->tgt_index - link_b->tgt_index );
  else
    return ( link_a->src_index - link_b->src_index );
}

static void
reorder_link_data_callback(struct communicator * comm,
                           struct comm_message msg, void * user_data);

/**
 * receives link data from other io processes
 * once all link data is received, it is sorted among the io processes
 */
static void
reorder_link_data_cont_callback(struct communicator * comm,
                                struct comm_message msg, void * user_data) {

  struct temp_reorder_link_data * temp_data =
    (struct temp_reorder_link_data *)user_data;
  struct temp_link_data * temp_link_data = temp_data->temp_link_data;
  unsigned num_links = temp_data->num_links;

  free(temp_data);

  unsigned idx = msg.src_rank / temp_link_data->io_proc_step;

  int position = 0;

  temp_link_data->src_indices_per_proc[idx] =
    malloc(num_links * sizeof(**temp_link_data->src_indices_per_proc));
  yac_comm_unpack(msg.buffer, msg.count, &position,
                  temp_link_data->src_indices_per_proc[idx], num_links,
                  COMM_INT, comm);
  temp_link_data->tgt_indices_per_proc[idx] =
    malloc(num_links * sizeof(**temp_link_data->tgt_indices_per_proc));
  yac_comm_unpack(msg.buffer, msg.count, &position,
                  temp_link_data->tgt_indices_per_proc[idx], num_links,
                  COMM_INT, comm);
  temp_link_data->weights_per_proc[idx] =
    malloc(num_links * temp_link_data->max_num_weights_per_link *
           sizeof(**temp_link_data->weights_per_proc));
  yac_comm_unpack(msg.buffer, msg.count, &position,
                  temp_link_data->weights_per_proc[idx], num_links *
                  temp_link_data->max_num_weights_per_link, COMM_DBLE, comm);
  temp_link_data->num_links_per_io_proc[idx] = num_links;

  // if all link data has been receive
  if (!--(temp_link_data->num_open_msgs)) {

    unsigned idx = msg.dst_rank / temp_link_data->io_proc_step;
    unsigned num_links = temp_link_data->total_num_links_per_io_proc[idx];

    double * weights =
      malloc(num_links * temp_link_data->max_num_weights_per_link *
             sizeof(*weights));
    struct link * links = malloc(num_links * sizeof(*links));

    for (unsigned i = 0, j = 0; i < temp_link_data->num_io_procs; ++i) {

      for (unsigned k = 0; k < temp_link_data->num_links_per_io_proc[i]; ++k, ++j) {

        links[j].src_index = temp_link_data->src_indices_per_proc[i][k];
        links[j].tgt_index = temp_link_data->tgt_indices_per_proc[i][k];
        links[j].weights =
          weights + j * temp_link_data->max_num_weights_per_link;
        memcpy(links[j].weights, temp_link_data->weights_per_proc[i] + k,
               temp_link_data->max_num_weights_per_link * sizeof(*weights));
      }

      free(temp_link_data->src_indices_per_proc[i]);
      free(temp_link_data->tgt_indices_per_proc[i]);
      free(temp_link_data->weights_per_proc[i]);
    }

    free(temp_link_data->num_links_per_io_proc);
    free(temp_link_data->src_indices_per_proc);
    free(temp_link_data->tgt_indices_per_proc);
    free(temp_link_data->weights_per_proc);

    qsort(links, num_links, sizeof(*links), compare_links);

    unsigned file_link_offset = 0;

    for (unsigned i = 0; i < msg.dst_rank / temp_link_data->io_proc_step; ++i)
      file_link_offset += temp_link_data->total_num_links_per_io_proc[i];
    free(temp_link_data->total_num_links_per_io_proc);

    // write link data to file
    write_links_to_file(temp_link_data->weight_file_name, links, num_links,
                        temp_link_data->max_num_weights_per_link,
                        file_link_offset);

    free(temp_link_data);
    free(links);
    free(weights);
  } else {

    // set up new receive for the link data from the other io processes
    yac_comm_recv_callback(temp_link_data->num_io_procs + 1, COMM_UINT,
                           COMM_ANYSOURCE,
                           temp_link_data->tags.link_reorder_header, comm,
                           temp_link_data, reorder_link_data_callback, NULL,
                           MSG_PRIO_MIDDLE);
  }
}

/**
 * receives information about link data from other io processes
 * sets up receive for actual link data if necessary
 */
static void
reorder_link_data_callback(struct communicator * comm,
                           struct comm_message msg, void * user_data) {

  struct temp_reorder_link_data * temp_data = malloc(1 * sizeof(*temp_data));

  temp_data->temp_link_data = (struct temp_link_data*)user_data;

  unsigned * num_links_per_io_proc = (unsigned *)(msg.buffer);

  for (unsigned i = 0; i < temp_data->temp_link_data->num_io_procs; ++i)
    temp_data->temp_link_data->total_num_links_per_io_proc[i] +=
      num_links_per_io_proc[i];

  temp_data->num_links =
    num_links_per_io_proc[msg.dst_rank /
                          temp_data->temp_link_data->io_proc_step];

  unsigned recv_buffer_size =
    num_links_per_io_proc[temp_data->temp_link_data->num_io_procs];

  if (recv_buffer_size > 0)
    yac_comm_recv_callback(recv_buffer_size, COMM_PACKED, msg.src_rank,
                           temp_data->temp_link_data->tags.link_reorder,
                           comm, temp_data, reorder_link_data_cont_callback,
                           NULL, MSG_PRIO_MIDDLE);
  else {
    struct comm_message temp_msg = msg;
    temp_msg.buffer = malloc(0);
    temp_msg.type = COMM_PACKED;
    temp_msg.count = 0;
    temp_msg.tag = temp_data->temp_link_data->tags.link_reorder;
    reorder_link_data_cont_callback(comm, temp_msg, temp_data);
    free(temp_msg.buffer);
  }
}

#ifdef HAVE_C_NETCDF
/**
 * create a link file with basic meta data
 */
static void
create_link_file(char const * file_name, unsigned num_links,
                 unsigned num_weights_per_link) {

  int ncid, status;

  // create file
  status = nc_create(file_name, NC_CLOBBER, &ncid);
  if (status != NC_NOERR) handle_error(status);

  int dim_weight_id[2];

  // define map size dimensions
  status = nc_def_dim(ncid, "num_links", num_links, &dim_weight_id[0]);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_dim(ncid, "num_wgts", num_weights_per_link,
                      &dim_weight_id[1]);
  if (status != NC_NOERR) handle_error(status);

  int var_src_add_id, var_dst_add_id, var_weight_id;

  // define mapping array
  status = nc_def_var(ncid, "src_address", NC_INT, 1, dim_weight_id, &var_src_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "dst_address", NC_INT, 1, dim_weight_id, &var_dst_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "remap_matrix", NC_DOUBLE, 2, dim_weight_id, &var_weight_id);
  if (status != NC_NOERR) handle_error(status);

  // end definition
  status = nc_enddef(ncid);
  if (status != NC_NOERR) handle_error(status);

  // close file
  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);
}
#else

static void
create_link_file(char const * file_name, unsigned num_links,
                 unsigned max_num_weights_per_link) {

  yac_internal_abort_message("ERROR(create_link_file): NETCDF not available",
                             __FILE__, __LINE__);
}

#endif // HAVE_C_NETCDF

/**
 * receives the minimum and maximum target index values of all links gathered on
 * the io processes
 */
static void
recv_min_max_callback(struct communicator * comm,
                      struct comm_message msg, void * user_data) {

  struct temp_link_data * temp_link_data = (struct temp_link_data*)user_data;

  int min_tgt_index = ((int*)(msg.buffer))[0];
  int max_tgt_index = ((int*)(msg.buffer))[1];
  unsigned total_num_links = ((unsigned*)(msg.buffer))[2];
  unsigned max_num_weights_per_link = ((unsigned*)(msg.buffer))[3];

  if (temp_link_data->total_num_links == 0) {
    temp_link_data->min_tgt_index = min_tgt_index;
    temp_link_data->max_tgt_index = max_tgt_index;
  } else if (total_num_links > 0) {
    temp_link_data->min_tgt_index = MIN(min_tgt_index,
                                        temp_link_data->min_tgt_index);
    temp_link_data->max_tgt_index = MAX(max_tgt_index,
                                        temp_link_data->max_tgt_index);
  }

  temp_link_data->total_num_links += total_num_links;
  temp_link_data->max_num_weights_per_link =
    MAX(temp_link_data->max_num_weights_per_link, max_num_weights_per_link);

  // if min/max from all io processes has been receive
  if (!--(temp_link_data->num_open_msgs)) {

    // if this is the io process with rank 0
    if (msg.dst_rank == 0) {

      // generate link file (this has to be done before the links to the other
      // io processes is sent -> file exists before other processes start
      // writing to is)

      create_link_file(temp_link_data->weight_file_name,
                       temp_link_data->total_num_links,
                       temp_link_data->max_num_weights_per_link);
    }

    // redistribute link data among io processes and distribute the total number
    // of points per io process

    
    unsigned min_tgt_index = temp_link_data->min_tgt_index;
    unsigned max_tgt_index = temp_link_data->max_tgt_index;
    unsigned num_link_step = (max_tgt_index - min_tgt_index) /
                             temp_link_data->num_io_procs + 1;

    unsigned * num_links_per_io_proc = calloc(temp_link_data->num_io_procs + 1,
                                              sizeof(*num_links_per_io_proc));

    unsigned num_link_msgs =
      MIN(temp_link_data->io_proc_step,
          yac_get_comm_size(comm) - yac_get_comm_rank(comm));

    for (unsigned i = 0; i < num_link_msgs; ++i) {

      for (unsigned j = 0; j < temp_link_data->num_links_per_proc[i]; ++j) {

        ++num_links_per_io_proc[(temp_link_data->tgt_indices_per_proc[i][j] -
                                 min_tgt_index) / num_link_step];
      }
    }

    unsigned * prefix_sum = malloc(temp_link_data->num_io_procs *
                                   sizeof(*prefix_sum));

    prefix_sum[0] = 0;
    for (unsigned i = 1; i < temp_link_data->num_io_procs; ++i)
      prefix_sum[i] = prefix_sum[i-1] + num_links_per_io_proc[i-1];

    unsigned total_num_links =
      prefix_sum[temp_link_data->num_io_procs - 1] +
      num_links_per_io_proc[temp_link_data->num_io_procs - 1];
    unsigned max_num_weights_per_link =
      temp_link_data->max_num_weights_per_link;

    int * src_indices = malloc(total_num_links * sizeof(*src_indices));
    int * tgt_indices = malloc(total_num_links * sizeof(*tgt_indices));
    double * weights = malloc(total_num_links * max_num_weights_per_link *
                              sizeof(*weights));

    for (unsigned i = 0; i < num_link_msgs; ++i) {

      for (unsigned j = 0; j < temp_link_data->num_links_per_proc[i]; ++j) {

        unsigned idx = prefix_sum[(temp_link_data->tgt_indices_per_proc[i][j] -
                                   min_tgt_index) / num_link_step]++;

        src_indices[idx] = temp_link_data->src_indices_per_proc[i][j];
        tgt_indices[idx] = temp_link_data->tgt_indices_per_proc[i][j];
        unsigned k = 0;
        for (;k < temp_link_data->max_num_weights_per_link_per_proc[i]; ++k)
          weights[idx * max_num_weights_per_link + k] =
            temp_link_data->weights_per_proc[i][j *
              temp_link_data->max_num_weights_per_link_per_proc[i] + k];

        for (; k < max_num_weights_per_link; ++k)
          weights[idx * max_num_weights_per_link + k] = 0.0;
      }

      free(temp_link_data->src_indices_per_proc[i]);
      free(temp_link_data->tgt_indices_per_proc[i]);
      free(temp_link_data->weights_per_proc[i]);
    }
    free(temp_link_data->max_num_weights_per_link_per_proc);
    free(temp_link_data->num_links_per_proc);
    free(prefix_sum);

    char * send_buffer = NULL;
    unsigned send_buffer_size = 0;

    // pack and send data for/to each io process
    for (unsigned i = 0, offset = 0; i < temp_link_data->num_io_procs;
         offset += num_links_per_io_proc[i++]) {

      unsigned send_size = 0;

      if (num_links_per_io_proc[i] != 0) {

        send_size =
          yac_comm_pack_size(2 * num_links_per_io_proc[i], COMM_INT, comm) +
          yac_comm_pack_size(num_links_per_io_proc[i] * max_num_weights_per_link,
                             COMM_DBLE, comm);

        ENSURE_ARRAY_SIZE(send_buffer, send_buffer_size, send_size);

        int position = 0;

        yac_comm_pack(src_indices + offset, num_links_per_io_proc[i], COMM_INT,
                      send_buffer, send_buffer_size, &position, comm);
        yac_comm_pack(tgt_indices + offset, num_links_per_io_proc[i], COMM_INT,
                      send_buffer, send_buffer_size, &position, comm);
        yac_comm_pack(weights + offset * max_num_weights_per_link,
                      num_links_per_io_proc[i] * max_num_weights_per_link,
                      COMM_DBLE, send_buffer, send_buffer_size, &position, comm);
      }

      num_links_per_io_proc[temp_link_data->num_io_procs] = send_size;

      unsigned rank = i * temp_link_data->io_proc_step;

      if (send_size > 0)
        yac_comm_bsend(send_buffer, send_size, COMM_PACKED, rank,
                       temp_link_data->tags.link_reorder, comm);

      yac_comm_bsend(num_links_per_io_proc, temp_link_data->num_io_procs + 1,
                     COMM_UINT, rank, temp_link_data->tags.link_reorder_header,
                     comm);
    }

    free(src_indices);
    free(tgt_indices);
    free(weights);

    temp_link_data->src_indices_per_proc =
      realloc(temp_link_data->src_indices_per_proc,
              temp_link_data->num_io_procs *
              sizeof(*(temp_link_data->src_indices_per_proc)));
    temp_link_data->tgt_indices_per_proc =
      realloc(temp_link_data->tgt_indices_per_proc,
              temp_link_data->num_io_procs *
              sizeof(*(temp_link_data->tgt_indices_per_proc)));
    temp_link_data->weights_per_proc =
      realloc(temp_link_data->weights_per_proc,
              temp_link_data->num_io_procs *
              sizeof(*(temp_link_data->weights_per_proc)));
    temp_link_data->total_num_links_per_io_proc =
      calloc(temp_link_data->num_io_procs,
             sizeof(*(temp_link_data->total_num_links_per_io_proc)));
    temp_link_data->num_links_per_io_proc = num_links_per_io_proc;
    temp_link_data->num_open_msgs = temp_link_data->num_io_procs;

    free(send_buffer);

    // set up receive for the link data from the other io processes
    yac_comm_recv_callback(temp_link_data->num_io_procs + 1, COMM_UINT,
                           COMM_ANYSOURCE,
                           temp_link_data->tags.link_reorder_header, comm,
                           temp_link_data, reorder_link_data_callback, NULL,
                           MSG_PRIO_MIDDLE);
  }
}

static void
gather_link_data_callback(struct communicator * comm,
                          struct comm_message msg, void * user_data);

/**
 * gathers link data on io processes
 * receive actual link data
 */
static void
gather_link_data_cont_callback(struct communicator * comm,
                               struct comm_message msg, void * user_data) {

  struct temp_gather_link_data * temp_data =
    (struct temp_gather_link_data *)user_data;

  struct temp_link_data * temp_link_data = temp_data->temp_link_data;
  unsigned num_links = temp_data->num_links;
  unsigned max_num_weights_per_link = temp_data->max_num_weights_per_link;

  free(temp_data);

  unsigned idx = msg.src_rank - msg.dst_rank;
  int position = 0;

  temp_link_data->num_links_per_proc[idx] = num_links;
  temp_link_data->max_num_weights_per_link_per_proc[idx] =
    max_num_weights_per_link;
  temp_link_data->src_indices_per_proc[idx] =
    malloc(num_links * sizeof(**(temp_link_data->src_indices_per_proc)));
  yac_comm_unpack(msg.buffer, msg.count, &position,
                  temp_link_data->src_indices_per_proc[idx], num_links,
                  COMM_INT, comm);
  temp_link_data->tgt_indices_per_proc[idx] =
    malloc(num_links * sizeof(**(temp_link_data->tgt_indices_per_proc)));
  yac_comm_unpack(msg.buffer, msg.count, &position,
                  temp_link_data->tgt_indices_per_proc[idx], num_links,
                  COMM_INT, comm);
  temp_link_data->weights_per_proc[idx] =
    malloc(num_links * max_num_weights_per_link *
           sizeof(**(temp_link_data->weights_per_proc)));
  yac_comm_unpack(msg.buffer, msg.count, &position,
                  temp_link_data->weights_per_proc[idx],
                  num_links * max_num_weights_per_link, COMM_DBLE, comm);

  // if all messages have been received
  if (!--(temp_link_data->num_open_msgs)) {

    unsigned num_msgs = MIN(temp_link_data->io_proc_step,
                            yac_get_comm_size(comm) - yac_get_comm_rank(comm));

    unsigned total_num_links = 0, max_num_weights_per_link = 0;
    int min_tgt_index = 0, max_tgt_index = 0;

    for (unsigned i = 0; i < num_msgs; ++i) {

      total_num_links += temp_link_data->num_links_per_proc[i];

      if (temp_link_data->num_links_per_proc[i] > 0) {

        min_tgt_index = temp_link_data->tgt_indices_per_proc[i][0];
        max_tgt_index = temp_link_data->tgt_indices_per_proc[i][0];
      }
    }

    if (total_num_links > 0){

      // find min and max target index
      for (unsigned i = 0; i < num_msgs; ++i) {

        max_num_weights_per_link =
          MAX(max_num_weights_per_link,
              temp_link_data->max_num_weights_per_link_per_proc[i]);

        for (unsigned j = 0; j < temp_link_data->num_links_per_proc[i]; ++j) {

          min_tgt_index = MIN(min_tgt_index,
                              temp_link_data->tgt_indices_per_proc[i][j]);
          max_tgt_index = MAX(max_tgt_index,
                              temp_link_data->tgt_indices_per_proc[i][j]);
        }
      }
    }

    temp_link_data->min_tgt_index = min_tgt_index;
    temp_link_data->max_tgt_index = max_tgt_index;
    temp_link_data->max_num_weights_per_link = max_num_weights_per_link;
    temp_link_data->total_num_links = 0;
    temp_link_data->num_open_msgs = temp_link_data->num_io_procs;

    int min_max_msg[4] = {min_tgt_index, max_tgt_index, total_num_links,
                          max_num_weights_per_link};

    for (unsigned i = 0; i < temp_link_data->num_io_procs; ++i) {

      unsigned rank = i * temp_link_data->io_proc_step;

      yac_comm_bsend(min_max_msg, 4, COMM_INT, rank,
                     temp_link_data->tags.min_max, comm);
      yac_comm_recv_callback(4, COMM_INT, rank, temp_link_data->tags.min_max,
                             comm, temp_link_data, recv_min_max_callback,
                             NULL, MSG_PRIO_MIDDLE);
    }
  } else {

    // set up receive for gathering of link data
    yac_comm_recv_callback(3, COMM_UINT, COMM_ANYSOURCE,
                           temp_link_data->tags.link_gather_header, comm,
                           temp_link_data, gather_link_data_callback, NULL,
                           MSG_PRIO_MIDDLE);
  }
}

/**
 * gathers information on link data on io processes
 * sets up receive for actual link data if required
 */
static void
gather_link_data_callback(struct communicator * comm,
                          struct comm_message msg, void * user_data) {

  struct temp_gather_link_data * temp_data = malloc(1 * sizeof(*temp_data));

  temp_data->temp_link_data = (struct temp_link_data*)user_data;

  temp_data->num_links = ((unsigned*)(msg.buffer))[0];
  temp_data->max_num_weights_per_link = ((unsigned*)(msg.buffer))[1];

  unsigned buffer_size = ((unsigned*)(msg.buffer))[2];

  if (buffer_size > 0) {

    // set up receive for link data
    yac_comm_recv_callback(buffer_size, COMM_PACKED, msg.src_rank,
                           temp_data->temp_link_data->tags.link_gather, comm,
                           temp_data, gather_link_data_cont_callback, NULL,
                           MSG_PRIO_MIDDLE);
  } else {

     struct comm_message temp_msg = msg;

     temp_msg.buffer = malloc(0);
     temp_msg.type = COMM_PACKED;
     temp_msg.count = 0;
     temp_msg.tag = temp_data->temp_link_data->tags.link_gather;
     gather_link_data_cont_callback(comm, temp_msg, temp_data);
     free(temp_msg.buffer);
  }
}

/**
 * exchanges required halo data between source processes in the put operation
 */
static void
exchange_halo_data(struct field_interpolation_data_src * interp_data,
                   unsigned halo_send_tag, unsigned halo_recv_tag,
                   void *** extended_data, enum yac_comm_data_type data_type) {

   if ((data_type != COMM_DBLE) && (data_type != COMM_INT))
      yac_internal_abort_message("ERROR(exchange_halo_data): invalid data type",
                                 __FILE__, __LINE__);

   unsigned max_send_buffer_size = 0;
   unsigned max_recv_buffer_size = 0;
   size_t data_size;

   if (data_type == COMM_DBLE) data_size = sizeof(double);
   else data_size = sizeof(int);

   for (unsigned i = 0; i < interp_data->num_halo_send_messages; ++i)
      if (interp_data->num_halo_send_points_per_msg[i] >
          max_send_buffer_size)
         max_send_buffer_size = interp_data->num_halo_send_points_per_msg[i];

   for (unsigned i = 0; i < interp_data->num_halo_recv_messages; ++i)
      if (interp_data->num_halo_recv_points_per_msg[i] >
          max_recv_buffer_size)
         max_recv_buffer_size = interp_data->num_halo_recv_points_per_msg[i];


   unsigned halo_send_point_id = 0;

   // send halo data
   void * send_buffer = malloc(max_send_buffer_size * data_size);

   for (unsigned i = 0; i < interp_data->num_halo_send_messages; ++i) {

      if (interp_data->num_halo_send_points_per_msg[i] == 0)
         continue;
   
      for (unsigned j = 0; j < interp_data->num_halo_send_points_per_msg[i];
           ++j) {

         unsigned subdomain_idx =
           interp_data->halo_send_points[halo_send_point_id].subdomain_idx;
         unsigned local_id =
           interp_data->halo_send_points[halo_send_point_id].local_id;
         unsigned points_set_idx =
           interp_data->halo_send_points[halo_send_point_id].points_set_idx;
         halo_send_point_id++;

         if (data_type == COMM_DBLE)
            ((double*)send_buffer)[j] =
               ((double***)extended_data)[1 + subdomain_idx][points_set_idx][local_id];
         else
            ((int*)send_buffer)[j] =
               ((int***)extended_data)[1 + subdomain_idx][points_set_idx][local_id];
      }

      yac_comm_bsend(send_buffer,
                     interp_data->num_halo_send_points_per_msg[i], data_type,
                     interp_data->halo_send_ranks[i], halo_send_tag,
                     interp_data->halo_comm);
   }
   free(send_buffer);

   unsigned halo_recv_point_id = 0;

   // recv halo data
   void * recv_buffer = malloc(max_recv_buffer_size * data_size);

   for (unsigned i = 0; i < interp_data->num_halo_recv_messages; ++i) {

      unsigned num_points_to_recv = interp_data->num_halo_recv_points_per_msg[i];

      if (num_points_to_recv > 0) {

         yac_comm_recv(recv_buffer, &num_points_to_recv, data_type,
                       interp_data->halo_recv_ranks[i], halo_recv_tag,
                       interp_data->halo_comm);

         for (unsigned j = 0; j < interp_data->num_halo_recv_points_per_msg[i];
              ++j) {

            unsigned position =
              interp_data->halo_recv_points[halo_recv_point_id].position;
            unsigned points_set_idx =
              interp_data->halo_recv_points[halo_recv_point_id].points_set_idx;
            halo_recv_point_id++;

            if (data_type == COMM_DBLE)
               ((double***)extended_data)[0][points_set_idx][position] =
                  ((double*)recv_buffer)[j];
            else
               ((int***)extended_data)[0][points_set_idx][position] =
                  ((int*)recv_buffer)[j];
         }
      }
   }
   free(recv_buffer);
}

static void
write_interpolation_to_file(struct field_interpolation_gen_src * interp_src) {

  //--------------------------------------------------------------------------
  // create input data for interpolation plan containing global source indices
  //--------------------------------------------------------------------------

  int *** global_indices =
    malloc((interp_src->interp_data->num_subdomains + 1) *
           sizeof(*global_indices));
  global_indices[0] =
    malloc(interp_src->interp_data->num_pointsets *
           sizeof(**global_indices));
  for (unsigned i = 0; i < interp_src->interp_data->num_pointsets; ++i)
     if (interp_src->interp_data->num_halo_recv_points_per_points_set[i])
        global_indices[0][i] =
          malloc(
           interp_src->interp_data->num_halo_recv_points_per_points_set[i] *
           sizeof(***global_indices));
     else
        global_indices[0][i] = NULL;

  struct domain * local_domain = yac_get_local_domain(interp_src->search);

  for (unsigned i = 0; i < interp_src->interp_data->num_subdomains; ++i) {

     global_indices[i+1] = malloc(interp_src->interp_data->num_pointsets *
                                  sizeof(**global_indices));

     for (unsigned j = 0; j < interp_src->interp_data->num_pointsets; ++j)
        global_indices[i+1][j] =
           (int*)yac_get_global_ids(local_domain, i, interp_src->locations[j]);
  }

  exchange_halo_data(interp_src->interp_data,
                     interp_src->tags.halo_exchange_send,
                     interp_src->tags.halo_exchange_recv,
                     (void***)global_indices, COMM_INT);

  //----------------------------------
  // get links from interpolation plan
  //----------------------------------

  unsigned num_interpolation_plans = 0;
  while (interp_src->interp_data->plans[++num_interpolation_plans] != NULL);

  unsigned * num_links_per_plan =
    calloc(num_interpolation_plans, sizeof(*num_links_per_plan));
  unsigned * num_weights_per_link_per_plan =
    calloc(num_interpolation_plans, sizeof(*num_weights_per_link_per_plan));
  unsigned ** num_links_per_tgt_per_plan =
    calloc(num_interpolation_plans, sizeof(*num_links_per_tgt_per_plan));
  int ** src_indices_per_plan = 
    calloc(num_interpolation_plans, sizeof(*src_indices_per_plan));
  double ** weights_per_plan = 
    calloc(num_interpolation_plans, sizeof(*weights_per_plan));

  yac_get_link_data(interp_src->interp_data->plans, global_indices,
                    num_links_per_plan, num_weights_per_link_per_plan,
                    num_links_per_tgt_per_plan, src_indices_per_plan,
                    weights_per_plan);

  for (unsigned i = 0; i < interp_src->interp_data->num_pointsets; ++i)
    free(global_indices[0][i]);
  for (unsigned i = 0; i < interp_src->interp_data->num_subdomains + 1; ++i)
    free(global_indices[i]);
  free(global_indices);

  //-----------------------
  // gather local link data
  //-----------------------

  unsigned num_links = 0, max_num_weights_per_link = 0;

  for (unsigned i = 0; i < num_interpolation_plans; ++i) {
    num_links += num_links_per_plan[i];
    max_num_weights_per_link = MAX(max_num_weights_per_link,
                                   num_weights_per_link_per_plan[i]);
  }

  int * src_indices = malloc(num_links * sizeof(*src_indices));
  int * tgt_indices = malloc(num_links * sizeof(*tgt_indices));
  double * weights = malloc(num_links * max_num_weights_per_link *
                            sizeof(*weights));

  for (unsigned i = 0, tgt_offset = 0, link_idx = 0;
       i < num_interpolation_plans; ++i) {

    unsigned curr_link_idx = 0;
    unsigned curr_tgt_idx = 0;

    while (curr_link_idx < num_links_per_plan[i]) {

      for (unsigned k = 0; k < num_links_per_tgt_per_plan[i][curr_tgt_idx];
           ++k, ++link_idx, ++curr_link_idx) {

        src_indices[link_idx] = src_indices_per_plan[i][curr_link_idx];
        tgt_indices[link_idx] = interp_src->collected_global_ids[tgt_offset];
        unsigned m = 0;
        for (; m < num_weights_per_link_per_plan[i]; ++m)
          weights[link_idx * max_num_weights_per_link + m] =
            weights_per_plan[i][curr_link_idx *
                                num_weights_per_link_per_plan[i] + m];

        for (; m < max_num_weights_per_link; ++m)
          weights[link_idx * max_num_weights_per_link + m] = 0.0;
      }
      tgt_offset++;
      curr_tgt_idx++;
    }

    free(num_links_per_tgt_per_plan[i]);
    free(src_indices_per_plan[i]);
    free(weights_per_plan[i]);
  }

  free(num_links_per_plan);
  free(num_weights_per_link_per_plan);
  free(num_links_per_tgt_per_plan);
  free(src_indices_per_plan);
  free(weights_per_plan);

  //------------------------------
  // reorder link data on io procs
  //------------------------------

  struct communicator * halo_comm =
    interp_src->interp_data->halo_comm;

  unsigned comm_size = yac_get_comm_size(halo_comm);
  unsigned comm_rank = yac_get_comm_rank(halo_comm);
  
  unsigned io_proc_step = (unsigned)sqrtf((float)comm_size);
  unsigned num_io_procs = (comm_size + io_proc_step - 1) / io_proc_step;
  unsigned is_io_proc = !(comm_rank % io_proc_step);

  if (is_io_proc) {

    // collect link data on io processes

    struct temp_link_data * temp_link_data =
      malloc(1 * sizeof(*temp_link_data));

    temp_link_data->tags = interp_src->link_data_tags;
    temp_link_data->num_open_msgs = MIN(io_proc_step, comm_size - comm_rank);
    temp_link_data->io_proc_step = io_proc_step;
    temp_link_data->num_io_procs = num_io_procs;
    temp_link_data->num_links_per_proc =
      calloc(temp_link_data->num_open_msgs,
             sizeof(*temp_link_data->num_links_per_proc));
    temp_link_data->max_num_weights_per_link_per_proc =
      calloc(temp_link_data->num_open_msgs,
             sizeof(*temp_link_data->max_num_weights_per_link_per_proc));
    temp_link_data->src_indices_per_proc =
      calloc(temp_link_data->num_open_msgs,
             sizeof(*temp_link_data->src_indices_per_proc));
    temp_link_data->tgt_indices_per_proc =
      calloc(temp_link_data->num_open_msgs,
             sizeof(*temp_link_data->tgt_indices_per_proc));
    temp_link_data->weights_per_proc =
      calloc(temp_link_data->num_open_msgs,
             sizeof(*temp_link_data->weights_per_proc));
    temp_link_data->weight_file_name =
      interp_src->weight_file_name;

    // set up receive for gathering of link data
    yac_comm_recv_callback(3, COMM_UINT, COMM_ANYSOURCE,
                           temp_link_data->tags.link_gather_header, halo_comm,
                           temp_link_data, gather_link_data_callback, NULL,
                           MSG_PRIO_MIDDLE);
  }

  // send links to the io process responsible for the local process
  {
    int buffer_size =
      yac_comm_pack_size(2 * num_links, COMM_INT, halo_comm) +
      yac_comm_pack_size(num_links * max_num_weights_per_link, COMM_DBLE,
                         halo_comm);

    void * buffer = malloc(buffer_size);

    int position = 0;

    yac_comm_pack(src_indices, num_links, COMM_INT, buffer, buffer_size,
                  &position, halo_comm);
    yac_comm_pack(tgt_indices, num_links, COMM_INT, buffer, buffer_size,
                  &position, halo_comm);
    yac_comm_pack(weights, num_links * max_num_weights_per_link, COMM_DBLE,
                  buffer, buffer_size, &position, halo_comm);

    unsigned io_proc_rank = comm_rank - (comm_rank%io_proc_step);

    if (buffer_size > 0)
      yac_comm_bsend(buffer, buffer_size, COMM_PACKED, io_proc_rank,
                     interp_src->link_data_tags.link_gather, halo_comm);

    unsigned header[3] = {num_links, max_num_weights_per_link, buffer_size};

    yac_comm_bsend(header, 3, COMM_UINT, io_proc_rank,
                   interp_src->link_data_tags.link_gather_header, halo_comm);

    free(buffer);
  }

  free(src_indices);
  free(tgt_indices);
  free(weights);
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

   // send halo requests to other source processes and set up local halo receive list
   send_halo_requests(search_data->interp_src, search_data->methods);

   cleanup_search_data(search_data);
}

/**
 * called once a halo request from another source process is receive
 *
 * stores these points in interpolation.halo_send_points, which is
 * then used in the halo exchange before the interpolation in a put
 * operation
 *
 * the matching comm_recv_callback can be found in the
 * \ref receive_interpolation_halo_callback
 */
static void
receive_interpolation_halo_cont_callback(struct communicator * comm,
                                         struct comm_message msg, void * user_data) {

   struct temp_receive_interpolation_halo_data * temp_data =
      (struct temp_receive_interpolation_halo_data *)user_data;

   struct temp_halo_search_data * halo_search_data =
      temp_data->halo_search_data;
                                    
   struct field_interpolation_gen_src * interp_src =
      halo_search_data->interp_src;

   unsigned * num_points_to_recv = temp_data->num_points_to_recv;
   unsigned max_num_points_to_recv = temp_data->max_num_points_to_recv;

   free(temp_data);

   int * global_ids = (int *)(msg.buffer);
   unsigned total_num_points_to_recv = msg.count;
   int * global_ids_sort_idx =
      malloc(max_num_points_to_recv * sizeof(*global_ids_sort_idx));

   unsigned curr_num_send_points = 0; // number of points already stored
                                      // in interp_src.halo_send_points

   for (unsigned i = 0; i < interp_src->interp_data->num_halo_send_messages; ++i)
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

   for (unsigned j = 0; j < interp_src->interp_data->num_pointsets; ++j) {
      if (num_points_to_recv[j] > 0) {

         for (unsigned i = 0; i < num_points_to_recv[j]; ++i)
            global_ids_sort_idx[i] = i;

         // sort the global ids (required by match_global_ids)
         yac_quicksort_index(curr_global_ids, num_points_to_recv[j], global_ids_sort_idx);

         for (unsigned i = 0; i < interp_src->interp_data->num_subdomains; ++i) {

            enum yac_location point_location;

            point_location = halo_search_data->locations[j];

            yac_match_global_ids(halo_search_data->local_domain, i, point_location,
                                 curr_global_ids, num_points_to_recv[j], NULL,
                                 matching_global_ids_idx, &num_matching_global_ids,
                                 local_ids, 0);

            total_num_matching_global_ids += num_matching_global_ids;

            for (unsigned k = 0; k < num_matching_global_ids; ++k) {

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
      yac_internal_abort_message("ERROR: could not find all received global "
                                 "ids in local data "
                                 "(receive_interpolation_halo_cont_callback) (Is "
                                 "halo data defined correctly?)\n", __FILE__,
                                 __LINE__);

   interp_src->interp_data->num_halo_send_points_per_msg[
     interp_src->interp_data->num_halo_send_messages] = total_num_points_to_recv;
   interp_src->interp_data->halo_send_ranks[
     interp_src->interp_data->num_halo_send_messages] = msg.src_rank;
   interp_src->interp_data->num_halo_send_messages++;

   free(num_points_to_recv);
   free(local_ids);
   free(matching_global_ids_idx);
   free(global_ids_sort_idx);
   free(halo_search_data);
}

/**
 * called once a halo request from another source process is receive
 *
 * sets up receive for halo points if required
 *
 * the matching comm_recv_callback can be found in the
 * field_interpolation_gen_src constructor (\ref yac_new_field_interpolation_gen_src)
 */
static void
receive_interpolation_halo_callback(struct communicator * comm,
                                    struct comm_message msg, void * user_data) {

   struct temp_halo_search_data * halo_search_data =
      (struct temp_halo_search_data *)user_data;
                                    
   struct field_interpolation_gen_src * interp_src =
      halo_search_data->interp_src;

   unsigned * num_points_to_recv, total_num_points_to_recv,
            max_num_points_to_recv;

   num_points_to_recv = (unsigned*)msg.buffer;

   // calculate the total number of points that are requested
   total_num_points_to_recv = 0;
   max_num_points_to_recv = 0;
   for (unsigned i = 0; i < interp_src->interp_data->num_pointsets; ++i) {
      total_num_points_to_recv += num_points_to_recv[i];
      if (max_num_points_to_recv < num_points_to_recv[i])
         max_num_points_to_recv = num_points_to_recv[i];
   }

   if (total_num_points_to_recv == 0) {

      free(halo_search_data);
      return;
   }

   struct temp_receive_interpolation_halo_data * temp_data =
      malloc(1 * sizeof(*temp_data));

   temp_data->halo_search_data = halo_search_data;
   temp_data->num_points_to_recv =
      malloc(msg.count * sizeof(*(temp_data->num_points_to_recv)));
   memcpy(temp_data->num_points_to_recv, num_points_to_recv,
          msg.count * sizeof(*(temp_data->num_points_to_recv)));
   temp_data->max_num_points_to_recv = max_num_points_to_recv;

   yac_comm_recv_callback(total_num_points_to_recv, COMM_INT, msg.src_rank,
                          interp_src->tags.halo_data_recv, comm, temp_data,
                          receive_interpolation_halo_cont_callback, NULL,
                          MSG_PRIO_HIGH);
}

static void tgt_point_location_recv_callback(struct communicator * comm,
                                             struct comm_message msg,
                                             void * user_data) {

  struct temp_tgt_point_location_data * temp_data =
    (struct temp_tgt_point_location_data *)user_data;

  unsigned root = yac_get_comm_rank(temp_data->comm);

  yac_comm_bcast_callback(msg.buffer, 1, COMM_INT, root, msg.tag,
                          temp_data->comm, temp_data->search_data,
                          temp_data->callback, MSG_PRIO_HIGH);

  free(user_data);
}

// in case the source process has no overlap with any target process, it
// gets it from the local root. This is required for calling the
// interpolation method stack.
// (the matching yac_comm_bcast_callback call for this routine can be found in
//  \ref yac_new_field_interpolation_gen_src)
static void tgt_point_location_bcast_callback(struct communicator * comm,
                                              struct comm_message msg,
                                              void * user_data) {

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

static void tgt_point_location_bcast_callback_dummy(struct communicator * comm,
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
                                    struct interpolation_method ** methods,
                                    char const * weight_file_name) {

   if (points == NULL)
      yac_internal_abort_message("ERROR: no point set defined", __FILE__, __LINE__);

   unsigned num_interpolation_methods;
   
   for (num_interpolation_methods = 0;
        methods[num_interpolation_methods] != NULL;
        num_interpolation_methods++);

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
   interp_src->num_interpolated_points_per_method =
      calloc(num_interpolation_methods,
             sizeof(*(interp_src->num_interpolated_points_per_method)));
   interp_src->collected_global_ids = NULL;
   interp_src->locations =
      malloc(num_pointsets * sizeof(*interp_src->locations));
   interp_src->num_interpolation_methods = num_interpolation_methods;
   for (unsigned i = 0; i < num_pointsets; ++i)
      interp_src->locations[i] = points[0][i]->location;
   if (weight_file_name != NULL) {
     size_t str_size = strlen(weight_file_name)+1;
     interp_src->weight_file_name = malloc(str_size);
     memcpy(interp_src->weight_file_name, weight_file_name, str_size);
   } else
     interp_src->weight_file_name = NULL;
   interp_src->interp_data->plans = malloc((num_interpolation_methods + 1)*
                                           sizeof(*(interp_src->interp_data->plans)));
   for (unsigned i = 0; i < num_interpolation_methods+1; ++i)
      interp_src->interp_data->plans[i] = NULL;

   unsigned comm_size;

   comm_size = yac_get_comm_size(interp_src->interp_data->comm);

   unsigned num_open_target_requests = 0;
   for (unsigned i = 0; i < comm_size; ++i)
      if (yac_source_process_has_overlap_with(interp_src->search, i))
         num_open_target_requests++;

   struct temp_point_search_data * search_data;
   search_data = malloc(1 * sizeof(*search_data));
   search_data->methods = methods;
   search_data->interp_src = interp_src;
   search_data->num_interpolation_methods = num_interpolation_methods;
   search_data->num_interpolated_points_per_method =
      interp_src->num_interpolated_points_per_method;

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

   func_recv_callback p_tgt_point_location_bcast_callback;

   if (num_open_target_requests > 0) {

      p_tgt_point_location_bcast_callback =
         tgt_point_location_bcast_callback_dummy;

      for (unsigned i = 0; i < comm_size; ++i)
         if (yac_source_process_has_overlap_with(interp_src->search, i))
            // the matching send can be found in field_interpolation_gen_tgt
            // routine send_interpolation_data
            yac_comm_recv_callback(4, COMM_UINT, i, interp_src->tags.point_data_header_recv,
                                   interp_src->interp_data->comm, search_data,
                                   receive_interpolation_init_header_callback, NULL,
                                   MSG_PRIO_HIGH);
   } else {

      p_tgt_point_location_bcast_callback =
         tgt_point_location_bcast_callback;
   }

   unsigned halo_comm_local_root_rank;
   unsigned local_root_rank =
      yac_get_lowest_local_domain_rank(interp_src->search,
                                       &halo_comm_local_root_rank);

   if (local_root_rank == yac_get_comm_rank(interp_src->interp_data->comm)) {

      struct temp_tgt_point_location_data * temp_data =
         malloc(1 * sizeof(*temp_data));

      temp_data->callback = p_tgt_point_location_bcast_callback;
      temp_data->comm = interp_src->interp_data->halo_comm;
      temp_data->search_data = search_data;

      unsigned target_rank =
         yac_get_lowest_remote_domain_rank(interp_src->search);

      // receive the target point location and broadcast it among all source
      // processes
      yac_comm_recv_callback(1, COMM_INT, target_rank,
                             interp_src->tags.tgt_point_location_recv,
                             interp_src->interp_data->comm, temp_data,
                             tgt_point_location_recv_callback, NULL,
                             MSG_PRIO_HIGH);

   } else {

      // get the target point location
      yac_comm_bcast_callback(NULL, 1, COMM_INT, halo_comm_local_root_rank,
                              interp_src->tags.tgt_point_location_recv,
                              interp_src->interp_data->halo_comm, search_data,
                              p_tgt_point_location_bcast_callback, MSG_PRIO_HIGH);
   }

   for (unsigned i = 0; i < halo_comm_size; ++i)
      if (i != halo_comm_rank) {

         struct temp_halo_search_data * halo_search_data;

         halo_search_data = malloc(1 * sizeof(*halo_search_data));
         halo_search_data->locations = interp_src->locations;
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

   while(yac_comm_wait(interp_src->interp_data->comm,
                       interp_src->tags.tgt_point_location_recv) ||
         yac_comm_wait(interp_src->interp_data->comm,
                       interp_src->tags.point_data_header_recv) ||
         yac_comm_wait(interp_src->interp_data->halo_comm,
                       interp_src->tags.halo_recv) ||
         yac_comm_wait(interp_src->interp_data->halo_comm,
                       interp_src->tags.halo_data_recv));
   yac_enddef_interpolation_method(interp_src->methods);
   interp_src->methods = NULL;

   if (interp_src->weight_file_name != NULL) {

      write_interpolation_to_file(interp_src);

      while (yac_comm_wait(interp_src->interp_data->halo_comm,
                           interp_src->link_data_tags.link_gather_header) ||
             yac_comm_wait(interp_src->interp_data->halo_comm,
                           interp_src->link_data_tags.link_gather) ||
             yac_comm_wait(interp_src->interp_data->halo_comm,
                           interp_src->link_data_tags.min_max) ||
             yac_comm_wait(interp_src->interp_data->halo_comm,
                           interp_src->link_data_tags.link_reorder_header) ||
             yac_comm_wait(interp_src->interp_data->halo_comm,
                           interp_src->link_data_tags.link_reorder));
   }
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

static void
field_interpolation_src_put(struct field_interpolation * interpolation,
                            double **** data, int collection_size) {

   struct field_interpolation_src * interp_src;

   interp_src = (struct field_interpolation_src *)interpolation;

   double * interpolated_data;

   interpolated_data =
    malloc(interp_src->interp_data->total_num_interpolated_points *
           sizeof(*interpolated_data));

   unsigned h, i, j;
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

   double ** send_buffer;

   send_buffer = malloc ( interp_src->interp_data->send_list.num_elements * sizeof(*send_buffer));

   for (i = 0; i < interp_src->interp_data->send_list.num_elements; ++i)
      send_buffer[i] = malloc ( collection_size * interp_src->interp_data->send_list.num_deps_per_element[i] *
                                sizeof(*(send_buffer[i])));

   for (h = 0; h < collection_size; ++h) {

       for (i = 0; i < interp_src->interp_data->num_subdomains; ++i)
           extended_data[i+1] = data[h][i];

       // do pre interpolation communication
       exchange_halo_data(interp_src->interp_data,
                          interp_src->tags.halo_exchange_send,
                          interp_src->tags.halo_exchange_recv,
                          (void***)extended_data,
                          COMM_DBLE);

       // execute interpolation plan
       yac_execute_interpolation_plan_element(interp_src->interp_data->plans,
                                              extended_data, interpolated_data);

       //----------------
       // collect results
       //----------------

       for (i = 0; i < interp_src->interp_data->send_list.num_elements; ++i) {

           if (interp_src->interp_data->send_list.num_deps_per_element[i] == 0)
                   continue;

           unsigned const * send_points;
           unsigned num_points_to_send;

           send_points =
               yac_get_dependencies_of_element(interp_src->interp_data->send_list, i);

           num_points_to_send = interp_src->interp_data->send_list.num_deps_per_element[i];

           for (j = 0; j < num_points_to_send; ++j)
               send_buffer[i][h*num_points_to_send+j] = interpolated_data[send_points[j]];
       }
   }

   //-------------------
   // distribute results
   //-------------------

   for (i = 0; i < interp_src->interp_data->send_list.num_elements; ++i) {

       if (interp_src->interp_data->send_list.num_deps_per_element[i] == 0) {
           free(send_buffer[i]);
           continue;
       }

       unsigned num_points_to_send =
           collection_size * interp_src->interp_data->send_list.num_deps_per_element[i];

       yac_comm_bsend(send_buffer[i], num_points_to_send, COMM_DBLE,
                      interp_src->interp_data->send_ranks[i],
                      interp_src->tags.put, interp_src->interp_data->comm);
       free(send_buffer[i]);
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
                            double *** data, int collection_size) {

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
   free(interp_src->weight_file_name);
   free(interp_src->num_interpolated_points_per_method);
   free(interp_src->locations);
   free(interp_src->collected_global_ids);

   free(interpolation_gen);
}

static void
field_interpolation_src_delete(struct field_interpolation * interpolation) {

   struct field_interpolation_src * interp_src;

   interp_src = (struct field_interpolation_src *)interpolation;

   field_interpolation_data_src_delete(interp_src->interp_data);

   free(interpolation);
}

