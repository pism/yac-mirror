#if 0
#define DEBUG
#endif
#if 0
#define DEBUG1
#endif
/**
 * @file interpolation_method_spmap.c
 * @brief implementation of the n-Nearest Neighbour interpolation method
 *
 * The Algorithm starts by matching the given target points with the
 * local source cells. The found target points are removed from all
 * lists on all processes except for the process, which the respective
 * target point was assigned to. (see \ref do_search_interpolation_method_spmap
 * and \ref do_search_continue_spmap). In this first stage it is ensured
 * that each single target cell is hosted on only one source process.
 *
 * Once all target points are distributed, each source process tries to
 * identify a target cell for each of the local source cells which is stored
 * in a local target list.
 *
 * The second step shall guarantee that the resulting mapping is independent
 * of the domain partitioning. The algorithm will only work correctly if the
 * target cells are connected!
 *
 * In case the target cells a made up of a list of scattered cells the only
 * way out is to perform an all to all comparison of construct some kind
 * of tree.
 *
 * A process receiving a search request (\ref recv_search_request_callback)
 * might also need to forward the search to another source process. The algorithm
 * ensures that no cyclic forwarding occurs.
 *
 * The answer to a forwarded search request contains the results and the search radius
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
#include <assert.h>

#include "interpolation_method.h"
#include "interpolation_method_spmap.h"
#include "interpolation_plan.h"
#include "grid_search.h"
#include "global_search.h"
#include "ensure_array_size.h"
#include "utils.h"
#include "geometry.h"
#include "grid.h"

static void
do_search_interpolation_method_spmap(struct interpolation_method ** method,
                                     struct interpolation_plan_element ** plan_stack,
                                     int * global_ids, double * x_coordinates,
                                     double * y_coordinates,
                                     enum yac_location tgt_location,
                                     unsigned num_points,
                                     unsigned * num_interpolated_points,
                                     struct interpolation_method_data_request ** data_request);

static void
enddef_interpolation_method_spmap(struct interpolation_method ** method);

static void
get_source_exchange_data_interpolation_method_spmap(
   struct interpolation_method ** method,
   struct interpolation_method_data_request *** data_request);

static void
delete_interpolation_method_spmap(struct interpolation_method * method);

static struct global_search *
get_global_search(struct interpolation_method * method);

static void
set_finish_callback(struct interpolation_method * method,
                    void (*callback)(void * user_data),
                    void * user_data);

static struct interpolation_method_vtable
   interpolation_method_spmap_vtable = {
      .do_search                = do_search_interpolation_method_spmap,
      .enddef                   = enddef_interpolation_method_spmap,
      .get_source_exchange_data = get_source_exchange_data_interpolation_method_spmap,
      .delete                   = delete_interpolation_method_spmap,
      .get_global_search        = get_global_search,
      .set_finish_callback      = set_finish_callback};

struct interpolation_method_spmap_tags {
   unsigned accepts_exchange;              //!< tag for messages
   unsigned spmap_target_exchange;         //!< tag for exchange in \ref do_search_interpolation_method_spmap
   unsigned spmap_forward_search;          //!< tag for exchange in \ref do_search_interpolation_method_spmap
   unsigned spmap_reply_results;           //!< tag for return of search results
   unsigned spmap_set_master;              //!< tag for setting the source master
   unsigned finished;                      //!< tag for messages that are sent to inform other processes that
                                           //!<     a process has finished all its local work
   unsigned header_spmap_1_exchange;       //!< tag for exchange in \ref do_search_interpolation_method_spmap
   unsigned header_spmap_2_exchange;       //!< tag for exchange in \ref do_search_continue_spmap
   unsigned header_spmap_reply_results;    //!< tag for exchange of forwarded requests
   unsigned header_spmap_forward_search;   //!< tag for exchange of forwarded requests
};

struct interpolation_method_spmap {
   struct interpolation_method_vtable * vtable;
   void (*finish_callback)(void * user_data); //!< callback routine that is called once the interpolation is finished
   void * finish_user_data;                   //!< user data that is passed to finish_callback
   struct global_search * search;             //!< global search object used a the basis for the interpolation
   struct domain * domain;                    //!< domain of the local process
   struct points *** points;                  //!< source points to be used for the weight generation
   struct mask *** masks;                     //!< mask to be used for the weight generation
   unsigned num_pointsets;                    //!< number of point sets
   unsigned points_idx;                       //!< index of the points set of field that is to be used for the interpolation
   struct interpolation_method_data_request ** data_request; //!< contains points required from other
   struct interpolation_method_spmap_tags tags; //!< unique tags to handle the communication for spmapping
   unsigned use_source_mask;                  //!< specifies how to handle masked source points
   unsigned finished;
};

/**
 * contains the information for one source point that was found for a target point
 */

enum source_cell_status {
        EMPTY     = 0,                        //!< no target available for the source cell
        CANDIDATE = 1,                        //!< initial value, a target was found but another request is forwarded
        FOUND     = 2,                        //!< a target was found for the source cell
} source_cell_status;

struct target_cell_results {
   double distance;           //!< distance between the source and target point in rad
   double coordinate_x;       //!< x coordinates of the source points
   double coordinate_y;       //!< y coordinates of the source points
   int global_source_id;      //!< global id of the source point
   int local_source_id;       //!< local id of the source point

   int is_local;              //!< true if the point is available in the local domain
   int rank;                  //!< rank when locally available
   int native_rank;           //!< rank if local source cell is in halo
   unsigned subdomain_id;     //!< handle to the grid struct (returned from \ref yac_cdef_subdomain)
   enum source_cell_status status;
} data;          //!< specific information on the source point (depends on
                 //!< whether the point is locally available or not)

/**
 * contains the information for one target cells about assigned source cells
 */

struct target_mapping {
  int cell_can_be_interpolated;        //!< .true. when target cell get assigned to at least one source cell
  unsigned num_sources;                //!< number of source cells for a particular target
  unsigned source_size;                //!< number of source cells for a particular target
  struct target_cell_results * source; //!< source cells for a particular target
  int master_rank;                     //!< rank of the source process that is
                                       //!< responsible for interpolating this
                                       //!< target cell
  int num_other_src_ranks;             //!< number of source processes (not including
                                       //!< the master) that have cells, which have
                                       //!< an overlap with the target cell (this is
                                       //!< only available on the respective master)
  unsigned * servant_ranks;            //!< ranks of source processes (not including
                                       //!< the master) that have cells, which have
                                       //!< an overlap with the target cell (this is
                                       //!< only available on the respective master)
};

/**
 * contains the information about forwarded search requests
 */

struct tgt_forward_search_data {
  unsigned remote_ranks_array_size;
  unsigned num_remote_ranks;
  unsigned num_total_cells;
  struct {
     int rank;
     unsigned num_source_cells;
     int * global_source_ids;
     int * global_target_ids;
     int * native_rank;
     int * sending_rank;
     double * max_distance;
     double * source_x_coord;
     double * source_y_coord;
     unsigned global_source_ids_size;
     unsigned global_target_ids_size;
     unsigned native_rank_size;
     unsigned sending_rank_size;
     unsigned source_x_coord_size;
     unsigned source_y_coord_size;
     unsigned max_distance_size;
  } * remote_ranks;
};

struct tgt_collect {
  int global_source_id;
  int global_target_id;
  int rank;
  double distance;
} * tgt_collect_answer;

struct tgt_reply_search_data {
  unsigned remote_ranks_array_size;
  unsigned num_remote_ranks;
  struct {
    int native_rank;
    int sending_rank;
    int target_list_rank;
    unsigned num_source_cells;
    double * distance;
    int * global_source_ids;
    int * global_target_ids;
    int * status;
    unsigned distance_size;
    unsigned global_source_ids_size;
    unsigned global_target_ids_size;
    unsigned status_size;
  } * remote_ranks;
};

/**
 * storage for exchange amongst source processes
 */

struct send_buffer {
  unsigned num_target_cells;        //!< number of target cells to be sent
  unsigned buffer_array_size;       //!< size of buffer
  int buffer_size;                  //!< size of buffer
  int position;                     //!< position of packed buffer
  int * ibuffer;                    //!< int buffer
  char * cbuffer;                   //!< buffer for packing
                                    //!< - source cell ids, its owners and number of vertices
                                    //!< - source cell edge types
                                    //!< - source cell coordinates
                                    //!< - target cell IDs
                                    //!< - number of source cells
};

/**
 * contains the temporary and final results of the spmapping
 */

struct search_data_spmap {

  struct interpolation_method ** method_stack;      //!< current method (spmapping) of plan stack handled here
  struct interpolation_plan_element ** plan_stack;  //!< stack containing all interpolation plans to be executed

  int * global_target_ids;                          //!< global ids of target cells that are to be
                                                    //!< interpolated by the local process
  double * target_x_coord;                          //!< x (centre) coordinates of the target cells
  double * target_y_coord;                          //!< y (centre) coordinates of the target cells
  enum yac_location tgt_location;                   //!< location of the target points
  unsigned size_of_target_list;                     //!< number of target cells
  struct target_mapping * target_list;              //!<
  unsigned num_answers_to_collect;                  //!<
  unsigned size_of_answer_list;                     //!<
  struct tgt_collect * tgt_collect_answer;          //!<
  unsigned num_spmap_target_messages_to_receive;    //!< number of open message for source cell exchange
  unsigned num_accepts_messages_to_receive;         //!< number of open message for rejected target cells
  int * target_cell_ids_to_remove;                  //!< array containing all global target cell ids of cells that have to be removed
  int num_target_cell_ids_to_remove;                //!< number of ids in target_cell_ids_to_remove
  unsigned * num_mapped_target_cells;               //!< number of cells that are interpolated by
                                                    //!< the spmapping interpolation method (this is
                                                    //!< determined in \ref do_search_spmap_continue
                                                    //!< ( \ref remove_cells ))
  unsigned num_remote_ranks;
};

struct local_point {
  int global_source_id;                             //!< global id of local source cell
  unsigned target_idx;                              //!< array index
  unsigned source_idx;                              //!< array index
};

struct halo_source_cell {
	  unsigned rank;
	  unsigned global_id;
	  double source_xyz[3];
} * list_of_halo_source_cells;

struct temp_forward_search_data {
  struct search_data_spmap * data;
  unsigned num_src_points;
};


struct temp_recv_spmap_targets {
  struct search_data_spmap * data;
  unsigned num_target_cells;                        //!< number of received target cells
};

double * target_xyz;

static void
recv_results_callback(struct communicator * comm, struct comm_message msg,
                      void * user_data);

static void
recv_callback_accepts ( struct communicator * comm, struct comm_message message,
                        void * user_data );

static void
recv_callback_spmap_targets ( struct communicator * comm,
                              struct comm_message msg,
                              void * user_data );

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

// Generation of tags
// -----------------------------------------------------------------------------

static void
generate_tag_string(char * buf,  size_t buffer_size,
                    char const * tag_base_str,
                    char const * source_domain_name,
                    char const * target_domain_name,
                    char const * stack_name,
                    unsigned points_idx,
                    unsigned use_source_mask,
                    int unique_interpolation_method_id,
                    char const * tag_str) {

   int ret_val;
   ret_val = snprintf(buf, buffer_size, "%s%s%s%s%d%d%d%s", tag_base_str,
                      source_domain_name, target_domain_name, stack_name,
                      points_idx, use_source_mask,
                      unique_interpolation_method_id, tag_str);

   if (ret_val < 0 || ret_val >= buffer_size)
      yac_internal_abort_message("ERROR(generate_tag_string): truncation", __FILE__, __LINE__);
}

static void
generate_interpolation_method_spmap_tag(struct interpolation_method_spmap * method,
                                        char const * stack_name) {

   char const * str_base_str                         = "interpolation method spmap";
   char const * str_accepts_exchange                 = "spmap accepts exchange";
   char const * str_target_exchange                  = "spmap target exchange";
   char const * str_forward_search_exchange          = "spmap forward search exchange";
   char const * str_spmap_remote_results             = "spmap remote results";
   char const * str_set_master                       = "spmap set master";
   char const * str_finished                         = "finished";

   char const * str_header1_exchange                 = "header spmap 1 exchange";
   char const * str_header2_exchange                 = "header spmap 2 exchange";
   char const * str_header_reply_results             = "header spmap reply results";
   char const * str_header_forward_search            = "header spmap forward search";

   struct global_search * search;

   search = get_global_search((struct interpolation_method *)method);

   struct communicator * comm = yac_get_domain_comm(method->domain);

   char const * source_domain_name;
   char const * target_domain_name;

   source_domain_name = yac_get_local_domain_name(search);
   target_domain_name = yac_get_remote_domain_name(search);

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_accepts_exchange);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(source_domain_name) +
                      strlen(target_domain_name) +
                      strlen(stack_name) + 10 + 2 + 10 + 1; // (+ 10) for points_idx
                                                            // (+ 2)  for mask handling
                                                            // (+ 10) for unique_method_id
                                                            // (+ 1)  for '\0'
   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_accepts_exchange);
   method->tags.accepts_exchange = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_target_exchange);
   method->tags.spmap_target_exchange = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_forward_search_exchange);
   method->tags.spmap_forward_search = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_spmap_remote_results);
   method->tags.spmap_reply_results = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_set_master);
   method->tags.spmap_set_master = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_finished);
   method->tags.finished = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_header1_exchange);
   method->tags.header_spmap_1_exchange = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_header2_exchange);
   method->tags.header_spmap_2_exchange = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_header_reply_results);
   method->tags.header_spmap_reply_results = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_header_forward_search);
   method->tags.header_spmap_forward_search = yac_get_unique_comm_tag(comm, str_buf);

   free(str_buf);
}

// Some auxiliary functions of a more generic character
// -----------------------------------------------------------------------------

static int inline
compare_local_points(const void * a, const void * b) {

  return ((struct local_point *)a)->global_source_id -
         ((struct local_point *)b)->global_source_id;
}

/**
 * search for result source points for which the local_id and subdomain_id
 * is not available
 */

static void
detect_local_points(struct search_data_spmap * data) {
#ifdef DEBUG
   printf ("DEBUG: detect_local_points start\n");
#endif
   struct interpolation_method_spmap * method_spmap;
   method_spmap = (struct interpolation_method_spmap*)(data->method_stack[0]);
   struct domain * domain = method_spmap->domain;
   struct communicator * comm = yac_get_domain_comm(yac_get_local_domain(method_spmap->search));
   int comm_rank = yac_get_comm_rank(comm);

   struct local_point * local_points = NULL;
   unsigned local_points_array_size = 0;
   unsigned num_local_points = 0;

   // search for local points for which the local_id and subdomain_id is not
   // available
#ifdef DEBUG
   printf ("DEBUG: detect_local_points size_of_target_list %d \n",
                   data->size_of_target_list);
#endif
   for (unsigned i = 0; i < data->size_of_target_list; ++i ) {
#ifdef DEBUG
      printf ("DEBUG: detect_local_points num_sources %d \n",
                      data->target_list[i].num_sources);
#endif
      for (unsigned k = 0; k < data->target_list[i].num_sources; ++k ) {
#ifdef DEBUG
         printf ("DEBUG: detect_local_points %d %d %d\n",
                         data->target_list[i].source[k].native_rank, comm_rank,
                         data->target_list[i].source[k].local_source_id);
#endif
         if (data->target_list[i].source[k].native_rank == comm_rank &&
             data->target_list[i].source[k].local_source_id == -2 ) {

            num_local_points++;
            ENSURE_ARRAY_SIZE(local_points, local_points_array_size, num_local_points);
            local_points[num_local_points-1].global_source_id =
                  data->target_list[i].source[k].global_source_id;
            local_points[num_local_points-1].target_idx = i;
            local_points[num_local_points-1].source_idx = k;

         }
      }
   }

   // if some points were found
   if (num_local_points > 0) {

      // sort the entries by their global ids (this is required by match_global_ids)
      qsort(local_points, num_local_points, sizeof(*local_points), compare_local_points);

      int * global_ids = malloc(num_local_points * sizeof(*global_ids));

      for (unsigned i = 0; i < num_local_points; ++i)
         global_ids[i] = local_points[i].global_source_id;

      unsigned * matched_global_ids_idx;
      unsigned * local_ids;
      unsigned curr_num_matched_global_ids = 0;
      unsigned num_subdomains;

      matched_global_ids_idx = malloc(num_local_points * sizeof(*matched_global_ids_idx));
      local_ids = malloc(num_local_points * sizeof(*local_ids));

      num_subdomains = yac_get_num_subdomains(domain);

      // search for the global ids within the local data
      for (unsigned i = 0; i < num_subdomains; ++i) {

#ifdef DEBUG
         for (unsigned m = 0; m < num_local_points; ++m)
           printf ("DEBUG: detect_local_points check for global ID %d \n", global_ids[m]);
#endif
         yac_match_global_ids(domain, i, CELL, global_ids, num_local_points,
                              NULL, matched_global_ids_idx,
                              &curr_num_matched_global_ids, local_ids, 0);

         for (unsigned j = 0; j < curr_num_matched_global_ids; ++j) {

            unsigned l = matched_global_ids_idx[j];
            unsigned target_idx = local_points[l].target_idx;
            unsigned source_idx = local_points[l].source_idx;
            data->target_list[target_idx].source[source_idx].local_source_id =
                  local_ids[l];
            data->target_list[target_idx].source[source_idx].subdomain_id = i;
            local_points[l].target_idx = -1;
         }

         if (curr_num_matched_global_ids == num_local_points) {
            num_local_points = 0;
            break;
         }

         unsigned new_num_local_points = 0;

         // remove the points that have already been found
         for (unsigned i = 0; i < num_local_points; ++i) {

            if (local_points[i].target_idx == -1) continue;

            if (i != new_num_local_points) {

               global_ids[new_num_local_points] = global_ids[i];
               local_points[new_num_local_points] = local_points[i];
            }

            new_num_local_points++;
         }

         num_local_points = new_num_local_points;
      }

      if (num_local_points != 0)
         yac_internal_abort_message("ERROR(detect_local_points) not all global ids were in "
                                    "the local data", __FILE__, __LINE__);

      free(matched_global_ids_idx);
      free(global_ids);
      free(local_ids);
   }

   free(local_points);
#ifdef DEBUG
   printf ("DEBUG: detect_local_points end\n");
   fflush(stdout);
#endif
}

