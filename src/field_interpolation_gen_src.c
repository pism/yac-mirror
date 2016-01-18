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
#include "interpolation_method_file.h"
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
field_interpolation_gen_src_add_weight_file_name
  (field_interpolation_gen interpolation_gen, char const * weight_file_name);
static void
field_interpolation_gen_src_delete(struct field_interpolation_gen * interpolation_gen);

static struct field_interpolation_gen_vtable field_interpolation_gen_src_vtable = {
                                       field_interpolation_gen_src_enddef,
                                       field_interpolation_gen_src_get_field_interpolation,
                                       field_interpolation_gen_src_add_weight_file_name,
                                       field_interpolation_gen_src_delete};

struct field_interpolation_gen_src_tags {

   unsigned results_send;
   unsigned point_data_recv;
   unsigned point_data_header_recv;
   unsigned halo_data_alltoallv;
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

struct link_data_tags {
  unsigned alltoallv_link_data;
  unsigned allreduce_num_links;
  unsigned allreduce_meta_data;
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

   char ** weight_file_names;
   unsigned weight_file_names_array_size;
   unsigned num_weight_file_names;
   unsigned * num_interpolated_points_per_method;
   int * collected_global_ids;
   enum yac_location * src_locations;
   unsigned num_interpolation_methods;
   enum yac_location tgt_location;

   struct field_interpolation_gen_src_tags tags;
   struct link_data_tags link_data_tags;

   struct field_interpolation_data_src * interp_data;
};

struct field_interpolation_src {

   struct field_interpolation_vtable * vtable;

   struct field_interpolation_src_tags tags;

   struct field_interpolation_data_src * interp_data;
   
};

struct temp_halo_search_data {

   enum yac_location * src_locations; //!< point locations (dimension [point set idx])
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

struct temp_tgt_point_location_data {

  func_recv_callback callback;
  struct communicator * comm;
  struct temp_point_search_data * search_data;
};

struct link {

  int src_index;
  int tgt_index;
  unsigned pointset_index;
  double * weights;
};

struct temp_io_proc_data {

  unsigned io_proc_idx;
  unsigned num_io_procs;
  unsigned num_weights_per_link;
  char * weight_file_name;
  unsigned * num_links_per_io_proc;
  struct link * links;
  double * weights;
  unsigned num_links;
  unsigned num_pointsets;
  struct link_data_tags tags;
};

struct temp_local_link_data {
  struct link_data_tags tags;
  unsigned num_links;
  unsigned num_weights_per_link;
  int * src_indices;
  int * tgt_indices;
  unsigned * pointset_indices;
  double * weights;
  char * weight_file_name;
  enum yac_location * src_locations;
  unsigned num_pointsets;
  enum yac_location tgt_location;
  char const * src_grid_name;
  char const * tgt_grid_name;
};

struct temp_weight_file_data {
  struct temp_local_link_data local_link_data;
};

static void
write_interpolation_to_file(struct field_interpolation_gen_src * interp_src);

static void generate_tag_string(char * buf, char const * tag_base_str,
                                char const * local_comp_name,
                                char const * remote_comp_name,
                                char const * local_domain_name,
                                char const * remote_domain_name,
                                char const * local_field_name,
                                char const * remote_field_name,
                                char const * tag_str) {

   strcpy(buf, tag_base_str);
   strcat(buf, local_comp_name);
   strcat(buf, remote_comp_name);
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
   char const * str_halo_data                  = "halo init data";
   char const * str_halo_exchange              = "halo init data exchange";
   char const * str_point_data                 = "point data";
   char const * str_tgt_point_location_recv    = "tgt point location";

   char const * str_alltoallv_link_data        = "alltoallv link data";
   char const * str_allreduce_num_links        = "allreduce num links";
   char const * str_allreduce_meta_data        = "allreduce meta data";

   struct global_search * search;

   search = interp_src->search;

   struct communicator * search_comm, * halo_comm;

   search_comm = yac_get_communicator(search);
   halo_comm = interp_src->interp_data->halo_comm;

   char const * local_comp_name = yac_get_local_component_name(search);
   char const * remote_comp_name = yac_get_remote_component_name(search);

   char const * local_domain_name = yac_get_local_domain_name(search);
   char const * remote_domain_name = yac_get_remote_domain_name(search);

   char const * remote_field_name;

   remote_field_name = other_field_name;

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_halo_exchange);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(local_comp_name) +
                      strlen(remote_comp_name) +
                      strlen(local_domain_name) +
                      strlen(remote_domain_name) +
                      strlen(local_field_name) +
                      strlen(remote_field_name) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, str_base_str, local_comp_name, remote_comp_name,
                       local_domain_name, remote_domain_name, local_field_name,
                       remote_field_name, str_results);
   interp_src->tags.results_send = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_comp_name, local_comp_name,
                       remote_domain_name, local_domain_name, remote_field_name,
                       local_field_name, str_point_data);
   interp_src->tags.point_data_recv = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_comp_name, local_comp_name,
                       remote_domain_name, local_domain_name, remote_field_name,
                       local_field_name, str_point_data_header);
   interp_src->tags.point_data_header_recv = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_comp_name, local_comp_name,
                       remote_domain_name, local_domain_name, remote_field_name,
                       local_field_name, str_halo_data);
   interp_src->tags.halo_data_alltoallv = yac_get_unique_comm_tag(halo_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_comp_name, local_comp_name,
                       remote_domain_name, local_domain_name, remote_field_name,
                       local_field_name, str_halo_exchange);
   interp_src->tags.halo_exchange_send = yac_get_unique_comm_tag(halo_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_comp_name, local_comp_name,
                       remote_domain_name, local_domain_name, remote_field_name,
                       local_field_name, str_halo_exchange);
   interp_src->tags.halo_exchange_recv = yac_get_unique_comm_tag(halo_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_comp_name, remote_comp_name,
                       local_domain_name, remote_domain_name, local_field_name,
                       remote_field_name, str_tgt_point_location_recv);
   interp_src->tags.tgt_point_location_recv = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_comp_name, remote_comp_name,
                       local_domain_name, remote_domain_name, local_field_name,
                       remote_field_name, str_alltoallv_link_data);
   interp_src->link_data_tags.alltoallv_link_data = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_comp_name, remote_comp_name,
                       local_domain_name, remote_domain_name, local_field_name,
                       remote_field_name, str_allreduce_num_links);
   interp_src->link_data_tags.allreduce_num_links = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_comp_name, remote_comp_name,
                       local_domain_name, remote_domain_name, local_field_name,
                       remote_field_name, str_allreduce_meta_data);
   interp_src->link_data_tags.allreduce_meta_data = yac_get_unique_comm_tag(search_comm, str_buf);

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

   char const * local_comp_name = yac_get_local_component_name(search);
   char const * remote_comp_name = yac_get_remote_component_name(search);

   char const * local_domain_name = yac_get_local_domain_name(search);
   char const * remote_domain_name = yac_get_remote_domain_name(search);

   char const * remote_field_name;

   remote_field_name = other_field_name;

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_halo_exchange);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(local_comp_name) +
                      strlen(remote_comp_name) +
                      strlen(local_domain_name) +
                      strlen(remote_domain_name) +
                      strlen(local_field_name) +
                      strlen(remote_field_name) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, str_base_str, remote_comp_name, local_comp_name,
                       remote_domain_name, local_domain_name, remote_field_name,
                       local_field_name, str_halo_exchange);
   interp_src->tags.halo_exchange_send = yac_get_unique_comm_tag(halo_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_comp_name, local_comp_name,
                       remote_domain_name, local_domain_name, remote_field_name,
                       local_field_name, str_halo_exchange);
   interp_src->tags.halo_exchange_recv = yac_get_unique_comm_tag(halo_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_comp_name, remote_comp_name,
                       local_domain_name, remote_domain_name, local_field_name,
                       remote_field_name, str_point_put_get);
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

   interp_src->tgt_location = tgt_point_location;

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
 * receive the halo requests from other source processes
 *
 * stores these points in interpolation.halo_send_points, which is
 * then used in the halo exchange before the interpolation in a put
 * operation
 *
 * the matching yac_comm_alltoallv_callback can be found in the
 * \ref exchange_halo_requests
 */
