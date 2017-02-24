/**
 * @file interpolation_method_nnn.c
 * @brief implementation of the n-Nearest Neighbour interpolation method
 *
 * The Algorithm starts by matching the given target points with the
 * local source cells. The locally found target points are matched with the
 * results on the other source processes (\ref yac_exchange_results).
 * Afterwards the found target points are removed from all lists on all processes
 * except for the process, which the respective target point was assigned to.
 * (see \ref do_search_interpolation_method_nnn and \ref do_search_continue_nnn)
 *
 * The remaining target points that did not match any source cell are distributed
 * among the source processes (\ref yac_exchange_results).
 * (see \ref do_search_continue_nnn and \ref do_search_continue_nnn_2)
 *
 * Once all target points are distributed, each source process tries to find
 * the required number of source points for each target points
 * (\ref nnn_search_local). The algorithm builds a bounding circle around the
 * target points and checks all source cell that overlap with this circle. In case
 * did no contain sufficient source points, it is increased until this is the case.
 * If in the process of checking cells for potential source points the algorithms
 * checks a halo cell, a search request containing the results of the local search
 * is forwarded to the respective process (\ref nnn_search_remote).
 *
 * A process receiving a search request (\ref receive_search_request_callback)
 * might also need to forward the search to another source process. The algorithm
 * ensures that no cyclic forwarding occurs.
 *
 * The answer to a forwarded search request contains the results an the search radius
 * around the target point that was used on the remote source process. If the radius
 * is bigger than the one being used locally, the local search is repeated and
 * another forwarding might occur. If the process that received the answer
 * (\ref recv_results_callback) was also just handling a forwarded search request,
 * its results are returned to origin of the request.
 *
 * In order to avoid race conditions the handling of forwarded search requests and
 * the receiving and evaluation of search request results cannot be done in
 * parallel. However, they can occur in an arbitrary order.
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
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "interpolation_method.h"
#include "interpolation_method_nnn.h"
#include "interpolation_plan.h"
#include "grid_search.h"
#include "global_search.h"
#include "ensure_array_size.h"
#include "utils.h"
#include "geometry.h"
#include "grid.h"

static void
do_search_interpolation_method_nnn(struct interpolation_method ** method,
                                   struct interpolation_plan_element ** plan_stack,
                                   int * global_ids, double * x_coordinates,
                                   double * y_coordinates,
                                   enum yac_location tgt_location,
                                   unsigned num_points,
                                   unsigned * num_interpolated_points,
                                   struct interpolation_method_data_request ** data_request);
static void
enddef_interpolation_method_nnn(struct interpolation_method ** method);
static void
get_source_exchange_data_interpolation_method_nnn(
   struct interpolation_method ** method,
   struct interpolation_method_data_request *** data_request);
static void
delete_interpolation_method_nnn(struct interpolation_method * method);
static struct global_search *
get_global_search(struct interpolation_method * method);
static void
set_finish_callback(struct interpolation_method * method,
                    void (*callback)(void * user_data),
                    void * user_data);

static struct interpolation_method_vtable
   interpolation_method_nnn_vtable = {
      .do_search                = do_search_interpolation_method_nnn,
      .enddef                   = enddef_interpolation_method_nnn,
      .get_source_exchange_data = get_source_exchange_data_interpolation_method_nnn,
      .delete                   = delete_interpolation_method_nnn,
      .get_global_search        = get_global_search,
      .set_finish_callback      = set_finish_callback};


struct interpolation_method_nnn_tags {

   unsigned results_or_search_request_header; //!< tag for messages that contain the header for a search request or for an answer to a search request
   unsigned search_request;           //!< tag for messages that contain the data for a search request
   unsigned results;                  //!< tag for messages that contain the results of a search request
   unsigned finished;                 //!< tag for messages that is send to inform other processes that a process has finished all its local work
   unsigned global_id_exchange_1[2];  //!< tags for the first global id exchange in \ref do_search_interpolation_method_nnn
   unsigned global_id_exchange_2[2];  //!< tags for the second global id exchange in \ref do_search_continue_nnn
   unsigned exchange_results[2];      //!< tags for exchanging which target points are actually interpolated
};

struct interpolation_method_nnn {

   struct interpolation_method_vtable * vtable;
   void (*finish_callback)(void * user_data); //!< callback routine that is called once the interpolation is finished
   void * finish_user_data;                   //!< user data that is passed to finish_callback
   struct global_search * search;             //!< global search object used a the basis for the interpolation
   struct domain * domain;
   struct points *** points;
   struct mask *** masks;
   unsigned num_pointsets;
   unsigned distance_weighted;                //!< flag to switch on and off weighting by distance
   unsigned n;                                //!< number of nearest neighbours per target point
   unsigned points_idx;                       //!< index of the points set of field that is to be used for the interpolation
   struct interpolation_method_data_request ** data_request;
   struct interpolation_method_nnn_tags tags;
   unsigned use_source_mask;
   unsigned finished;
};

enum interp_flag {
  LOCAL = 0,  //!< interpolated on the local process
  NOT = 1,    //!< not assigned to any process yet
  REMOTE = 2, //!< interpolated by a remote process
};

/**
 * contain the information for on source point that was found for a target point
 */
struct tgt_point_results {

   int global_id;   //!< global id of the source point
   double distance; //!< distance between the source and target point in rad

   int is_local;    //!< true if the point is available in the local domain

   union {

      struct {
         unsigned local_id;
         unsigned subdomain_id;
      } local;

      struct {
         int rank;
      } remote;
   } data;          //!< specific information on the source point (depends on
                    //!< whether the point is locally available or not)
};

/**
 * contains all temporary search specific data for one target point
 */
struct tgt_point_search_data {

   int global_id;                 //!< global id of the target point
   enum interp_flag flag;
   struct bounding_circle circle; //!< current bounding circle used to identify
                                  //!< potential source points (the centre of the
                                  //!< bounding circle is the target point)

   struct tgt_point_results * results; //!< the source points found for the target point
   unsigned num_found_points;          //!< number of found source points
   struct {
      unsigned local_id;
      unsigned subdomain_id;
      int global_id;
   } * local_cells; //!< contains all local (including halo) cells that have
                    //!< been and have to be checked for the target point \n
                    //!< the first "num_processed_cells" entries contain
                    //!< cells that have already been processes, these are
                    //!< followed by "num_cells_to_be_processed" cells that
                    //!< still need to be processes
   unsigned local_cells_array_size;    //!< size of the local_cells array (can be bigger
                                       //!< than "num_processed_cells" +
                                       //!< "num_processed_cells")
   unsigned num_processed_cells;       //!< number of cells that have already been
                                       //!< checked for the target point
   unsigned num_cells_to_be_processed; //!< number of cells that still have to be
                                       //!< checked for the target point

   struct {
      double max_distance;
      int rank;
   } * remote_ranks; //!< contains information on processes that need to be
                     //!< checked or already have been checked
   unsigned remote_ranks_array_size;
   unsigned num_remote_ranks;

   int * no_search_forward_ranks; //!< contains rank to which no search is
                                  //!< to be forwarded
   unsigned num_no_search_forward_ranks; //!< number of ranks in no_search_forward_ranks
};

struct search_data {

   struct tgt_point_search_data * tgt_point_data;
   unsigned num_tgt_points;           //!< total number of entries in tgt_point_data
   unsigned num_tgt_points_to_interpolate; //!< number of tgt_point_data entries
                                           //!< that are marked as LOCAL

   unsigned num_open_remote_requests; //!< number for forwarded search requests that
                                      //!< that have not yet been answered

   unsigned orig_rank; //!< if this search_request generated by forwarded search request,
                       //!< this contains the respective rank, otherwise it is -1
   unsigned search_data_reference; //!< if forwarded_search_request == true then this
                                   //!< contains a reference of the original search_data
                                   //!< on the process that forwarded this request
};

struct temp_search_request_data {

  struct intermediate_method_data * data;
  unsigned num_tgt_points;
};

#define RESULTS_MSG_TYPE 0
#define SEARCH_REQUEST_MSG_TYPE 1

//! collection of data that is required through out the nearest neighbourhood search
struct intermediate_method_data {

   struct search_data search_data; //!< search data for the target points that
                                   //!< are assigned to the process

   struct interpolation_method ** method_stack;
   struct interpolation_plan_element ** plan_stack;
   unsigned * num_interpolated_points;
   double * x_coordinates;
   double * y_coordinates;
   int * global_ids;
   enum yac_location tgt_location;
};

static void
generate_tag_string(char * buf,  size_t buffer_size,
                    char const * tag_base_str,
                    char const * source_comp_name,
                    char const * target_comp_name,
                    char const * source_domain_name,
                    char const * target_domain_name,
                    char const * stack_name,
                    unsigned points_idx,
                    unsigned distance_weighted,
                    unsigned n,
                    unsigned use_source_mask,
                    int unique_interpolation_method_id,
                    char const * tag_str) {

   int ret_val;
   ret_val = snprintf(buf, buffer_size, "%s%s%s%s%s%s%d%d%d%d%d%s", tag_base_str,
                      source_comp_name, target_comp_name, source_domain_name,
                      target_domain_name, stack_name, points_idx,
                      distance_weighted, n, use_source_mask,
                      unique_interpolation_method_id, tag_str);

   if (ret_val < 0 || ret_val >= buffer_size)
      yac_internal_abort_message("ERROR(generate_tag_string): truncation", __FILE__, __LINE__);
}

static void
generate_interpolation_method_nnn_tag(struct interpolation_method_nnn * method,
                                      char const * stack_name) {

   char const * str_base_str                         = "interpolation method nnn";
   char const * str_results_or_search_request_header = "results or search request header";
   char const * str_search_request                   = "search request";
   char const * str_results                          = "results";
   char const * str_global_id_exchange_1_a           = "global id exchange 1 a";
   char const * str_global_id_exchange_1_b           = "global id exchange 1 b";
   char const * str_global_id_exchange_2_a           = "global id exchange 2 a";
   char const * str_global_id_exchange_2_b           = "global id exchange 2 b";
   char const * str_exchange_results_a               = "exchange results a";
   char const * str_exchange_results_b               = "exchange results b";
   char const * str_finished                         = "finished";

   struct global_search * search;

   search = get_global_search((struct interpolation_method *)method);

   struct communicator * comm = yac_get_domain_comm(method->domain);

   char const * source_comp_name = yac_get_local_component_name(search);
   char const * target_comp_name = yac_get_remote_component_name(search);

   char const * source_domain_name = yac_get_local_domain_name(search);
   char const * target_domain_name = yac_get_remote_domain_name(search);

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_results_or_search_request_header);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(source_comp_name) + strlen(target_comp_name) +
                      strlen(source_domain_name) + strlen(target_domain_name) +
                      strlen(stack_name) + 10 + 10 + 2 + 10 + 1; // (+ 10) for points_idx
                                                                 // (+ 10) for distance_weighted
                                                                 // (+ 10) for n
                                                                 // (+ 2)  for mask handling
                                                                 // (+ 10) for unique_method_id
                                                                 // (+ 1)  for '\0'

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_results_or_search_request_header);
   method->tags.results_or_search_request_header = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_search_request);
   method->tags.search_request = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_results);
   method->tags.results = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_global_id_exchange_1_a);
   method->tags.global_id_exchange_1[0] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_global_id_exchange_1_b);
   method->tags.global_id_exchange_1[1] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_global_id_exchange_2_a);
   method->tags.global_id_exchange_2[0] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_global_id_exchange_2_b);
   method->tags.global_id_exchange_2[1] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_exchange_results_a);
   method->tags.exchange_results[0] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_exchange_results_b);
   method->tags.exchange_results[1] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_comp_name,
                       target_comp_name,  source_domain_name, target_domain_name,
                       stack_name, method->points_idx, method->distance_weighted,
                       method->n, method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_finished);
   method->tags.finished = yac_get_unique_comm_tag(comm, str_buf);

   free(str_buf);
}