// -----------------------------------------------------------------------------

/**
 * Check for source points that are required for the interpolation, which are located on
 * other source processes or on another local subdomain (which the target point is
 * not assigned to).
 *
 * @param[in] len  size of list
 * @param[in] list list of integer numbers
 * @param[in] list_req list element for which the index is requested
 *
 * @return returns the index of list containing list_req
 *
 */

static int
index_location_spmap ( unsigned len, int * list, int list_req ) {

   //
   // simple bisection algorithm, list must be ordered.
   // -------------------------------------------------

   int j1, j2, j3;

   // Initialise lower and upper limits

   int location = -1;

   j1 = 0;

   j3 = len;

   while ( (j3-j1) > 0 ) {

      // Compute midpoint

      j2 = (j3+j1)/2;

      // replace lower or upper limit

      if ( (list[len-1] > list[0]) == (list_req > list[j2]) )
         j1 = j2;
      else
         j3 = j2;

      if ( list_req == list[j2] ) {
         location = j2;
         break;
      }
   }
   return location;
}

// -----------------------------------------------------------------------------

static int
compare_sources(const void * a, const void * b) {

   struct target_cell_results * w_a = (struct target_cell_results *)a;
   struct target_cell_results * w_b = (struct target_cell_results *)b;

   int ret = w_a->global_source_id - w_b->global_source_id;

   if (ret == 0) ret = w_a->local_source_id - w_b->local_source_id;

   return ret;
}

// -----------------------------------------------------------------------------

static void
insertion_sort_int ( int element, int * a, unsigned * curr_length ) {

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

// -----------------------------------------------------------------------------

static unsigned inline
translate_rank(unsigned rank, unsigned * ranks) {

   unsigned translated_rank = ranks[rank];
   if (translated_rank == -1)
      yac_internal_abort_message("ERROR: could not translate rank\n", __FILE__, __LINE__);

   return translated_rank;
}

// -----------------------------------------------------------------------------

static int inline
compare_int(const void * a, const void * b) {

  return ((*(int*)a) > (*(int*)b)) - (*((int*)a) < (*(int*)b));
}

// -----------------------------------------------------------------------------

static void
recv_results_or_search_request_callback(struct communicator * comm,
                                        struct comm_message msg,
                                        void * user_data);

// -----------------------------------------------------------------------------

/**
 * Check for source points that are required for the interpolation, which are located on
 * other source processes or on another local subdomain (which the target point is
 * not assigned to).
 *
 * @param[out] num_remote_points  number of points in remote_points
 * @param[out] remote_points      global ids of source points, required for
 *                               the interpolation, that are located on
 *                               remote source domains
 * @param[out] remote_point_ranks rank for process that has the respective
 *                               remote point
 * @param[in]  data              basic search data (see \ref search_data_spmap)
 */

static void
check_for_remote_points ( unsigned * num_remote_points,
                         int ** remote_points,
                         int ** remote_point_ranks,
                         struct search_data_spmap * data ) {

  struct interpolation_method_spmap * method_spmap;
  method_spmap = (struct interpolation_method_spmap*)(data->method_stack[0]);
  struct communicator * comm = yac_get_domain_comm(yac_get_local_domain(method_spmap->search));
  int comm_rank = yac_get_comm_rank(comm);

  unsigned i, j, k;
  int remote_points_size = 0;
  int remote_point_ranks_size = 0;

  struct target_mapping * target_list = data->target_list;

  *num_remote_points = 0;
  *remote_points = NULL;
  *remote_point_ranks = NULL;

#ifdef DEBUG1
  printf ("DEBUG: check_for_remote_points: size_of_target_list: %d\n",
                  data->size_of_target_list);
  for ( i = 0; i < data->size_of_target_list; ++i ) {
     printf ("DEBUG: check_for_remote_points: num_sources: %d\n",
                     target_list[i].num_sources);
     for  ( k = 0; k < target_list[i].num_sources; ++k ) {
        printf ("DEBUG: check_for_remote_points %d rank: %d\n",
                        k, target_list[i].source[k].rank);
#else
  for ( i = 0; i < data->size_of_target_list; ++i ) {
     for  ( k = 0; k < target_list[i].num_sources; ++k ) {

#endif
        if ( target_list[i].source[k].rank != comm_rank) {

           // avoid double entries
           for (j = 0; j < *num_remote_points; ++j)
              if ((*remote_points)[j] == target_list[i].source[k].global_source_id)
                 break;

           if ((j != *num_remote_points) && (*num_remote_points > 0)) continue;

           // remote points
           *num_remote_points = *num_remote_points + 1;

           ENSURE_ARRAY_SIZE(*remote_points, remote_points_size,
                 *num_remote_points);

           ENSURE_ARRAY_SIZE(*remote_point_ranks, remote_point_ranks_size,
                 *num_remote_points);

           (*remote_points)[*num_remote_points-1] = target_list[i].source[k].global_source_id;
           (*remote_point_ranks)[*num_remote_points-1] = target_list[i].source[k].native_rank;

        }
     }
  }

  yac_quicksort_index ( *remote_points, *num_remote_points, *remote_point_ranks );
}

// -----------------------------------------------------------------------------

static unsigned
get_halo_cells ( struct search_data_spmap * data,
                 unsigned subdomain_id,
                 struct halo_source_cell ** list_of_halo_source_cells ) {

  struct interpolation_method_spmap * method;
  method = (struct interpolation_method_spmap*)(data->method_stack[0]);

  struct communicator * domain_comm = yac_get_domain_comm(yac_get_local_domain(method->search));
  int comm_rank = yac_get_comm_rank(domain_comm);

  unsigned list_size = 0;
  *list_of_halo_source_cells = NULL;

  struct points *** points = method->points;
  unsigned points_idx = method->points_idx;

  struct domain * domain = method->domain;

  struct grid * grid = yac_get_subdomain_grid ( *domain, subdomain_id );
  unsigned num_source_cells = yac_get_num_grid_cells ( grid );
  enum yac_location location = points[subdomain_id][points_idx]->location;

  int const * global_source_ids = yac_get_global_ids(domain, subdomain_id, location);

  unsigned n = 0;

  for ( unsigned cell_id = 0; cell_id < num_source_cells; ++cell_id ) {

      unsigned const * local_point_idx = get_local_point_ids ( grid, &cell_id, location );
      unsigned index = local_point_idx[0];
      unsigned rank;

      // ... and consider only halo cells on remote ranks

      if ( !yac_is_halo_value(domain, subdomain_id, location, index, &rank)) continue;

      if ( rank == comm_rank ) continue;

      double lonlat[2], source_xyz[3];
      yac_get_point_coordinates(points[subdomain_id][points_idx], index, lonlat);

      LLtoXYZ(lonlat[0], lonlat[1], source_xyz);

      ENSURE_ARRAY_SIZE(*list_of_halo_source_cells, list_size, n+1);

      (*list_of_halo_source_cells)[n].rank       = rank;
      (*list_of_halo_source_cells)[n].global_id  = global_source_ids[index];
      memcpy((*list_of_halo_source_cells)[n].source_xyz,source_xyz,3*sizeof(*source_xyz));
      n++;
  }
  return n;
}

// -----------------------------------------------------------------------------

/**
 * Check for a given target cell (accessed by target_index) whether its distance to
 * a source cell in the halo region is smaller than the currently set distance.
 *
 * @param[out] tgt_forward_search_data  forwarded source cell for which we may
 *                                      find another target cell.
 * @param[in]  data                     basic search data (see \ref search_data_spmap)
 * @param[in]  target_index             index in target cell list that we test
 * @param[in]  subdomain_id             source grid subdomain ID we are working in
 */

static void
check_touching_halo ( struct tgt_forward_search_data * tgt_forward_search_data,
                      struct search_data_spmap * data,
                      unsigned target_index,
					  unsigned num_halo_source_cells,
					  struct halo_source_cell * list_of_halo_source_cells ) {

  struct interpolation_method_spmap * method;
  method = (struct interpolation_method_spmap*)(data->method_stack[0]);

  struct communicator * domain_comm = yac_get_domain_comm(yac_get_local_domain(method->search));
  int comm_rank = yac_get_comm_rank(domain_comm);

  double target_xyz[3];
  LLtoXYZ( data->target_x_coord[target_index], data->target_y_coord[target_index], target_xyz );

  tgt_forward_search_data->num_total_cells = 0;

  // Loop over all halo source cells in the local subdomain ...

#ifdef DEBUG
  printf ("DEBUG: check_touching_halo target_index %d, num_sources %d, num_source_cells %d\n",
                  target_index,
                  data->target_list[target_index].num_sources,
                  num_halo_source_cells);
#endif

  for ( unsigned cell_id = 0; cell_id < num_halo_source_cells; ++cell_id ) {

      double distance = get_vector_angle(list_of_halo_source_cells[cell_id].source_xyz, target_xyz );

      for (unsigned source_index = 0; source_index < data->target_list[target_index].num_sources; source_index++ ) {
          // TODO: We need to check whether the cell is in the sphere rather than comparing distances between centres

          // if the point is halo point in one local subdomain and belongs to a
          // cell of another local subdomain, then the cell of the other subdomain
          // will be checked as well, therefore we do not need to consider this
          // point here

#ifdef DEBUG1
          printf ("DEBUG: check_touching_halo target and source index %d, %d, target ID %d\n",
                          target_index,
                          source_index,
                          data->global_target_ids[target_index]);

          printf ("DEBUG: check_touching_halo if statement %f %f and %d %d\n",
                          data->target_list[target_index].source[source_index].distance,
                          distance,
                          data->target_list[target_index].source[source_index].global_source_id,
						  list_of_halo_source_cells[cell_id].global_id );
#endif

          if ( ( data->target_list[target_index].source[source_index].distance < distance ) ||
               ( data->target_list[target_index].source[source_index].distance == distance  &&
                 data->target_list[target_index].source[source_index].global_source_id < list_of_halo_source_cells[cell_id].global_id ) ) continue;

#ifdef DEBUG1
          printf ( "DEBUG: check_touching_halo we need to check neighbouring source processes!\n" );
#endif
          unsigned l;

          for (l = 0; l < tgt_forward_search_data->num_remote_ranks; ++l)
            if (list_of_halo_source_cells[cell_id].rank == tgt_forward_search_data->remote_ranks[l].rank)
              break;

          if (l == tgt_forward_search_data->num_remote_ranks) {

              ENSURE_ARRAY_SIZE(tgt_forward_search_data->remote_ranks,
                                tgt_forward_search_data->remote_ranks_array_size,
                                tgt_forward_search_data->num_remote_ranks+1);

              tgt_forward_search_data->remote_ranks[l].rank = list_of_halo_source_cells[cell_id].rank;
              tgt_forward_search_data->num_remote_ranks++;
              tgt_forward_search_data->remote_ranks[l].num_source_cells = 0;
              tgt_forward_search_data->remote_ranks[l].global_source_ids_size = 0;
              tgt_forward_search_data->remote_ranks[l].global_target_ids_size = 0;
              tgt_forward_search_data->remote_ranks[l].native_rank_size = 0;
              tgt_forward_search_data->remote_ranks[l].sending_rank_size = 0;
              tgt_forward_search_data->remote_ranks[l].source_x_coord_size = 0;
              tgt_forward_search_data->remote_ranks[l].source_y_coord_size = 0;
              tgt_forward_search_data->remote_ranks[l].max_distance_size = 0;
              tgt_forward_search_data->remote_ranks[l].global_source_ids = NULL;
              tgt_forward_search_data->remote_ranks[l].global_target_ids = NULL;
              tgt_forward_search_data->remote_ranks[l].native_rank = NULL;
              tgt_forward_search_data->remote_ranks[l].sending_rank = NULL;
              tgt_forward_search_data->remote_ranks[l].source_x_coord = NULL;
              tgt_forward_search_data->remote_ranks[l].source_y_coord = NULL;
              tgt_forward_search_data->remote_ranks[l].max_distance = NULL;
          }

          unsigned  index = tgt_forward_search_data->remote_ranks[l].num_source_cells;

          ENSURE_ARRAY_SIZE(tgt_forward_search_data->remote_ranks[l].global_source_ids,
                            tgt_forward_search_data->remote_ranks[l].global_source_ids_size,
                            index+1);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data->remote_ranks[l].global_target_ids,
                            tgt_forward_search_data->remote_ranks[l].global_target_ids_size,
                            index+1);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data->remote_ranks[l].native_rank,
                            tgt_forward_search_data->remote_ranks[l].native_rank_size,
                            index+1);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data->remote_ranks[l].sending_rank,
                            tgt_forward_search_data->remote_ranks[l].sending_rank_size,
                            index+1);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data->remote_ranks[l].source_x_coord,
                            tgt_forward_search_data->remote_ranks[l].source_x_coord_size,
                            index+1);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data->remote_ranks[l].source_y_coord,
                            tgt_forward_search_data->remote_ranks[l].source_y_coord_size,
                            index+1);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data->remote_ranks[l].max_distance,
                            tgt_forward_search_data->remote_ranks[l].max_distance_size,
                            index+1);

          tgt_forward_search_data->remote_ranks[l].max_distance[index]      = data->target_list[target_index].source[source_index].distance;
          tgt_forward_search_data->remote_ranks[l].global_source_ids[index] = data->target_list[target_index].source[source_index].global_source_id;
          tgt_forward_search_data->remote_ranks[l].global_target_ids[index] = data->global_target_ids[target_index];
          tgt_forward_search_data->remote_ranks[l].native_rank[index]       = data->target_list[target_index].source[source_index].rank;
          tgt_forward_search_data->remote_ranks[l].sending_rank[index]      = comm_rank;
          tgt_forward_search_data->remote_ranks[l].source_x_coord[index]    = data->target_list[target_index].source[source_index].coordinate_x;
          tgt_forward_search_data->remote_ranks[l].source_y_coord[index]    = data->target_list[target_index].source[source_index].coordinate_y;
          tgt_forward_search_data->remote_ranks[l].num_source_cells++;
          tgt_forward_search_data->num_total_cells++;

          data->target_list[target_index].source[source_index].status = CANDIDATE;
      }
  }
}

// -----------------------------------------------------------------------------