static void
alltoallv_interpolation_halo_callback(struct communicator * comm,
                                      struct comm_message msg,
                                      void * user_data) {

  struct temp_halo_search_data * halo_search_data =
    (struct temp_halo_search_data *)user_data;
  struct field_interpolation_gen_src * interp_src =
    halo_search_data->interp_src;
  unsigned num_pointsets = interp_src->interp_data->num_pointsets;

  int * buffer = (int*)(msg.buffer);
  unsigned halo_comm_size = yac_get_comm_size(comm);
  unsigned num_halo_send_messages = 0;

  // compute the number of processes that require data from the local process
  for (unsigned i = 0; i < halo_comm_size; ++i) {

    int * num_points_per_pointset = buffer;
    int num_halo_points = 0;

    for (unsigned j = 0; j < num_pointsets; ++j)
      num_halo_points += num_points_per_pointset[j];

    num_halo_send_messages += (num_halo_points > 0);

    buffer += num_halo_points + num_pointsets;
  }

  unsigned total_num_halo_points = msg.count - halo_comm_size * num_pointsets;
  interp_src->interp_data->halo_send_points =
    malloc(total_num_halo_points *
           sizeof(*(interp_src->interp_data->halo_send_points)));
  interp_src->interp_data->num_halo_send_points_per_msg =
    calloc(num_halo_send_messages,
    sizeof(*(interp_src->interp_data->num_halo_send_points_per_msg)));
  interp_src->interp_data->halo_send_ranks = calloc(num_halo_send_messages,
    sizeof(*(interp_src->interp_data->halo_send_ranks)));
  interp_src->interp_data->num_halo_send_messages = num_halo_send_messages;
  num_halo_send_messages = 0;

  buffer = (int*)(msg.buffer);
  int * global_ids_sort_idx = NULL;
  unsigned global_ids_sort_idx_array_size = 0;
  unsigned * found_flag = NULL;
  unsigned found_flag_array_size = 0;
  unsigned * matching_global_ids_idx = NULL;
  unsigned matching_global_ids_idx_array_size = 0;
  unsigned * local_ids = NULL;
  unsigned local_ids_array_size = 0;
  unsigned halo_send_points_idx = 0;

  for (unsigned i = 0; i < halo_comm_size; ++i) {

    int * num_points_per_pointset = buffer;
    unsigned curr_num_halo_points = 0;

    buffer += num_pointsets;

    for (unsigned j = 0; j < num_pointsets; ++j) {

      if (num_points_per_pointset[j] == 0) continue;

      ENSURE_ARRAY_SIZE(global_ids_sort_idx, global_ids_sort_idx_array_size,
                        num_points_per_pointset[j]);
      ENSURE_ARRAY_SIZE(found_flag, found_flag_array_size,
                        num_points_per_pointset[j]);
      ENSURE_ARRAY_SIZE(matching_global_ids_idx,
                        matching_global_ids_idx_array_size,
                        num_points_per_pointset[j]);
      ENSURE_ARRAY_SIZE(local_ids, local_ids_array_size,
                        num_points_per_pointset[j]);

      for (unsigned k = 0; k < num_points_per_pointset[j]; ++k) {
        global_ids_sort_idx[k] = k;
        found_flag[k] = 0;
      }

      // sort the global ids (required by matching_global_ids_idx)
      yac_quicksort_index(buffer, num_points_per_pointset[j],
                          global_ids_sort_idx);

      for (unsigned k = 0; k < interp_src->interp_data->num_subdomains; ++k) {

        unsigned num_matching_global_ids;

        yac_match_global_ids(halo_search_data->local_domain, k,
                             halo_search_data->src_locations[j],
                             buffer, num_points_per_pointset[j], NULL,
                             matching_global_ids_idx, &num_matching_global_ids,
                             local_ids, 0);

        for (unsigned l = 0; l < num_matching_global_ids; ++l) {

           unsigned point_idx = halo_send_points_idx +
                                global_ids_sort_idx[matching_global_ids_idx[l]];
           found_flag[global_ids_sort_idx[matching_global_ids_idx[l]]] = 1;
           interp_src->interp_data->halo_send_points[point_idx].subdomain_idx = k;
           interp_src->interp_data->halo_send_points[point_idx].local_id = local_ids[l];
           interp_src->interp_data->halo_send_points[point_idx].points_set_idx = j;
        }
      }

      halo_send_points_idx += num_points_per_pointset[j];
      buffer += num_points_per_pointset[j];
      curr_num_halo_points += num_points_per_pointset[j];

      for (unsigned k = 0; k < num_points_per_pointset[j]; ++k)
        if (!found_flag[k])
          yac_internal_abort_message("ERROR: could not find all received global "
                                     "ids in local data "
                                     "(alltoallv_interpolation_halo_callback) (Is "
                                     "halo data defined correctly?)\n", __FILE__,
                                     __LINE__);
    }

    if (curr_num_halo_points > 0) {

      interp_src->interp_data->num_halo_send_points_per_msg[
        num_halo_send_messages] = curr_num_halo_points;
      interp_src->interp_data->halo_send_ranks[num_halo_send_messages] = i;
      num_halo_send_messages++;
    }
  }

  free(local_ids);
  free(matching_global_ids_idx);
  free(found_flag);
  free(global_ids_sort_idx);
  free(halo_search_data);

  // at this point we can start the writing of the weight file if required
   if (interp_src->num_weight_file_names > 0)
      write_interpolation_to_file(interp_src);
}