static int
compare_int(const void * a, const void * b) {

  return ((*(int*)a) - (*(int*)b));
}

static void
init_tgt_search_data(struct tgt_point_search_data * data,
                     unsigned num_src_per_tgt, double x_coordinate,
                     double y_coordinate, int global_id) {

   unsigned i;

   data->global_id = global_id;
   data->flag = NOT;
   data->circle.base_point[0] = x_coordinate;
   data->circle.base_point[1] = y_coordinate;
   LLtoXYZ(data->circle.base_point[0], data->circle.base_point[1],
               data->circle.base_vector);
   data->circle.inc_angle = 0;

   data->results = malloc(num_src_per_tgt * sizeof(*(data->results)));
   for (i = 0; i < num_src_per_tgt; ++i) {

      data->results[i].global_id = -1;
      data->results[i].distance = -1;
      data->results[i].is_local = -1;
   }
   data->num_found_points = 0;
   data->local_cells = NULL;
   data->local_cells_array_size = 0;
   data->num_processed_cells = 0;
   data->num_cells_to_be_processed = 0;
   data->remote_ranks = NULL;
   data->remote_ranks_array_size = 0;
   data->num_remote_ranks = 0;
   data->no_search_forward_ranks = NULL;
   data->num_no_search_forward_ranks = 0;
}

static void
unpack_tgt_search_request(void * buffer, unsigned buffer_size,
                          int * position, unsigned num_tgt_points,
                          struct domain * domain, unsigned num_src_per_tgt,
                          struct search_data * search_data,
                          struct communicator * comm) {

   unsigned i, j;

   search_data->num_tgt_points = num_tgt_points;
   search_data->num_tgt_points_to_interpolate = num_tgt_points;
   search_data->num_open_remote_requests = 0;

   search_data->tgt_point_data = malloc(num_tgt_points *
                                        sizeof(*(search_data->tgt_point_data)));

   for (i = 0; i < num_tgt_points; ++i) {

      double x_coordinate, y_coordinate, circle_angle;
      int global_tgt_id;

      // unpack the information about the target point
      yac_comm_unpack(buffer, buffer_size, position, &x_coordinate, 1, COMM_DBLE, comm);
      yac_comm_unpack(buffer, buffer_size, position, &y_coordinate, 1, COMM_DBLE, comm);
      yac_comm_unpack(buffer, buffer_size, position, &circle_angle, 1, COMM_DBLE, comm);
      yac_comm_unpack(buffer, buffer_size, position, &global_tgt_id, 1, COMM_INT, comm);

      // initialise the specific target point information
      init_tgt_search_data(search_data->tgt_point_data+i, num_src_per_tgt, x_coordinate,
                           y_coordinate, global_tgt_id);

      // set the circle angle which is to be used for the nearest neighbour search
      search_data->tgt_point_data[i].circle.inc_angle = circle_angle;

      // unpack the ranks that are excluded from a forwarded search
      yac_comm_unpack(buffer, buffer_size, position,
                      &(search_data->tgt_point_data[i].num_no_search_forward_ranks),
                      1, COMM_UINT, comm);
      search_data->tgt_point_data[i].no_search_forward_ranks = malloc(
         search_data->tgt_point_data[i].num_no_search_forward_ranks *
         sizeof(*(search_data->tgt_point_data[i].no_search_forward_ranks)));
      yac_comm_unpack(buffer, buffer_size, position, 
                      search_data->tgt_point_data[i].no_search_forward_ranks,
                      search_data->tgt_point_data[i].num_no_search_forward_ranks,
                      COMM_INT, comm);

      unsigned num_found_points;

      // unpack the source points that have been found till now
      yac_comm_unpack(buffer, buffer_size, position, &num_found_points, 1, COMM_UINT, comm);
      search_data->tgt_point_data[i].num_found_points = num_found_points;

      if (num_found_points > num_src_per_tgt)
         yac_internal_abort_message("ERROR(unpack_tgt_search_request): num_found_points >"
                                    " num_src_per_tgt\n", __FILE__, __LINE__);

      for (j = 0; j < num_found_points; ++j) {
         search_data->tgt_point_data[i].results[j].is_local = 0;
         yac_comm_unpack(buffer, buffer_size, position,
                         &(search_data->tgt_point_data[i].results[j].distance),
                         1, COMM_DBLE, comm);
         yac_comm_unpack(buffer, buffer_size, position,
                         &(search_data->tgt_point_data[i].results[j].global_id),
                         1, COMM_INT, comm);
         yac_comm_unpack(buffer, buffer_size, position,
                         &(search_data->tgt_point_data[i].results[j].data.remote.rank),
                         1, COMM_INT, comm);
      }
   }

   // unpack an id to the search_data on the origin of the search request
   yac_comm_unpack(buffer, buffer_size, position,
                   &(search_data->search_data_reference),
                   1, COMM_UINT, comm);
}

//! returns the result of a forwarded search request to the origin of the request
static void
send_forward_search_results(struct search_data * search_data,
                            struct interpolation_method_nnn * method,
                            struct communicator * comm) {

   char * buffer = NULL;
   unsigned buffer_array_size = 0;
   unsigned buffer_size = 0;
   int position = 0;

   buffer_size += yac_comm_pack_size(1, COMM_UINT, comm);
   buffer_size += yac_comm_pack_size(1, COMM_UINT, comm);

   ENSURE_ARRAY_SIZE(buffer, buffer_array_size, buffer_size);

   // pack the reference of the search_data on the origin
   yac_comm_pack(&(search_data->search_data_reference), 1, COMM_UINT, buffer, buffer_size,
                 &position, comm);

   // pack the number of points for which the search was conducted
   yac_comm_pack(&(search_data->num_tgt_points), 1, COMM_UINT, buffer,
                 buffer_size, &position, comm);

   unsigned i, j;

   for (i = 0; i < search_data->num_tgt_points; ++i) {

      unsigned num_found_points;
      struct tgt_point_search_data * curr_tgt_point_data;
      unsigned num_remote_ranks;

      num_found_points = search_data->tgt_point_data[i].num_found_points;
      curr_tgt_point_data = search_data->tgt_point_data + i;
      num_remote_ranks = ++(curr_tgt_point_data->num_remote_ranks);
      ENSURE_ARRAY_SIZE(curr_tgt_point_data->remote_ranks,
                        curr_tgt_point_data->remote_ranks_array_size,
                        num_remote_ranks);
      curr_tgt_point_data->remote_ranks[num_remote_ranks-1].rank =
        yac_get_comm_rank(comm);
      curr_tgt_point_data->remote_ranks[num_remote_ranks-1].max_distance =
        curr_tgt_point_data->circle.inc_angle;

      buffer_size += yac_comm_pack_size(1, COMM_INT, comm);
      buffer_size += yac_comm_pack_size(1, COMM_UINT, comm);
      buffer_size += yac_comm_pack_size(1, COMM_DBLE, comm);
      buffer_size += yac_comm_pack_size(2*num_found_points, COMM_INT, comm);
      buffer_size += yac_comm_pack_size(num_found_points, COMM_DBLE, comm);
      buffer_size += yac_comm_pack_size(1, COMM_UINT, comm);
      buffer_size += yac_comm_pack_size(num_remote_ranks, COMM_INT, comm);
      buffer_size += yac_comm_pack_size(num_remote_ranks, COMM_DBLE, comm);

      ENSURE_ARRAY_SIZE(buffer, buffer_array_size, buffer_size);

      int comm_rank = yac_get_comm_rank(comm);

      yac_comm_pack(&(curr_tgt_point_data->global_id), 1, COMM_INT, buffer, buffer_size, &position, comm);
      yac_comm_pack(&(curr_tgt_point_data->num_found_points), 1, COMM_UINT, buffer, buffer_size, &position, comm);
      yac_comm_pack(&(curr_tgt_point_data->circle.inc_angle), 1, COMM_DBLE, buffer, buffer_size, &position, comm);
      for (j = 0; j < curr_tgt_point_data->num_found_points; ++j) {
         yac_comm_pack(&(curr_tgt_point_data->results[j].distance), 1, COMM_DBLE, buffer, buffer_size, &position, comm);
         yac_comm_pack(&(curr_tgt_point_data->results[j].global_id), 1, COMM_INT, buffer, buffer_size, &position, comm);
         if (curr_tgt_point_data->results[j].is_local)
            yac_comm_pack(&comm_rank, 1, COMM_INT, buffer, buffer_size, &position, comm);
         else
            yac_comm_pack(&(curr_tgt_point_data->results[j].data.remote.rank), 1, COMM_INT, buffer, buffer_size, &position, comm);
      }

      yac_comm_pack(&num_remote_ranks, 1, COMM_UINT, buffer, buffer_size, &position, comm);
      for (j = 0; j < num_remote_ranks; ++j) {
         yac_comm_pack(&(curr_tgt_point_data->remote_ranks[j].rank), 1, COMM_INT, buffer,
                       buffer_size, &position, comm);
         yac_comm_pack(&(curr_tgt_point_data->remote_ranks[j].max_distance), 1, COMM_DBLE,
                       buffer, buffer_size, &position, comm);
      }
   }

   // send data
   yac_comm_bsend(buffer, buffer_size, COMM_PACKED, search_data->orig_rank,
                  method->tags.results, comm);

   unsigned header[2] = {RESULTS_MSG_TYPE, buffer_size};
              
   // send header
   yac_comm_bsend(&header, 2, COMM_UINT, search_data->orig_rank,
                  method->tags.results_or_search_request_header, comm);

   free(buffer);
}

static struct tgt_point_search_data *
tgt_point_search_data_new(unsigned num_points,
                          unsigned num_src_per_tgt,
                          double * x_coordinates,
                          double * y_coordinates,
                          int * global_ids) {

   struct tgt_point_search_data * data;

   data = malloc(num_points * sizeof(*data));

   unsigned i;

   for (i = 0; i < num_points; ++i)
      init_tgt_search_data(data+i, num_src_per_tgt, x_coordinates[i], 
                           y_coordinates[i],global_ids[i]);

   return data;
}

static unsigned
get_num_cell_data_points(struct grid * grid, unsigned cell_id,
                         enum yac_location location) {

   switch (location) {

      case (CELL):
         return 1;
      case (EDGE):
         return yac_get_num_cell_edges(grid, cell_id);
      case (CORNER):
         return yac_get_num_cell_corners(grid, cell_id);
      default:
         return 0;
   };
}

static unsigned const *
get_local_point_ids(struct grid * grid, unsigned * cell_id,
                    enum yac_location location) {

   switch (location) {

      case (CELL):
         return cell_id;
      case (EDGE):
         return yac_get_cell_edge_indices(grid, *cell_id);
      case (CORNER):
         return yac_get_cell_corner_indices(grid, *cell_id);
      default:
         return NULL;
   };
}

/**
 * adds a source point to the results for a target point \n
 * the point is only added if the required number of source points per target points
 * is not exceeded \n
 * if there are already enough source points and if there are source points that have a
 * higher distance, the new point will replace the one with the highest distance
 */
