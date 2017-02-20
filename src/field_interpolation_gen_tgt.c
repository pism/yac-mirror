/**
 * @file field_interpolation_gen_tgt.c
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
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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
#ifdef DEBUG
#include <stdio.h>
#endif

#include "field_interpolation_gen.h"
#include "field_interpolation_gen_tgt.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "global_search.h"
#include "points.h"

static void
field_interpolation_gen_tgt_enddef(struct field_interpolation_gen * interpolation_gen);
static struct field_interpolation *
field_interpolation_gen_tgt_get_field_interpolation
  (struct field_interpolation_gen * interpolation_gen,
   char const * local_field_name,
   char const * remote_field_name);
static void 
field_interpolation_gen_tgt_add_weight_file_name
  (field_interpolation_gen interpolation_gen, char const * weight_file_name);
static void
field_interpolation_gen_tgt_delete(struct field_interpolation_gen * interpolation_gen);

static struct field_interpolation_gen_vtable field_interpolation_gen_tgt_vtable = {
                                       field_interpolation_gen_tgt_enddef,
                                       field_interpolation_gen_tgt_get_field_interpolation,
                                       field_interpolation_gen_tgt_add_weight_file_name,
                                       field_interpolation_gen_tgt_delete};

static void
field_interpolation_tgt_put(struct field_interpolation * interpolation,
                            double **** data, int collection_size);
static void
field_interpolation_tgt_get(struct field_interpolation * interpolation,
                            double *** data, int collection_size);
static void
field_interpolation_tgt_delete(struct field_interpolation * interpolation);

static struct field_interpolation_vtable field_interpolation_tgt_vtable = {
                                       field_interpolation_tgt_put,
                                       field_interpolation_tgt_get,
                                       field_interpolation_tgt_delete};

struct field_interpolation_gen_tags {

   unsigned results_recv;
   unsigned point_data_send;
   unsigned point_data_header_send;
   unsigned tgt_point_location_send;
};

struct field_interpolation_tags {

   unsigned get;
};

struct recv_msg {
   struct dep_list list_from; //!< contains for each source process that interpolates
                              //!< points for the local process the positions in the
                              //!< receive buffer of data designated for each local
                              //!< subdomain (dimension [message idx]; element in
                              //!< list_from = domain)
   struct dep_list list_to;   //!< contains for each source process that interpolates
                              //!< points for the local process the positions where to
                              //!< copy the interpolated points in a get operation
                              //!< (dimension [message idx]; element in
                              //!< list_to = domain)
   unsigned rank;             //!< source process ranks for the messages in recv_list
};

struct field_interpolation_data_tgt {

   struct communicator * comm;

   unsigned num_subdomains;

   struct recv_msg * recv_msgs;
   unsigned num_recv_messages;       //!< number of message to receive in a get operation
   unsigned total_recv_buffer_size;

   unsigned reference_counter; //!< number of active references if the data in
                               //!< this field interpolation
};

struct field_interpolation_gen_tgt {

   struct field_interpolation_gen_vtable * vtable;

   struct field_interpolation_gen_tags tags;

   struct field_interpolation_data_tgt * interp_data;

   struct global_search * search;

#ifdef DEBUG
   struct domain * domain;
   enum yac_location point_location;
#endif
};

struct field_interpolation_tgt {

   struct field_interpolation_vtable * vtable;

   struct field_interpolation_tags tags;

   struct field_interpolation_data_tgt * interp_data;
};

struct temp_search_data {

   struct domain * local_domain;
   enum yac_location point_location;
   struct field_interpolation_gen_tgt * interp_tgt;
};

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
generate_field_interpolation_gen_tag(struct field_interpolation_gen_tgt * interp_tgt,
                                     struct global_search * search,
                                     char const * field_config_name,
                                     char const * other_field_config_name) {

   char const * str_base_str                = "field interpolation gen";
   char const * str_results                 = "results";
   char const * str_point_data_header       = "point data header";
   char const * str_point_data              = "point data";
   char const * str_tgt_point_location_send = "tgt point location";

   struct communicator * search_comm;

   search_comm = yac_get_communicator(search);

   char const * local_comp_name = yac_get_local_component_name(search);
   char const * remote_comp_name = yac_get_remote_component_name(search);

   char const * local_domain_name = yac_get_local_domain_name(search);
   char const * remote_domain_name = yac_get_remote_domain_name(search);

   char const * local_field_name;
   char const * remote_field_name;

   local_field_name  = field_config_name;
   remote_field_name = other_field_config_name;

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_base_str);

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
                       local_field_name, str_results);
   interp_tgt->tags.results_recv = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_comp_name, remote_comp_name,
                       local_domain_name, remote_domain_name, local_field_name,
                       remote_field_name, str_point_data);
   interp_tgt->tags.point_data_send = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_comp_name, remote_comp_name,
                       local_domain_name, remote_domain_name, local_field_name,
                       remote_field_name, str_point_data_header);
   interp_tgt->tags.point_data_header_send = yac_get_unique_comm_tag(search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_comp_name, local_comp_name,
                       remote_domain_name, local_domain_name, remote_field_name,
                       local_field_name, str_tgt_point_location_send);
   interp_tgt->tags.tgt_point_location_send = yac_get_unique_comm_tag(search_comm, str_buf);

   free(str_buf);
}

static void
generate_field_interpolation_tag(struct field_interpolation_tgt * interp_tgt,
                                 struct global_search * search,
                                 char const * field_config_name,
                                 char const * other_field_config_name) {

   char const * str_base_str                = "field interpolation";
   char const * str_point_put_get           = "point put get";

   struct communicator * search_comm;

   search_comm = yac_get_communicator(search);

   char const * local_comp_name = yac_get_local_component_name(search);
   char const * remote_comp_name = yac_get_remote_component_name(search);

   char const * local_domain_name = yac_get_local_domain_name(search);
   char const * remote_domain_name = yac_get_remote_domain_name(search);

   char const * local_field_name;
   char const * remote_field_name;

   local_field_name  = field_config_name;
   remote_field_name = other_field_config_name;

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_point_put_get);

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
                       local_field_name, str_point_put_get);
   interp_tgt->tags.get = yac_get_unique_comm_tag(search_comm, str_buf);

   free(str_buf);
}

/**
 * receives from source process the global ids of points which are interpolated by it
 *
 * the matching call to comm_recv_callback can be found in \ref send_interpolation_data
 */