/**
 * exchanges halo requests with other source processes and set up local halo
 * receive list
 */
static void
exchange_halo_requests(struct field_interpolation_gen_src * interp_src,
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

   int * send_buffer = malloc((total_num_halo_points + halo_comm_size *
                              interp_src->interp_data->num_pointsets) *
                              sizeof(*send_buffer));
   int * curr_send_buffer = send_buffer;
   unsigned halo_recv_point_id = 0;
   unsigned * send_count_per_proc =
      malloc(halo_comm_size * sizeof(*send_count_per_proc));

   // extract, for each source process, from the total number of
   // required points, the ones that can be supplied by the respective
   // source process
   for (i = 0; i < halo_comm_size; ++i) {

      unsigned num_points_to_send = 0;

      int * curr_num_points_to_send_per_point_set = curr_send_buffer;
      curr_send_buffer += interp_src->interp_data->num_pointsets;

      for (j = 0; j < interp_src->interp_data->num_pointsets; ++j) {

         unsigned num_points_to_send_per_point_set = 0;

         for (k = 0; k < data_request[j].num_values; ++k) {

            if (data_request[j].ranks[k] != (int)i) continue;

            curr_send_buffer[num_points_to_send++] =
               data_request[j].global_ids[k];
            num_points_to_send_per_point_set++;

            interp_src->interp_data->halo_recv_points[halo_recv_point_id].position = k;
            interp_src->interp_data->halo_recv_points[halo_recv_point_id].points_set_idx = j;
            halo_recv_point_id++;
         }

         curr_num_points_to_send_per_point_set[j] =
            num_points_to_send_per_point_set;
      }

      curr_send_buffer += num_points_to_send;

      send_count_per_proc[i] = interp_src->interp_data->num_pointsets +
                               num_points_to_send;

      interp_src->interp_data->halo_recv_ranks[
        interp_src->interp_data->num_halo_recv_messages] = i;
      interp_src->interp_data->num_halo_recv_points_per_msg[
        interp_src->interp_data->num_halo_recv_messages] = num_points_to_send;

      interp_src->interp_data->num_halo_recv_messages++;
   }

   struct temp_halo_search_data * halo_search_data =
      malloc(1 * sizeof(*halo_search_data));
   halo_search_data->src_locations = interp_src->src_locations;
   halo_search_data->local_domain = yac_get_local_domain(interp_src->search);
   halo_search_data->interp_src = interp_src;

   // exchange the required halo points
   yac_comm_alltoallv_callback(send_buffer, send_count_per_proc, COMM_INT,
                               interp_src->tags.halo_data_alltoallv,
                               interp_src->interp_data->halo_comm,
                               halo_search_data,
                               alltoallv_interpolation_halo_callback,
                               MSG_PRIO_MIDDLE);

   free(send_count_per_proc);
   free(send_buffer);
   yac_free_interpolation_method_data_request(
      data_request, interp_src->interp_data->num_pointsets);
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
write_links_to_file(struct temp_io_proc_data * temp_data) {

  int ncid, status;

  // create file
  status = nc_open(temp_data->weight_file_name, NC_WRITE | NC_SHARE, &ncid);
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

  unsigned num_links = temp_data->num_links;
  unsigned num_weights_per_link = temp_data->num_weights_per_link;
  struct link * links = temp_data->links;
  int * src_address = malloc(num_links * sizeof(*src_address));
  int * tgt_address = malloc(num_links * sizeof(*tgt_address));
  double * weights =
    malloc(num_links * num_weights_per_link * sizeof(*weights));
  unsigned * num_links_per_pointset = temp_data->num_links_per_io_proc +
                                      temp_data->num_pointsets *
                                      temp_data->io_proc_idx;

  for (unsigned i = 0; i < num_links; i++) {
    src_address[i] = links[i].src_index + 1;
    tgt_address[i] = links[i].tgt_index + 1;
    memcpy(weights + i * num_weights_per_link, links[i].weights,
           num_weights_per_link * sizeof(*weights));
  }

  unsigned file_link_offset = 0, link_offset = 0;

  for (unsigned i = 0; i < temp_data->num_pointsets; ++i) {

    for (unsigned j = 0; j < temp_data->io_proc_idx; ++j)
      file_link_offset +=
        temp_data->num_links_per_io_proc[j * temp_data->num_pointsets + i];

    if (num_links_per_pointset[i] == 0) continue;

    size_t start[2] = {file_link_offset, 0};
    size_t count[2] = {num_links_per_pointset[i], num_weights_per_link};
    status = nc_put_vara_int(ncid, var_src_add_id, start, count,
                             src_address + link_offset);
    if (status != NC_NOERR) handle_error(status);
    status = nc_put_vara_int(ncid, var_dst_add_id, start, count,
                             tgt_address + link_offset);
    if (status != NC_NOERR) handle_error(status);
    status = nc_put_vara_double(ncid, var_weight_id, start, count,
                                weights + link_offset);
    if (status != NC_NOERR) handle_error(status);

    link_offset += num_links_per_pointset[i];

    for (unsigned j = temp_data->io_proc_idx; j < temp_data->num_io_procs; ++j)
      file_link_offset +=
        temp_data->num_links_per_io_proc[j * temp_data->num_pointsets + i];
  }

  // close file
  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);

  free(weights);
  free(tgt_address);
  free(src_address);
  free(temp_data->links);
  free(temp_data->weights);
  free(temp_data->num_links_per_io_proc);
  free(temp_data);
}
#else
static void
write_links_to_file(struct temp_io_proc_data * temp_data) {

  yac_internal_abort_message("ERROR(write_links_to_file): NETCDF not available",
                             __FILE__, __LINE__);
}
#endif // HAVE_C_NETCDF