static void
add_src_point_to_results(struct tgt_point_results src_point,
                         struct tgt_point_search_data * search_data,
                         unsigned num_src_per_tgt) {

   unsigned i;

   for (i = 0; i < search_data->num_found_points; ++i) {
      // check whether point is already in the list
      if (search_data->results[i].global_id == src_point.global_id) return;
      // check whether there is a source point with a higher distance or a
      // source point with equal distance but higher global_id
      if ((search_data->results[i].distance > src_point.distance) ||
          ((search_data->results[i].distance == src_point.distance) &&
           (search_data->results[i].global_id > src_point.global_id))) break;
   }

   // if there are not yet enough source points or if there is a source point
   // with higher distance
   if (i < num_src_per_tgt) {

      size_t copy_size;

      copy_size = (MIN(num_src_per_tgt-1, search_data->num_found_points) - i) *
                  sizeof(*((*search_data).results));

      if (copy_size > 0)
         memmove(search_data->results+i+1, search_data->results+i, copy_size);

      search_data->results[i] = src_point;
      search_data->num_found_points = MIN(search_data->num_found_points + 1,
                                          num_src_per_tgt);
   }
}

/**
 * adds cells, which are adjacent to the current area that is being checked for a
 * target cell, to list of cells being checked in the next iteration
 */
static void
add_neighbours(struct tgt_point_search_data * search_data,
               struct domain * domain) {

   unsigned i, j, k;
   unsigned num_neigh = 0;
   unsigned num_cells;

   num_cells = search_data->num_cells_to_be_processed + search_data->num_processed_cells;

   // for all cells that have been processed in the last iteration
   for (i = search_data->num_processed_cells; i < num_cells; ++i) {

      struct dep_list cell_neigh_dep_list;
      int const * global_ids;

      // get neighs of current cell
      cell_neigh_dep_list =
         yac_get_cell_neigh_dep_list(
          yac_get_subdomain_grid(*domain, search_data->local_cells[i].subdomain_id));
      global_ids =
        yac_get_global_ids(domain, search_data->local_cells[i].subdomain_id, CELL);

      unsigned const * neighs;
      unsigned num_cell_neigh;
      unsigned num_added_neigh = 0;

      neighs = yac_get_dependencies_of_element(cell_neigh_dep_list,
                                               search_data->local_cells[i].local_id);
      num_cell_neigh = cell_neigh_dep_list.num_deps_per_element[search_data->local_cells[i].local_id];

      // add missing cells
      for (j = 0; j < num_cell_neigh; ++j) {

         for (k = 0; k < num_cells + num_neigh; ++k)
            if (search_data->local_cells[k].global_id == global_ids[neighs[j]])
               break;

         if (k != num_cells + num_neigh) continue;

         ENSURE_ARRAY_SIZE(search_data->local_cells, search_data->local_cells_array_size,
                           num_cells + num_neigh + num_added_neigh + 1);

         search_data->local_cells[num_cells + num_neigh + num_added_neigh].subdomain_id =
            search_data->local_cells[i].subdomain_id;
         search_data->local_cells[num_cells + num_neigh + num_added_neigh].local_id =
            neighs[j];
         search_data->local_cells[num_cells + num_neigh + num_added_neigh].global_id =
            global_ids[neighs[j]];
         num_added_neigh++;
      }

      num_neigh += num_added_neigh;
   }

   search_data->num_processed_cells += search_data->num_cells_to_be_processed;
   search_data->num_cells_to_be_processed = num_neigh;
}

// computes the search distance that is to be used for the iteration of the local search
static double
get_max_search_distance(struct tgt_point_search_data * tgt_point_data,
                        struct grid_cell * cell, struct domain * domain) {

   double max_angle = tgt_point_data->circle.inc_angle;

   unsigned j;

   for (j = 0; j < tgt_point_data->num_found_points; ++j)
      if (tgt_point_data->results[j].distance > max_angle)
         max_angle = tgt_point_data->results[j].distance;

   struct bounding_circle cell_bnd_circle;

   for (j = 0; j < tgt_point_data->num_cells_to_be_processed; ++j) {

      yac_get_grid_cell2(yac_get_subdomain_grid(*domain,
         tgt_point_data->local_cells[j+tgt_point_data->num_processed_cells].subdomain_id),
         tgt_point_data->local_cells[j+tgt_point_data->num_processed_cells].local_id,
         cell, &cell_bnd_circle);

      double curr_angle;

      curr_angle = get_vector_angle(tgt_point_data->circle.base_vector,
                                        cell_bnd_circle.base_vector) +
                   cell_bnd_circle.inc_angle;

      if (curr_angle > max_angle) max_angle = curr_angle;
   }

   for (j = 0; j < tgt_point_data->num_remote_ranks; ++j)
      if (tgt_point_data->remote_ranks[j].max_distance > max_angle)
         max_angle = tgt_point_data->remote_ranks[j].max_distance;

   return max_angle;
}

//! searches in the local data for source points
static void
nnn_search_local(struct search_data * search_data, unsigned points_idx,
                 struct domain * domain, struct points *** points,
                 struct mask *** masks, unsigned num_src_per_tgt,
                 unsigned use_source_mask, struct communicator * comm) {

   unsigned i, j, k, l;
   struct grid_cell cell;

   yac_init_grid_cell(&cell);

   unsigned num_subdomains = yac_get_num_subdomains(domain);

   unsigned * local_cell_ids = NULL;
   unsigned local_cell_ids_array_size = 0;
   unsigned num_cell_ids = 0;

   enum yac_location location = points[0][points_idx]->location;

   int comm_rank = yac_get_comm_rank(yac_get_domain_comm(domain));

   // for all target points
   for (i = 0; i < search_data->num_tgt_points_to_interpolate; ++i) {

      if ((i % 1024) == 0) yac_comm_check(comm);

      struct tgt_point_search_data * curr_tgt_point_data;

      curr_tgt_point_data = search_data->tgt_point_data + i;

      // get the bounding circle of the previous call to
      // nnn_search_local for this target points

      do { // for as long as there are source points that need to be checked

         // compute the search range for the current iteration
         curr_tgt_point_data->circle.inc_angle =
            get_max_search_distance(curr_tgt_point_data, &cell, domain);

         // get cells that overlap with bounding circle but are not yet in
         // the list of cell to be checked

         unsigned num_cells = curr_tgt_point_data->num_processed_cells +
                              curr_tgt_point_data->num_cells_to_be_processed;

         for (j = 0; j < num_subdomains; ++j) {

            struct grid * grid;
            int const * global_ids;

            grid = yac_get_subdomain_grid(*domain, j);
            global_ids = yac_get_global_ids(domain, j, CELL);

            yac_get_matching_grid_cells(grid, curr_tgt_point_data->circle, NULL,
                                        0, &local_cell_ids, &local_cell_ids_array_size,
                                        &num_cell_ids, 0);

            for (k = 0; k < num_cell_ids; ++k) {

               for (l = 0; l < num_cells; ++l)
                  if (global_ids[local_cell_ids[k]] ==
                      curr_tgt_point_data->local_cells[l].global_id)
                     break;

               // if the cell is not already in the list
               if (l == num_cells) {

                  ENSURE_ARRAY_SIZE(curr_tgt_point_data->local_cells,
                                    curr_tgt_point_data->local_cells_array_size,
                                    num_cells+1);

                  curr_tgt_point_data->local_cells[num_cells].local_id = local_cell_ids[k];
                  curr_tgt_point_data->local_cells[num_cells].subdomain_id = j;
                  curr_tgt_point_data->local_cells[num_cells].global_id = global_ids[local_cell_ids[k]];
                  curr_tgt_point_data->num_cells_to_be_processed++;
                  num_cells++;
               }
            }
         }

         // for all cells that need to be checked
         for (j = curr_tgt_point_data->num_processed_cells; j < num_cells; ++j) {

            struct grid * grid;
            unsigned subdomain_id;

            subdomain_id = curr_tgt_point_data->local_cells[j].subdomain_id;
            grid = yac_get_subdomain_grid(*domain, subdomain_id);

            unsigned num_data_points = get_num_cell_data_points(grid,
               curr_tgt_point_data->local_cells[j].local_id, location);

            unsigned const * local_point_idx = get_local_point_ids(grid,
               &(curr_tgt_point_data->local_cells[j].local_id), location);

            int const * global_ids = yac_get_global_ids(domain, subdomain_id,
                                                    location);

            unsigned rank;

            for (k = 0; k < num_data_points; ++k) {

               double lonlat[2], xyz[3];

               yac_get_point_coordinates(points[subdomain_id][points_idx],
                                     local_point_idx[k], lonlat);

               LLtoXYZ(lonlat[0], lonlat[1], xyz);

               struct tgt_point_results src_point;

               src_point.distance = get_vector_angle(xyz, curr_tgt_point_data->circle.base_vector);
               src_point.global_id = global_ids[local_point_idx[k]];

               struct mask * mask;

               if (masks != NULL)
                  mask = masks[subdomain_id][points_idx];
               else
                  mask = NULL;

               // if the point is masked and if we have to ignore masked points
               if (mask != NULL && mask->mask[local_point_idx[k]] && use_source_mask) continue;

               // if current point is a halo point
               if (yac_is_halo_value(domain, subdomain_id, location,
                                 local_point_idx[k], &rank)) {

                  src_point.is_local = 0;
                  src_point.data.remote.rank = rank;
               } else {
                  src_point.is_local = 1;
                  src_point.data.local.local_id = local_point_idx[k];
                  src_point.data.local.subdomain_id = subdomain_id;
               }

               // add distances to results if they "fit"
               add_src_point_to_results(src_point, curr_tgt_point_data, num_src_per_tgt);
            }

            // if current cell is halo cell
            if (yac_is_halo_value(domain, subdomain_id, CELL,
                              curr_tgt_point_data->local_cells[j].local_id, &rank)) {

               // if the point is halo point in one local subdomain and belongs to a
               // cell of another local subdomain, then the cell of the other subdomain
               // will be checked as well, therefore we do not need to consider this
               // point here
               if (rank != comm_rank) {

                  for (l = 0; l < curr_tgt_point_data->num_no_search_forward_ranks; ++l)
                     if (rank == curr_tgt_point_data->no_search_forward_ranks[l])
                        break;

                  if (l != curr_tgt_point_data->num_no_search_forward_ranks)
                     continue;

                  for (l = 0; l < curr_tgt_point_data->num_remote_ranks; ++l)
                     if (rank == curr_tgt_point_data->remote_ranks[l].rank)
                        break;

                  if (l != curr_tgt_point_data->num_remote_ranks)
                     continue;

                  ENSURE_ARRAY_SIZE(curr_tgt_point_data->remote_ranks,
                                    curr_tgt_point_data->remote_ranks_array_size,
                                    curr_tgt_point_data->num_remote_ranks+1);

                  curr_tgt_point_data->num_remote_ranks++;
                  curr_tgt_point_data->remote_ranks[l].rank = rank;
                  curr_tgt_point_data->remote_ranks[l].max_distance = 0;
               }
            }
         }

         // if enough points have been found
         if (curr_tgt_point_data->num_found_points == num_src_per_tgt) {

            curr_tgt_point_data->num_processed_cells +=
               curr_tgt_point_data->num_cells_to_be_processed;
            curr_tgt_point_data->num_cells_to_be_processed = 0;

         } else {

            // add neighbour cells of all cells that have just been processes
            add_neighbours(curr_tgt_point_data, domain);
         }

      } while (curr_tgt_point_data->num_cells_to_be_processed > 0);
   }

   yac_free_grid_cell(&cell);
   free(local_cell_ids);
}