static void
receive_interpolation_results_callback(struct communicator * comm,
                                       struct comm_message msg,
                                       void * user_data) {

   struct temp_search_data * search_data;

   search_data = (struct temp_search_data*)user_data;
                                       
   struct field_interpolation_gen_tgt * interp_tgt;

   interp_tgt = search_data->interp_tgt;

   interp_tgt->interp_data->recv_msgs[
     interp_tgt->interp_data->num_recv_messages].rank = msg.src_rank;

   unsigned * recv_points;
   unsigned * num_recv_points_per_subdomain;
   unsigned * matching_ids_idx;

   recv_points = malloc(msg.count * sizeof(*recv_points));
   num_recv_points_per_subdomain =
     malloc(interp_tgt->interp_data->num_subdomains *
            sizeof(*num_recv_points_per_subdomain));
   matching_ids_idx = malloc(msg.count * sizeof(*matching_ids_idx));

   unsigned i, offset = 0;

   // match the received global ids with the global ids of each
   // local subdomain and generate the receive list
   for (i = 0; i < interp_tgt->interp_data->num_subdomains; ++i) {

      // the global ids ((int*)(msg.buffer)) have to be sorted
      yac_match_global_ids(search_data->local_domain, i, search_data->point_location,
                           (int*)(msg.buffer), msg.count, NULL, matching_ids_idx + offset,
                           num_recv_points_per_subdomain+i, recv_points + offset,0);

      offset += num_recv_points_per_subdomain[i];
   }

   if (offset != msg.count)
      yac_internal_abort_message("ERROR: could not find all received global ids in local "
                                 "data (receive_interpolation_results_callback)\n",
                                 __FILE__, __LINE__);

   yac_set_dependencies(&(interp_tgt->interp_data->recv_msgs[
                          interp_tgt->interp_data->num_recv_messages].list_from),
                        interp_tgt->interp_data->num_subdomains,
                        num_recv_points_per_subdomain,
                        matching_ids_idx);
   unsigned * num_recv_points_per_subdomain_;
   num_recv_points_per_subdomain_ =
    malloc(interp_tgt->interp_data->num_subdomains *
           sizeof(*num_recv_points_per_subdomain_));
   memcpy(num_recv_points_per_subdomain_, num_recv_points_per_subdomain,
          interp_tgt->interp_data->num_subdomains *
          sizeof(*num_recv_points_per_subdomain_));
   yac_set_dependencies(&(interp_tgt->interp_data->recv_msgs[
                           interp_tgt->interp_data->num_recv_messages].list_to),
                        interp_tgt->interp_data->num_subdomains,
                        num_recv_points_per_subdomain_,
                        recv_points);

   interp_tgt->interp_data->num_recv_messages++;

   interp_tgt->interp_data->total_recv_buffer_size += msg.count;

   free(search_data);
}