#ifdef HAVE_C_NETCDF
/**
 * create a link file with basic meta data
 */
static void
create_link_file(char const * file_name, unsigned num_links,
                 unsigned num_weights_per_link,
                 enum yac_location * src_locations,
                 unsigned num_pointsets, unsigned * num_links_per_pointset,
                 enum yac_location tgt_location, char const * src_grid_name,
                 char const * dst_grid_name) {

  int ncid, status;

  // create file
  status = nc_create(file_name, NC_CLOBBER, &ncid);
  if (status != NC_NOERR) handle_error(status);

  int dim_weight_id[4];

  // define dimensions
  status = nc_def_dim(ncid, "num_links", num_links, &dim_weight_id[0]);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_dim(ncid, "num_wgts", num_weights_per_link,
                      &dim_weight_id[1]);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_dim(ncid, "num_src_fields", num_pointsets,
                      &dim_weight_id[2]);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_dim(ncid, "max_loc_str_len", YAC_MAX_LOC_STR_LEN, &dim_weight_id[3]);
  if (status != NC_NOERR) handle_error(status);

  int var_src_add_id, var_dst_add_id, var_weight_id, var_num_links_id,
      src_var_locs_id, tgt_var_loc_id;

  // define variables
  status = nc_def_var(ncid, "src_address", NC_INT, 1, dim_weight_id, &var_src_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "dst_address", NC_INT, 1, dim_weight_id, &var_dst_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "remap_matrix", NC_DOUBLE, 2, dim_weight_id, &var_weight_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "num_links_per_src_field", NC_INT, 1,
                      &dim_weight_id[2], &var_num_links_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "src_locations", NC_CHAR, 2, &dim_weight_id[2],
                      &src_var_locs_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "dst_location", NC_CHAR, 1, &dim_weight_id[3],
                      &tgt_var_loc_id);
  if (status != NC_NOERR) handle_error(status);

  // put attributes
  status = nc_put_att_text(ncid, NC_GLOBAL, "src_grid_name",
                           strlen(src_grid_name), src_grid_name);
  if (status != NC_NOERR) handle_error(status);
  status = nc_put_att_text(ncid, NC_GLOBAL, "dst_grid_name",
                           strlen(dst_grid_name), dst_grid_name);
  if (status != NC_NOERR) handle_error(status);

  // end definition
  status = nc_enddef(ncid);
  if (status != NC_NOERR) handle_error(status);

  // write some basic data

  status = nc_put_var_int(ncid, var_num_links_id, num_links_per_pointset);
  if (status != NC_NOERR) handle_error(status);

  for (unsigned i = 0; i < num_pointsets; ++i) {
    char const * loc_str = yac_loc2str(src_locations[i]);
    size_t str_start[2] = {i, 0};
    size_t str_count[2] = {1, strlen(loc_str)};
    status = nc_put_vara_text(ncid, src_var_locs_id, str_start, str_count,
                              loc_str);
    if (status != NC_NOERR) handle_error(status);
  }

  {
    char const * loc_str = yac_loc2str(tgt_location);
    size_t str_start[1] = {0};
    size_t str_count[1] = {strlen(loc_str)};
    status = nc_put_vara_text(ncid, tgt_var_loc_id, str_start, str_count,
                              loc_str);
  }

  // close file
  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);
}
#else

static void
create_link_file(char const * file_name, unsigned num_links,
                 unsigned num_weights_per_link,
                 enum yac_location * src_locations,
                 unsigned num_pointsets, unsigned * num_links_per_pointset,
                 enum yac_location tgt_location, char const * src_grid_name,
                 char const * dst_grid_name) {

  yac_internal_abort_message("ERROR(create_link_file): NETCDF not available",
                             __FILE__, __LINE__);
}