/**
 * pack all information on a target point that is required by a remote
 * process to perform a forwarded search
 */
static void
pack_tgt_search_request(struct tgt_point_search_data * point_data,
                        void ** buffer, int * curr_buffer_size,
                        int * position, struct communicator * comm) {

   unsigned num_no_search_forward_ranks =
     MAX(point_data->num_no_search_forward_ranks, 1) +
     point_data->num_remote_ranks;

   unsigned i;

   char * buffer_;
   int buffer_size;

   buffer_ = (char *)*buffer;

   buffer_size  = yac_comm_pack_size(3, COMM_DBLE, comm);
   buffer_size += yac_comm_pack_size(1, COMM_INT, comm);
   buffer_size += yac_comm_pack_size(1, COMM_UINT, comm);
   buffer_size += yac_comm_pack_size(num_no_search_forward_ranks, COMM_INT, comm);
   buffer_size += yac_comm_pack_size(1, COMM_UINT, comm);
   buffer_size += yac_comm_pack_size(point_data->num_found_points, COMM_DBLE, comm);
   buffer_size += yac_comm_pack_size(point_data->num_found_points, COMM_INT, comm);
   buffer_size += yac_comm_pack_size(point_data->num_found_points, COMM_INT, comm);

   ENSURE_ARRAY_SIZE(buffer_, *curr_buffer_size, *position + buffer_size);

   yac_comm_pack(&(point_data->circle.base_point[0]), 1, COMM_DBLE, buffer_, *curr_buffer_size, position, comm);
   yac_comm_pack(&(point_data->circle.base_point[1]), 1, COMM_DBLE, buffer_, *curr_buffer_size, position, comm);
   yac_comm_pack(&(point_data->circle.inc_angle), 1, COMM_DBLE, buffer_, *curr_buffer_size, position, comm);
   yac_comm_pack(&(point_data->global_id), 1, COMM_INT, buffer_, *curr_buffer_size, position, comm);
   yac_comm_pack(&num_no_search_forward_ranks, 1, COMM_UINT, buffer_, *curr_buffer_size, position, comm);
   if (point_data->num_no_search_forward_ranks == 0) {
     int comm_rank = yac_get_comm_rank(comm);
     yac_comm_pack(&comm_rank, 1, COMM_INT, buffer_, *curr_buffer_size, position, comm);
   } else {
     yac_comm_pack(point_data->no_search_forward_ranks, point_data->num_no_search_forward_ranks, COMM_INT, buffer_, *curr_buffer_size, position, comm);
   }
   for (i = 0; i < point_data->num_remote_ranks; ++i)
     yac_comm_pack(&(point_data->remote_ranks[i].rank), 1, COMM_INT, buffer_, *curr_buffer_size, position, comm);

   int comm_rank = yac_get_comm_rank(comm);

   // pack the current results
   yac_comm_pack(&(point_data->num_found_points), 1, COMM_UINT, buffer_, *curr_buffer_size, position, comm);
   for (i = 0; i < point_data->num_found_points; ++i) {
      yac_comm_pack(&(point_data->results[i].distance), 1, COMM_DBLE, buffer_, *curr_buffer_size, position, comm);
      yac_comm_pack(&(point_data->results[i].global_id), 1, COMM_INT, buffer_, *curr_buffer_size, position, comm);
      if (point_data->results[i].is_local)
         yac_comm_pack(&comm_rank, 1, COMM_INT, buffer_, *curr_buffer_size, position, comm);
      else
         yac_comm_pack(&(point_data->results[i].data.remote.rank), 1, COMM_INT, buffer_, *curr_buffer_size, position, comm);
   }

   *buffer = buffer_;
}

//! unpacks results received from another process that performed a forwarded search
static void
unpack_results(void * buffer, unsigned buffer_size, int * position,
               struct interpolation_method_nnn * method,
               struct search_data * search_data, int remote_rank,
               struct communicator * comm) {

   unsigned i, j, k, l;

   unsigned num_remote_tgt_points; // number of target points for which we
                                   // have received search results

   yac_comm_unpack(buffer, buffer_size, position, &num_remote_tgt_points, 1,
                   COMM_UINT, comm);

   struct tgt_point_results src_point;

   src_point.is_local = 0;

   for (i = 0, j = 0; i < num_remote_tgt_points; ++i) {

      int global_id;
      unsigned num_found_src_points;
      double circle_angle;

      yac_comm_unpack(buffer, buffer_size, position, &global_id, 1, COMM_INT, comm);
      yac_comm_unpack(buffer, buffer_size, position, &num_found_src_points, 1,
                      COMM_UINT, comm);
      yac_comm_unpack(buffer, buffer_size, position, &circle_angle, 1, COMM_DBLE, comm);

      while ((j < search_data->num_tgt_points_to_interpolate) &&
             (search_data->tgt_point_data[j].global_id != global_id)) ++j;

      if (j >= search_data->num_tgt_points_to_interpolate)
         yac_internal_abort_message("ERROR (unpack_results): did not find target point for"
                                    " which results were received\n", __FILE__, __LINE__);

      for (k = 0; k < search_data->tgt_point_data[j].num_remote_ranks; ++k)
         if (search_data->tgt_point_data[j].remote_ranks[k].rank == remote_rank) {
            search_data->tgt_point_data[j].remote_ranks[k].max_distance = circle_angle;
            break;
         }

      for (k = 0; k < num_found_src_points; ++k) {

         yac_comm_unpack(buffer, buffer_size, position, &(src_point.distance), 1,
                         COMM_DBLE, comm);
         yac_comm_unpack(buffer, buffer_size, position, &(src_point.global_id), 1,
                         COMM_INT, comm);
         yac_comm_unpack(buffer, buffer_size, position, &(src_point.data.remote.rank), 1,
                        COMM_INT, comm);

         add_src_point_to_results(src_point, search_data->tgt_point_data+j, method->n);
      }

      unsigned num_remote_ranks;

      yac_comm_unpack(buffer, buffer_size, position, &num_remote_ranks, 1,
                      COMM_UINT, comm);
      for (k = 0; k < num_remote_ranks; ++k) {

         ENSURE_ARRAY_SIZE(search_data->tgt_point_data[j].remote_ranks,
                           search_data->tgt_point_data[j].remote_ranks_array_size,
                           search_data->tgt_point_data[j].num_remote_ranks+1);

         int rank;
         double max_distance;

         yac_comm_unpack(buffer, buffer_size, position, &rank, 1, COMM_INT, comm);
         yac_comm_unpack(buffer, buffer_size, position, &max_distance, 1, COMM_DBLE, comm);

         for (l = 0; l < search_data->tgt_point_data[j].num_remote_ranks; ++l)
            if (search_data->tgt_point_data[j].remote_ranks[l].rank == rank) {
               search_data->tgt_point_data[j].remote_ranks[l].max_distance = max_distance;
               break;
            }

         if (l == search_data->tgt_point_data[j].num_remote_ranks) {

            search_data->tgt_point_data[j].remote_ranks[l].rank = rank;
            search_data->tgt_point_data[j].remote_ranks[l].max_distance = max_distance;
            search_data->tgt_point_data[j].num_remote_ranks++;
         }
      }
   }
}

static void
pack_search_data_reference(struct search_data * search_data,
                           void ** buffer, int * curr_buffer_size,
                           int * position, struct communicator * comm) {

   char * buffer_ = (char*)*buffer;
                                       
   ENSURE_ARRAY_SIZE(buffer_, *curr_buffer_size, *position +
                     yac_comm_pack_size(1, COMM_UINT, comm));

   unsigned search_data_reference = yac_pointer_to_unique_id(search_data);

   yac_comm_pack(&search_data_reference, 1, COMM_UINT, buffer_, *curr_buffer_size,
                 position, comm);

   *buffer = buffer_;
}

/**
  * reorders search_data such that the points specified in the put_to_front
  * array are at the beginning
  */
static void
reorder_points(struct tgt_point_search_data * search_data, int * put_to_front,
               unsigned num_points, unsigned num_points_to_front) {

   unsigned i, j;

   for (i = 0; i < num_points_to_front; ++i) {

      if (!put_to_front[i]) {

         // find a point to replace the current one
         for (j = i + 1;!put_to_front[j];++j);

         int temp_put_to_front;
         struct tgt_point_search_data temp_search_data;

         temp_search_data = search_data[i];
         search_data[i] = search_data[j];
         search_data[j] = temp_search_data;
         temp_put_to_front = put_to_front[i];
         put_to_front[i] = put_to_front[j];
         put_to_front[j] = temp_put_to_front;
      }
   }
}

/**
 * search for result source points that are marked as remote, but are actually
 * available locally
 */
static void
detect_local_points(struct intermediate_method_data * data) {

   struct search_data * search_data;
   struct interpolation_method_nnn * method;

   search_data = &(data->search_data);
   method = (struct interpolation_method_nnn *)(data->method_stack[0]);

   struct domain * domain = method->domain;

   int comm_rank;

   comm_rank = yac_get_comm_rank(yac_get_domain_comm(domain));

   int * global_ids = NULL;
   unsigned global_ids_array_size = 0;
   unsigned num_global_ids = 0;

   unsigned i, j, k;

   // search for remote points that have the same rank as the local process
   for (i = 0; i < data->num_interpolated_points[0]; ++i) {

      for (j = 0; j < search_data->tgt_point_data[i].num_found_points; ++j) {

         if (search_data->tgt_point_data[i].results[j].is_local == 0 &&
             search_data->tgt_point_data[i].results[j].data.remote.rank == comm_rank) {

            ENSURE_ARRAY_SIZE(global_ids, global_ids_array_size, num_global_ids + 1);
            global_ids[num_global_ids++] = search_data->tgt_point_data[i].results[j].global_id;
         }
      }
   }

   // if some points were found
   if (num_global_ids > 0) {

      enum yac_location location = method->points[0][method->points_idx]->location;

      int * matched_global_ids;
      unsigned * local_ids;
      unsigned * subdomain_ids;
      unsigned num_matched_global_ids = 0;
      unsigned curr_num_matched_global_ids = 0;
      unsigned num_subdomains;

      matched_global_ids = malloc(num_global_ids * sizeof(*matched_global_ids));
      local_ids = malloc(num_global_ids * sizeof(*local_ids));
      subdomain_ids = malloc(num_global_ids * sizeof(*subdomain_ids));

      num_subdomains = yac_get_num_subdomains(domain);

      // sort global_ids (required by match_global_ids)
      qsort(global_ids, num_global_ids, sizeof(*global_ids), compare_int);

      // search for the global ids within the local data
      for (i = 0; i < num_subdomains; ++i) {

         yac_match_global_ids(domain, i, location, global_ids, num_global_ids,
                              matched_global_ids + num_matched_global_ids, NULL,
                              &curr_num_matched_global_ids, local_ids +
                              num_matched_global_ids, 0);


         for (j = 0; j < curr_num_matched_global_ids; ++j)
            subdomain_ids[num_matched_global_ids+j] = i;

         num_matched_global_ids += curr_num_matched_global_ids;
      }

      if (num_matched_global_ids != num_global_ids)
         yac_internal_abort_message("ERROR(detect_local_points): is the definition of the global"
                                    " ids correct?", __FILE__, __LINE__);

      // convert the "remote" points to local ones
      for (i = 0; i < data->num_interpolated_points[0]; ++i) {

         for (j = 0; j < search_data->tgt_point_data[i].num_found_points; ++j) {

            if (search_data->tgt_point_data[i].results[j].is_local == 0 &&
                search_data->tgt_point_data[i].results[j].data.remote.rank == comm_rank) {

               for (k = 0; k < num_global_ids; ++k) {

                  if (search_data->tgt_point_data[i].results[j].global_id ==
                      matched_global_ids[k]) {

                     search_data->tgt_point_data[i].results[j].is_local = 1;
                     search_data->tgt_point_data[i].results[j].data.local.local_id = local_ids[k];
                     search_data->tgt_point_data[i].results[j].data.local.subdomain_id = subdomain_ids[k];
                  }
               }
            }
         }
      }

      free(matched_global_ids);
      free(local_ids);
      free(subdomain_ids);
   }

   free(global_ids);
}