static void
pack_points_data_cell(void ** buffer, unsigned * buffer_size, unsigned * has_coordinates,
                      unsigned * num_points_to_send, struct global_search * search,
                      enum yac_location point_location, struct points *** points,
                      struct mask *** masks, unsigned points_idx, unsigned rank,
                      struct communicator * comm) {

   unsigned num_subdomains;

   num_subdomains = yac_get_num_subdomains(yac_get_local_domain(search));

   struct dep_list const * search_results;

   search_results = yac_get_matching_local_cell_ids(search, rank);

   unsigned const * matching_local_cell_ids;
   unsigned num_matching_local_cell_ids;

   *num_points_to_send = 0;

   if (search_results != NULL)
      // for all subdomains
      for (unsigned i = 0; i < num_subdomains; ++i)
         *num_points_to_send += search_results->num_deps_per_element[i];

   *has_coordinates = 1;

   for (unsigned i = 0; i < num_subdomains; ++i)
      if (points == NULL || points[i] == NULL || points[i][points_idx] == NULL ||
          points[i][points_idx]->coordinates_x == NULL ||
          points[i][points_idx]->coordinates_x == NULL) {
         *has_coordinates = 0;
         break;
      }

   unsigned max_buffer_size =
      yac_comm_pack_size(*num_points_to_send, COMM_INT, comm) +
      ((*has_coordinates)?
        (yac_comm_pack_size(2 * *num_points_to_send, COMM_DBLE, comm)):(0));
   *buffer = malloc(max_buffer_size);
   *buffer_size = 0;

   if (search_results == NULL) return;

   // for all subdomains
   for (unsigned i = 0; i < num_subdomains; ++i) {

      matching_local_cell_ids = yac_get_dependencies_of_element(*search_results, i);
      num_matching_local_cell_ids = search_results->num_deps_per_element[i];

      int const * subdomain_global_ids;

      subdomain_global_ids = yac_get_global_ids(yac_get_local_domain(search), i, point_location);

      if (subdomain_global_ids == NULL)
         yac_internal_abort_message("ERROR(field_interpolation_gen_tgt):global cell ids "
                                    "are undefined\n", __FILE__, __LINE__);

      struct grid * point_grid = NULL;

      if (*has_coordinates)
         point_grid = yac_get_point_grid(points[i][points_idx]);

      double temp_coord_buffer[2];

      for (unsigned j = 0; j < num_matching_local_cell_ids; ++j) {

         unsigned local_id;
         local_id = matching_local_cell_ids[j];

         if (masks != NULL && masks[i] != NULL && masks[i][points_idx] != NULL &&
             masks[i][points_idx]->mask[local_id] == 1) {

            --*num_points_to_send;
            continue;
         }

         yac_comm_pack((void*)(subdomain_global_ids + local_id), 1, COMM_INT,
                       *buffer, max_buffer_size, (int*)buffer_size, comm);
         if (*has_coordinates) {
            temp_coord_buffer[0] = yac_get_corner_x_coord(point_grid, local_id);
            temp_coord_buffer[1] = yac_get_corner_y_coord(point_grid, local_id);
            yac_comm_pack(temp_coord_buffer, 2, COMM_DBLE, *buffer,
                          max_buffer_size, (int*)buffer_size, comm);
         }
      }
   }
}

static int compare_int(const void * a, const void * b) {

  return ((*(int*)a) > (*(int*)b)) - (*((int*)a) < (*(int*)b));
}

/**
 * packs CORNER or EDGE point data, of points that might be able to be interpolated
 * by the  specified source process (defined by rank), of the local target process
 * into the array point_coords and global_ids
 *
 * this routine is slightly more complex than pack_points_data_cell, because the
 * global_search object only contains information about cells the overlap with the
 * source data, from this we have to derive the respective information for corners
 * or edges
 */