static void
pack_and_send_forward_request ( struct tgt_forward_search_data * tgt_forward_search_data,
                                struct search_data_spmap * data ) {

  struct interpolation_method_spmap * method;
  method = (struct interpolation_method_spmap*)(data->method_stack[0]);

  struct communicator * domain_comm =
      yac_get_domain_comm(yac_get_local_domain(method->search));

  unsigned num_sends = tgt_forward_search_data->num_remote_ranks;

  if ( num_sends > 0 )  {

      struct send_buffer * send_msg = NULL;
      send_msg = malloc(num_sends * sizeof(*send_msg));

      for ( unsigned l = 0; l < num_sends; ++l ) {
          send_msg[l].cbuffer           = NULL;
          send_msg[l].buffer_array_size = 0;
          send_msg[l].buffer_size       = 0;
          send_msg[l].position          = 0;
      }

      for ( unsigned l = 0 ; l < num_sends; ++l ) {

          // allocate sufficient memory

          send_msg[l].buffer_size +=
          yac_comm_pack_size(4 * tgt_forward_search_data->remote_ranks[l].num_source_cells, COMM_INT, domain_comm);
          send_msg[l].buffer_size +=
          yac_comm_pack_size(3 * tgt_forward_search_data->remote_ranks[l].num_source_cells, COMM_DBLE, domain_comm);

          ENSURE_ARRAY_SIZE(send_msg[l].cbuffer,
                            send_msg[l].buffer_array_size,
                            send_msg[l].buffer_size);

          // incrementally fill send buffer

          for ( unsigned n = 0; n < tgt_forward_search_data->remote_ranks[l].num_source_cells; ++n ) {

              // global source cell ID
              yac_comm_pack(&(tgt_forward_search_data->remote_ranks[l].global_source_ids[n]), 1, COMM_INT,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // global target cell ID
              yac_comm_pack(&(tgt_forward_search_data->remote_ranks[l].global_target_ids[n]), 1, COMM_INT,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // native rank of source cell
              yac_comm_pack(&(tgt_forward_search_data->remote_ranks[l].native_rank[n]), 1, COMM_INT,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // native rank of source cell
              yac_comm_pack(&(tgt_forward_search_data->remote_ranks[l].sending_rank[n]), 1, COMM_INT,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // current distance to target to beat
              yac_comm_pack(&(tgt_forward_search_data->remote_ranks[l].max_distance[n]), 1, COMM_DBLE,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // source x coordinate
              yac_comm_pack(&(tgt_forward_search_data->remote_ranks[l].source_x_coord[n]), 1, COMM_DBLE,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // source y coordinate
              yac_comm_pack(&(tgt_forward_search_data->remote_ranks[l].source_y_coord[n]), 1, COMM_DBLE,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);
          }

          // send data
          yac_comm_bsend(send_msg[l].cbuffer, send_msg[l].buffer_size, COMM_PACKED,
                         tgt_forward_search_data->remote_ranks[l].rank,
                         method->tags.spmap_forward_search, domain_comm);

          // send header
#ifdef DEBUG
          printf ("DEBUG: pack_and_send_forward_request "
                          "yac_comm_bsend tags.spmap_forward_search %d, size %d\n",
                          l, send_msg[l].buffer_size);
          printf ("DEBUG: pack_and_send_forward_request "
                          "yac_comm_bsend tags.header_spmap_forward_search size 3, %d\n", l);
#endif
          unsigned buffer[3];
          buffer[0] = 1; // 1 indicates search request, see recv_results_or_search_request_callback
          buffer[1] = send_msg[l].buffer_size;
          buffer[2] = tgt_forward_search_data->remote_ranks[l].num_source_cells;

          yac_comm_bsend ( buffer, 3,
                           COMM_UINT, tgt_forward_search_data->remote_ranks[l].rank,
                           method->tags.header_spmap_forward_search, domain_comm );
      }
      free (send_msg);
  }
}

// -----------------------------------------------------------------------------

static void
pack_and_send_reply_results ( struct tgt_reply_search_data tgt_reply_search_data,
                              struct search_data_spmap * data ) {

  struct interpolation_method_spmap * method;
  method = (struct interpolation_method_spmap*)(data->method_stack[0]);

  struct communicator * domain_comm =
      yac_get_domain_comm(yac_get_local_domain(method->search));

  int comm_rank = yac_get_comm_rank(domain_comm);

  unsigned num_sends = tgt_reply_search_data.num_remote_ranks;

  if ( num_sends > 0 )  {

      struct send_buffer * send_msg = NULL;

      send_msg = malloc(num_sends * sizeof(*send_msg));

      for ( unsigned l = 0; l < num_sends; ++l ) {
          send_msg[l].cbuffer           = NULL;
          send_msg[l].buffer_array_size = 0;
          send_msg[l].buffer_size       = 0;
          send_msg[l].position          = 0;

          // allocate sufficient memory

          send_msg[l].buffer_size +=
          yac_comm_pack_size(4 * tgt_reply_search_data.remote_ranks[l].num_source_cells, COMM_INT, domain_comm);

          send_msg[l].buffer_size +=
          yac_comm_pack_size(1 * tgt_reply_search_data.remote_ranks[l].num_source_cells, COMM_DBLE, domain_comm);

          ENSURE_ARRAY_SIZE(send_msg[l].cbuffer,
                            send_msg[l].buffer_array_size,
                            send_msg[l].buffer_size);

          // incrementally fill send buffer

          for ( unsigned n = 0; n < tgt_reply_search_data.remote_ranks[l].num_source_cells; ++n ) {

              // cell IDs
              yac_comm_pack(&(tgt_reply_search_data.remote_ranks[l].global_source_ids[n]), 1, COMM_INT,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              yac_comm_pack(&(tgt_reply_search_data.remote_ranks[l].global_target_ids[n]), 1, COMM_INT,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // status of source cell - safety dance, probably not needed
              yac_comm_pack(&(tgt_reply_search_data.remote_ranks[l].status[n]), 1, COMM_INT,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // rank which keeps the list
              yac_comm_pack(&(comm_rank), 1, COMM_INT,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);

              // current distance to target to beat
              yac_comm_pack(&(tgt_reply_search_data.remote_ranks[l].distance[n]), 1, COMM_DBLE,
                            send_msg[l].cbuffer, send_msg[l].buffer_size,
                            &send_msg[l].position, domain_comm);
          }
      }

      for ( unsigned l = 0; l < num_sends; ++l ) {

          // send data
          yac_comm_bsend(send_msg[l].cbuffer, send_msg[l].buffer_size, COMM_PACKED,
                         tgt_reply_search_data.remote_ranks[l].sending_rank,
                         method->tags.spmap_reply_results, domain_comm);

          // send header
#ifdef DEBUG
          printf ("DEBUG: pack_and_send_reply_request "
                          "yac_comm_bsend tags.spmap_reply_results %d, size %d\n",
                          l, send_msg[l].buffer_size);
          printf ("DEBUG: pack_and_send_reply_request "
                          "yac_comm_bsend tags.header_spmap_reply_results %d, size 3\n", l);
#endif
          unsigned buffer[3];
          buffer[0] = 0; // 0 indicates reply message, see recv_results_or_search_request_callback
          buffer[1] = send_msg[l].buffer_size;
          buffer[2] = tgt_reply_search_data.remote_ranks[l].num_source_cells;

          yac_comm_bsend ( buffer, 3,
                           COMM_UINT, tgt_reply_search_data.remote_ranks[l].sending_rank,
                           method->tags.header_spmap_reply_results, domain_comm );
          free (send_msg[l].cbuffer);
      }
      free (send_msg);
  }
}

// -----------------------------------------------------------------------------

static void
set_up_recv_results_or_search_request_callback (
   struct interpolation_method_spmap * method,
   struct search_data_spmap * data) {

#ifdef DEBUG
   printf ("DEBUG: set_up_recv_results_or_search_request_callback "
                   "tags.header_spmap_forward_search 3, method->finished %d\n",
                   method->finished);
#endif

   if (!method->finished)
      yac_comm_recv_callback(3, COMM_UINT, COMM_ANYSOURCE,
                             method->tags.header_spmap_forward_search,
                             yac_get_domain_comm(method->domain),
                             data, recv_results_or_search_request_callback,
                             NULL, MSG_PRIO_HIGH);
}
// -----------------------------------------------------------------------------

/**
 * Once all local work is done, i.e. all non-masked source cells
 * got assigned to a target cell, and duplicated target cells having
 * been removed we now check whether with the set distance we
 * touch the local halo; in this case we need to check neighbouring
 * source processes for even closer target cells.
 *
 * @param[in]  data              basic search data (see \ref search_data_spmap)
 */

static void
check_neighboring_source_processes ( struct search_data_spmap * data ) {

  struct interpolation_method_spmap * method;
  method = (struct interpolation_method_spmap*)(data->method_stack[0]);

  struct domain * domain = method->domain;

  unsigned num_subdomains = yac_get_num_subdomains(domain);

  struct tgt_forward_search_data * tgt_forward_search_data;
  tgt_forward_search_data = malloc( 1 * sizeof(*tgt_forward_search_data));

  tgt_forward_search_data->num_total_cells = 0;
  tgt_forward_search_data->num_remote_ranks = 0;
  tgt_forward_search_data->remote_ranks_array_size = 0;
  tgt_forward_search_data->remote_ranks = NULL;

  tgt_forward_search_data->remote_ranks = NULL;

#ifdef DEBUG
  printf ("DEBUG: check_neighboring_source_processes call halo check? %d %d\n",
                  num_subdomains,
                  data->size_of_target_list );
#endif

  // check whether we reach into the source grid halo
  for ( unsigned subdomain_id = 0; subdomain_id < num_subdomains; ++subdomain_id ) {

      struct halo_source_cell * list_of_halo_source_cells = NULL;
      unsigned num_halo_source_cells =
      get_halo_cells ( data, subdomain_id, &list_of_halo_source_cells );

      for ( unsigned n = 0; n < data->size_of_target_list; ++n ) {
          if ( data->target_list[n].source == NULL ) continue;
               check_touching_halo ( tgt_forward_search_data,
                                     data, n, num_halo_source_cells, list_of_halo_source_cells );
      }

      if ( list_of_halo_source_cells != NULL ) {
          free (list_of_halo_source_cells);
          list_of_halo_source_cells = NULL;
          num_halo_source_cells = 0;
      }

  }

  pack_and_send_forward_request ( tgt_forward_search_data, data );

  // TODO: implement corresponding finalising call
#ifdef DEBUG
   printf ("DEBUG: check_neighboring_source_processes "
                   "calling set_up_recv_results_or_search_request_callback\n");
#endif

  data->num_remote_ranks = tgt_forward_search_data->num_remote_ranks;

  // free local data
  for (unsigned l = 0; l < tgt_forward_search_data->num_remote_ranks; ++l) {
      free (tgt_forward_search_data->remote_ranks[l].global_source_ids);
      free (tgt_forward_search_data->remote_ranks[l].global_target_ids);
      free (tgt_forward_search_data->remote_ranks[l].max_distance);
      free (tgt_forward_search_data->remote_ranks[l].native_rank);
      free (tgt_forward_search_data->remote_ranks[l].sending_rank);
      free (tgt_forward_search_data->remote_ranks[l].source_x_coord);
      free (tgt_forward_search_data->remote_ranks[l].source_y_coord);
  }
  free (tgt_forward_search_data->remote_ranks);
  free (tgt_forward_search_data);

  set_up_recv_results_or_search_request_callback(method, data);
}

// The main routines
// -----------------------------------------------------------------------------

/**
 * generates the interpolation plan based on the results \n
 * uses a wpointsum as for the interpolation plan
 *
 * @param[in] data               basic search data (see \ref search_data_spmap)
 * @param[in] remote_points      global ids of source points, required for
 *                               the interpolation, that are located on
 *                               remote source domains
 * @param[in] num_remote_points  number of points in remote_points
 */

static struct interpolation_plan_element *
generate_interpolation_plan_spmap(struct search_data_spmap * data,
                                  int * remote_points,
                                  unsigned num_remote_points ) {

   unsigned i, j;

   struct interpolation_method_spmap * method_spmap;
   method_spmap = (struct interpolation_method_spmap*)(data->method_stack[0]);

   unsigned points_idx = method_spmap->points_idx;
   unsigned num_pointsets = method_spmap->num_pointsets;

   struct target_mapping * target_list = data->target_list;

   unsigned total_num_mapped_source_cells = 0;
   unsigned total_num_mapped_target_cells = data->num_mapped_target_cells[0];

   unsigned * num_src_per_tgt_array = malloc(data->size_of_target_list *
                                  sizeof(*num_src_per_tgt_array));

   for (i = 0; i < data->size_of_target_list; ++i) {
       total_num_mapped_source_cells = total_num_mapped_source_cells + target_list[i].num_sources;
     num_src_per_tgt_array[i] = 0;
   }

#ifdef DEBUG
   printf ("DEBUG: generate_interpolation_plan_spmap: size_of_target_list: %d\n",
                   data->size_of_target_list);
   printf ("DEBUG: generate_interpolation_plan_spmap: total_num_mapped_source_cells: %d\n",
                   total_num_mapped_source_cells);
   printf ("DEBUG: generate_interpolation_plan_spmap: num_remote_points: %d\n",
                   num_remote_points );
   printf ("DEBUG: generate_interpolation_plan_spmap: num_pointsets: %d\n",
                   num_pointsets);
   printf ("DEBUG: generate_interpolation_plan_spmap: points_idx: %d\n",
                   points_idx);
#endif
#ifdef DEBUG1
   for (i = 0; i < data->size_of_target_list; ++i) {
      for (j = 0; j < target_list[i].num_sources; ++j) {
          printf ("DEBUG: generate_interpolation_plan_spmap target list %d %d \n",
                          target_list[i].num_sources,
                          target_list[i].source[j].rank);
      }
   }
#endif

   unsigned * src_indices = malloc(3 * total_num_mapped_source_cells * sizeof(*src_indices));
   unsigned * curr_src_indices = src_indices;

   total_num_mapped_source_cells = 0;

   struct communicator * comm = yac_get_domain_comm(yac_get_local_domain(method_spmap->search));
   int comm_rank = yac_get_comm_rank(comm);

   for (i = 0; i < data->size_of_target_list; ++i) {
      for (j = 0; j < target_list[i].num_sources; ++j) {
         if ( target_list[i].source[j].rank != comm_rank ) {

              // source cell weights come from a remote rank

              int index = index_location_spmap ( num_remote_points, remote_points,
                                                 target_list[i].source[j].global_source_id );
              if (index == -1)
                yac_internal_abort_message("ERROR: could not find source point in remote data\n",
                                           __FILE__, __LINE__);

              curr_src_indices[0] = 0;
              curr_src_indices[1] = points_idx;
              curr_src_indices[2] = index;
#ifdef DEBUG
              printf ("DEBUG: generate_interpolation_plan_spmap remote results %d: %d %d %d %d \n",
                              data->global_target_ids[i],
                              curr_src_indices[0],
                              curr_src_indices[1],
                              curr_src_indices[2],
                              target_list[i].source[j].global_source_id);
#endif
          } else {

              // we have the source cell data in our own subdomain
              curr_src_indices[0] = target_list[i].source[j].subdomain_id + 1;
              curr_src_indices[1] = points_idx;
              curr_src_indices[2] = target_list[i].source[j].local_source_id;
#ifdef DEBUG
              printf ("DEBUG: generate_interpolation_plan_spmap local results %d %d: %d %d %d %d \n",
                              i, data->global_target_ids[i],
                              curr_src_indices[0],
                              curr_src_indices[1],
                              curr_src_indices[2],
                              target_list[i].source[j].global_source_id);
              fflush(stdout);
#endif
          }
          num_src_per_tgt_array[i] += 1;
          total_num_mapped_source_cells++;
          curr_src_indices += 3;
      }
   }

   // all data contribute with weight = 1.0
   // equivalent to a sum over all contributing source point values
#ifdef DEBUG
   printf ("DEBUG: generate_interpolation_plan_spmap: final total mapped source cells: %d\n",
                   total_num_mapped_source_cells );
   fflush(stdout);
#endif
   double * weights = (double *) malloc(total_num_mapped_source_cells * sizeof(*weights));

   for (i = 0; i < total_num_mapped_source_cells; ++i)
     weights[i] = 1.0;

   // generate a plan to execute the interpolation

   unsigned * num_remote_points_;

   num_remote_points_ = calloc(num_pointsets, sizeof(*num_remote_points_));
   num_remote_points_[points_idx] = num_remote_points;

   struct interpolation_plan_element * plan = malloc(1 * sizeof(*plan));

#ifdef DEBUG
   printf ("DEBUG: generate_interpolation_plan_spmap calling yac_init_interpolation_plan_element_wpointsum \n");
   printf ("DEBUG: generate_interpolation_plan_spmap data->size_of_target_list %d\n", data->size_of_target_list);
   printf ("DEBUG: generate_interpolation_plan_spmap total_num_mapped_target_cells %d\n", total_num_mapped_target_cells);
   printf ("DEBUG: generate_interpolation_plan_spmap data->num_mapped_target_cells[0] %d\n", data->num_mapped_target_cells[0]);

   fflush(stdout);
#endif

   // TODO use total_num_mapped_target_cells
   yac_init_interpolation_plan_element_wpointsum(plan, total_num_mapped_target_cells,
                                                 src_indices, num_src_per_tgt_array, weights,
                                                 num_remote_points_, num_pointsets);
   free(num_remote_points_);
   free(num_src_per_tgt_array);
   free(src_indices);
   free(weights);

   return plan;
}

// -----------------------------------------------------------------------------

/**
 * callback routine the is called once a finish message from another
 * source process is received
 */
static void
finish_barrier_callback(struct communicator * comm,
                        struct comm_message msg, void * user_data) {

   struct search_data_spmap * data;
   struct interpolation_method_spmap * method;

   data = (struct search_data_spmap *)user_data;

#ifdef DEBUG
   printf ("DEBUG: finish_barrier_callback %d\n", data->size_of_target_list);
   fflush(stdout);
#endif

   method = (struct interpolation_method_spmap *)(data->method_stack[0]);

   method->finished = 1;

   yac_comm_cancel_recv(comm, method->tags.header_spmap_forward_search);
   yac_comm_cancel_recv(comm, method->tags.header_spmap_1_exchange);
   yac_comm_cancel_recv(comm, method->tags.header_spmap_2_exchange);

#ifdef DEBUG
   printf ("DEBUG: finish_barrier_callback finishing\n" );
   fflush(stdout);
#endif

   if (method->finish_callback != NULL)
      method->finish_callback(method->finish_user_data);
}

// -----------------------------------------------------------------------------

struct interpolation_method *
yac_new_interpolation_method_spmap_mask(struct global_search * search,
                                        struct domain * domain,
                                        char const * stack_name,
                                        struct points *** points,
                                        struct mask *** masks,
                                        unsigned num_pointsets,
                                        unsigned points_idx,
                                        unsigned use_source_mask) {

   struct interpolation_method_spmap * method;

   method = malloc(1 * sizeof(*method));

   method->vtable = &interpolation_method_spmap_vtable;
   method->search = search;
   method->domain = domain;
   method->points = points;
   method->masks  = masks;
   method->num_pointsets = num_pointsets;
   method->finish_callback = NULL;
   method->finish_user_data = NULL;
   method->points_idx = points_idx;
   method->use_source_mask = use_source_mask;
   method->finished = 0;

   yac_init_interpolation_method((struct interpolation_method *)method, search);

   generate_interpolation_method_spmap_tag(method, stack_name);

   // ensure that the right point data is available

   if (num_pointsets == 0)
      yac_internal_abort_message ("ERROR(new_interpolation_method_spmap): missing "
                                  "data points.", __FILE__, __LINE__);

   if ((points_idx >= num_pointsets) || ((int)points_idx < 0))
      yac_internal_abort_message ("ERROR(new_interpolation_method_spmap): invalid "
                                  "points_idx.", __FILE__, __LINE__);

   if (points == NULL || points[0] == NULL || points[0][points_idx] == NULL)
      yac_internal_abort_message ("ERROR(new_interpolation_method_spmap): no point set "
                                  "data available", __FILE__, __LINE__);

   if (points[0][points_idx]->location != CELL)
      yac_internal_abort_message ("ERROR(new_interpolation_method_avg_mask): data points "
                                  "have wrong location type (needs to be CELL).",
                                  __FILE__, __LINE__);

   return (struct interpolation_method *)method;
}

// -----------------------------------------------------------------------------

struct interpolation_method *
yac_new_interpolation_method_spmap(struct global_search * search,
                                   struct domain * domain,
                                   char const * stack_name,
                                   struct points *** points,
                                   struct mask *** masks,
                                   unsigned num_pointsets,
                                   unsigned points_idx) {

   unsigned use_source_mask = 1;

   return (struct interpolation_method *)yac_new_interpolation_method_spmap_mask(
      search, domain, stack_name, points, masks, num_pointsets, points_idx,
      use_source_mask);
}

// -----------------------------------------------------------------------------

/**
 * Removes cells from the list of target cells (even if they could
 * be interpolated by the local process). This is because they are going
 * to be interpolated by another source process which might later
 * request some data from the local process to do the interpolation.
 *
 * @param[in] num_cells_to_be_removed  number of cells that are interpolated
 *                                     by another source process
 * @param[in] global_ids_to_be_removed array with global ids of target cells
 *                                     that are to be removed from the local list
 * @param[in] data                     basic search data (see \ref search_data_patch)
 *
 */

static void
remove_target_points ( unsigned num_targets_to_be_removed,
                       int * global_ids_to_be_removed,
                       struct search_data_spmap * data ) {

   unsigned i, j;

#ifdef DEBUG
   printf ("DEBUG: remove_target_points removes %d out of %d\n",
                   num_targets_to_be_removed, data->size_of_target_list);
#endif

   if (num_targets_to_be_removed > 0) {

      unsigned new_num_targets;

      // remove targets, which are interpolated by other source processes
      for (i = 0, new_num_targets = 0; i < data->size_of_target_list; ++i) {
         for (j = 0; j < num_targets_to_be_removed; ++j)
            if (global_ids_to_be_removed[j] == data->global_target_ids[i])
               break;

         // if the current target is not to be removed
         if (j >= num_targets_to_be_removed) {

            // if no targets have been removed yet -> the order in the arrays global_ids
            // x_coordinates and y_coordinates is still correct to this point
            if (i != new_num_targets) {

               data->target_list[new_num_targets] = data->target_list[i];

               data->global_target_ids[new_num_targets] = data->global_target_ids[i];
               data->target_x_coord[new_num_targets] = data->target_x_coord[i];
               data->target_y_coord[new_num_targets] = data->target_y_coord[i];

            }

            ++new_num_targets;

         } else {

            // if a target is to be removed
#ifdef DEBUG
            printf ("DEBUG: remove_target_points removes global target ID %d from list\n",
                            data->global_target_ids[i]);
#endif
            if ( data->target_list[i].source != NULL ) {
                //free (data->target_list[i].source);
                data->target_list[i].source = NULL;
                data->target_list[i].num_sources = 0;
                data->target_list[i].source_size = 0;
                data->target_list[i].cell_can_be_interpolated = 0;
            }
            if ( data->target_list[i].servant_ranks != NULL ) free (data->target_list[i].servant_ranks);
         }
      }

      // write back the data that was reduced by the cells that are interpolated by
      // another source process

      data->size_of_target_list = new_num_targets;
   }
}

// -----------------------------------------------------------------------------

/** reorders the arrays global_ids, x_coordinates and y_coordinates such
 * that the cells specified in the put_to_front array are at the
 * beginning of the three arrays
 *
 * @param[in] global_ids    list global_ids global target IDs that are to be removed
 * @param[in] x_coordinates list of x_coordinates that are to be removed
 * @param[in] y_coordinates list of y_coordinates that are to be removed
 * @param[in] target_list   target list which get reduced
 * @param[in] num_cells_to_front number of target cells to be removed
 *
 */

static void
reorder_target_points ( int * global_ids, double * x_coordinates, double * y_coordinates,
                        struct target_mapping * target_list, unsigned num_cells_to_front ) {
#ifdef DEBUG
   printf ("DEBUG: reorder_target_points %d\n", num_cells_to_front);
#endif
   unsigned i, j;

   for (i = 0; i < num_cells_to_front; ++i) {

      if ( !target_list[i].cell_can_be_interpolated ) {

         // find a cell to replace the current one
         for (j = i + 1;!target_list[j].cell_can_be_interpolated;++j);

         double temp_x, temp_y;
         int temp_id;
         struct target_mapping temp_target_list;

         temp_x = x_coordinates[i], x_coordinates[i] = x_coordinates[j], x_coordinates[j] = temp_x;
         temp_y = y_coordinates[i], y_coordinates[i] = y_coordinates[j], y_coordinates[j] = temp_y;

         temp_id = global_ids[i], global_ids[i] = global_ids[j], global_ids[j] = temp_id;
         temp_target_list = target_list[i];
         target_list[i]   = target_list[j];
         target_list[j]   = temp_target_list;
#ifdef DEBUG
         printf ("DEBUG: reorder_target_points %d %d %d %d\n", i, j, global_ids[i], target_list[i].num_sources);
#endif
      }
   }
}

// -----------------------------------------------------------------------------

static void
do_search_final_spmap ( struct search_data_spmap * data ) {
#ifdef DEBUG
  printf ("DEBUG: do_search_final_spmap start\n");
#endif

  unsigned i, n;

  struct interpolation_method_spmap * method;
  method = (struct interpolation_method_spmap*)(data->method_stack[0]);

  // remove all cells that are interpolated by other source processes

  yac_quicksort_index ( data->target_cell_ids_to_remove,
                        data->num_target_cell_ids_to_remove, NULL );

  remove_target_points ( data->num_target_cell_ids_to_remove,
                         data->target_cell_ids_to_remove, data );

  free(data->target_cell_ids_to_remove);

  // if not all cells can be interpolated

  unsigned num_mapped_target_cells = 0;
  for ( unsigned n = 0; n < data->size_of_target_list; ++n )
    if ( data->target_list[n].num_sources > 0 ) num_mapped_target_cells++;

  if (num_mapped_target_cells != data->size_of_target_list) {

     // The criteria for cell_can_be_interpolated needs to be revised
     // Note that masks of source cells are not yet communicated to the master
     // nor are they used or stored.

     // move cells to the end for further treatment that cannot be interpolated

     reorder_target_points ( data->global_target_ids, data->target_x_coord, data->target_y_coord,
                             data->target_list, num_mapped_target_cells );
  }

  data->num_mapped_target_cells[0] = num_mapped_target_cells;

  // detect local points for which the local_id and the subdomain_id is not known

  detect_local_points ( data );

  int * remote_points = NULL;
  int * remote_point_ranks = NULL;
  unsigned num_remote_points = 0;

  // Prepare information about source points required for the mapping that are not
  // locally available.

  check_for_remote_points ( &num_remote_points, &remote_points, &remote_point_ranks, data );

  //----------------------------------------------------------
  // generate a interpolation plan based on the collected data
  //----------------------------------------------------------
#ifdef DEBUG
  printf ("DEBUG: do_search_final_spmap generate_interpolation_plan_spmap\n");
#endif
  data->plan_stack[0] = generate_interpolation_plan_spmap ( data,
                                                            remote_points,
                                                            num_remote_points );

  // advance interpolation plan stack if an interpolation plan was generated

  if (data->plan_stack[0] != NULL) data->plan_stack++;

  unsigned num_pointsets;
  unsigned points_idx;

  points_idx = method->points_idx;
  num_pointsets = method->num_pointsets;

  // structure of data_request is given and cannot be modified

  method->data_request[0] = malloc(num_pointsets *
                                     sizeof(*(method->data_request[0])));

  method->data_request[0][points_idx].num_values = num_remote_points;
  method->data_request[0][points_idx].global_ids = remote_points;
  method->data_request[0][points_idx].ranks = remote_point_ranks;

  for (i = 0; i < num_pointsets; ++i) {
     if (i != points_idx) {
        method->data_request[0][i].num_values = 0;
        method->data_request[0][i].global_ids = NULL;
        method->data_request[0][i].ranks = NULL;
     }
  }

  for ( n = 0; n < data->size_of_target_list; ++n ) {
     if ( data->target_list[n].servant_ranks != NULL ) free(data->target_list[n].servant_ranks);
     if ( data->target_list[n].source        != NULL ) {
         //free(data->target_list[n].source);
         data->target_list[n].source = NULL;
         data->target_list[n].source_size = 0;
         data->target_list[n].num_sources = 0;
         data->target_list[n].cell_can_be_interpolated = 0;
     }
  }

  struct communicator * comm = yac_get_domain_comm(method->domain);

#ifdef DEBUG
  printf ("DEBUG: do_search_final_spmap calling yac_comm_barrier_callback\n");
#endif

  yac_comm_barrier_callback(method->tags.finished, comm, data,
                            finish_barrier_callback, MSG_PRIO_LOW);

  // call next interpolation method on stack

  if (data->method_stack[1] != NULL) {

      if ( data->size_of_target_list > 0 ) {
         free(data->target_list);
         data->size_of_target_list -= num_mapped_target_cells;
      }

      data->method_stack[1]->vtable->do_search ( data->method_stack+1, data->plan_stack,
                                                 data->global_target_ids+num_mapped_target_cells,
                                                 data->target_x_coord, data->target_y_coord,
                                                 data->tgt_location,
                                                 data->size_of_target_list,
                                                 data->num_mapped_target_cells+1,
                                                 method->data_request+1);
#ifdef DEBUG
      printf ("DEBUG: do_search_final_spmap calling method->finish_callback\n");
      fflush(stdout);
#endif
      if (method->finish_callback != NULL)
          method->finish_callback(method->finish_user_data);
  }

  // TODO: we still need to free(data) somewhere;

}

// -----------------------------------------------------------------------------

/**
 * callback routine to process a search request. It checks on the requested
 * source process whether this owns a target cell which is located closer
 * to the source than the one identified so far.
 *
 */

static void
recv_search_request_cont_callback(struct communicator * comm,
                                  struct comm_message msg,
                                  void * user_data) {

  struct temp_forward_search_data * temp_data =
     (struct temp_forward_search_data *)user_data;

  struct search_data_spmap * data = temp_data->data;

  unsigned num_src_points = temp_data->num_src_points;

  struct interpolation_method_spmap * method =
     (struct interpolation_method_spmap *)(data->method_stack[0]);

  free(temp_data);

  void * recv_buffer = msg.buffer;
  unsigned recv_buffer_size = msg.count;
  int position = 0;

  // TODO: make more functions to avoid redundant code (e.g. unpack)

  // unpack data

  unsigned * global_source_ids = malloc ( num_src_points * sizeof(global_source_ids) );
  unsigned * global_target_ids = malloc ( num_src_points * sizeof(global_target_ids) );
  int * native_rank       = malloc ( num_src_points * sizeof(native_rank) );
  int * sending_rank      = malloc ( num_src_points * sizeof(sending_rank) );
  int * status_array      = malloc ( num_src_points * sizeof(status_array) );
  double * max_distance   = malloc ( num_src_points * sizeof(max_distance) );
  double * source_x_coord = malloc ( num_src_points * sizeof(source_x_coord) );
  double * source_y_coord = malloc ( num_src_points * sizeof(source_y_coord) );

#ifdef DEBUG
  printf ("DEBUG: recv_search_request_cont_callback recv_buffer_size %d %d\n",
                  recv_buffer_size, num_src_points);
#endif
  for ( unsigned m = 0; m < num_src_points; ++m ) {

      // global source cell ID
      yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(global_source_ids[m]), 1,
                      COMM_INT, comm);

      // global target cell ID
      yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(global_target_ids[m]), 1,
                      COMM_INT, comm);

      // native rank of source cell
      yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(native_rank[m]), 1,
                      COMM_INT, comm);

      // rank from which the request was coming
      yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(sending_rank[m]), 1,
                      COMM_INT, comm);

      // current distance to target to beat
      yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(max_distance[m]), 1,
                      COMM_DBLE, comm);

      // source x coordinate
      yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(source_x_coord[m]), 1,
                      COMM_DBLE, comm);

      // source y coordinate
      yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(source_y_coord[m]), 1,
                      COMM_DBLE, comm);
  }

  struct communicator * domain_comm = yac_get_domain_comm(yac_get_local_domain(method->search));
  int comm_rank = yac_get_comm_rank(domain_comm);

  for ( unsigned m = 0; m < num_src_points; ++m )
    status_array[m] = EMPTY;

  // check received sources with locally available target cells

#ifdef DEBUG
  printf ("DEBUG: recv_search_request_cont_callback size or target list %d\n",
                  data->size_of_target_list);
#endif

  for (unsigned n = 0; n < data->size_of_target_list; ++n ) {
      if ( data->target_list[n].source == NULL ) {
           data->target_list[n].source_size = 0;
           data->target_list[n].num_sources = 0;
           data->target_list[n].cell_can_be_interpolated = 0;
      }
  }

  unsigned in_list = 0;
  unsigned n_target = 0;

  for ( unsigned m = 0; m < num_src_points; ++m ) {

      double source_xyz[3];
      LLtoXYZ( source_x_coord[m], source_y_coord[m], source_xyz );

      unsigned store_new_cell = 0;
      struct target_cell_results src_cell;

      src_cell.distance = max_distance[m];

      for (unsigned n = 0; n < data->size_of_target_list; ++n )
          for ( unsigned num_source = 0; num_source < data->target_list[n].num_sources; ++num_source )
              if ( !in_list ) in_list = data->target_list[n].source[num_source].global_source_id == global_source_ids[m];

      if ( !in_list ) {

          for (unsigned n = 0; n < data->size_of_target_list; ++n ) {

              double target_xyz[3];
              LLtoXYZ( data->target_x_coord[n], data->target_y_coord[n], target_xyz );

              double distance = get_vector_angle ( source_xyz, target_xyz );
#ifdef DEBUG
              printf ("DEBUG: recv_search_request_cont_callback distance %f %f, ID %d %d\n",
                              max_distance[m], distance,
                              data->global_target_ids[n],
                              global_source_ids[m]);
#endif
              if ( src_cell.distance > distance ||
                 ( src_cell.distance == distance &&
                     data->global_target_ids[n] < global_target_ids[m] ) ) {

                  src_cell.is_local = 0;
                  src_cell.local_source_id = -1;
                  src_cell.subdomain_id = -1;
                  src_cell.global_source_id = global_source_ids[m];
                  src_cell.native_rank = native_rank[m];
                  src_cell.rank = -1;
                  src_cell.distance = distance;
                  src_cell.status = FOUND;
                  src_cell.coordinate_x = source_x_coord[m];
                  src_cell.coordinate_y = source_y_coord[m];

                  status_array[m] = src_cell.status;
                  max_distance[m] = distance;
                  global_target_ids[m] = data->global_target_ids[n];

                  store_new_cell = 1;
                  n_target = n;
              }
          }
      }

      if ( store_new_cell ) {

          unsigned num_sources = data->target_list[n_target].num_sources;
          unsigned source_size = data->target_list[n_target].source_size;

          ENSURE_ARRAY_SIZE ( data->target_list[n_target].source,
                              source_size,
                              num_sources+1 );
#ifdef DEBUG
          printf ("DEBUG: recv_search_request_cont_callback "
                          "store new target %d for source cell %d in list %d\n",
                          data->global_target_ids[n_target],
                          src_cell.global_source_id, n_target);
#endif
          data->target_list[n_target].source[num_sources] = src_cell;
          data->target_list[n_target].cell_can_be_interpolated = 1;
          data->target_list[n_target].num_sources++;
          data->target_list[n_target].source_size = source_size;
      }
  }

  // inform sender of request about results (FOUND or EMPTY)

  struct tgt_reply_search_data tgt_reply_search_data;

  tgt_reply_search_data.num_remote_ranks = 1;
  tgt_reply_search_data.remote_ranks_array_size = 1;
  tgt_reply_search_data.remote_ranks = malloc ( 1 * sizeof(*(tgt_reply_search_data.remote_ranks)) );

  tgt_reply_search_data.remote_ranks[0].sending_rank = sending_rank[0];

  for ( unsigned m = 1; m < num_src_points; ++m ) {

      if ( sending_rank[m-1] != sending_rank[m] )
        yac_internal_abort_message("ERROR(recv_search_request_cont_callback): "
                                   "inconsistent ranks\n", __FILE__, __LINE__);
      // consider only remote ranks
      if ( comm_rank == sending_rank[m] )
        yac_internal_abort_message("ERROR(recv_search_request_cont_callback): "
                                   "not prepared to communicate with oneself\n", __FILE__, __LINE__);
  }

  tgt_reply_search_data.remote_ranks[0].native_rank = native_rank[0];

  tgt_reply_search_data.remote_ranks[0].num_source_cells       = num_src_points;
  tgt_reply_search_data.remote_ranks[0].global_source_ids_size = num_src_points;
  tgt_reply_search_data.remote_ranks[0].global_target_ids_size = num_src_points;
  tgt_reply_search_data.remote_ranks[0].distance_size          = num_src_points;
  tgt_reply_search_data.remote_ranks[0].status_size            = num_src_points;

  tgt_reply_search_data.remote_ranks[0].global_source_ids =
      malloc ( num_src_points * sizeof(*(tgt_reply_search_data.remote_ranks[0].global_source_ids)) );
  tgt_reply_search_data.remote_ranks[0].global_target_ids =
      malloc ( num_src_points * sizeof(*(tgt_reply_search_data.remote_ranks[0].global_target_ids)) );
  tgt_reply_search_data.remote_ranks[0].distance =
      malloc ( num_src_points * sizeof(*(tgt_reply_search_data.remote_ranks[0].distance)) );
  tgt_reply_search_data.remote_ranks[0].status =
      malloc ( num_src_points * sizeof(*(tgt_reply_search_data.remote_ranks[0].status)) );

  for ( unsigned m = 0; m < num_src_points; ++m ) {
      tgt_reply_search_data.remote_ranks[0].distance[m]          = max_distance[m];
      tgt_reply_search_data.remote_ranks[0].global_source_ids[m] = global_source_ids[m];
      tgt_reply_search_data.remote_ranks[0].global_target_ids[m] = global_target_ids[m];
      tgt_reply_search_data.remote_ranks[0].status[m]            = status_array[m];
  }

  pack_and_send_reply_results ( tgt_reply_search_data, data );

  // free local memory

  free(global_source_ids);
  free(global_target_ids);
  free(native_rank);
  free(sending_rank);
  free(status_array);
  free(max_distance);
  free(source_x_coord);
  free(source_y_coord);

  for (unsigned l = 0; l < tgt_reply_search_data.num_remote_ranks; ++l) {
      free (tgt_reply_search_data.remote_ranks[l].distance);
      free (tgt_reply_search_data.remote_ranks[l].global_source_ids);
      free (tgt_reply_search_data.remote_ranks[l].global_target_ids);
      free (tgt_reply_search_data.remote_ranks[l].status);
  }
  free (tgt_reply_search_data.remote_ranks);

  // set up new request
#ifdef DEBUG
   printf ("DEBUG: recv_search_request_cont_callback "
                   "calling set_up_recv_results_or_search_request_callback\n");
#endif
  set_up_recv_results_or_search_request_callback ( method, data );

}

/**
 * callback routine that receives and processes a forwarded search requests
 */

static void
recv_search_request_callback(struct communicator * comm,
                             struct comm_message msg,
                             void * user_data) {

   struct search_data_spmap * data =
      (struct search_data_spmap *)user_data;

   struct interpolation_method_spmap * method =
      (struct interpolation_method_spmap *)(data->method_stack[0]);

   struct temp_forward_search_data * temp_data = malloc(1 * sizeof(*temp_data));

   unsigned buffer_size = ((unsigned *)(msg.buffer))[0];
   unsigned num_src_points = ((unsigned *)(msg.buffer))[1];

#ifdef DEBUG
   printf ("DEBUG: recv_search_request_callback msg.buffer %d %d \n",
                   ((unsigned *)(msg.buffer))[0], num_src_points);
#endif

   temp_data->data = data;
   temp_data->num_src_points = num_src_points;

#ifdef DEBUG
   printf ("DEBUG: recv_search_request_callback tags.spmap_forward_search %d\n",
                   buffer_size);
#endif
   yac_comm_recv_callback(buffer_size, COMM_PACKED, msg.src_rank,
                          method->tags.spmap_forward_search, comm, temp_data,
                          recv_search_request_cont_callback, NULL,
                          MSG_PRIO_HIGH);
}

// -----------------------------------------------------------------------------

/**
 * this is a callback routine, which is called once the results from a forwarded
 * have been received
 */

static void
recv_results_cont_callback(struct communicator * comm, struct comm_message msg,
                           void * user_data) {

   struct temp_forward_search_data * temp_data =
     (struct temp_forward_search_data *)user_data;

   struct search_data_spmap * data = temp_data->data;

   struct interpolation_method_spmap * method;

   method = (struct interpolation_method_spmap *)(data->method_stack[0]);

   unsigned num_src_points = temp_data->num_src_points;

   free(temp_data);

   void * recv_buffer = msg.buffer;
   unsigned recv_buffer_size = msg.count;
   int position = 0;

   // unpack data
#ifdef DEBUG
       printf ("DEBUG: recv_results_cont_callback buffer size %d and num sources %d\n",
                       recv_buffer_size, num_src_points);
#endif

   int * global_source_ids = malloc ( num_src_points * sizeof(global_source_ids) );
   int * global_target_ids = malloc ( num_src_points * sizeof(global_target_ids) );
   int * status_array = malloc ( num_src_points * sizeof(status_array) );
   int * list_rank = malloc ( num_src_points * sizeof(list_rank) );
   double * distances = malloc ( num_src_points * sizeof(distances) );

   for ( unsigned n = 0; n < num_src_points; ++n ) {

       // global source cell ID
       yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(global_source_ids[n]), 1,
                       COMM_INT, comm);

       yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(global_target_ids[n]), 1,
                       COMM_INT, comm);

       // global source cell ID
       yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(status_array[n]), 1,
                       COMM_INT, comm);

       // rank of returning source ID
       yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(list_rank[n]), 1,
                       COMM_INT, comm);

       // distances
       yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(distances[n]), 1,
                       COMM_DBLE, comm);
   }

   // update local target-to-source list

   if ( data->size_of_target_list == 0 ) {
#ifdef DEBUG
       printf ("DEBUG: recv_results_cont_callback zero target list results\n");
#endif
       for ( unsigned i = 0; i < data->size_of_answer_list; ++i ) {
           for ( unsigned n = 0; n < num_src_points; ++n ) {
               if ( data->tgt_collect_answer[i].global_source_id == global_source_ids[n] ) {
                    if ( data->tgt_collect_answer[i].distance > distances[n] ||
                       ( data->tgt_collect_answer[i].distance == distances[n] &&
                         data->tgt_collect_answer[i].global_target_id > global_target_ids[n] ) ) {
                         data->tgt_collect_answer[i].rank = list_rank[n];
                         data->tgt_collect_answer[i].global_target_id = global_target_ids[n];
                         data->tgt_collect_answer[i].distance = distances[n];
                    }
#ifdef DEBUG
                    printf ("DEBUG: recv_results_cont_callback zero list %d %d %d %f\n",
                                    data->tgt_collect_answer[i].global_source_id,
                                    data->tgt_collect_answer[i].global_target_id,
                                    data->tgt_collect_answer[i].rank,
                                    data->tgt_collect_answer[i].distance);
#endif
               }
           }
       }
       data->num_answers_to_collect--;

       if ( data->num_answers_to_collect > 0 )
           recv_results_callback ( comm, msg, user_data );
   }

   for (unsigned n = 0; n < data->size_of_target_list; ++n ) {

       struct target_mapping target_list = ((struct target_mapping *)(data->target_list))[n];

       if ( target_list.source == NULL ) continue;

       for ( unsigned l = 0; l < num_src_points; ++l ) {

           for ( unsigned m = 0; m < target_list.num_sources; ++m ) {

               // we need to check the distance again as in a multi-forward answer
               // some ranks may have already provided some valid information

               if ( target_list.source[m].global_source_id == global_source_ids[l] ) {

                   if ( status_array[l] == FOUND ) {

                       // we can erase this entry from the list
                       for ( unsigned m1 = m; m1 < target_list.num_sources - 1; ++m1 )
                           target_list.source[m1] = target_list.source[m1+1];
                       target_list.num_sources--;

                       if ( target_list.num_sources == 0 ) {
                           //free (target_list.source);
                           target_list.source = NULL;
                           target_list.source_size = 0;
                           target_list.cell_can_be_interpolated = 0;
                       }
                   }
                   continue;
               }
           }
       }
   }

   // free local memory

   free(global_source_ids);
   free(global_target_ids);
   free(distances);
   free(status_array);
   free(list_rank);

   // set up new request