/**
 * analyses the results of the search and generates a data_request object, which
 * is required by the field_interpolation in order to be able to provide the
 * remote points needed for the local interpolation
 */
static void
generate_data_request(struct intermediate_method_data * data) {

   struct search_data * search_data;
   struct interpolation_method_nnn * method;
   struct interpolation_method_data_request * data_request;
   unsigned points_idx;
   unsigned num_pointsets;

   search_data = &(data->search_data);
   method = (struct interpolation_method_nnn *)(data->method_stack[0]);
   points_idx = method->points_idx;
   num_pointsets = method->num_pointsets;
   method->data_request[0] = malloc(num_pointsets *
                                    sizeof(*(method->data_request[0])));
   data_request = method->data_request[0];

   unsigned global_ids_array_size = 0;
   unsigned ranks_array_size = 0;
   unsigned num_requested_points = 0;

   unsigned i, j, k;

   for (i = 0; i < num_pointsets; ++i) {
      data_request[i].num_values = 0;
      data_request[i].global_ids = NULL;
      data_request[i].ranks = NULL;
   }

   data_request += points_idx;

   for (i = 0; i < data->num_interpolated_points[0]; ++i) {

      struct tgt_point_search_data * curr_tgt_point_data;

      curr_tgt_point_data = search_data->tgt_point_data + i;

      for (j = 0; j < curr_tgt_point_data->num_found_points; ++j) {

         if (!curr_tgt_point_data->results[j].is_local) {

            ENSURE_ARRAY_SIZE(data_request->global_ids, global_ids_array_size,
                              num_requested_points + 1);
            ENSURE_ARRAY_SIZE(data_request->ranks, ranks_array_size,
                              num_requested_points + 1);

            for (k = 0; k < num_requested_points; ++k)
               if (curr_tgt_point_data->results[j].global_id ==
                   data_request->global_ids[k]) break;

            if (k == num_requested_points) {

               data_request->global_ids[num_requested_points] =
                  curr_tgt_point_data->results[j].global_id;
               data_request->ranks[num_requested_points] =
                  curr_tgt_point_data->results[j].data.remote.rank;
               num_requested_points++;
            }
         }
      }
   }

   data_request->num_values = num_requested_points;
   data_request->global_ids = realloc(data_request->global_ids, num_requested_points *
                                      sizeof(*(data_request->global_ids)));
   data_request->ranks = realloc(data_request->ranks, num_requested_points *
                                 sizeof(*(data_request->ranks)));
}

static void
free_search_data(struct search_data * search_data) {

   if (search_data->num_open_remote_requests != 0)
      yac_internal_abort_message("ERROR (free_search_data): search_data still has open requests",
                                 __FILE__, __LINE__);

   unsigned i;

   for (i = 0; i < search_data->num_tgt_points; ++i) {

      free(search_data->tgt_point_data[i].results);
      free(search_data->tgt_point_data[i].local_cells);
      free(search_data->tgt_point_data[i].remote_ranks);
      free(search_data->tgt_point_data[i].no_search_forward_ranks);
   }

   free(search_data->tgt_point_data);
   free(search_data);
}

static void
free_intermediate_method_data(struct intermediate_method_data * data) {

   // this works because search_data is the first object in data...I know it is
   // a little hack
   free_search_data((struct search_data *)data);
}

/**
 * generates the interpolation plan based on the results \n
 * uses a point-type plan for the interpolation plan
 */
static struct interpolation_plan_element *
generate_interpolation_plan_1nn(struct intermediate_method_data * data) {

   if (*(data->num_interpolated_points) == 0) return NULL;

   unsigned points_idx;
   unsigned num_interpolated_points;
   struct tgt_point_search_data * tgt_results;
   struct interpolation_method_data_request * data_request;
   unsigned num_pointsets;

   points_idx = ((struct interpolation_method_nnn*)(data->method_stack[0]))->points_idx;
   num_interpolated_points = data->num_interpolated_points[0];
   tgt_results = data->search_data.tgt_point_data;
   data_request = ((struct interpolation_method_nnn*)(data->method_stack[0]))->data_request[0];
   num_pointsets = ((struct interpolation_method_nnn*)(data->method_stack[0]))->num_pointsets;

   unsigned * src_indices;
   src_indices = malloc(3  * num_interpolated_points * sizeof(*src_indices));

   for (unsigned i = 0; i < num_interpolated_points; ++i) {

      if (tgt_results[i].results[0].is_local) {

         src_indices[3*i+0] = tgt_results[i].results[0].data.local.subdomain_id+1;
         src_indices[3*i+1] = points_idx;
         src_indices[3*i+2] = tgt_results[i].results[0].data.local.local_id;

      } else {

         unsigned k;
         for (k = 0; k < data_request->num_values; ++k)
            if (data_request->global_ids[k] == tgt_results[i].results[0].global_id)
               break;

         src_indices[3*i+0] = 0;
         src_indices[3*i+1] = points_idx;
         src_indices[3*i+2] = k;
      }
   }

   unsigned * num_remote_points;

   num_remote_points = calloc(num_pointsets, sizeof(*num_remote_points));
   num_remote_points[points_idx] = data_request->num_values;

   // generate a plan to execute the interpolation
   struct interpolation_plan_element * plan = malloc(1 * sizeof(*plan));

   yac_init_interpolation_plan_element_point(plan, num_interpolated_points,
                                             src_indices, num_remote_points,
                                             num_pointsets);

   free(num_remote_points);
   free(src_indices);

   return plan;
}

/**
 * generates the interpolation plan based on the results \n
 * uses a wpointsum as for the interpolation plan
 */
static struct interpolation_plan_element *
generate_interpolation_plan_nnn(struct intermediate_method_data * data) {

   if (*(data->num_interpolated_points) == 0) return NULL;

   unsigned points_idx;
   unsigned distance_weighted;
   unsigned num_src_per_tgt;
   unsigned num_interpolated_points;
   struct tgt_point_search_data * tgt_results;
   struct interpolation_method_data_request * data_request;
   unsigned num_pointsets;

   points_idx = ((struct interpolation_method_nnn*)(data->method_stack[0]))->points_idx;
   distance_weighted = ((struct interpolation_method_nnn*)(data->method_stack[0]))->distance_weighted;
   num_src_per_tgt = ((struct interpolation_method_nnn*)(data->method_stack[0]))->n;
   num_interpolated_points = data->num_interpolated_points[0];
   tgt_results = data->search_data.tgt_point_data;
   data_request = ((struct interpolation_method_nnn*)(data->method_stack[0]))->data_request[0];
   num_pointsets = ((struct interpolation_method_nnn*)(data->method_stack[0]))->num_pointsets;

   unsigned * src_indices;

   src_indices = malloc(3 * num_src_per_tgt * num_interpolated_points *
                        sizeof(*src_indices));

   unsigned i, j, k;
   unsigned * curr_src_indices;

   curr_src_indices = src_indices;

   for (i = 0; i < num_interpolated_points; ++i) {

      for (j = 0; j < tgt_results[i].num_found_points; ++j) {

         if (tgt_results[i].results[j].is_local) {

            curr_src_indices[0] = tgt_results[i].results[j].data.local.subdomain_id+1;
            curr_src_indices[1] = points_idx;
            curr_src_indices[2] = tgt_results[i].results[j].data.local.local_id;

         } else {

            for (k = 0; k < data_request->num_values; ++k)
               if (data_request->global_ids[k] == tgt_results[i].results[j].global_id)
                  break;

            curr_src_indices[0] = 0;
            curr_src_indices[1] = points_idx;
            curr_src_indices[2] = k;
         }

         curr_src_indices += 3;
      }
   }

   double * weights;
   unsigned * num_src_per_tgt_array;
   unsigned * num_remote_points;

   weights = malloc(num_interpolated_points * num_src_per_tgt * sizeof(*weights));
   num_src_per_tgt_array = malloc(num_interpolated_points *
                                  sizeof(*num_src_per_tgt_array));
   num_remote_points = calloc(num_pointsets, sizeof(*num_remote_points));

   if ( distance_weighted ) {

       for (i = 0; i < num_interpolated_points; ++i) {

           if (tgt_results[i].num_found_points > 0) {

               double distance_sum = 0.0;

               for (j = 0; j < tgt_results[i].num_found_points; ++j)
                 distance_sum += 1.0 / tgt_results[i].results[j].distance;

               distance_sum = 1.0 / distance_sum;

               for (j = 0; j < tgt_results[i].num_found_points; ++j) {
                   if ( tgt_results[i].results[j].distance > 0.0 ) {
                       weights[i*num_src_per_tgt+j] =
                           1.0 / tgt_results[i].results[j].distance * distance_sum;
                   } else {
                       // special case: source and target at same location
                       break;
                   }
               }

               // special case: source and target at same location

               if ( j < tgt_results[i].num_found_points ) {

                   for ( int jj = 0; jj < tgt_results[i].num_found_points; ++jj )
                     weights[i*num_src_per_tgt+jj] = 0.0;

                   weights[i*num_src_per_tgt+j] = 1.0;

               }
           }

           for (j = tgt_results[i].num_found_points; j < num_src_per_tgt; ++j)
             weights[i*num_src_per_tgt+j] = 0.0;
       }

   } else {

       // arithmetic average

       for (i = 0; i < num_interpolated_points * num_src_per_tgt; ++i)
         weights[i] = 1.0 / (double)num_src_per_tgt;
   }

   for (i = 0; i < num_interpolated_points; ++i)
      num_src_per_tgt_array[i] = num_src_per_tgt;
   num_remote_points[points_idx] = data_request->num_values;

   // generate a plan to execute the interpolation
   struct interpolation_plan_element * plan;

   plan = malloc(1 * sizeof(*plan));

   yac_init_interpolation_plan_element_wpointsum(plan, num_interpolated_points,
                                                 src_indices, num_src_per_tgt_array, weights,
                                                 num_remote_points, num_pointsets);

   free(num_remote_points);
   free(num_src_per_tgt_array);
   free(src_indices);
   free(weights);

   return plan;
}

/**
 * callback routine the is called once a finish message from another
 * source process is received
 */
static void
finish_barrier_callback(struct communicator * comm,
                        struct comm_message msg, void * user_data) {

   struct intermediate_method_data * data;
   struct interpolation_method_nnn * method;

   data = (struct intermediate_method_data *)user_data;
   method = (struct interpolation_method_nnn *)(data->method_stack[0]);

   method->finished = 1;
   yac_comm_cancel_recv(comm, method->tags.results_or_search_request_header);

   free_intermediate_method_data(data);

   if (method->finish_callback != NULL)
      method->finish_callback(method->finish_user_data);
}