static void
pack_points_data_corner_edge(void ** buffer, unsigned * buffer_size, unsigned * has_coordinates,
                             unsigned * num_points_to_send, struct global_search * search,
                             enum yac_location point_location, struct points *** points,
                             struct mask *** masks, unsigned points_idx, unsigned rank,
                             struct communicator * comm) {

   unsigned num_subdomains;
   struct domain * domain = yac_get_local_domain(search);

   num_subdomains = yac_get_num_subdomains(domain);

   unsigned * local_ids = NULL; // local corner or edge ids
   unsigned local_ids_array_size = 0;

   *num_points_to_send = 0;

   struct dep_list const * search_results;

   search_results = yac_get_matching_local_cell_ids(search, rank);

   if (search_results == NULL) return;

   unsigned const * matching_local_cell_ids;
   unsigned num_matching_local_cell_ids;

   *has_coordinates = 1;

   for (unsigned i = 0; i < num_subdomains; ++i)
      if (points == NULL || points[i] == NULL || points[i][points_idx] == NULL ||
          points[i][points_idx]->coordinates_x == NULL ||
          points[i][points_idx]->coordinates_x == NULL) {
         *has_coordinates = 0;
         break;
      }

   *buffer = NULL;
   *buffer_size = 0;
   unsigned max_buffer_size = 0;

   // for all subdomains
   for (unsigned i = 0; i < num_subdomains; ++i) {

      unsigned num_local_ids = 0;

      matching_local_cell_ids = yac_get_dependencies_of_element(*search_results, i);
      num_matching_local_cell_ids = search_results->num_deps_per_element[i];

      struct grid * grid;

      grid = yac_get_subdomain_grid(*domain, i);

      for (unsigned j = 0; j < num_matching_local_cell_ids; ++j) {

         unsigned const * curr_local_ids;
         unsigned curr_num_points;

         if (point_location == EDGE) {
            curr_local_ids = yac_get_cell_edge_indices(grid, matching_local_cell_ids[j]);
            curr_num_points = yac_get_num_cell_edges(grid, matching_local_cell_ids[j]);
         } else {
            curr_local_ids = yac_get_cell_corner_indices(grid, matching_local_cell_ids[j]);
            curr_num_points = yac_get_num_cell_corners(grid, matching_local_cell_ids[j]);
         }

         ENSURE_ARRAY_SIZE(local_ids, local_ids_array_size,
                           num_local_ids + curr_num_points);

         memcpy(local_ids + num_local_ids, curr_local_ids,
                curr_num_points * sizeof(*curr_local_ids));

         num_local_ids += curr_num_points;
      }

      // sort local_ids
      yac_mergesort(local_ids, num_local_ids, sizeof(*local_ids), compare_int);

      if (num_local_ids > 0) {

         // remove duplicated points
         yac_remove_duplicates_uint(local_ids, &num_local_ids);

         unsigned const * global_ranks = yac_get_global_ranks(domain, i,
                                                              point_location);
         unsigned num_halo_points =
            yac_get_num_total_halo_points(domain, i, point_location);

         // remove halo points
         if (num_halo_points > 0 && global_ranks != NULL) {

            unsigned j;

            // find first non-halo point
            for(j = 0; j < num_local_ids; ++j)
               if (global_ranks[local_ids[j]] == (unsigned)-1)
                  break;

            if (j < num_local_ids) {

               unsigned curr_pos = 0;

               if (j > 0) local_ids[0] = local_ids[j];

               for (unsigned i = j + 1; i < num_local_ids; ++i)
                  if ((local_ids[curr_pos] != local_ids[i]) &&
                      (global_ranks[local_ids[i]] == (unsigned)-1))
                     local_ids[++curr_pos] = local_ids[i];

               num_local_ids = curr_pos + 1;

            } else {

               num_local_ids = 0;
            }
         }
      }

      max_buffer_size =
        *buffer_size + yac_comm_pack_size(num_local_ids, COMM_INT, comm) +
        ((*has_coordinates)?(yac_comm_pack_size(2 * num_local_ids, COMM_DBLE,
                                               comm)):(0));

      *buffer = realloc(*buffer, max_buffer_size);

      int const * subdomain_global_ids;

      subdomain_global_ids = yac_get_global_ids(domain, i, point_location);

      if (subdomain_global_ids == NULL)
         yac_internal_abort_message("ERROR(field_interpolation_gen_tgt):global corner or edge ids "
                                    "are undefined\n", __FILE__, __LINE__);

      double temp_coord_buffer[2];

      // pack the corners into the buffers
      for (unsigned j = 0; j < num_local_ids; ++j) {

         if (masks != NULL && masks[i] != NULL && masks[i][points_idx] != NULL &&
             masks[i][points_idx]->mask[local_ids[j]] == 1)
            continue;

         yac_comm_pack((void*)(subdomain_global_ids + local_ids[j]), 1, COMM_INT,
                       *buffer, max_buffer_size, (int*)buffer_size, comm);

         if (*has_coordinates) {
            yac_get_point_coordinates(points[i][points_idx], local_ids[j],
                                      temp_coord_buffer);
            yac_comm_pack((void*)temp_coord_buffer, 2, COMM_DBLE, *buffer,
                          max_buffer_size, (int*)buffer_size, comm);
         }

         ++*num_points_to_send;
      }
   }

   free(local_ids);
}

/**
 * packs point data, of points that might be able to be interpolated by the
 * specified source process (defined by rank), of the local target process
 * into the array point_coords and global_ids
 */
static void
pack_point_data(void ** buffer, unsigned * buffer_size, unsigned * has_coordinates,
                unsigned * num_points_to_send, struct global_search * search,
                enum yac_location point_location, struct points *** points,
                struct mask *** masks, unsigned points_idx, unsigned rank,
                struct communicator * comm) {

   switch(point_location) {

      case (CELL):
         pack_points_data_cell(buffer, buffer_size, has_coordinates,
                               num_points_to_send, search, point_location,
                               points, masks, points_idx, rank, comm);
         break;
      case (CORNER):
      case (EDGE):
         pack_points_data_corner_edge(buffer, buffer_size, has_coordinates,
                                      num_points_to_send, search,
                                      point_location, points, masks, points_idx,
                                      rank, comm);
         break;
      default:
         yac_internal_abort_message(
          "ERROR: invalid point location in pack_point_data\n",
          __FILE__, __LINE__);
         break;
   };
}