#ifdef DEBUG
   printf ("DEBUG: recv_results_cont_callback "
                   "calling set_up_recv_results_or_search_request_callback\n");
#endif
   set_up_recv_results_or_search_request_callback(method, data);
}

// -----------------------------------------------------------------------------

/**
 * this is a callback routine, which is called once the replies for
 * zero target lists have been answered to receive information about
 * who has the final control.
 */

static void
recv_master_cont_callback(struct communicator * comm, struct comm_message msg,
                          void * user_data) {

  struct temp_forward_search_data * temp_data =
      (struct temp_forward_search_data *)user_data;

  struct search_data_spmap * data = temp_data->data;

  unsigned num_src_points = temp_data->num_src_points;

  free(temp_data);

  void * recv_buffer = msg.buffer;
  unsigned recv_buffer_size = msg.count;
  int position = 0;

  // unpack data
#ifdef DEBUG
  printf ("DEBUG: recv_master_cont_callback buffer size %d and num sources %d\n",
                  recv_buffer_size, num_src_points);
#endif

  int * global_source_ids = malloc ( num_src_points * sizeof(global_source_ids) );

  for ( unsigned n = 0; n < num_src_points; ++n )
    yac_comm_unpack(recv_buffer, recv_buffer_size, &position, &(global_source_ids[n]), 1,
                    COMM_INT, comm);

  // update local target-to-source list

  for (unsigned n = 0; n < data->size_of_target_list; ++n ) {

      struct target_mapping target_list = ((struct target_mapping *)(data->target_list))[n];

      if ( target_list.source == NULL ) continue;

      for ( unsigned l = 0; l < num_src_points; ++l ) {

          unsigned num_removed_sources = 0;

          for ( unsigned m = 0; m < target_list.num_sources; ++m ) {

              if ( target_list.source[m].global_source_id == global_source_ids[l] ) {

                  // we can erase this entry from the list
                  for ( unsigned m1 = m; m1 < target_list.num_sources - 1; ++m1 )
                    target_list.source[m1] = target_list.source[m1+1];
                  num_removed_sources++;
                  continue; // we assume that a global source ID is contained only once
              }
          }
          target_list.num_sources -= num_removed_sources;

          if ( target_list.num_sources == 0 ) {
              //free(target_list.source);
              target_list.source = NULL;
              target_list.source_size = 0;
              target_list.cell_can_be_interpolated = 0;
          }
      }
  }
  free(global_source_ids);
}