#endif // HAVE_C_NETCDF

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

static void allreduce_num_links_callback(struct communicator * comm,
                                         struct comm_message msg,
                                         void * user_data) {

  struct temp_io_proc_data * temp_data = (struct temp_io_proc_data *)user_data;

  unsigned buffer_size = temp_data->num_io_procs * temp_data->num_pointsets *
       sizeof(unsigned);
  unsigned * num_links_per_io_proc = malloc(buffer_size);
  memcpy(num_links_per_io_proc, msg.buffer, buffer_size);
  temp_data->num_links_per_io_proc = num_links_per_io_proc;

  // if the links have already been received
  if (temp_data->links != NULL)
    write_links_to_file(temp_data);
}

static int compare_links (const void * a, const void * b) {
  struct link * link_a = (struct link*)a;
  struct link * link_b = (struct link*)b;

  if (link_a->pointset_index != link_b->pointset_index)
    return ( link_a->pointset_index - link_b->pointset_index );
  if (link_a->tgt_index != link_b->tgt_index)
    return ( link_a->tgt_index - link_b->tgt_index );
  else
    return ( link_a->src_index - link_b->src_index );
}

static void alltoallv_link_data_callback(struct communicator * comm,
                                         struct comm_message msg,
                                         void * user_data) {

  struct temp_io_proc_data * temp_data = (struct temp_io_proc_data *)user_data;

  unsigned num_weights_per_link = temp_data->num_weights_per_link;

  unsigned buffer_size_per_link = yac_comm_pack_size(2, COMM_INT, comm) +
                                  yac_comm_pack_size(1, COMM_UINT, comm) +
                                  yac_comm_pack_size(num_weights_per_link,
                                                     COMM_DBLE, comm);
  unsigned num_links = msg.count / buffer_size_per_link;

  temp_data->num_links = num_links;

  if (msg.count % buffer_size_per_link)
    yac_internal_abort_message("ERROR(alltoallv_link_data_callback): "
                               "invalid buffer size", __FILE__, __LINE__);

  struct link * links = malloc(num_links * sizeof(*links));
  double * weights =
    malloc(num_links * num_weights_per_link * sizeof(*weights));

  int position = 0;

  for (unsigned i = 0; i < num_links; ++i) {

    yac_comm_unpack(msg.buffer, msg.count, &position, &(links[i].src_index), 1,
                    COMM_INT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position, &(links[i].tgt_index), 1,
                    COMM_INT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(links[i].pointset_index), 1, COMM_UINT, comm);
    links[i].weights = weights + i * num_weights_per_link;
    yac_comm_unpack(msg.buffer, msg.count, &position, links[i].weights,
                    num_weights_per_link, COMM_DBLE, comm);
  }

  qsort(links, num_links, sizeof(*links), compare_links);

  // remark: the assignment of the following points needs to be done after the
  //         unpacking is completed, otherwise a race condition with
  //         allreduce_num_links_callback might occure
  temp_data->links = links;
  temp_data->weights = weights;

  // if the number of links per io proc is known
  if (temp_data->num_links_per_io_proc != NULL)
    write_links_to_file(temp_data);
}