static void
retrieve_tgt_point_data(struct tgt_point_search_data * tgt_point_data,
                        unsigned num_tgt_points, double * x_coordinates,
                        double * y_coordinates, int * global_ids) {

  for (unsigned i = 0; i < num_tgt_points; ++i) {
    global_ids[i] = tgt_point_data[i].global_id;
    x_coordinates[i] = tgt_point_data[i].circle.base_point[0];
    y_coordinates[i] = tgt_point_data[i].circle.base_point[1];
  }
}

/**
 * Marks points from the list of target points (even if they could
 * be interpolated by the local process). This is done because they are going
 * to be interpolated by another source process, which might later
 * request some data from the local process to do the interpolation.
 * @param[in] num_points_to_be_marked number of points that are interpolated
 *                                    by another source process
 * @param[in] global_ids_to_be_marked array with global ids of target points
 *                                    that are to be marked from the local list
 * @param[in,out] data                basic search data
 *                                    (see \ref intermediate_method_data)
 */
static void
mark_tgt_points(unsigned num_points_to_be_marked, int * global_ids_to_be_marked,
                struct intermediate_method_data * data) {

  if (num_points_to_be_marked == 0) return;

  // first sort all global ids that need to be marked
  yac_quicksort_index(global_ids_to_be_marked, num_points_to_be_marked, NULL);

  // for all target points that need to be marked
  for (unsigned i = 0, j = 0; i < num_points_to_be_marked; ++i) {

    // find the matching entry in the local target points
    while ((j < data->search_data.num_tgt_points) &&
           (data->search_data.tgt_point_data[j].global_id <
            global_ids_to_be_marked[i])) ++j;

    // if no matching entry could be found
    if ((j == data->search_data.num_tgt_points) ||
        (data->search_data.tgt_point_data[j].global_id !=
        global_ids_to_be_marked[i]))
      yac_internal_abort_message(
        "ERROR(mark_tgt_points): invalid global target id\n",
        __FILE__, __LINE__);

    // mark the target point
    data->search_data.tgt_point_data[j].flag = REMOTE;
  }
}

static inline int compare_tgt_point_data(const void * a,const void * b) {

   return ((struct tgt_point_search_data*)a)->global_id -
          ((struct tgt_point_search_data*)b)->global_id;
}

static inline int compare_tgt_point_data_flag(const void * a,const void * b) {

   if (((struct tgt_point_search_data*)a)->flag !=
       ((struct tgt_point_search_data*)b)->flag)
      return ((struct tgt_point_search_data*)a)->flag -
             ((struct tgt_point_search_data*)b)->flag;
   else
      return (((struct tgt_point_search_data*)a)->global_id -
              ((struct tgt_point_search_data*)b)->global_id);
}

/**
 * this routine receive all global ids
 * once the search is finished, this routine generates the data_request object for
 * the field_interpolation and the interpolation_plan \n
 * afterwards it informs all other source processes that the nnn search on this
 * process is finished
 * finally it call the next interpolation method on the interpolation method
 * stack for the remaining target points that could not be interpolated
 */
static void
finish_nnn_interpolation_cont(void * user_data, int * global_ids_to_mark,
                              unsigned num_global_ids) {

   struct intermediate_method_data * data =
      (struct intermediate_method_data *)user_data;
   struct interpolation_method_nnn * method =
      (struct interpolation_method_nnn *)(data->method_stack[0]);
   struct communicator * comm = yac_get_domain_comm(method->domain);

   //--------------------------------------------------------------
   // reset all REMOTE flags to NOT
   //--------------------------------------------------------------
   for (unsigned i = 0; i < data->search_data.num_tgt_points; ++i)
      if (data->search_data.tgt_point_data[i].flag == REMOTE)
         data->search_data.tgt_point_data[i].flag = NOT;

   //--------------------------------------------------------------
   // mark all target points that are interpolated by remote
   // source processes
   //--------------------------------------------------------------
   mark_tgt_points(num_global_ids, global_ids_to_mark, data);

   //--------------------------------------------------------------
   // sort tgt_point_data by the global ids and put the ones
   // flagged as LOCAL in front
   //--------------------------------------------------------------
   qsort(data->search_data.tgt_point_data, data->search_data.num_tgt_points,
         sizeof(*data->search_data.tgt_point_data),
         compare_tgt_point_data_flag);

   // count the number of interpolated points
   unsigned num_interpolated_points = 0;
   unsigned num_not_interpolated_points = 0;
   for (unsigned i = 0; i < data->search_data.num_tgt_points; ++i) {
      if (data->search_data.tgt_point_data[i].flag == LOCAL)
         num_interpolated_points++;
      else if (data->search_data.tgt_point_data[i].flag == NOT)
         num_not_interpolated_points++;
   }
   data->search_data.num_tgt_points_to_interpolate = num_interpolated_points;
   *(data->num_interpolated_points) = num_interpolated_points;

   // detect local result points that are marked as remote ones
   detect_local_points(data);

   // collect all remote points required for the interpolation
   generate_data_request(data);

   // generate final results
   if (method->n == 1)
      data->plan_stack[0] = generate_interpolation_plan_1nn(data);
   else
      data->plan_stack[0] = generate_interpolation_plan_nnn(data);
   if (data->plan_stack[0] != NULL) data->plan_stack++;

   // retrieve x_coordinates, y_coordinates and global_ids from tgt_point_data
   retrieve_tgt_point_data(data->search_data.tgt_point_data,
                           num_interpolated_points +
                           num_not_interpolated_points,
                           data->x_coordinates, data->y_coordinates,
                           data->global_ids);

   struct interpolation_method ** method_stack     = data->method_stack+1;
   struct interpolation_plan_element ** plan_stack = data->plan_stack;
   unsigned * p_num_interpolated_points            = data->num_interpolated_points+1;
   double * x_coordinates                          = data->x_coordinates;
   double * y_coordinates                          = data->y_coordinates;
   int * global_ids                                = data->global_ids+*(data->num_interpolated_points);
   enum yac_location tgt_location                  = data->tgt_location;

   x_coordinates += *(data->num_interpolated_points);
   y_coordinates += *(data->num_interpolated_points);

   yac_comm_barrier_callback(method->tags.finished, comm, data,
                             finish_barrier_callback, MSG_PRIO_LOW);

   // call next interpolation method on stack
   if (*method_stack != NULL)
      (*method_stack)->vtable->do_search(
         method_stack, plan_stack, global_ids, x_coordinates, y_coordinates,
         tgt_location, num_not_interpolated_points, p_num_interpolated_points,
         method->data_request+1);
}

/**
 * once the search is finished, this routine exchanges the points that can be
 * interpolated by the local process with the other source processes. This
 * allows then to remove these points from their target point lists, which are
 * then passed to the next interpolation method in the stack.
 */
static void
finish_nnn_interpolation(struct intermediate_method_data * data){

   struct interpolation_method_nnn * method =
      (struct interpolation_method_nnn *)(data->method_stack[0]);
   struct communicator * comm = yac_get_domain_comm(method->domain);

   // search for target points for which the number of found source
   // points is insufficient
   for (unsigned i = 0; i < data->search_data.num_tgt_points_to_interpolate;
        ++i)
      if (data->search_data.tgt_point_data[i].num_found_points < method->n)
         data->search_data.tgt_point_data[i].flag = NOT;

   // get all points that can be interpolated
   unsigned num_interpolated_points = 0;
   for (unsigned i = 0; i < data->search_data.num_tgt_points_to_interpolate;
        ++i)
      if (data->search_data.tgt_point_data[i].flag == LOCAL)
         data->global_ids[num_interpolated_points++] =
            data->search_data.tgt_point_data[i].global_id;
   // get the remaining points
   for (unsigned i = 0, j = num_interpolated_points;
        i < data->search_data.num_tgt_points; ++i)
      if (data->search_data.tgt_point_data[i].flag != LOCAL)
         data->global_ids[j++] =
            data->search_data.tgt_point_data[i].global_id;

   // sort the target point data by global ids
   qsort(data->search_data.tgt_point_data, data->search_data.num_tgt_points,
         sizeof(*data->search_data.tgt_point_data), compare_tgt_point_data);

   // exchange final results with other source processes
   yac_exchange_results((struct interpolation_method*)method,
                        data->global_ids, num_interpolated_points,
                        data->search_data.num_tgt_points,
                        method->tags.exchange_results,
                        comm, finish_nnn_interpolation_cont, data);
}

static void
recv_results_or_search_request_callback(struct communicator * comm,
                                        struct comm_message msg,
                                        void * user_data);

static void
set_up_recv_results_or_search_request_callback(
   struct interpolation_method_nnn * method,
   struct intermediate_method_data * data) {


   if (!method->finished)
      yac_comm_recv_callback(3, COMM_UINT, COMM_ANYSOURCE,
                             method->tags.results_or_search_request_header,
                             yac_get_domain_comm(method->domain),
                             data, recv_results_or_search_request_callback,
                             NULL, MSG_PRIO_HIGH);
}

// forward declaration of nnn_search_remote, because it is used by
// recv_results_callback, but recv_results_callback is also required by
// nnn_search_remote
static int
nnn_search_remote(struct intermediate_method_data * data,
                  struct search_data * search_data);


static void
recv_results_cont_callback(struct communicator * comm, struct comm_message msg,
                           void * user_data) {

   struct intermediate_method_data * data;
   struct interpolation_method_nnn * method;

   data = (struct intermediate_method_data *)user_data;
   method = (struct interpolation_method_nnn *)(data->method_stack[0]);

   void * recv_buffer = msg.buffer;
   unsigned recv_buffer_size = msg.count;
   int position = 0;

   unsigned search_data_reference;

   // unpack search_data_reference;
   yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &search_data_reference, 1,
                   COMM_UINT, comm);

   struct search_data * search_data =
      yac_unique_id_to_pointer(search_data_reference);

   // unpack the results
   unpack_results(recv_buffer, recv_buffer_size, &position, method, search_data,
                  msg.src_rank, comm);

   // if some results are still missing
   if (search_data->num_open_remote_requests-- <= 1) {


      // local search
      nnn_search_local(search_data, method->points_idx, method->domain,
                       method->points, method->masks, method->n,
                       method->use_source_mask, comm);

      int request_flag;

      // search again remotely if necessary
      request_flag = nnn_search_remote(data, search_data);

      // if the origin of the forwarded search was not the local process
      if (search_data->orig_rank != -1) {

         // if no search was forwarded
         if (!request_flag) {

            // send results to origin of forwarded search
            send_forward_search_results(search_data, method, comm);

            free_search_data(search_data);
         }
      } else {

         // if there are no more open requests
         if (data->search_data.num_open_remote_requests == 0) {

            // everything is finished
            finish_nnn_interpolation(data);
         }
      }
   }

   // set up new request
   set_up_recv_results_or_search_request_callback(method, data);
}

/**
 * this is a callback routine, which is called once the results from a forwarded
 * have been received
 */
static void
recv_results_callback(struct communicator * comm, struct comm_message msg,
                      void * user_data) {

   struct intermediate_method_data * data;
   struct interpolation_method_nnn * method;

   data = (struct intermediate_method_data *)user_data;
   method = (struct interpolation_method_nnn *)(data->method_stack[0]);

   unsigned recv_buffer_size = ((unsigned *)(msg.buffer))[0];

   yac_comm_recv_callback(recv_buffer_size, COMM_PACKED, msg.src_rank,
                          method->tags.results, comm, user_data,
                          recv_results_cont_callback, NULL, MSG_PRIO_HIGH);
}

/**
 * forwards search requests to other source processes, if necessary
 */