// -----------------------------------------------------------------------------

static void
recv_results_callback(struct communicator * comm, struct comm_message msg,
                      void * user_data) {

   struct search_data_spmap * data =
      (struct search_data_spmap *)user_data;

   struct interpolation_method_spmap * method =
      (struct interpolation_method_spmap *)(data->method_stack[0]);

   struct temp_forward_search_data * temp_data = malloc(1 * sizeof(*temp_data));

   unsigned buffer_size = ((unsigned *)(msg.buffer))[1];
   temp_data->data = data;
   temp_data->num_src_points = ((unsigned *)(msg.buffer))[2];

#ifdef DEBUG
   printf ("DEBUG: recv_results_callback tags.spmap_reply_results %d\n",
                   buffer_size);
#endif
   yac_comm_recv_callback(buffer_size, COMM_PACKED, msg.src_rank,
                          method->tags.spmap_reply_results, comm, temp_data,
                          recv_results_cont_callback, NULL, MSG_PRIO_HIGH);
}

// -----------------------------------------------------------------------------

static void
recv_master_callback(struct communicator * comm, struct comm_message msg,
                      void * user_data) {

   struct search_data_spmap * data =
      (struct search_data_spmap *)user_data;

   struct interpolation_method_spmap * method =
      (struct interpolation_method_spmap *)(data->method_stack[0]);

   struct temp_forward_search_data * temp_data = malloc(1 * sizeof(*temp_data));

   unsigned buffer_size = ((unsigned *)(msg.buffer))[0];
   temp_data->data = data;
   temp_data->num_src_points = ((unsigned *)(msg.buffer))[1];

#ifdef DEBUG
   printf ("DEBUG: recv_results_callback tags.spmap_set_master %d from rank %d\n",
                   buffer_size, msg.src_rank);
#endif
   yac_comm_recv_callback(buffer_size, COMM_PACKED, msg.src_rank,
                          method->tags.spmap_set_master, comm, temp_data,
                          recv_master_cont_callback, NULL, MSG_PRIO_HIGH);
}

// -----------------------------------------------------------------------------