/**
 * send the data about points that need to be interpolated to the
 * specified source process and sets up a comm_recv_callback for the results
 */
static void
send_interpolation_data(struct field_interpolation_gen_tgt * interp_tgt, unsigned rank,
                        struct global_search * search, struct points *** points,
                        struct mask *** masks, unsigned points_idx,
                        enum yac_field_interpolation_tgt_mask_handling mask_handling) {

   enum yac_location point_location = points[0][points_idx]->location;

   void * buffer;
   unsigned buffer_size;
   unsigned num_points_to_send;

   if (mask_handling != TGT_NO_INTERP)
      masks = NULL;

   unsigned has_coordinates;

   // generate list of cells/points might be interpolated by the other process
   pack_point_data(&buffer, &buffer_size, &has_coordinates,
                   &num_points_to_send, search, point_location, points, masks,
                   points_idx, rank, interp_tgt->interp_data->comm);

   struct temp_search_data * search_data;

   search_data = malloc(1 * sizeof(*search_data));

   search_data->local_domain = yac_get_local_domain(search);
   search_data->point_location = point_location;
   search_data->interp_tgt = interp_tgt;

   // set up receive for results
   // the matching send can be found in the field_interpolation_gen_src routine
   // return_interpolation_points
   yac_comm_recv_callback(num_points_to_send, COMM_INT, rank,
                          interp_tgt->tags.results_recv,
                          interp_tgt->interp_data->comm, search_data,
                          receive_interpolation_results_callback, NULL,
                          MSG_PRIO_HIGH);

   unsigned header[4];

   header[0] = num_points_to_send;
   header[1] = point_location;
   header[2] = has_coordinates;
   header[3] = buffer_size;

   // send header (buffer size, point_location)
   // the matching receive can be found in the field_interpolation_gen_src constructor
   // (new_field_interpolation_gen_src)
   yac_comm_bsend(header, 4, COMM_UINT, rank, interp_tgt->tags.point_data_header_send,
                  interp_tgt->interp_data->comm);

   // send point data
   if (num_points_to_send > 0)
      // send packed data
      yac_comm_bsend(buffer, buffer_size, COMM_PACKED, rank,
                     interp_tgt->tags.point_data_send,
                     interp_tgt->interp_data->comm);

   free(buffer);
}