static int
nnn_search_remote(struct intermediate_method_data * data,
                  struct search_data * search_data) {

   int request_flag = 0;

   struct interpolation_method_nnn * method;
   struct communicator * comm;

   method = (struct interpolation_method_nnn*)(data->method_stack[0]);
   comm = yac_get_domain_comm(method->domain);

   unsigned comm_size, comm_rank;

   comm_size = yac_get_comm_size(comm);
   comm_rank = yac_get_comm_rank(comm);

   unsigned i, j, k, l;

   void * send_buffer = NULL;
   int send_buffer_size = 0;

   // for all other processes
   for (i = 0; i < comm_size; ++i) {

      if (i == comm_rank) continue;

      int position = 0;
      unsigned num_tgt_points_to_send = 0;

      for (j = 0; j < search_data->num_tgt_points_to_interpolate; ++j) {

         // check whether there are remote ranks for this process
         if (search_data->tgt_point_data[j].num_remote_ranks == 0)
            continue;

         // check whether we need information for the current point from the
         // current rank
         for (k = 0; k < search_data->tgt_point_data[j].num_remote_ranks; ++k)
            if (i == search_data->tgt_point_data[j].remote_ranks[k].rank)
              break;

         if (k == search_data->tgt_point_data[j].num_remote_ranks)
           continue;

         // check if we already have the results from the current in a range
         // bigger or equal to the current bounding_circle extent
         if (search_data->tgt_point_data[j].circle.inc_angle <=
             search_data->tgt_point_data[j].remote_ranks[k].max_distance)
            continue;

         // check whether the current rank is excluded from search forwarding
         for (k = 0; k < search_data->tgt_point_data[j].num_no_search_forward_ranks; ++k)
            if (i == search_data->tgt_point_data[j].no_search_forward_ranks[k]) break;
         if (k != search_data->tgt_point_data[j].num_no_search_forward_ranks)
            continue;

         num_tgt_points_to_send++;

         pack_tgt_search_request(search_data->tgt_point_data+j,
                                 &send_buffer, &send_buffer_size, &position, comm);
      }

      if (position > 0) {

         // attach reference to the search_data object to the message
         pack_search_data_reference(search_data, &send_buffer, &send_buffer_size,
                                    &position, comm);

         // send message
         yac_comm_bsend(send_buffer, position, COMM_PACKED, i, method->tags.search_request,
                        comm);

         unsigned header[3] = {SEARCH_REQUEST_MSG_TYPE, position, num_tgt_points_to_send};

         // send header (does not contain data, just informs other process about
         //              pending message)
         yac_comm_bsend(header, 3, COMM_UINT, i,
                        method->tags.results_or_search_request_header, comm);

         request_flag = 1;

         // set up recv callback for results
         search_data->num_open_remote_requests++;
      }
   }

   free(send_buffer);

   return request_flag;
}

static void
receive_search_request_cont_callback(struct communicator * comm,
                                     struct comm_message msg,
                                     void * user_data) {

   struct temp_search_request_data * temp_data =
      (struct temp_search_request_data *)user_data;

   struct intermediate_method_data * data = temp_data->data;
   struct interpolation_method_nnn * method =
      (struct interpolation_method_nnn *)(data->method_stack[0]);
   unsigned num_tgt_points = temp_data->num_tgt_points;

   free(temp_data);

   int position = 0;

   struct search_data * search_data = malloc(1 * sizeof(*search_data));

   search_data->orig_rank = msg.src_rank;
   unpack_tgt_search_request(msg.buffer, msg.count, &position, num_tgt_points,
                             method->domain, method->n, search_data, comm);

   // local search
   nnn_search_local(search_data, method->points_idx, method->domain,
                    method->points, method->masks, method->n,
                    method->use_source_mask, comm);

   int request_flag;

   // forward search request to other processes if necessary
   request_flag = nnn_search_remote(data, search_data);

   // return results if no search request was forwarded
   if (!request_flag) {
      send_forward_search_results(search_data, method, comm);
      free_search_data(search_data);
   }

   // set up new request
   set_up_recv_results_or_search_request_callback(method, data);
}

/**
 * callback routine that receives and processes a forwarded search requests
 */
static void
receive_search_request_callback(struct communicator * comm,
                                struct comm_message msg,
                                void * user_data) {

   struct intermediate_method_data * data =
      (struct intermediate_method_data *)user_data;
   struct interpolation_method_nnn * method =
      (struct interpolation_method_nnn *)(data->method_stack[0]);

   struct temp_search_request_data * temp_data = malloc(1 * sizeof(*temp_data));

   unsigned buffer_size = ((unsigned *)(msg.buffer))[0];
   unsigned num_tgt_points = ((unsigned *)(msg.buffer))[1];

   temp_data->data = data;
   temp_data->num_tgt_points = num_tgt_points;

   yac_comm_recv_callback(buffer_size, COMM_PACKED, msg.src_rank,
                          method->tags.search_request, comm, temp_data,
                          receive_search_request_cont_callback, NULL,
                          MSG_PRIO_HIGH);
}

static void
recv_results_or_search_request_callback(struct communicator * comm,
                                        struct comm_message msg,
                                        void * user_data) {

   struct comm_message temp_msg = msg;

   unsigned msg_type = *(unsigned*)(temp_msg.buffer);

   unsigned * temp = (unsigned*)(temp_msg.buffer);
   temp_msg.buffer = ++temp;
   temp_msg.count--;

   switch (msg_type) {

      case (0) :
      {
         recv_results_callback(comm, temp_msg, user_data);
         break;
      }
      case (1) :
      {
         receive_search_request_callback(comm, temp_msg, user_data);
         break;
      }
      default:
      {
         yac_internal_abort_message("ERROR(recv_results_or_search_request_callback): "
                                    "undefined message type\n", __FILE__, __LINE__);
         break;
      }
   }
}

//! constructor for a nearest neighbour interpolation method
struct interpolation_method *
yac_new_interpolation_method_nnn_mask(struct global_search * search,
                                      struct domain * domain,
                                      char const * stack_name,
                                      struct points *** points,
                                      struct mask *** masks,
                                      unsigned num_pointsets,
                                      unsigned distance_weighted,
                                      unsigned n, unsigned points_idx,
                                      unsigned use_source_mask) {

   struct interpolation_method_nnn * method;

   method = malloc(1 * sizeof(*method));

   method->vtable = &interpolation_method_nnn_vtable;
   method->search = search;
   method->domain = domain;
   method->points = points;
   method->masks = masks;
   method->num_pointsets = num_pointsets;
   method->finish_callback = NULL;
   method->finish_user_data = NULL;
   method->distance_weighted = distance_weighted;
   method->n = n;
   method->points_idx = points_idx;
   method->use_source_mask = use_source_mask;
   method->finished = 0;

   yac_init_interpolation_method((struct interpolation_method *)method, search);

   generate_interpolation_method_nnn_tag(method, stack_name);

   // ensure that the right point data is available

   if (num_pointsets == 0)
      yac_internal_abort_message ("ERROR(new_interpolation_method_nnn): missing "
                                  "data points.", __FILE__, __LINE__);

   if (points_idx >= num_pointsets)
      yac_internal_abort_message ("ERROR(new_interpolation_method_nnn): invalid "
                                  "points_idx.", __FILE__, __LINE__);

   if (points == NULL || points[0] == NULL || points[0][points_idx] == NULL)
      yac_internal_abort_message ("ERROR(new_interpolation_method_nnn): no point set "
                                  "data available", __FILE__, __LINE__);

   return (struct interpolation_method *)method;
}

//! constructor for a nearest neighbour interpolation method
struct interpolation_method *
yac_new_interpolation_method_nnn(struct global_search * search,
                                 struct domain * domain,
                                 char const * stack_name,
                                 struct points *** points,
                                 struct mask *** masks,
                                 unsigned num_pointsets,
                                 unsigned distance_weighted,
                                 unsigned n, unsigned points_idx) {

   unsigned use_source_mask = 1;

   return (struct interpolation_method *)yac_new_interpolation_method_nnn_mask(
      search, domain, stack_name, points, masks, num_pointsets, distance_weighted,
      n, points_idx, use_source_mask);
}

/**
 * checks whether every target point has an initial source cell to start the search \n
 * if this is not the case (e.g. it did not fall into a source cell) the routine
 * searches for a source cell that is relatively close using brute force 
 */
static void
check_initial_cells(struct search_data * search_data,
                    struct domain * domain) {

   unsigned i, j, k;
   unsigned num_missing_cells = 0;
   unsigned * tgt_point_ids = NULL;
   unsigned tgt_point_ids_array_size = 0;

   // search for target points that have no matching source cells
   for (i = 0; i < search_data->num_tgt_points_to_interpolate; ++i) {

      if (search_data->tgt_point_data[i].num_cells_to_be_processed == 0) {

         ENSURE_ARRAY_SIZE(tgt_point_ids, tgt_point_ids_array_size, num_missing_cells + 1);
         tgt_point_ids[num_missing_cells++] = i;
      }
   }

   // if all target points have a matching source cell
   if (num_missing_cells == 0) return;

   double * max_angle;

   max_angle = malloc(num_missing_cells * sizeof(*max_angle));

   for (i = 0; i < num_missing_cells; ++i)
      max_angle[i] = -1;

   struct grid_cell cell;

   yac_init_grid_cell(&cell);

   for (i = 0; i < search_data->num_tgt_points; ++i)
      ENSURE_ARRAY_SIZE(search_data->tgt_point_data[i].local_cells,
                        search_data->tgt_point_data[i].local_cells_array_size, 1);

   unsigned num_subdomains;

   num_subdomains = yac_get_num_subdomains(domain);

   for (i = 0; i < num_subdomains; ++i) {

      struct grid * subdomain_grid;

      subdomain_grid = yac_get_subdomain_grid(*domain, i);

      unsigned num_grid_cells;

      num_grid_cells = yac_get_num_grid_cells(subdomain_grid);

      int const * global_ids;

      global_ids = yac_get_global_ids(domain, i, CELL);

      for (j = 0; j < num_grid_cells; ++j) {

         struct bounding_circle cell_circle;
         yac_get_grid_cell2(subdomain_grid, j, &cell, &cell_circle);

         for (k = 0; k < num_missing_cells; ++k) {

            double angle;

            angle = get_vector_angle(
               search_data->tgt_point_data[tgt_point_ids[k]].circle.base_vector,
               cell_circle.base_vector);

            if (max_angle[k] == -1 || angle < max_angle[k]) {
               max_angle[k] = angle;
               search_data->tgt_point_data[tgt_point_ids[k]].local_cells[0].local_id = j;
               search_data->tgt_point_data[tgt_point_ids[k]].local_cells[0].subdomain_id = i;
               search_data->tgt_point_data[tgt_point_ids[k]].local_cells[0].global_id = global_ids[j];
            }
         }
      }
   }

   for (i = 0; i < num_missing_cells; ++i)
      if (max_angle[i] >= 0)
         search_data->tgt_point_data[tgt_point_ids[i]].num_cells_to_be_processed = 1;

   free(max_angle);
   free(tgt_point_ids);
   yac_free_grid_cell(&cell);
}

/**
 * callback routine passed to exchange_results_init by
 * do_search_continue_nnn
 */