static void
recv_results_or_search_request_callback(struct communicator * comm,
                                        struct comm_message msg,
                                        void * user_data) {

   struct comm_message temp_msg = msg;

   unsigned msg_type = *(unsigned*)(temp_msg.buffer);

   unsigned * temp = (unsigned*)(temp_msg.buffer);
   temp_msg.buffer = ++temp;
   temp_msg.count--;
#ifdef DEBUG
   printf ("DEBUG: recv_results_or_search_request_callback msg_type %d\n",
                   msg_type);
#endif

   switch (msg_type) {

      case (0) :
      {
         recv_results_callback(comm, temp_msg, user_data);
         break;
      }
      case (1) :
      {
         recv_search_request_callback(comm, temp_msg, user_data);
         break;
      }
      case (2) :
      {
         recv_master_callback(comm, temp_msg, user_data);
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

// -----------------------------------------------------------------------------

/** remove duplicated temporary source entries and those
 *  which have been marked as local_source_id = -1
 *
 */

static void
remove_source ( struct target_cell_results *sources, unsigned *num_sources ) {

   unsigned i;
   unsigned nSourceCells = *num_sources;
   unsigned new_num_sources = 0;

   if ( nSourceCells == 0 ) return;

   // remove sources with local_source_id == -1

   for (i = 0; i < nSourceCells; ++i) {
     if ( sources[i].local_source_id != -1) {
         if (i != new_num_sources)
            sources[new_num_sources] = sources[i];
         new_num_sources++;
     }
   }
#ifdef DEBUG
   int removed_source = *num_sources - new_num_sources;
   if ( removed_source > 0 )
     printf ("DEBUG: remove_source removed %d sources \n", removed_source);
#endif
   *num_sources = new_num_sources;
}

// -----------------------------------------------------------------------------

static void
do_search_spmap_continue ( struct search_data_spmap * user_data ) {

  // 2nd part
  //
  // once all spmap cells have been received by recv_callback_spmap_cells
  // the spmap cell list shall be complete.
  // now we can check whether the source cell information is complete for the
  // target cells. The master ranks send back a list of target cells, which can
  // be processed (are accepted) by the master. Thus, these can be erased on the
  // servant side (see recv_callback_accepts)

#ifdef DEBUG
  printf ("DEBUG: do_search_spmap_continue %d\n", user_data->size_of_target_list);
  fflush(stdout);
#endif
  int n, m, i;

  int * sends_rank_list = NULL;
  struct send_buffer * send_msg = NULL;

  unsigned num_sends = 0;
  int sends_rank_list_size = 0;

  check_neighboring_source_processes ( user_data );

  user_data->num_mapped_target_cells[0] = 0;

  if ( user_data->target_list == NULL ) return;

  struct target_mapping * target_list = user_data->target_list;
  struct interpolation_method_spmap * method =
    (struct interpolation_method_spmap *) (user_data->method_stack[0]);
  struct communicator * comm = yac_get_domain_comm(yac_get_local_domain(method->search));
  int comm_rank = yac_get_comm_rank(comm);

#ifdef DEBUG
  printf ("DEBUG: do_search_spmap_continue size_of_target_list %d\n",
                  user_data->size_of_target_list);
#endif

  for ( n = 0; n < user_data->size_of_target_list; ++n ) {

#ifdef DEBUG1
    printf ("DEBUG: do_search_spmap_continue ranks %d %d\n",
                    target_list[n].master_rank, comm_rank);
#endif

    if ( target_list[n].master_rank == comm_rank ) {

      for ( m = 0; m < target_list[n].num_other_src_ranks; ++m ) {

        ENSURE_ARRAY_SIZE ( sends_rank_list, sends_rank_list_size, num_sends+1 );

        insertion_sort_int ( target_list[n].servant_ranks[m],
                             sends_rank_list, &num_sends );
      }
    }
  }

#ifdef DEBUG1
  printf ("DEBUG: do_search_spmap_continue num_sends %d\n", num_sends);
#endif

  send_msg = malloc(num_sends * sizeof(*send_msg));

  for ( i = 0; i < num_sends; ++i ) {
    send_msg[i].ibuffer          = NULL;
    send_msg[i].buffer_size      = 0;
    send_msg[i].num_target_cells = 0;
  }

  for ( n = 0; n < user_data->size_of_target_list; ++n ) {

      if ( target_list[n].master_rank == comm_rank ) {

          // handling of target points that can be interpolated

          for ( m = 0; m < target_list[n].num_other_src_ranks; ++m ) {

              int index = index_location_spmap ( num_sends,
                                                 sends_rank_list,
                                                 target_list[n].servant_ranks[m] );

              ENSURE_ARRAY_SIZE ( send_msg[index].ibuffer,
                                  send_msg[index].buffer_size,
                                  send_msg[index].num_target_cells + 1 );

              // store target cell IDs which can be erased on the servant side in send buffer

              send_msg[index].ibuffer[send_msg[index].num_target_cells++] =
                  user_data->global_target_ids[n];
          }
          // reorder sources in accordance with increasing source cell id

          unsigned reorder = 0;

          for ( i = 1; i < target_list[n].num_sources; ++i )
            if ( target_list[n].source[i].global_source_id <=
                 target_list[n].source[i-1].global_source_id ) reorder = 1;

          if ( reorder == 1 )
            qsort(target_list[n].source, target_list[n].num_sources,
                  sizeof(*(target_list[n].source)), compare_sources);

          int last_valid_id = -1;

          for (i = 0; i < target_list[n].num_sources; ++i) {
#ifdef DEBUG1
              printf ("DEBUG: do_search_spmap_continue last_valid_id %d %d\n",
                              target_list[n].source[i].global_source_id, last_valid_id);
#endif
              if ( target_list[n].source[i].global_source_id == last_valid_id ) {
                   target_list[n].source[i].local_source_id = -1;
              } else {
                  last_valid_id = target_list[n].source[i].global_source_id;
              }
          }
          for ( i = 0; i < target_list[n].num_sources; ++i )
              remove_source ( target_list[n].source,
                             &target_list[n].num_sources );

          if ( target_list[n].num_sources == 0 ) {
              //free(target_list.source);
              target_list[n].source = NULL;
              target_list[n].source_size = 0;
              target_list[n].cell_can_be_interpolated = 0;
          }
      }
  }

  // send target IDs that can be treated
  for ( i = 0; i < num_sends; ++i ) {
#ifdef DEBUG1
     printf ("DEBUG: do_search_spmap_continue send_msg[%d].num_target_cells %d\n",
                    i, send_msg[i].num_target_cells);
#endif
     // send data before sending header, this does not give a
     // conflict as messages are identified by their tag.

     if ( send_msg[i].num_target_cells > 0 ) {
#ifdef DEBUG
       printf ("DEBUG: do_search_spmap_continue "
                       "yac_comm_bsend tags.accepts_exchange %d, size %d\n",
                       i, send_msg[i].num_target_cells);
#endif
       yac_comm_bsend ( send_msg[i].ibuffer, send_msg[i].num_target_cells, COMM_INT, sends_rank_list[i],
                       method->tags.accepts_exchange, comm );
     }

     // send header
#ifdef DEBUG
     printf ("DEBUG: do_search_spmap_continue "
                    "yac_comm_bsend tags.header_spmap_2_exchange %d, size 1\n", i);
#endif
     yac_comm_bsend ( &send_msg[i].num_target_cells, 1, COMM_UINT, sends_rank_list[i],
                      method->tags.header_spmap_2_exchange, comm );
   }

  for ( i = 0; i < num_sends; ++i )
      free(send_msg[i].ibuffer);
  free(send_msg);

  free(sends_rank_list);
}

// -----------------------------------------------------------------------------

static void
recv_callback_spmap_targets_cont ( struct communicator * comm,
                                   struct comm_message msg,
                                   void * user_data ) {

  struct temp_recv_spmap_targets * temp_data =
    (struct temp_recv_spmap_targets *)user_data;

  struct search_data_spmap * data = temp_data->data;

  struct interpolation_method_spmap * method =
    (struct interpolation_method_spmap*)(data->method_stack[0]);

  unsigned num_target_cells   = temp_data->num_target_cells;

  free(temp_data);

  unsigned i, n;
  unsigned offset = 0;
  int position = 0;
#ifdef DEBUG
  printf ("DEBUG: recv_callback_spmap_targets_cont num_target_cells %d\n",
                  num_target_cells);
  fflush(stdout);
#endif
  for ( n = 0; n < num_target_cells; ++n ) {

     unsigned m;
     int target_cell_id;
     int num_sources;

     yac_comm_unpack(msg.buffer, msg.count, &position,
                     &target_cell_id, 1, COMM_INT, comm);

     yac_comm_unpack(msg.buffer, msg.count, &position,
                     &num_sources, 1, COMM_INT, comm);
#ifdef DEBUG
     printf ("DEBUG: recv_callback_spmap_targets_cont unpack %d source(s) for target ID %d\n",
                     num_sources, target_cell_id);
#endif
     for ( m = 0; m < data->size_of_target_list; ++m )
       if ( target_cell_id == data->global_target_ids[m] ) break;

     if ( m == data->size_of_target_list ) continue;

     // increase size of data->target_list[m].sources

     ENSURE_ARRAY_SIZE ( data->target_list[m].source,
                         data->target_list[m].source_size,
                         data->target_list[m].num_sources+num_sources );

     offset = data->target_list[m].num_sources;
     data->target_list[m].num_sources += num_sources;
     data->target_list[m].cell_can_be_interpolated = 1;

     for ( i = 0; i < num_sources; ++i ) {

        yac_comm_unpack(msg.buffer, msg.count, &position,
                        &(data->target_list[m].source[offset+i].native_rank),
                        1, COMM_INT, comm);
        yac_comm_unpack(msg.buffer, msg.count, &position,
                        &(data->target_list[m].source[offset+i].global_source_id),
                        1, COMM_INT, comm);
        yac_comm_unpack(msg.buffer, msg.count, &position,
                        &(data->target_list[m].source[offset+i].coordinate_x),
                        1, COMM_DBLE, comm);
        yac_comm_unpack(msg.buffer, msg.count, &position,
                        &(data->target_list[m].source[offset+i].coordinate_y),
                        1, COMM_DBLE, comm);
        yac_comm_unpack(msg.buffer, msg.count, &position,
                        &(data->target_list[m].source[offset+i].distance),
                        1, COMM_DBLE, comm);

        data->target_list[m].source[offset+i].local_source_id = -2;
        data->target_list[m].source[offset+i].rank = -1;
        data->target_list[m].source[offset+i].status = FOUND;
#ifdef DEBUG
        printf ("DEBUG: recv_callback_spmap_targets_cont target ID %d has %d sources\n",
                        data->global_target_ids[m], offset);
        printf ("DEBUG: recv_callback_spmap_targets_cont target ID %d : "
                        "unpack source ID %d with ranks %d %d\n",
                        data->global_target_ids[m],
                        data->target_list[m].source[offset+i].global_source_id,
                        data->target_list[m].source[offset+i].native_rank,
                        data->target_list[m].source[offset+i].rank);
#endif
     }
  }

  // receive next header message

  // Even though the following part looks rather simple, you have to be really
  // careful when changing it!
  //
  // do_search_final_spmap has to be called once all accept messages and all
  // spmap_targets messages have been received. It is only allowed to be called
  // ONCE by EITHER recv_callback_accepts or recv_callback_spmap_targets. It is
  // possible that both routines are on the stack. So you have to ensure, that
  // only one call on the stack sees:
  //
  //   "data->num_accepts_messages_to_receive == 0 &&
  //    data->num_spmap_target_messages_to_receive == 0"
  //
  // On the other hand you also have to ensure that when calling
  // comm_recv_callback the respective message counter
  // (num_accepts_messages_to_receive or num_spmap_target_messages_to_receive)
  // is correct. Otherwise comm_recv_callback will be called to often,
  // which causes a deadlock in enddef_interpolation_method_spmap.

  if ( data->num_spmap_target_messages_to_receive > 1 ) {

    data->num_spmap_target_messages_to_receive--;
#ifdef DEBUG
    printf ("DEBUG: recv_callback_spmap_targets_cont "
                    "comm_recv_callback tags.header_spmap_1_exchange 2\n");
    fflush(stdout);
#endif
    yac_comm_recv_callback ( 2, COMM_UINT, COMM_ANYSOURCE,
                             method->tags.header_spmap_1_exchange,
                             comm, data, recv_callback_spmap_targets, NULL,
                             MSG_PRIO_HIGH );

  } else {

    // num_spmap_target_messages_to_receive must be decreased after
    // do_search_spmap_continue was called, because
    // otherwise it would be possible that recv_callback_accepts might call
    // do_search_final_spmap before do_search_spmap_continue
    // was finished, which is mandatory

#ifdef DEBUG
  printf ("DEBUG: recv_callback_spmap_targets_cont calling do_search_spmap_continue \n");
  fflush(stdout);
#endif
   do_search_spmap_continue ( data );

    data->num_spmap_target_messages_to_receive--;

    if ( data->num_accepts_messages_to_receive == 0 &&
         data->num_spmap_target_messages_to_receive == 0 )
      do_search_final_spmap ( data );
  }
}

// -----------------------------------------------------------------------------

static void
recv_callback_spmap_targets ( struct communicator * comm,
                              struct comm_message msg,
                              void * user_data ) {

  unsigned num_target_cells   = ((unsigned *)(msg.buffer))[0];
  unsigned packed_buffer_size = ((unsigned *)(msg.buffer))[1];

  struct search_data_spmap * data = (struct search_data_spmap*) user_data;
  struct interpolation_method_spmap * method =
    (struct interpolation_method_spmap*)(data->method_stack[0]);

  struct temp_recv_spmap_targets * temp_data = malloc(1 * sizeof(*temp_data));

  temp_data->data = data;
  temp_data->num_target_cells  = num_target_cells;
#ifdef DEBUG
  printf ("DEBUG: recv_callback_spmap_targets %d\n", packed_buffer_size );
#endif
  if ( packed_buffer_size > 0 ) {

    // receive owners (ranks) of source cell IDs, source cell IDs, and number of
    // vertices per source cell
#ifdef DEBUG
    printf ("DEBUG: recv_callback_spmap_targets "
                    "comm_recv_callback tags.spmap_target_exchange %d\n",
                     packed_buffer_size);
#endif
    yac_comm_recv_callback(packed_buffer_size, COMM_PACKED, msg.src_rank,
                           method->tags.spmap_target_exchange, comm,
                           temp_data, recv_callback_spmap_targets_cont, NULL,
                           MSG_PRIO_HIGH);
  } else {

    if ( data->num_spmap_target_messages_to_receive > 1 )
        data->num_spmap_target_messages_to_receive--;

    struct comm_message temp_msg = msg;
    temp_msg.buffer = malloc(0);
    temp_msg.type = COMM_PACKED;
    temp_msg.count = 0;
    temp_msg.tag = method->tags.spmap_target_exchange;
    recv_callback_spmap_targets_cont(comm, temp_msg, temp_data);
    free(temp_msg.buffer);
  }
}

// -----------------------------------------------------------------------------

static void
recv_callback_accepts_cont ( struct communicator * comm,
                             struct comm_message message,
                             void * user_data ) {

  struct search_data_spmap * data = (struct search_data_spmap*) user_data;
  struct interpolation_method_spmap * method =
    (struct interpolation_method_spmap*)(data->method_stack[0]);

  unsigned num_target_cells = message.count;

  // receive list of target cell IDs that can be processed by the master
#ifdef DEBUG
  printf ("DEBUG: recv_callback_accepts_cont: num_target_cells is %d\n",
                  num_target_cells );
#endif
  if ( num_target_cells > 0 ) {

    data->target_cell_ids_to_remove = realloc(data->target_cell_ids_to_remove,
                                             (data->num_target_cell_ids_to_remove +
                                              num_target_cells) *
                                              sizeof(*(data->target_cell_ids_to_remove)));

    memcpy(data->target_cell_ids_to_remove +
           data->num_target_cell_ids_to_remove, message.buffer,
           num_target_cells * sizeof(*(data->target_cell_ids_to_remove)));

    data->num_target_cell_ids_to_remove += num_target_cells;
  }

  // send the next header message

  // Even though the following part looks rather simple, you have to be really
  // careful when changing it!
  //
  // do_search_final_spmap has to be called once all accept messages and all
  // spmap_cell messages have been received. It is only allowed to be called
  // ONCE by EITHER recv_callback_accepts or recv_callback_spmap_cells. It is
  // possible that both routines are on the stack. So you have to ensure, that
  // only one call on the stack sees:
  //
  //    "data->num_accepts_messages_to_receive == 0 &&
  //     data->num_spmap_cells_messages_to_receive == 0"
  //
  // On the other hand you also have to ensure that when calling
  // comm_recv_callback the respective message counter
  // (num_accepts_messages_to_receive or num_spmap_cells_messages_to_receive)
  // is correct. Otherwise comm_recv_callback will be called to often,
  // which causes a deadlock in enddef_interpolation_method_spmap.

  data->num_accepts_messages_to_receive--;

  if ( data->num_accepts_messages_to_receive > 0 ) {
#ifdef DEBUG
    printf ("DEBUG: recv_callback_accepts_cont "
                    "comm_recv_callback a) tags.header_spmap_2_exchange 1\n");
#endif
    yac_comm_recv_callback ( 1, COMM_UINT, COMM_ANYSOURCE,
                             method->tags.header_spmap_2_exchange,
                             comm, user_data, recv_callback_accepts, NULL,
                             MSG_PRIO_HIGH );

  } else if ( data->num_spmap_target_messages_to_receive == 0) {

    do_search_final_spmap ( data );
  }
}

// -----------------------------------------------------------------------------

static void
recv_callback_accepts ( struct communicator * comm,
                        struct comm_message message,
                        void * user_data ) {

  struct search_data_spmap * data = (struct search_data_spmap*) user_data;
  struct interpolation_method_spmap * method =
    (struct interpolation_method_spmap*)(data->method_stack[0]);

  unsigned num_target_cells = *(unsigned *)(message.buffer);

  // receive list of target cell IDs that can be processed by the master
#ifdef DEBUG
  printf("DEBUG: recv_callback_accepts: num_target_cells %d\n",
                 num_target_cells);
#endif
  if ( num_target_cells > 0 ) {
#ifdef DEBUG
    printf ("DEBUG: recv_callback_accepts comm_recv_callback tags.accepts_exchange %d\n",
                    num_target_cells);
#endif
    yac_comm_recv_callback(num_target_cells, COMM_INT, message.src_rank,
                           method->tags.accepts_exchange, comm, user_data,
                           recv_callback_accepts_cont, NULL, MSG_PRIO_HIGH);
  } else {

    struct comm_message temp_msg = message;
    temp_msg.buffer = malloc(0);
    temp_msg.type = COMM_INT;
    temp_msg.count = 0;
    temp_msg.tag = method->tags.accepts_exchange;
    recv_callback_accepts_cont(comm, temp_msg, user_data);
    free(temp_msg.buffer);
  }
}

// -----------------------------------------------------------------------------

void spmap_search_local ( struct interpolation_method_spmap * method,
                          unsigned size_of_target_list,
                          struct target_mapping * target_list,
                          int * global_target_ids,
                          double * target_x_coord,
                          double * target_y_coord ) {

  struct domain * domain = method->domain;
  unsigned num_subdomains = yac_get_num_subdomains(domain);

  struct points *** points = method->points;
  struct mask *** masks = method->masks;

  unsigned points_idx = method->points_idx;

  struct communicator * domain_comm =
      yac_get_domain_comm(yac_get_local_domain(method->search));
  unsigned domain_comm_rank = yac_get_comm_rank(domain_comm);

  target_xyz = malloc(3*size_of_target_list * sizeof(target_xyz) );

  // get all target xyz coordinates for later use
  for ( unsigned n=0; n< size_of_target_list; n++ )
    LLtoXYZ( target_x_coord[n], target_y_coord[n], target_xyz+(3*n) );

  // find targets for all source points
  for ( unsigned subdomain_id = 0; subdomain_id < num_subdomains; ++subdomain_id ) {

      if ( points[subdomain_id][points_idx] == NULL )
        yac_internal_abort_message("ERROR (spmap local search):"
            " source points required\n", __FILE__, __LINE__);

      if ( points[subdomain_id][points_idx]->coordinates_x == NULL ||
          points[subdomain_id][points_idx]->coordinates_y == NULL )
        yac_internal_abort_message("ERROR (spmap local search):"
            " source point coordinates required\n", __FILE__, __LINE__);

      enum yac_location location = points[subdomain_id][points_idx]->location;

      int const * global_source_ids = yac_get_global_ids(domain, subdomain_id, location);

      struct grid * grid = yac_get_subdomain_grid ( *domain, subdomain_id );
      unsigned num_source_cells = yac_get_num_grid_cells ( grid );

      struct target_cell_results src_cell;

      struct mask * mask;

      if (masks != NULL)
        mask = masks[subdomain_id][points_idx];
      else
        mask = NULL;

      int use_mask = method->use_source_mask &&
          (masks != NULL);

      for ( unsigned i = 0; i < num_source_cells; ++i ) {

          unsigned cell_id = i;
          unsigned num_data_points = get_num_cell_data_points ( grid, cell_id, location );

          if ( num_data_points > 1 ) printf ("WARNING: more than one point per cell is defined!\n");

          unsigned const * local_point_idx = get_local_point_ids ( grid, &cell_id, location );

          unsigned index = local_point_idx[0];

          // we skip the rest if the source cell is masked and
          // if we have to ignore masked source cells

          if ( use_mask && mask->mask[index] ) continue;

          unsigned rank;

          if (yac_is_halo_value(domain, subdomain_id, location,
                                index, &rank)) {

              src_cell.is_local = 0;
              src_cell.local_source_id = -1;
              src_cell.global_source_id = global_source_ids[index];
              src_cell.native_rank = rank;
              src_cell.rank = -1;
          } else {
              src_cell.is_local = 1;
              src_cell.local_source_id = index;
              src_cell.subdomain_id = subdomain_id;
              src_cell.global_source_id = global_source_ids[index];
              src_cell.rank = domain_comm_rank;
              src_cell.native_rank = -1;
          }

          src_cell.distance = 9.0;

          // we ignore halo source cells

          if ( src_cell.is_local ) {

              double source_coords[2], source_xyz[3];

              yac_get_point_coordinates(points[subdomain_id][points_idx],
                                        index, source_coords);

              LLtoXYZ(source_coords[0], source_coords[1], source_xyz);

              // Loop over all target cells

              int n_target = size_of_target_list;
              int stored_target_id = -1;

              for (unsigned n = 0; n < size_of_target_list; ++n ) {

                  double distance = get_vector_angle(source_xyz, target_xyz+(3*n) );

                  if ( distance < src_cell.distance ) {
                      n_target = n;
                      stored_target_id = global_target_ids[n];
                      src_cell.distance = distance;
#ifdef DEBUG1
                      printf ("DEBUG: spmap_search_local checked distance [%d] %d : %f %f\n",
                                      n, stored_target_id, distance, src_cell.distance);
#endif
                  } else if ( distance == src_cell.distance ) {

                      if (stored_target_id > global_target_ids[n]) {
                          n_target = n;
                          stored_target_id = global_target_ids[n];
                          src_cell.distance = distance;
#ifdef DEBUG1
                          printf ("DEBUG: spmap_search_local store equal [%d] %d: \n",
                                          n, stored_target_id);
#endif
                      }
                  }

              } // size_of_target_list

              if ( n_target < size_of_target_list ) {
#ifdef DEBUG
                  printf ("DEBUG: spmap_search_local initially store source cell %d on target[%d] %d\n",
                                  src_cell.global_source_id, n_target, stored_target_id);
#endif
                  src_cell.coordinate_x = source_coords[0];
                  src_cell.coordinate_y = source_coords[1];
                  src_cell.status = FOUND;

                  target_list[n_target].num_sources++;
                  ENSURE_ARRAY_SIZE ( target_list[n_target].source,
                                      target_list[n_target].source_size,
                                      target_list[n_target].num_sources );
                  target_list[n_target].source[target_list[n_target].num_sources-1] = src_cell;
                  target_list[n_target].cell_can_be_interpolated = 1;
#ifdef DEBUG1
                  printf ("DEBUG: spmap_search_local target_list source_size %d %d\n",
                                  target_list[n_target].source_size,
                                  target_list[n_target].num_sources );
#endif
              }
          } // is_local
      } // num_source_cells
  } // subdomain_id

  free (target_xyz);
}

// -----------------------------------------------------------------------------

int get_num_inner_source_cells_in_domain ( struct interpolation_method ** method ) {

  struct interpolation_method_spmap * method_spmap = (struct interpolation_method_spmap*)(method[0]);
  struct domain *domain;
  domain = yac_get_local_domain(method_spmap->search);
  unsigned num_subdomains = yac_get_num_subdomains(domain);

  struct points *** points = method_spmap->points;
  unsigned points_idx = method_spmap->points_idx;
  struct mask *** masks = method_spmap->masks;
  struct mask * mask;

  unsigned num_inner_source_cells_in_domain = 0;

  for ( unsigned subdomain_id = 0; subdomain_id < num_subdomains; ++subdomain_id ) {
      struct grid * grid = yac_get_subdomain_grid ( *domain, subdomain_id );
      unsigned num_source_cells = yac_get_num_grid_cells ( grid );

      enum yac_location location = points[subdomain_id][points_idx]->location;

      if (masks != NULL)
        mask = masks[subdomain_id][points_idx];
      else
        mask = NULL;

      int use_mask = method_spmap->use_source_mask &&
          (masks != NULL);

      for ( unsigned i = 0; i < num_source_cells; ++i ) {

          unsigned cell_id = i;
          unsigned num_data_points = get_num_cell_data_points ( grid, cell_id, location );

          if ( num_data_points > 1 ) printf ("WARNING: more than one point per cell is defined!\n");

          unsigned const * local_point_idx = get_local_point_ids ( grid, &cell_id, location );

          unsigned index = local_point_idx[0];

          if ( use_mask && mask->mask[index] ) continue;

          unsigned rank;
          if ( yac_is_halo_value(domain, subdomain_id, location,
                                 index, &rank)) continue;

          num_inner_source_cells_in_domain++;
      }
  }
  return num_inner_source_cells_in_domain;
}

// -----------------------------------------------------------------------------

static void
do_search_interpolation_method_spmap(struct interpolation_method ** method,
                                     struct interpolation_plan_element ** plan_stack,
                                     int * global_target_ids, double * target_x_coord,
                                     double * target_y_coord,
                                     enum yac_location tgt_location,
                                     unsigned size_of_target_list,
                                     unsigned * num_mapped_target_cells,
                                     struct interpolation_method_data_request ** data_request) {
#ifdef DEBUG
  printf ("DEBUG: do_search_interpolation_method_spmap start \n");
#endif

  if ( ( target_x_coord == NULL || target_y_coord == NULL ) && size_of_target_list > 0 )
    yac_internal_abort_message("ERROR: missing target point coordinates "
                  "(x_coordinates == NULL || y_coordinates == NULL)",
                  __FILE__, __LINE__);

  struct target_mapping * target_list = malloc ( size_of_target_list * sizeof(*target_list));
  for ( unsigned n = 0; n < size_of_target_list; ++n ) {
      target_list[n].num_sources   = 0;
      target_list[n].source        = NULL;
      target_list[n].source_size   = 0;
      target_list[n].servant_ranks = NULL;
      target_list[n].cell_can_be_interpolated = 0;
  }

  //TODO: we need to free user data somewhere

  struct search_data_spmap * user_data;
  user_data = malloc(1 * sizeof(*user_data));

  user_data->method_stack                         = method;
  user_data->plan_stack                           = plan_stack;
  user_data->global_target_ids                    = global_target_ids;
  user_data->target_x_coord                       = target_x_coord;
  user_data->target_y_coord                       = target_y_coord;
  user_data->tgt_location                         = tgt_location;
  user_data->size_of_target_list                  = size_of_target_list;
  user_data->target_list                          = target_list;
  user_data->num_answers_to_collect               = 0;
  user_data->size_of_answer_list                  = 0;
  user_data->tgt_collect_answer                   = NULL;
  user_data->num_mapped_target_cells              = 0;
  user_data->num_spmap_target_messages_to_receive = 0;
  user_data->num_accepts_messages_to_receive      = 0;
  user_data->num_target_cell_ids_to_remove        = 0;
  user_data->target_cell_ids_to_remove            = NULL;
  user_data->num_remote_ranks                     = -1;

  struct interpolation_method_spmap * method_spmap = (struct interpolation_method_spmap*)(method[0]);
  method_spmap->data_request = data_request;

  // set up prerequisites for communication among source processes
  //
  // check whether we are alone or if we have to share information
  // with other sources for this particular target cell.
  // in case we have to share information we have to determine
  // master and servants for each target cell

  struct domain * domain = method_spmap->domain;

  struct communicator * domain_comm = yac_get_domain_comm(domain);
  unsigned domain_comm_rank = yac_get_comm_rank(domain_comm);
  unsigned domain_comm_size = yac_get_comm_size(domain_comm);

  if ( size_of_target_list == 0 ) {

      unsigned num_subdomains = yac_get_num_subdomains(domain);

      struct points *** points = method_spmap->points;
      unsigned points_idx = method_spmap->points_idx;
      struct mask *** masks = method_spmap->masks;
      struct mask * mask;

      struct tgt_forward_search_data tgt_forward_search_data;

      tgt_forward_search_data.num_total_cells = 0;
      tgt_forward_search_data.num_remote_ranks = 0;
      tgt_forward_search_data.remote_ranks_array_size = 0;
      tgt_forward_search_data.remote_ranks = NULL;

      unsigned * ranks;
      yac_get_domain_neighbours ( *domain, CELL,
                                  &ranks,
                                  &tgt_forward_search_data.num_remote_ranks );

      ENSURE_ARRAY_SIZE(tgt_forward_search_data.remote_ranks,
                        tgt_forward_search_data.remote_ranks_array_size,
                        tgt_forward_search_data.num_remote_ranks);

      int num_inner_source_cells_in_domain = get_num_inner_source_cells_in_domain ( method );
#ifdef DEBUG
      printf ("DEBUG: do_search_interpolation_method_spmap no local targets available. "
                      "need to contact %d rank(s) to pass %d cell(s)\n",
                      tgt_forward_search_data.num_remote_ranks, num_inner_source_cells_in_domain);
      printf ("DEBUG: do_search_interpolation_method_spmap rank list:\n");
      for ( unsigned l = 0; l < tgt_forward_search_data.num_remote_ranks; ++l )
          printf ("DEBUG: do_search_interpolation_method_spmap          - %d\n", ranks[l]);
#endif
      unsigned nn;

      for (unsigned l = 0; l < tgt_forward_search_data.num_remote_ranks; ++l) {

          tgt_forward_search_data.remote_ranks[l].rank = ranks[l];
          tgt_forward_search_data.remote_ranks[l].num_source_cells       = num_inner_source_cells_in_domain;
          tgt_forward_search_data.remote_ranks[l].global_source_ids_size = 0;
          tgt_forward_search_data.remote_ranks[l].global_target_ids_size = 0;
          tgt_forward_search_data.remote_ranks[l].native_rank_size       = 0;
          tgt_forward_search_data.remote_ranks[l].sending_rank_size      = 0;
          tgt_forward_search_data.remote_ranks[l].source_x_coord_size    = 0;
          tgt_forward_search_data.remote_ranks[l].source_y_coord_size    = 0;
          tgt_forward_search_data.remote_ranks[l].max_distance_size      = 0;
          tgt_forward_search_data.remote_ranks[l].global_source_ids      = NULL;
          tgt_forward_search_data.remote_ranks[l].global_target_ids      = NULL;
          tgt_forward_search_data.remote_ranks[l].native_rank            = NULL;
          tgt_forward_search_data.remote_ranks[l].sending_rank           = NULL;
          tgt_forward_search_data.remote_ranks[l].source_x_coord         = NULL;
          tgt_forward_search_data.remote_ranks[l].source_y_coord         = NULL;
          tgt_forward_search_data.remote_ranks[l].max_distance           = NULL;

          ENSURE_ARRAY_SIZE(tgt_forward_search_data.remote_ranks[l].global_source_ids,
                            tgt_forward_search_data.remote_ranks[l].global_source_ids_size,
                            num_inner_source_cells_in_domain);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data.remote_ranks[l].global_target_ids,
                            tgt_forward_search_data.remote_ranks[l].global_target_ids_size,
                            num_inner_source_cells_in_domain);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data.remote_ranks[l].native_rank,
                            tgt_forward_search_data.remote_ranks[l].native_rank_size,
                            num_inner_source_cells_in_domain);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data.remote_ranks[l].sending_rank,
                            tgt_forward_search_data.remote_ranks[l].sending_rank_size,
                            num_inner_source_cells_in_domain);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data.remote_ranks[l].source_x_coord,
                            tgt_forward_search_data.remote_ranks[l].source_x_coord_size,
                            num_inner_source_cells_in_domain);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data.remote_ranks[l].source_y_coord,
                            tgt_forward_search_data.remote_ranks[l].source_y_coord_size,
                            num_inner_source_cells_in_domain);

          ENSURE_ARRAY_SIZE(tgt_forward_search_data.remote_ranks[l].max_distance,
                            tgt_forward_search_data.remote_ranks[l].max_distance_size,
                            num_inner_source_cells_in_domain);
          nn = 0;

          for ( unsigned subdomain_id = 0; subdomain_id < num_subdomains; ++subdomain_id ) {

              if ( points[subdomain_id][points_idx] == NULL )
                yac_internal_abort_message("ERROR (do_search_interpolation_method_spmap):"
                    " source points required\n", __FILE__, __LINE__);

              if ( points[subdomain_id][points_idx]->coordinates_x == NULL ||
                  points[subdomain_id][points_idx]->coordinates_y == NULL )
                yac_internal_abort_message("ERROR (do_search_interpolation_method_spmap):"
                    " source point coordinates required\n", __FILE__, __LINE__);

              enum yac_location location = points[subdomain_id][points_idx]->location;

              int const * global_source_ids = yac_get_global_ids(domain, subdomain_id, location);

              struct grid * grid = yac_get_subdomain_grid ( *domain, subdomain_id );
              unsigned num_source_cells = yac_get_num_grid_cells ( grid );

              if (masks != NULL)
                mask = masks[subdomain_id][points_idx];
              else
                mask = NULL;

              int use_mask = method_spmap->use_source_mask &&
                  (masks != NULL);

              for ( unsigned i = 0; i < num_source_cells; ++i ) {

                  unsigned cell_id = i;
                  unsigned const * local_point_idx = get_local_point_ids ( grid, &cell_id, location );
                  unsigned index = local_point_idx[0];

                  // we only consider non-masked source cells

                  if ( use_mask && mask->mask[index] ) continue;

                  unsigned rank;
                  if ( yac_is_halo_value(domain, subdomain_id, location,
                                         index, &rank)) continue;

                  double source_coordinates[2];
                  yac_get_point_coordinates(points[subdomain_id][points_idx],
                                            index, source_coordinates);

                  tgt_forward_search_data.remote_ranks[l].max_distance[nn]      = 9.0;
                  tgt_forward_search_data.remote_ranks[l].global_source_ids[nn] = global_source_ids[index];
                  tgt_forward_search_data.remote_ranks[l].global_target_ids[nn] = -2;
                  tgt_forward_search_data.remote_ranks[l].native_rank[nn]       = domain_comm_rank;
                  tgt_forward_search_data.remote_ranks[l].sending_rank[nn]      = domain_comm_rank;
                  tgt_forward_search_data.remote_ranks[l].source_x_coord[nn]    = source_coordinates[0];
                  tgt_forward_search_data.remote_ranks[l].source_y_coord[nn]    = source_coordinates[1];
                  nn++;
              }
          }
      }

      free(ranks);

      user_data->size_of_answer_list = nn;
      user_data->num_answers_to_collect = tgt_forward_search_data.num_remote_ranks;

      user_data->tgt_collect_answer = malloc ( user_data->size_of_answer_list * sizeof (*(user_data->tgt_collect_answer)) );
      tgt_collect_answer = user_data->tgt_collect_answer;

      for ( unsigned i = 0 ; i < user_data->size_of_answer_list; ++i ) {
          tgt_collect_answer[i].global_source_id = tgt_forward_search_data.remote_ranks[0].global_source_ids[i];
          tgt_collect_answer[i].global_target_id = -1;
          tgt_collect_answer[i].rank = tgt_forward_search_data.remote_ranks[0].rank;
          tgt_collect_answer[i].distance = 9.0;
      }

      pack_and_send_forward_request ( &tgt_forward_search_data, user_data );