static void allreduce_weight_file_meta_data_callback(struct communicator * comm,
                                                     struct comm_message msg,
                                                     void * user_data) {

  struct temp_weight_file_data * weight_file_data =
    (struct temp_weight_file_data *)user_data;

  unsigned comm_size = yac_get_comm_size(comm);
  unsigned comm_rank = yac_get_comm_rank(comm);

  unsigned total_num_links = ((unsigned*)msg.buffer)[0];
  unsigned num_weights_per_link = ((unsigned*)msg.buffer)[1];
  unsigned num_pointsets = ((unsigned*)msg.buffer)[2];
  int min_tgt_index = ((int*)msg.buffer)[3];
  int max_tgt_index = ((int*)msg.buffer)[4];
  unsigned * num_links_per_pointset = ((unsigned*)msg.buffer) + 5;

  // if this is root
  if (msg.dst_rank == 0) {
    create_link_file(weight_file_data->local_link_data.weight_file_name,
                     total_num_links, num_weights_per_link,
                     weight_file_data->local_link_data.src_locations,
                     num_pointsets, num_links_per_pointset,
                     weight_file_data->local_link_data.tgt_location,
                     weight_file_data->local_link_data.src_grid_name,
                     weight_file_data->local_link_data.tgt_grid_name);
  }

  // redistribute link data among the io procs

  unsigned io_proc_step = (unsigned)sqrtf((float)comm_size);
  unsigned num_io_procs = (comm_size + io_proc_step - 1) / io_proc_step;
  unsigned is_io_proc = !(comm_rank % io_proc_step);

  unsigned num_link_step = (max_tgt_index - min_tgt_index) / num_io_procs + 1;

  unsigned * num_links_per_io_proc =
    calloc(num_io_procs * num_pointsets, sizeof(*num_links_per_io_proc));
  unsigned * send_buffer_size_per_proc =
    calloc(comm_size, sizeof(*send_buffer_size_per_proc));
  int * positions = malloc(num_io_procs * sizeof(*positions));

  unsigned buffer_size_per_link = yac_comm_pack_size(2, COMM_INT, comm) +
                                  yac_comm_pack_size(1, COMM_UINT, comm) +
                                  yac_comm_pack_size(num_weights_per_link,
                                                     COMM_DBLE, comm);

  for (unsigned i = 0; i < weight_file_data->local_link_data.num_links; ++i)
    ++num_links_per_io_proc[
      num_pointsets * ((weight_file_data->local_link_data.tgt_indices[i]-min_tgt_index)/num_link_step) +
      weight_file_data->local_link_data.pointset_indices[i]];
  for (unsigned i = 0; i < num_io_procs; ++i) {
    send_buffer_size_per_proc[i * io_proc_step] = 0;
    for (unsigned j = 0; j < num_pointsets; ++j)
      send_buffer_size_per_proc[i * io_proc_step] +=
        num_links_per_io_proc[i * num_pointsets + j];
    send_buffer_size_per_proc[i * io_proc_step] *= buffer_size_per_link;
  }

  positions[0] = 0;
  for (unsigned i = 1; i < num_io_procs; ++i)
    positions[i] = positions[i-1] +
                   send_buffer_size_per_proc[(i-1) * io_proc_step];

  unsigned send_buffer_size = weight_file_data->local_link_data.num_links * buffer_size_per_link;
  void * send_buffer = malloc(send_buffer_size);

  for(unsigned i = 0; i < weight_file_data->local_link_data.num_links; ++i) {

    unsigned io_proc_idx =
      (weight_file_data->local_link_data.tgt_indices[i] - min_tgt_index) / num_link_step;

    yac_comm_pack(weight_file_data->local_link_data.src_indices + i, 1, COMM_INT, send_buffer,
                  send_buffer_size, positions + io_proc_idx, comm);
    yac_comm_pack(weight_file_data->local_link_data.tgt_indices + i, 1, COMM_INT, send_buffer,
                  send_buffer_size, positions + io_proc_idx, comm);
    yac_comm_pack(weight_file_data->local_link_data.pointset_indices + i, 1, COMM_UINT, send_buffer,
                  send_buffer_size, positions + io_proc_idx, comm);
    yac_comm_pack(weight_file_data->local_link_data.weights + i * num_weights_per_link,
                  num_weights_per_link, COMM_DBLE, send_buffer,
                  send_buffer_size, positions + io_proc_idx, comm);
  }

  // the following is just to ensure that the packing does not leave any holes
  // in the send buffer (should theoretically never happen)
  char * to_buffer = send_buffer;
  int buffer_start = 0;
  for (unsigned i = 0; i < num_io_procs; ++i) {
    unsigned packed_size = positions[i] - buffer_start;
    char * from_buffer = (char*)send_buffer + buffer_start;
    buffer_start += send_buffer_size_per_proc[i * io_proc_step];
    send_buffer_size_per_proc[i * io_proc_step] = packed_size;
    // should never happen
    if (from_buffer != to_buffer) memmove(to_buffer, from_buffer, packed_size);
    to_buffer += packed_size;
  }

  char * weight_file_name = weight_file_data->local_link_data.weight_file_name;
  struct link_data_tags tags = weight_file_data->local_link_data.tags;
  free(weight_file_data->local_link_data.src_indices);
  free(weight_file_data->local_link_data.tgt_indices);
  free(weight_file_data->local_link_data.pointset_indices);
  free(weight_file_data->local_link_data.weights);
  free(weight_file_data);

  {
    struct temp_io_proc_data * temp_data;

    if (is_io_proc) {
      temp_data = malloc(1 * sizeof(*temp_data));
      temp_data->io_proc_idx = comm_rank / io_proc_step;
      temp_data->num_io_procs = num_io_procs;
      temp_data->num_weights_per_link = num_weights_per_link;
      temp_data->weight_file_name = weight_file_name;
      temp_data->num_links_per_io_proc = NULL;
      temp_data->num_pointsets = num_pointsets;
      temp_data->links = NULL;
      temp_data->weights = NULL;
      temp_data->tags = tags;
    } else {
      temp_data = NULL;
    }

    // gather link data
    yac_comm_alltoallv_callback(send_buffer, send_buffer_size_per_proc,
                                COMM_PACKED, tags.alltoallv_link_data, comm,
                                temp_data,
                                (is_io_proc)?alltoallv_link_data_callback:NULL,
                                MSG_PRIO_MIDDLE);

    // determine number of links per io process
    yac_comm_allreduce_callback(num_links_per_io_proc,
                                num_io_procs * num_pointsets, COMM_UINT,
                                COMM_OP_SUM, tags.allreduce_num_links, comm,
                                temp_data,
                                (is_io_proc)?allreduce_num_links_callback:NULL,
                                MSG_PRIO_MIDDLE);
  }

  free(send_buffer);
  free(positions);
  free(send_buffer_size_per_proc);
  free(num_links_per_io_proc);
}

void weight_file_meta_data_allreduce_op(void * invec, void * inoutvec,
                                        unsigned count,
                                        enum yac_comm_data_type type) {

  if (count < 5)
    yac_internal_abort_message(
      "ERROR(weight_file_meta_data_allreduce_op): count too small",
      __FILE__, __LINE__);

  if (type != COMM_UINT)
    yac_internal_abort_message(
      "ERROR(weight_file_meta_data_allreduce_op): invalid type",
      __FILE__, __LINE__);

  // num links
  unsigned * new_num_links = (unsigned*)inoutvec;
  *new_num_links = ((unsigned*)invec)[0] + ((unsigned*)inoutvec)[0];
  // num_weights_per_link
  if (((unsigned*)invec)[1] != ((unsigned*)inoutvec)[1]) {
    if ((((unsigned*)invec)[1] == 0) || (((unsigned*)inoutvec)[1] == 0))
      ((unsigned*)inoutvec)[1] =
      MAX(((unsigned*)invec)[1], ((unsigned*)inoutvec)[1]);
    else
      yac_internal_abort_message(
        "ERROR(weight_file_meta_data_allreduce_op): "
        "num_weights_per_link do not match", __FILE__, __LINE__);
  }
  // num_pointsets
  if (((unsigned*)invec)[2] != ((unsigned*)inoutvec)[2])
    yac_internal_abort_message(
      "ERROR(weight_file_meta_data_allreduce_op): "
      "num_pointsets do not match", __FILE__, __LINE__);
  unsigned num_pointsets = ((unsigned*)invec)[2];
  // min_tgt_idx
  int * new_min_tgt_index = (int*)inoutvec + 3;
  *new_min_tgt_index = MIN(((int*)invec)[3], ((int*)inoutvec)[3]);
  // max_tgt_idx
  int * new_max_tgt_index = (int*)inoutvec + 4;
  *new_max_tgt_index = MAX(((int*)invec)[4], ((int*)inoutvec)[4]);

  if ((count - 5) != num_pointsets)
    yac_internal_abort_message(
      "ERROR(weight_file_meta_data_allreduce_op): invalid count",
      __FILE__, __LINE__);

  // num links per pointset
  unsigned * new_num_links_per_pointset = (unsigned*)inoutvec + 5;
  for (unsigned i = 0; i < num_pointsets; ++i)
    new_num_links_per_pointset[i] = ((unsigned*)invec)[i+5] +
                                    new_num_links_per_pointset[i];
}