static void
do_search_continue_nnn_2(void * user_data,
                         int * global_ids_to_mark,
                         unsigned num_global_ids) {

   struct intermediate_method_data * data;
   struct interpolation_method_nnn * method_nnn;

   data = (struct intermediate_method_data *)user_data;
   method_nnn = (struct interpolation_method_nnn*)(data->method_stack[0]);

   //-------------------------------------------------------------------
   // mark target points that are interpolated by another source process
   //-------------------------------------------------------------------
   mark_tgt_points(num_global_ids, global_ids_to_mark, data);

   //------------------------------------------------------------------------
   // all target points not marked as LOCAL or REMOTE have to be interpolated
   // by the local process
   //------------------------------------------------------------------------
   for (unsigned i = 0; i < data->search_data.num_tgt_points; ++i)
     if (data->search_data.tgt_point_data[i].flag == NOT)
       data->search_data.tgt_point_data[i].flag = LOCAL;

   int request_flag = 0;

   //--------------------------------------------------------------
   // sort tgt_point_data by the global ids and put the ones
   // flagged as LOCAL in front
   //--------------------------------------------------------------
   qsort(data->search_data.tgt_point_data, data->search_data.num_tgt_points,
         sizeof(*data->search_data.tgt_point_data),
         compare_tgt_point_data_flag);

   //-------------------------------------------------------------
   // count the number of target point that are to be interpolated
   // by the local process
   //-------------------------------------------------------------
   unsigned num_tgt_points_to_interpolate = 0;
   for (unsigned i = 0; i < data->search_data.num_tgt_points; ++i)
      if (data->search_data.tgt_point_data[i].flag == LOCAL)
         ++num_tgt_points_to_interpolate;
   data->search_data.num_tgt_points_to_interpolate =
       num_tgt_points_to_interpolate;

   //---------------------------------------------------------
   // ensure that every target point has a initial source cell
   //---------------------------------------------------------
   check_initial_cells(&(data->search_data), method_nnn->domain);
   
   nnn_search_local(&(data->search_data), method_nnn->points_idx,
                    method_nnn->domain, method_nnn->points,
                    method_nnn->masks, method_nnn->n,
                    method_nnn->use_source_mask,
                    yac_get_domain_comm(method_nnn->domain));
   
   request_flag = nnn_search_remote(data, &(data->search_data));

   // set up recv_callback for remote search requests
   set_up_recv_results_or_search_request_callback(method_nnn, data);

   // if there are no remote requests
   if (!request_flag) finish_nnn_interpolation(data);
}

/**
 * callback routine passed to yac_exchange_results by
 * do_search_interpolation_method_nnn
 */
static void
do_search_continue_nnn(void * user_data,
                       int * global_ids_to_mark,
                       unsigned num_global_ids) {

   struct intermediate_method_data * data;
   struct interpolation_method_nnn * method_nnn;

   data = (struct intermediate_method_data *)user_data;
   method_nnn = (struct interpolation_method_nnn*)(data->method_stack[0]);

   //-------------------------------------------------------------------
   // mark target points that are interpolated by another source process
   //-------------------------------------------------------------------
   mark_tgt_points(num_global_ids, global_ids_to_mark, data);

   //----------------------------------------------------------------
   // distribute the target points that did not match any source cell
   //----------------------------------------------------------------
   unsigned num_uninterpolated_points = 0;
    for (unsigned i = 0; i < data->search_data.num_tgt_points; ++i)
      if (data->search_data.tgt_point_data[i].flag == NOT)
        data->global_ids[num_uninterpolated_points++] =
          data->search_data.tgt_point_data[i].global_id;

   yac_exchange_results((struct interpolation_method*)method_nnn,
                        data->global_ids, num_uninterpolated_points,
                        num_uninterpolated_points,
                        method_nnn->tags.global_id_exchange_2,
                        yac_get_domain_comm(method_nnn->domain),
                        do_search_continue_nnn_2, data);
}

/**
 * convert the initial search results into results usable by the nearest neighbour
 * search
 */
static void
add_initial_cells(struct search_data * search_data, struct domain * domain,
                  struct dep_list tgt_to_src_cell, unsigned subdomain_id) {

   unsigned i, j;

   int const * global_ids;

   global_ids = yac_get_global_ids(domain, subdomain_id, CELL);

   for (i = 0; i < tgt_to_src_cell.num_elements; ++i) {

      if (tgt_to_src_cell.num_deps_per_element[i] == 0) continue;

      unsigned num_cells = tgt_to_src_cell.num_deps_per_element[i];
      unsigned const * cell_ids = yac_get_dependencies_of_element(tgt_to_src_cell, i);

      search_data->tgt_point_data[i].num_cells_to_be_processed = num_cells;

      ENSURE_ARRAY_SIZE(search_data->tgt_point_data[i].local_cells,
                        search_data->tgt_point_data[i].local_cells_array_size,
                        search_data->tgt_point_data[i].num_cells_to_be_processed);

      for (j = 0; j < num_cells; ++j) {

         search_data->tgt_point_data[i].local_cells[j].local_id = cell_ids[j];
         search_data->tgt_point_data[i].local_cells[j].subdomain_id = subdomain_id;
         search_data->tgt_point_data[i].local_cells[j].global_id =
            global_ids[cell_ids[j]];
      }
   }
}

static unsigned
tgt_point_search_data_contains_local_cells(
  struct domain * domain, struct tgt_point_search_data * tgt_point_data) {

  for (unsigned i = 0; i < tgt_point_data->num_processed_cells +
                       tgt_point_data->num_cells_to_be_processed; ++i)
    if (!yac_is_halo_value(domain, tgt_point_data->local_cells[i].subdomain_id,
                           CELL, tgt_point_data->local_cells[i].local_id, NULL))
      return 1;
  return 0;
}

static void
do_search_interpolation_method_nnn(struct interpolation_method ** method,
                                   struct interpolation_plan_element ** plan_stack,
                                   int * global_ids, double * x_coordinates,
                                   double * y_coordinates,
                                   enum yac_location tgt_location,
                                   unsigned num_points,
                                   unsigned * num_interpolated_points,
                                   struct interpolation_method_data_request ** data_request) {

   if ( ( x_coordinates == NULL || y_coordinates == NULL ) && num_points > 0 )
     yac_internal_abort_message("ERROR: missing target point coordinates "
                   "(x_coordinates == NULL || y_coordinates == NULL)",
                   __FILE__, __LINE__);

   unsigned i, j;

   struct interpolation_method_nnn * method_nnn;
   method_nnn = (struct interpolation_method_nnn*)(method[0]);

   method_nnn->data_request = data_request;

   struct intermediate_method_data * data;
   struct search_data * search_data;

   struct domain * domain = method_nnn->domain;

   struct communicator * domain_comm = yac_get_domain_comm(domain);

   // initialise data that is required for the nearest neighbourhood search

   data = malloc(1 * sizeof(*data));
   data->method_stack = method;
   data->plan_stack = plan_stack;
   data->num_interpolated_points = num_interpolated_points;
   *num_interpolated_points = 0;
   data->x_coordinates = x_coordinates;
   data->y_coordinates = y_coordinates;
   data->global_ids = global_ids;
   data->tgt_location = tgt_location;
   search_data = &(data->search_data);
   search_data->tgt_point_data = tgt_point_search_data_new(
      num_points, method_nnn->n, x_coordinates, y_coordinates, global_ids);
   search_data->num_tgt_points = num_points;
   search_data->num_tgt_points_to_interpolate = num_points;
   search_data->num_open_remote_requests = 0;
   search_data->orig_rank = -1;

    struct dep_list tgt_to_src_cell;
    unsigned num_subdomains;

    num_subdomains = yac_get_num_subdomains(domain);

    // do an initial search that tries to find for each target point a matching
    // local cell
    for (i = 0; i < num_subdomains; ++i) {

       yac_do_point_search_c2(yac_get_subdomain_grid_search(method_nnn->search, i), x_coordinates,
                              y_coordinates, num_points, &tgt_to_src_cell);

       add_initial_cells(search_data, domain, tgt_to_src_cell, i);

       for (j = 0; j < num_points; ++j)
         if (tgt_point_search_data_contains_local_cells(
            domain, search_data->tgt_point_data + j))
          search_data->tgt_point_data[j].flag = LOCAL;

       yac_free_dep_list(&tgt_to_src_cell);

       yac_comm_check(domain_comm);
    }

    // sort the target point data by global ids
    qsort(data->search_data.tgt_point_data, data->search_data.num_tgt_points,
          sizeof(*data->search_data.tgt_point_data), compare_tgt_point_data);

    // count the number of target points for which at least one matching local
    // source cell was found
    unsigned num_matching_tgt_points = 0;
    for (unsigned i = 0; i < num_points; ++i)
      if (search_data->tgt_point_data[i].flag == LOCAL)
        data->global_ids[num_matching_tgt_points++] =
          search_data->tgt_point_data[i].global_id;
    for (unsigned i = 0, j = num_matching_tgt_points; i < num_points; ++i)
      if (search_data->tgt_point_data[i].flag != LOCAL)
        data->global_ids[j++] =
          search_data->tgt_point_data[i].global_id;

   // exchange the cells results of the initial search with the other source
   // processes and determine points for which multiple source processes have
   // found matching cells once this exchange is finished the algorithms
   // continues in the routine do_search_continue_nnn
   yac_exchange_results((struct interpolation_method*)method_nnn,
                        data->global_ids, num_matching_tgt_points, num_points,
                        method_nnn->tags.global_id_exchange_1,
                        domain_comm, do_search_continue_nnn, data);
}

/**
 * blocking routine that ensures that the search is finished and everything
 * is cleaned up
 */
static void
enddef_interpolation_method_nnn(struct interpolation_method ** method) {

   struct interpolation_method_nnn * method_nnn;

   method_nnn = (struct interpolation_method_nnn*)(method[0]);

   struct communicator * domain_comm = yac_get_domain_comm(method_nnn->domain);

   while(yac_comm_wait(domain_comm, method_nnn->tags.global_id_exchange_1[0]) ||
         yac_comm_wait(domain_comm, method_nnn->tags.global_id_exchange_1[1]) ||
         yac_comm_wait(domain_comm, method_nnn->tags.global_id_exchange_2[0]) ||
         yac_comm_wait(domain_comm, method_nnn->tags.global_id_exchange_2[1]) ||
         yac_comm_wait(domain_comm, method_nnn->tags.exchange_results[0]) ||
         yac_comm_wait(domain_comm, method_nnn->tags.exchange_results[1]) ||
         yac_comm_wait(domain_comm,
                       method_nnn->tags.results_or_search_request_header) ||
         yac_comm_wait(domain_comm, method_nnn->tags.search_request) ||
         yac_comm_wait(domain_comm, method_nnn->tags.results) ||
         yac_comm_wait(domain_comm, method_nnn->tags.finished));

   if (method[1] != NULL)
      method[1]->vtable->enddef(method + 1);
}

static void get_source_exchange_data_interpolation_method_nnn (
   struct interpolation_method ** method,
   struct interpolation_method_data_request *** data_request) {

   struct interpolation_method_nnn * method_nnn;

   method_nnn = (struct interpolation_method_nnn*)(method[0]);

   *data_request = method_nnn->data_request;
   method_nnn->data_request = NULL;
}

static void
delete_interpolation_method_nnn(struct interpolation_method * method) {

   free(method);
}

 static struct global_search *
 get_global_search(struct interpolation_method * method) {

   return ((struct interpolation_method_nnn*)(method))->search;
 }

 static void
 set_finish_callback(struct interpolation_method * method,
                     void (*callback)(void * user_data),
                     void * user_data) {

   struct interpolation_method_nnn * method_nnn;

   method_nnn = (struct interpolation_method_nnn*)method;

   method_nnn->finish_callback = callback;
   method_nnn->finish_user_data = user_data;
}