#ifdef DEBUG
      printf ("DEBUG: do_search_interpolation_method_spmap zero target list"
                      "comm_recv_callback tags.header_spmap_reply_results.  3\n");
#endif

      yac_comm_recv_callback ( 3, COMM_UINT, COMM_ANYSOURCE,
                               method_spmap->tags.header_spmap_reply_results,
                               domain_comm, user_data, recv_results_callback, NULL,
                               MSG_PRIO_HIGH );

      // inform all participating source process about the result as only
      // one process shall be responsible for a particular source cell

      struct send_buffer send_msg;
      send_msg.cbuffer           = NULL;
      send_msg.buffer_array_size = 0;

      for (unsigned l = 0; l < tgt_forward_search_data.num_remote_ranks; ++l) {

          send_msg.buffer_size = 0;
          send_msg.position = 0;

          for ( unsigned i = 0 ; i < user_data->size_of_answer_list; ++i ) {

              if ( tgt_forward_search_data.remote_ranks[l].rank == tgt_collect_answer[i].rank ) {
                  send_msg.buffer_size +=
                      yac_comm_pack_size(2 * tgt_forward_search_data.remote_ranks[l].num_source_cells, COMM_INT, domain_comm);

                  ENSURE_ARRAY_SIZE(send_msg.cbuffer,
                                    send_msg.buffer_array_size,
                                    send_msg.buffer_size);

                  // incrementally fill send buffer with source cell IDs that can be erased remotely

                  for ( unsigned n = 0; n < tgt_forward_search_data.remote_ranks[l].num_source_cells; ++n )
                    yac_comm_pack(&(tgt_forward_search_data.remote_ranks[l].global_source_ids[n]), 1, COMM_INT,
                                  send_msg.cbuffer, send_msg.buffer_size,
                                  &send_msg.position, domain_comm);
              }
          }
          // send data & header
#ifdef DEBUG
          printf ("DEBUG: do_search_interpolation_method_spmap "
                          "yac_comm_bsend tags.spmap_set_master %d, size %d\n",
                          l, send_msg.buffer_size);
          printf ("DEBUG: do_search_interpolation_method_spmap "
                          "yac_comm_bsend tags.header_spmap_forward_search size 3, %d\n", l);
#endif

          yac_comm_bsend(send_msg.cbuffer, send_msg.buffer_size, COMM_PACKED,
                         tgt_forward_search_data.remote_ranks[l].rank,
                         method_spmap->tags.spmap_set_master, domain_comm);

          unsigned buffer[3];
          buffer[0] = 2; // 2 indicates message identifying the master
          buffer[1] = send_msg.buffer_size;
          buffer[2] = tgt_forward_search_data.remote_ranks[l].num_source_cells;

          yac_comm_bsend ( buffer, 3,
                           COMM_UINT, tgt_forward_search_data.remote_ranks[l].rank,
                           method_spmap->tags.header_spmap_forward_search, domain_comm );

          {
            // send empty header_spmap_2_exchange

            unsigned header[1] = {0};
#ifdef DEBUG
            printf ("DEBUG: do_search_interpolation_method_spmap "
                           "yac_comm_bsend tags.header_spmap_2_exchange %d, size 0\n", l);
            fflush(stdout);
#endif
            yac_comm_bsend(&header, 1, COMM_UINT, tgt_forward_search_data.remote_ranks[l].rank,
                           method_spmap->tags.header_spmap_2_exchange, domain_comm );
          }

      }

      // free local data
      for (unsigned l = 0; l < tgt_forward_search_data.num_remote_ranks; ++l) {
          free (tgt_forward_search_data.remote_ranks[l].global_source_ids);
          free (tgt_forward_search_data.remote_ranks[l].global_target_ids);
          free (tgt_forward_search_data.remote_ranks[l].max_distance);
          free (tgt_forward_search_data.remote_ranks[l].native_rank);
          free (tgt_forward_search_data.remote_ranks[l].sending_rank);
          free (tgt_forward_search_data.remote_ranks[l].source_x_coord);
          free (tgt_forward_search_data.remote_ranks[l].source_y_coord);
      }

      free (tgt_forward_search_data.remote_ranks);
      // free (send_msg.cbuffer);

  } else {

      unsigned * ranks;
      unsigned num_remote_ranks;
      yac_get_domain_neighbours ( *domain, CELL,
                                  &ranks,
                                  &num_remote_ranks );
      free (ranks);

      user_data->num_spmap_target_messages_to_receive = num_remote_ranks;
      user_data->num_accepts_messages_to_receive      = num_remote_ranks;

      spmap_search_local ( method_spmap, size_of_target_list,
                           target_list, global_target_ids,
                           target_x_coord, target_y_coord );

  } // size_of_target_list == 0

  // receive the first header, all following header messages
  // are received inside recv_callback_spmap_targets.