void
handle_interp_stack_link_data(struct field_interpolation_gen_src * interp_src,
                              int *** global_indices,
                              struct temp_weight_file_data * weight_file_data) {

  //----------------------------------------
  // get links from interpolation plan stack
  //----------------------------------------

  unsigned num_targets;
  unsigned * num_links_per_point_set;
  unsigned num_weights_per_link;
  unsigned * num_links_per_tgt;
  int * src_indices;
  unsigned * pointset_indices;
  double * weights;

  yac_get_link_data(interp_src->interp_data->plans, global_indices,
                    interp_src->interp_data->num_pointsets,
                    &num_targets, &num_links_per_point_set,
                    &num_weights_per_link, &num_links_per_tgt, &src_indices,
                    &pointset_indices, &weights);

  //-----------------------
  // gather local link data
  //-----------------------

  unsigned num_links = 0;

  for (unsigned i = 0; i < interp_src->interp_data->num_pointsets; ++i)
    num_links += num_links_per_point_set[i];

  int * tgt_indices = malloc(num_links * sizeof(*tgt_indices));

  for (unsigned num_remaining_links = num_links, tgt_idx = 0, offset = 0;
       num_remaining_links > 0;
       num_remaining_links -= num_links_per_tgt[tgt_idx++]) {

    unsigned tgt_id = interp_src->collected_global_ids[tgt_idx];

    for (unsigned i = 0; i < num_links_per_tgt[tgt_idx]; ++i, ++offset)
      tgt_indices[offset] = tgt_id;
  }

  //--------------------------------------------------------------------------
  // allgather min/max tgt index, max num weights per file and num links,
  // afterwards redistribute link data among io procs
  //--------------------------------------------------------------------------

  weight_file_data->local_link_data.tags =
    interp_src->link_data_tags;
  weight_file_data->local_link_data.num_links =
    num_links;
  weight_file_data->local_link_data.num_weights_per_link =
    num_weights_per_link;
  weight_file_data->local_link_data.src_indices =
    src_indices;
  weight_file_data->local_link_data.tgt_indices =
    tgt_indices;
  weight_file_data->local_link_data.pointset_indices =
    pointset_indices;
  weight_file_data->local_link_data.weights =
    weights;
  weight_file_data->local_link_data.weight_file_name =
    interp_src->weight_file_name;
  weight_file_data->local_link_data.num_pointsets =
    interp_src->interp_data->num_pointsets;
  weight_file_data->local_link_data.src_locations =
    interp_src->src_locations;
  weight_file_data->local_link_data.tgt_location =
    interp_src->tgt_location;
  weight_file_data->local_link_data.src_grid_name =
    yac_get_local_domain_name(interp_src->search);
  weight_file_data->local_link_data.tgt_grid_name =
    yac_get_remote_domain_name(interp_src->search);

  int min_tgt_index = 0;
  int max_tgt_index = 0;
  if (num_links > 0) {
    min_tgt_index = tgt_indices[0];
    max_tgt_index = tgt_indices[0];
    for (unsigned i = 0; i < num_links; ++i) {
      if (tgt_indices[i] < min_tgt_index) min_tgt_index = tgt_indices[i];
      else if (tgt_indices[i] > max_tgt_index) max_tgt_index = tgt_indices[i];
    }
  }

  unsigned * weight_file_meta_data =
    malloc((5 + weight_file_data->local_link_data.num_pointsets) *
           sizeof(*weight_file_meta_data));
  weight_file_meta_data[0] = num_links;
  weight_file_meta_data[1] = num_weights_per_link;
  weight_file_meta_data[2] = weight_file_data->local_link_data.num_pointsets;
  ((int*)weight_file_meta_data)[3] = min_tgt_index;
  ((int*)weight_file_meta_data)[4] = max_tgt_index;
  for (unsigned i = 0; i < weight_file_data->local_link_data.num_pointsets; ++i)
    weight_file_meta_data[5+i] = num_links_per_point_set[i];

  free(num_links_per_point_set);
  free(num_links_per_tgt);

  // reduce meta data
  yac_comm_allreduce_callback(weight_file_meta_data,
                              5 + weight_file_data->local_link_data.num_pointsets,
                              COMM_UINT, weight_file_meta_data_allreduce_op,
                              weight_file_data->local_link_data.tags.allreduce_meta_data,
                              interp_src->interp_data->halo_comm,
                              weight_file_data,
                              allreduce_weight_file_meta_data_callback,
                              MSG_PRIO_MIDDLE);

  free(weight_file_meta_data);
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
           (int*)yac_get_global_ids(local_domain, i, interp_src->src_locations[j]);
  }

  exchange_halo_data(interp_src->interp_data,
                     interp_src->tags.halo_exchange_send,
                     interp_src->tags.halo_exchange_recv,
                     (void***)global_indices, COMM_INT);

  struct temp_weight_file_data * weight_file_data =
    malloc(1 * sizeof(*weight_file_data));

  //-------------------------------------------
  // handle link data from interpolation stack
  //-------------------------------------------

  handle_interp_stack_link_data(interp_src, global_indices, weight_file_data);

  // global indices are not needed anymore
  for (unsigned i = 0; i < interp_src->interp_data->num_pointsets; ++i)
    free(global_indices[0][i]);
  for (unsigned i = 0; i < interp_src->interp_data->num_subdomains + 1; ++i)
    free(global_indices[i]);
  free(global_indices);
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

   // exchange halo requests with other source processes and set up local halo
   // receive list
   exchange_halo_requests(search_data->interp_src, search_data->methods);

   cleanup_search_data(search_data);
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
   interp_src->src_locations =
      malloc(num_pointsets * sizeof(*interp_src->src_locations));
   interp_src->num_interpolation_methods = num_interpolation_methods;
   for (unsigned i = 0; i < num_pointsets; ++i)
      interp_src->src_locations[i] = points[0][i]->location;
   interp_src->weight_file_names = NULL;
   interp_src->weight_file_names_array_size = 0;
   interp_src->num_weight_file_names = 0;
   field_interpolation_gen_src_add_weight_file_name(
     (field_interpolation_gen)interp_src, weight_file_name);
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

   unsigned halo_comm_size;

   halo_comm_size = yac_get_comm_size(interp_src->interp_data->halo_comm);

   interp_src->interp_data->halo_recv_points = NULL;
   interp_src->interp_data->halo_send_points = NULL;
   interp_src->interp_data->num_halo_recv_points_per_msg = calloc(halo_comm_size,
      sizeof(*(interp_src->interp_data->num_halo_recv_points_per_msg)));
   interp_src->interp_data->num_halo_send_points_per_msg = NULL;
   interp_src->interp_data->halo_recv_ranks = calloc(halo_comm_size,
      sizeof(*(interp_src->interp_data->halo_recv_ranks)));
   interp_src->interp_data->halo_send_ranks = NULL;
   interp_src->interp_data->num_halo_recv_messages = 0;
   interp_src->interp_data->num_halo_send_messages = 0;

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
            yac_comm_recv_callback(4, COMM_UINT, i,
                                   interp_src->tags.point_data_header_recv,
                                   interp_src->interp_data->comm, search_data,
                                   receive_interpolation_init_header_callback,
                                   NULL, MSG_PRIO_HIGH);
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

   return (struct field_interpolation_gen*)interp_src;
}