#ifdef DEBUG
void print_non_overlapping_cells(struct field_interpolation_gen_tgt * interp_tgt,
                                 struct global_search * search,
                                 struct domain * domain) {

   unsigned i, j, k;

   unsigned comm_rank, comm_size;

   comm_rank = yac_get_comm_rank(yac_get_communicator(search);
   comm_size = yac_get_comm_size(yac_get_communicator(search);

   int **cell_has_overlap;
   unsigned num_subdomains;

   num_subdomains = yac_get_num_subdomains(domain);
   cell_has_overlap = malloc(num_subdomains * sizeof(*cell_has_overlap));

   unsigned num_missing_cells = 0;

   for (i = 0; i < num_subdomains; ++i) {
      cell_has_overlap[i] = calloc(get_subdomain_data_size(domain, i, CELL),
                                   sizeof(**cell_has_overlap));
      num_missing_cells += get_subdomain_data_size(domain, i, CELL);
   }

   for (i = 0; i < comm_size; ++i) {

      if (i == comm_rank) continue;

      struct dep_list const * overlapping_cells;

      overlapping_cells = yac_get_matching_local_cell_ids(search, i);

      if (overlapping_cells == NULL) continue;

      if (yac_get_total_num_dependencies(*(struct dep_list*)overlapping_cells) == 0)
         continue;

      for (j = 0; j < num_subdomains; ++j) {

         unsigned num_overlapping_cell;
         unsigned const * curr_overlapping_cells;

         num_overlapping_cell = overlapping_cells->num_deps_per_element[j];
         curr_overlapping_cells = yac_get_dependencies_of_element(*overlapping_cells, j);

         for (k = 0; k < num_overlapping_cell; ++k)
            if (cell_has_overlap[j][curr_overlapping_cells[k]] == 0) {
               cell_has_overlap[j][curr_overlapping_cells[k]] = 1;
               num_missing_cells--;
            }
      }
   }
   
   if (num_missing_cells > 0) {

      int local_domain_hash, remote_domain_hash;

      local_domain_hash = hash(yac_get_local_domain_name(search));
      remote_domain_hash = hash(yac_get_remote_domain_name(search));

      fprintf(stderr, "The following %d target cells of target domain \"%s\"(%d) have no"
                      " overlap with the source domain \"%s\"(%d).\n", num_missing_cells,
              yac_get_local_domain_name(search), local_domain_hash,
              yac_get_remote_domain_name(search), remote_domain_hash);
      fprintf(stderr, "rank|tgt domain|src domain|subdomain id|local cell id|"
                      "global cell id\n");

      for (i = 0; i < num_subdomains; ++i) {

         int const * global_cell_ids;
         global_cell_ids = yac_get_global_ids(domain, i, CELL);

         for (j = 0; j < get_subdomain_data_size(domain, i, CELL); ++j) {

            if (!cell_has_overlap[i][j])
               fprintf(stderr, "%4d %10d %10d %12d %13d %14d\n", comm_rank,
                       local_domain_hash, remote_domain_hash, i, j,
                       global_cell_ids[j]);
         }
      }
   }

   for (i = 0; i < num_subdomains; ++i)
      free(cell_has_overlap[i]);
   free(cell_has_overlap);
}
#endif

struct field_interpolation_gen *
yac_new_field_interpolation_gen_tgt_mask(struct points *** points,
                                         struct mask *** masks,
                                         unsigned num_pointsets,
                                         char const * field_config_name,
                                         struct global_search * search,
                                         const char * other_field_config_name,
                                         unsigned points_idx,
                                         enum yac_field_interpolation_tgt_mask_handling mask_handling) {

   if (num_pointsets == 0 || points == NULL)
      yac_internal_abort_message("ERROR: no point set defined\n", __FILE__, __LINE__);

   struct field_interpolation_gen_tgt * interp_tgt;

   interp_tgt = malloc(1 * sizeof(*interp_tgt));
   interp_tgt->interp_data = malloc(1 * sizeof(*(interp_tgt->interp_data)));

   interp_tgt->vtable = &field_interpolation_gen_tgt_vtable;
   interp_tgt->interp_data->num_subdomains =
     yac_get_num_subdomains(yac_get_local_domain(search));
   interp_tgt->interp_data->comm = yac_get_communicator(search);
#ifdef DEBUG
   interp_tgt->domain = yac_get_local_domain(search);
   interp_tgt->point_location = points[0][points_idx]->yac_location;
#endif
   interp_tgt->interp_data->reference_counter = 1;
   interp_tgt->search = search;

   generate_field_interpolation_gen_tag(interp_tgt, search, field_config_name,
                                    other_field_config_name);

   unsigned i, comm_size, comm_rank;

   comm_size = yac_get_comm_size(interp_tgt->interp_data->comm);
   comm_rank = yac_get_comm_rank(interp_tgt->interp_data->comm);

   // if this is the target process with the lowest rank
   if (comm_rank == yac_get_lowest_local_domain_rank(search, NULL)) {

      int tgt_location = points[0][points_idx]->location;

      // send the target location to a source process, which distributes
      // it among the other source processes
      // some source that have no overlap with any target process have no
      // communication partner that could give them this information
      yac_comm_bsend(&tgt_location, 1, COMM_INT,
                     yac_get_lowest_remote_domain_rank(search),
                     interp_tgt->tags.tgt_point_location_send,
                     interp_tgt->interp_data->comm);
   }

   int * has_overlap;
   unsigned num_result_requests;

   has_overlap = malloc(comm_size * sizeof(*has_overlap));
   num_result_requests = 0;

   for (i = 0; i < comm_size; ++i) {
      has_overlap[i] = yac_target_process_has_overlap_with(search, i);
      if (has_overlap[i])
         num_result_requests++;
   }

   interp_tgt->interp_data->recv_msgs =
     malloc(num_result_requests *
            sizeof(*(interp_tgt->interp_data->recv_msgs)));
   interp_tgt->interp_data->num_recv_messages = 0;
   interp_tgt->interp_data->total_recv_buffer_size = 0;

   for (i = 0; i < comm_size; ++i)
      if (has_overlap[i])
         // send points to be interpolated to the source processes
         send_interpolation_data(interp_tgt, i, search, points, masks,
                                 points_idx, mask_handling);

   free(has_overlap);

#ifdef DEBUG
   print_non_overlapping_cells(interp_tgt, search, field->domain);
#endif

   return (struct field_interpolation_gen*)interp_tgt;
}

struct field_interpolation_gen *
yac_new_field_interpolation_gen_tgt(struct points *** points,
                                    unsigned num_pointsets,
                                    char const * field_config_name,
                                    struct global_search * search,
                                    const char * other_field_config_name,
                                    unsigned points_idx) {

   return yac_new_field_interpolation_gen_tgt_mask(points, NULL, num_pointsets,
                                                   field_config_name, search,
                                                   other_field_config_name, points_idx,
                                                   TGT_IGNORE_MASK);
}

#ifdef DEBUG
void print_non_interpolated_points(struct field_interpolation_gen_tgt * interp_tgt) {

   unsigned i, j, k;

   int **point_is_interpolated;
   unsigned num_subdomains;
   struct domain * domain;
   enum yac_location yac_location;

   domain = interp_tgt->domain;
   yac_location = interp_tgt->point_location;
   num_subdomains = yac_get_num_subdomains(domain);
   point_is_interpolated = malloc(num_subdomains * sizeof(*point_is_interpolated));

   unsigned num_missing_points = 0;

   for (i = 0; i < num_subdomains; ++i) {
      point_is_interpolated[i] = calloc(get_subdomain_data_size(domain, i, yac_location),
                                        sizeof(**point_is_interpolated));
      num_missing_points += get_subdomain_data_size(domain, i, yac_location);
   }

   for (i = 0; i < interp_tgt->interp_data->num_recv_messages; ++i) {

      struct dep_list * curr_recv_list_to;

      curr_recv_list_to = &(interp_tgt->interp_data->recv_msgs[i].list_to);

      if (yac_get_total_num_dependencies(*curr_recv_list_to) == 0)
         continue;

      for (j = 0; j < num_subdomains; ++j) {

         unsigned num_interpolated_points;
         unsigned const * curr_interpolated_points;

         num_interpolated_points = curr_recv_list_to->num_deps_per_element[j];
         curr_interpolated_points = yac_get_dependencies_of_element(*curr_recv_list_to, j);

         for (k = 0; k < num_interpolated_points; ++k)
            if (point_is_interpolated[j][curr_interpolated_points[k]] == 0) {
               point_is_interpolated[j][curr_interpolated_points[k]] = 1;
               num_missing_points--;
            }
      }
   }

   unsigned comm_rank;

   comm_rank = yac_get_comm_rank(interp_tgt->interp_data->comm);

   if (num_missing_points > 0) {

      int local_domain_hash;

      local_domain_hash = hash(domain->name);

      fprintf(stderr, "The following %d target points of target domain \"%s\"(%d)"
                      " cannot be interpolated.\n", num_missing_points,
              domain->name, local_domain_hash);
      fprintf(stderr, "rank|tgt domain|subdomain id|local point id|global point id\n");

      for (i = 0; i < num_subdomains; ++i) {

         int const * global_cell_ids;
         global_cell_ids = yac_get_global_ids(domain, i, yac_location);

         for (j = 0; j < get_subdomain_data_size(domain, i, yac_location); ++j) {

            if (!point_is_interpolated[i][j])
               fprintf(stderr, "%4d %10d %12d %14d %15d\n", comm_rank,
                       local_domain_hash, i, j, global_cell_ids[j]);
         }
      }
   }

   for (i = 0; i < num_subdomains; ++i)
      free(point_is_interpolated[i]);
   free(point_is_interpolated);
}
#endif

static struct field_interpolation *
field_interpolation_gen_tgt_get_field_interpolation(
  struct field_interpolation_gen * interpolation_gen,
  char const * local_field_name, char const * remote_field_name) {

  struct field_interpolation_gen_tgt * interp_gen_tgt;
  struct field_interpolation_tgt * interp_tgt;

  interp_gen_tgt = (struct field_interpolation_gen_tgt*)interpolation_gen;
  interp_tgt = malloc(1 * sizeof(*interp_tgt));

  interp_tgt->vtable = &field_interpolation_tgt_vtable;
  interp_tgt->interp_data = interp_gen_tgt->interp_data;
  interp_gen_tgt->interp_data->reference_counter++;

  generate_field_interpolation_tag(interp_tgt, interp_gen_tgt->search,
                                   local_field_name, remote_field_name);

  return (struct field_interpolation *)interp_tgt;
}

static int compare_recv_msgs (const void * a, const void * b) {
  return ( ((struct recv_msg*)b)->rank - ((struct recv_msg*)a)->rank );
}

static void
field_interpolation_gen_tgt_enddef(struct field_interpolation_gen * interpolation_gen) {

   struct field_interpolation_gen_tgt * interp_tgt;

   interp_tgt = (struct field_interpolation_gen_tgt*)interpolation_gen;

   yac_comm_wait(interp_tgt->interp_data->comm,
                 interp_tgt->tags.tgt_point_location_send);
   yac_comm_wait(interp_tgt->interp_data->comm,
                 interp_tgt->tags.results_recv);

   interp_tgt->interp_data->recv_msgs =
    realloc(interp_tgt->interp_data->recv_msgs,
            interp_tgt->interp_data->num_recv_messages *
            sizeof(*(interp_tgt->interp_data->recv_msgs)));

   // reorder receive messages
   unsigned rank = yac_get_comm_rank(interp_tgt->interp_data->comm);
   unsigned size = yac_get_comm_size(interp_tgt->interp_data->comm);
   for (unsigned i = 0; i < interp_tgt->interp_data->num_recv_messages; ++i)
     if (interp_tgt->interp_data->recv_msgs[i].rank <= rank)
        interp_tgt->interp_data->recv_msgs[i].rank += size;
   // the receive order is invers to the send order
   qsort(interp_tgt->interp_data->recv_msgs,
         interp_tgt->interp_data->num_recv_messages,
         sizeof(*(interp_tgt->interp_data->recv_msgs)),
         compare_recv_msgs);
   for (unsigned i = 0; i < interp_tgt->interp_data->num_recv_messages; ++i)
     if (interp_tgt->interp_data->recv_msgs[i].rank >= size)
        interp_tgt->interp_data->recv_msgs[i].rank -= size;

#ifdef DEBUG
   print_non_interpolated_points(interp_tgt);
#endif
}

static void
field_interpolation_tgt_put(struct field_interpolation * interpolation,
                            double **** data, int collection_size) {

   yac_internal_abort_message("ERROR: put operation is not defined for a target field interpolation\n",
                              __FILE__, __LINE__);
}

static void
field_interpolation_tgt_get(struct field_interpolation * interpolation,
                            double *** data, int collection_size) {

   struct field_interpolation_tgt * interp_tgt =
      (struct field_interpolation_tgt*)interpolation;

   unsigned num_requests = interp_tgt->interp_data->num_recv_messages;
   struct comm_request ** requests = malloc(num_requests * sizeof(*requests));


   double * recv_buffer =
      malloc(collection_size * interp_tgt->interp_data->total_recv_buffer_size *
             sizeof(*recv_buffer));

   double * restrict curr_recv_buffer = recv_buffer;
   for (unsigned i = 0; i < interp_tgt->interp_data->num_recv_messages; ++i) {

      //----------------
      // receive results
      //----------------

      unsigned num_points_to_recv =
         collection_size * yac_get_total_num_dependencies(
         interp_tgt->interp_data->recv_msgs[i].list_to);

      if (num_points_to_recv == 0) {
         requests[i] = COMM_REQUEST_NULL;
         continue;
      }

      yac_comm_irecv(curr_recv_buffer, num_points_to_recv, COMM_DBLE,
                     interp_tgt->interp_data->recv_msgs[i].rank,
                     interp_tgt->tags.get, interp_tgt->interp_data->comm,
                     &(requests[i]));

      curr_recv_buffer += num_points_to_recv;
   }

   yac_comm_waitall(num_requests, requests);

   curr_recv_buffer = recv_buffer;
   for (unsigned i = 0; i < interp_tgt->interp_data->num_recv_messages; ++i) {

      //---------------------------
      // copy results to data array
      //---------------------------

      unsigned num_points_to_recv =
         collection_size * yac_get_total_num_dependencies(
         interp_tgt->interp_data->recv_msgs[i].list_to);

      if (num_points_to_recv == 0) continue;

      for (unsigned j = 0; j < interp_tgt->interp_data->num_subdomains; ++j) {

         unsigned const * restrict copy_points_to =
           yac_get_dependencies_of_element(
             interp_tgt->interp_data->recv_msgs[i].list_to, j);
         unsigned const * restrict copy_points_from =
           yac_get_dependencies_of_element(
             interp_tgt->interp_data->recv_msgs[i].list_from, j);
         unsigned num_points_to_copy =
           interp_tgt->interp_data->recv_msgs[i].list_to.num_deps_per_element[j];

         for (unsigned h = 0; h < collection_size; ++h)
            for (unsigned k = 0; k < num_points_to_copy; ++k)
               data[h][j][copy_points_to[k]] =
                  curr_recv_buffer[h*num_points_to_copy+copy_points_from[k]];
      }

      curr_recv_buffer += num_points_to_recv;
   }

   free(recv_buffer);
}

static void 
field_interpolation_gen_tgt_add_weight_file_name
  (field_interpolation_gen interpolation_gen, char const * weight_file_name) {

  yac_internal_abort_message("ERROR: add_weight_file_name is not defined for a "
                             "target field interpolation\n", __FILE__, __LINE__);
}

static void
field_interpolation_data_tgt_delete(struct field_interpolation_data_tgt * data) {

   data->reference_counter--;

   if (!data->reference_counter) {

     unsigned i;

     for (i = 0; i < data->num_recv_messages; ++i) {
        yac_free_dep_list(&(data->recv_msgs[i].list_from));
        yac_free_dep_list(&(data->recv_msgs[i].list_to));
     }
     free(data->recv_msgs);

     free(data);
   }
}

static void
field_interpolation_gen_tgt_delete(struct field_interpolation_gen * interpolation_gen) {

   struct field_interpolation_gen_tgt * interp_tgt;

   interp_tgt = (struct field_interpolation_gen_tgt*)interpolation_gen;

   field_interpolation_data_tgt_delete(interp_tgt->interp_data);

   free(interpolation_gen);
}

static void
field_interpolation_tgt_delete(struct field_interpolation * interpolation) {

   struct field_interpolation_tgt * interp_tgt;

   interp_tgt = (struct field_interpolation_tgt*)interpolation;

   field_interpolation_data_tgt_delete(interp_tgt->interp_data);

   free(interpolation);
}