#ifdef DEBUG
  printf ("DEBUG: do_search_interpolation_method_spmap "
                  "comm_recv_callback tags.header_spmap_1_exchange 2\n");
  fflush(stdout);
#endif

  yac_comm_recv_callback ( 2, COMM_UINT, COMM_ANYSOURCE,
                           method_spmap->tags.header_spmap_1_exchange,
                           domain_comm, user_data, recv_callback_spmap_targets, NULL,
                           MSG_PRIO_HIGH );

  struct communicator * global_comm = yac_get_communicator(method_spmap->search);
  unsigned global_comm_size = yac_get_comm_size(global_comm);

  unsigned * global_to_domain_ranks = malloc(global_comm_size *
                                             sizeof(*global_to_domain_ranks));
  for (unsigned i = 0; i < global_comm_size; ++i)
    global_to_domain_ranks[i] = -1;

  {
    unsigned * domain_to_global_ranks = malloc(domain_comm_size *
                                               sizeof(*domain_to_global_ranks));

    yac_comm_translate_ranks(global_comm, domain_comm, domain_to_global_ranks);
    for (unsigned i = 0; i < domain_comm_size; ++i)
      global_to_domain_ranks[domain_to_global_ranks[i]] = i;
    free(domain_to_global_ranks);
  }

  num_mapped_target_cells[0] = 0;

  for (unsigned n = 0; n < size_of_target_list; ++n ) {

      target_list[n].master_rank = domain_comm_rank;

      struct source_search_results const * source_target_relation =
        yac_get_search_results_for_tgt_cell(method_spmap->search, global_target_ids[n]);

      target_list[n].num_other_src_ranks = source_target_relation->num_other_src_ranks;

      if (source_target_relation == NULL)
         yac_internal_abort_message("ERROR: there are no search results for a requested cell\n",
               __FILE__, __LINE__);

      if (source_target_relation->num_other_src_ranks > 0) {

        for (unsigned i=0; i < source_target_relation->num_other_src_ranks; ++i)
          target_list[n].master_rank =
            MIN(target_list[n].master_rank,
                translate_rank(source_target_relation->other_src_ranks[i],
                               global_to_domain_ranks));

        if ( domain_comm_rank == target_list[n].master_rank ) {

            target_list[n].servant_ranks =
            malloc ( source_target_relation->num_other_src_ranks *
                     sizeof(*(target_list[n].servant_ranks)) );

          for (unsigned i = 0; i < source_target_relation->num_other_src_ranks;
               ++i)
            target_list[n].servant_ranks[i] =
              translate_rank(source_target_relation->other_src_ranks[i],
                             global_to_domain_ranks);
        }
      }

      if ( target_list[n].num_sources > 0 ) num_mapped_target_cells[0]++;
  }

  // from here on we work with the target_list data, which does not
  // contain any halo source cells

  int *sends_rank_list = NULL;
  unsigned num_receives;
  unsigned num_sends = 0;

  // determine the send and receive operations

  int *receives_rank_list = NULL;
  unsigned receives_rank_list_size = 0;
  unsigned temp_num_receives = 0;
  unsigned sends_rank_list_size = 0;

  for (unsigned n = 0; n < size_of_target_list; ++n) {

      if ( target_list[n].num_other_src_ranks != 0 ) {

          // prepare exchange among source cells for this target.
          // note that master_rank can be different for individual target
          // cells.

          if ( target_list[n].master_rank == domain_comm_rank ) {
              // build/fill receive lists The receive list itself is not
              // used. It is mainly to get the correct value for num_receives

              ENSURE_ARRAY_SIZE( receives_rank_list, receives_rank_list_size,
                                 temp_num_receives +
                                 target_list[n].num_other_src_ranks );

              memcpy(receives_rank_list + temp_num_receives,
                     target_list[n].servant_ranks,
                     target_list[n].num_other_src_ranks *
                     sizeof(*receives_rank_list));

              temp_num_receives += target_list[n].num_other_src_ranks;

          } else {

              // build/fill send lists

              ENSURE_ARRAY_SIZE ( sends_rank_list, sends_rank_list_size,
                                  num_sends+1 );

              sends_rank_list[num_sends++] = target_list[n].master_rank;
          }

      }
  }

  // sort receive ranks
  yac_mergesort(receives_rank_list, temp_num_receives,
                sizeof(*receives_rank_list), compare_int);

  // count number of unique entries in receives_rank_list
  num_receives = temp_num_receives > 0;
  for (unsigned i = 1; i < temp_num_receives; ++i)
     if (receives_rank_list[i] != receives_rank_list[i-1])
        ++num_receives;

  free(receives_rank_list);

  // sort send ranks
  yac_mergesort(sends_rank_list, num_sends, sizeof(*sends_rank_list),
                compare_int);

  // remove duplicated ranks
  yac_remove_duplicates_int(sends_rank_list, &num_sends);

  sends_rank_list = realloc(sends_rank_list, num_sends *
                            sizeof(*sends_rank_list));

  // store data that is to be passed to do_search_final_spmap

  user_data->num_mapped_target_cells              = num_mapped_target_cells;
  user_data->num_spmap_target_messages_to_receive = num_receives;
  user_data->num_accepts_messages_to_receive      = num_sends;

  // if we do not require any weights from other source processes, we have to call
  // do_search_spmap_continue here in order to not
  // interfere with a call to do_search_final_spmap from recv_callback_accepts
#ifdef DEBUG
  printf ("DEBUG: do_search_interpolation_method_spmap num_receives num_sends %d %d\n",
                  num_receives, num_sends);
#endif

  if (num_receives == 0)
    do_search_spmap_continue( user_data );

  // fill send buffer

  struct send_buffer * send_msg = NULL;

#ifdef DEBUG
  printf ("DEBUG: do_search_interpolation_method_spmap num_sends %d \n", num_sends);
#endif

  if ( num_sends > 0 ) {
      send_msg = calloc ( num_sends, sizeof(*send_msg) );

      for ( unsigned index = 0; index < num_sends; ++index ) {
          send_msg[index].buffer_size = 0;
          send_msg[index].buffer_array_size = 0;
          send_msg[index].position = 0;
          send_msg[index].cbuffer = NULL;
      }

      // find the correct size

      for ( unsigned n = 0; n < size_of_target_list; ++n ) {

         if ( ( target_list[n].master_rank != domain_comm_rank ) &&
              ( target_list[n].num_other_src_ranks != 0    ) ) {

            int index = index_location_spmap ( num_sends, sends_rank_list,
                                               target_list[n].master_rank );

            send_msg[index].buffer_size +=
                yac_comm_pack_size(2+2*target_list[n].num_sources, COMM_INT, domain_comm);
            send_msg[index].buffer_size +=
                yac_comm_pack_size(3*target_list[n].num_sources, COMM_DBLE, domain_comm);
         }
      }

      // allocate sufficient memory

      for ( unsigned index = 0; index < num_sends; ++index )
         ENSURE_ARRAY_SIZE(send_msg[index].cbuffer,
                           send_msg[index].buffer_array_size,
                           send_msg[index].buffer_size);

      // incrementally fill send buffer

      for ( unsigned n = 0; n < size_of_target_list; ++n ) {

         if ( ( target_list[n].master_rank != domain_comm_rank ) &&
              ( target_list[n].num_other_src_ranks != 0    ) ) {

            int index = index_location_spmap ( num_sends, sends_rank_list,
                                               target_list[n].master_rank );

            yac_comm_pack(&(user_data->global_target_ids[n]), 1, COMM_INT,
                          send_msg[index].cbuffer, send_msg[index].buffer_size,
                          &send_msg[index].position, domain_comm);

            yac_comm_pack(&(target_list[n].num_sources), 1, COMM_INT,
                          send_msg[index].cbuffer, send_msg[index].buffer_size,
                          &send_msg[index].position, domain_comm);

            for ( unsigned i = 0; i < target_list[n].num_sources; ++i ) {

                yac_comm_pack(&(target_list[n].source[i].rank), 1, COMM_INT,
                              send_msg[index].cbuffer, send_msg[index].buffer_size,
                              &send_msg[index].position, domain_comm);

                yac_comm_pack(&(target_list[n].source[i].global_source_id), 1, COMM_INT,
                              send_msg[index].cbuffer, send_msg[index].buffer_size,
                              &send_msg[index].position, domain_comm);

                yac_comm_pack(&(target_list[n].source[i].coordinate_x), 1, COMM_DBLE,
                              send_msg[index].cbuffer, send_msg[index].buffer_size,
                              &send_msg[index].position, domain_comm);

                yac_comm_pack(&(target_list[n].source[i].coordinate_y), 1, COMM_DBLE,
                              send_msg[index].cbuffer, send_msg[index].buffer_size,
                              &send_msg[index].position, domain_comm);

                yac_comm_pack(&(target_list[n].source[i].distance), 1, COMM_DBLE,
                              send_msg[index].cbuffer, send_msg[index].buffer_size,
                              &send_msg[index].position, domain_comm);
            }
            send_msg[index].num_target_cells++;
         }
      }
   }

   for ( unsigned i = 0; i < num_sends; ++i ) {

      // send data before sending header, this does not give a
      // conflict as messages are identified by their tag.

      if ( send_msg[i].buffer_size > 0 ) {
         // send data
#ifdef DEBUG
         printf ("DEBUG: do_search_interpolation_method_spmap send_msg[%d].cbuffer_size\n",i);
         printf ("DEBUG: do_search_interpolation_method_spmap "
                        "yac_comm_bsend tags.spmap_target_exchange %d, size %d\n",
                         i, send_msg[i].buffer_size );
#endif
         yac_comm_bsend(send_msg[i].cbuffer, send_msg[i].buffer_size, COMM_PACKED, sends_rank_list[i],
                        method_spmap->tags.spmap_target_exchange, domain_comm);

         free(send_msg[i].cbuffer);
      }

      // send header

      {
        unsigned header[2] = {send_msg[i].num_target_cells,
                              send_msg[i].buffer_size};
#ifdef DEBUG
        printf ("DEBUG: do_search_interpolation_method_spmap "
                       "yac_comm_bsend tags.header_spmap_1_exchange %d, size 2\n",i);
        fflush(stdout);
#endif
        yac_comm_bsend(&header, 2, COMM_UINT, sends_rank_list[i],
                       method_spmap->tags.header_spmap_1_exchange, domain_comm );
      }
   }

   if ( num_sends > 0 || num_receives > 0 ) {
#ifdef DEBUG
      printf ("DEBUG: do_search_interpolation_method_spmap "
                      "comm_recv_callback b) tags.header_spmap_2_exchange 1\n");
      fflush(stdout);
#endif
      yac_comm_recv_callback ( 1, COMM_UINT, COMM_ANYSOURCE,
                               method_spmap->tags.header_spmap_2_exchange,
                               domain_comm, user_data, recv_callback_accepts, NULL,
                               MSG_PRIO_HIGH );
   }
   if ( num_sends > 0 ) free (send_msg);

   // do_search_final_spmap and do_search_spmap_continue
   // are called by the callback function in case
   // messages have to be processed from other source ranks. If no messages
   // are expected we call do_search_final_spmap here.
#ifdef DEBUG
   printf ("DEBUG: do_search_interpolation_method_spmap finalising with "
                   "num_receives, num_sends, and size of target list: %d %d %d \n",
                    num_receives, num_sends, size_of_target_list);
   printf (" ********** finalising ********** \n");
#endif

   if ( num_receives == 0 && num_sends == 0 )
 //    if ( num_receives == 0 )
       do_search_final_spmap ( user_data );

   if ( sends_rank_list != NULL ) free(sends_rank_list);

   free(global_to_domain_ranks);
}

// -----------------------------------------------------------------------------

/**
 * blocking routine that ensures that the search is finished and everything
 * is cleaned up
 */

static void
enddef_interpolation_method_spmap(struct interpolation_method ** method) {
#ifdef DEBUG
   printf ("DEBUG: enddef_interpolation_method_spmap \n");
   fflush(stdout);
   fflush(stderr);
#endif

   struct interpolation_method_spmap * method_spmap;

   method_spmap = (struct interpolation_method_spmap*)(method[0]);

   struct communicator * domain_comm = yac_get_domain_comm(method_spmap->domain);

   while(yac_comm_wait(domain_comm, method_spmap->tags.header_spmap_1_exchange)      ||
         yac_comm_wait(domain_comm, method_spmap->tags.header_spmap_forward_search) );

   if (method[1] != NULL)
       method[1]->vtable->enddef(method + 1);
}

static void get_source_exchange_data_interpolation_method_spmap (
   struct interpolation_method ** method,
   struct interpolation_method_data_request *** data_request) {

   struct interpolation_method_spmap * method_spmap;

   method_spmap = (struct interpolation_method_spmap*)(method[0]);

   *data_request = method_spmap->data_request;
   method_spmap->data_request = NULL;
}

static void
delete_interpolation_method_spmap(struct interpolation_method * method) {
#ifdef DEBUG
   printf ("DEBUG delete_interpolation_method_spmap \n");
   fflush(stdout);
   fflush(stderr);
#endif
   free(method);
}

 static struct global_search *
 get_global_search ( struct interpolation_method * method ) {

   return ((struct interpolation_method_spmap*)(method))->search;
 }

 static void
 set_finish_callback ( struct interpolation_method * method,
                       void (*callback)(void * user_data),
                       void * user_data ) {

   struct interpolation_method_spmap * method_spmap;

   method_spmap = (struct interpolation_method_spmap*)method;

   method_spmap->finish_callback = callback;
   method_spmap->finish_user_data = user_data;
 }