static void
field_interpolation_gen_src_enddef(
   struct field_interpolation_gen * interpolation_gen) {

   struct field_interpolation_gen_src * interp_src;

   interp_src = (struct field_interpolation_gen_src *)interpolation_gen;

   // the order in which the while's and the yac_enddef_interpolation_method
   // is called is significant
   while (yac_comm_wait(interp_src->interp_data->comm,
                       interp_src->tags.point_data_header_recv) ||
          yac_comm_wait(interp_src->interp_data->comm,
                         interp_src->tags.tgt_point_location_recv) ||
          yac_comm_wait(interp_src->interp_data->comm,
                         interp_src->tags.point_data_recv));
   yac_enddef_interpolation_method(interp_src->methods);
   while(yac_comm_wait(interp_src->interp_data->halo_comm,
                       interp_src->tags.halo_data_alltoallv));

   interp_src->methods = NULL;

   if (interp_src->num_weight_file_names > 0) {

      while (yac_comm_wait(interp_src->interp_data->halo_comm,
                           interp_src->link_data_tags.alltoallv_link_data) ||
             yac_comm_wait(interp_src->interp_data->halo_comm,
                           interp_src->link_data_tags.allreduce_num_links) ||
             yac_comm_wait(interp_src->interp_data->halo_comm,
                           interp_src->link_data_tags.allreduce_meta_data));

      // if the weight file is to be stored under multiple file names
      if ((interp_src->num_weight_file_names > 1) &&
          (yac_get_comm_rank(interp_src->interp_data->halo_comm) == 0)) {

        char * command = NULL;
        unsigned command_size = 0;
        unsigned from_size = strlen(interp_src->weight_file_names[0]);

        for (unsigned i = 1; i < interp_src->num_weight_file_names; ++i) {

          unsigned to_size = strlen(interp_src->weight_file_names[1]);
          ENSURE_ARRAY_SIZE(command, command_size, 5 + from_size + to_size);
          sprintf(command, "cp %s %s", interp_src->weight_file_names[0],
                  interp_src->weight_file_names[1]);
          system(command);
        }

        free(command);
      }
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
field_interpolation_gen_src_add_weight_file_name
  (field_interpolation_gen interpolation_gen, char const * weight_file_name) {

  struct field_interpolation_gen_src * interp_src =
    (struct field_interpolation_gen_src *)interpolation_gen;
  
  if (weight_file_name == NULL) return;

  unsigned idx = interp_src->num_weight_file_names;

  interp_src->num_weight_file_names++;

  ENSURE_ARRAY_SIZE(interp_src->weight_file_names,
                    interp_src->weight_file_names_array_size,
                    interp_src->num_weight_file_names);
  size_t str_size = strlen(weight_file_name)+1;
  interp_src->weight_file_names[idx] = malloc(str_size);
  memcpy(interp_src->weight_file_names[idx], weight_file_name, str_size);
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
   for (unsigned i = 0; i < interp_src->num_weight_file_names; ++i)
     free(interp_src->weight_file_names[i]);
   free(interp_src->weight_file_names);
   free(interp_src->num_interpolated_points_per_method);
   free(interp_src->src_locations);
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
