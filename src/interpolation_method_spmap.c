#undef VERBOSE
/**
 * @file interpolation_method_spmap.c
 * @brief implementation of the n-Nearest Neighbour interpolation method
 *
 * The Algorithm starts by matching the given target points with the
 * local source cells. The locally found target points are matched with the
 * results on the other source processes (\ref yac_exchange_results).
 * Afterwards the found target points are removed from all lists on all processes
 * except for the process, which the respective target point was assigned to.
 * (see \ref do_search_interpolation_method_spmap and \ref do_search_continue_spmap)
 *
 * The remaining target points that did not match any source cell are distributed
 * among the source processes (\ref yac_exchange_results).
 * (see \ref do_search_continue_spmap and \ref do_search_continue_spmap_2)
 *
 * Once all target points are distributed, each source process tries to find
 * the required number of source points for each target points
 * The algorithm builds a bounding circle around the
 * target points and checks all source cell that overlap with this circle. In case
 * did no contain sufficient source points, it is increased until this is the case.
 * If in the process of checking cells for potential source points the algorithms
 * checks a halo cell, a search request containing the results of the local search
 * is forwarded to the respective process (\ref spmap_search_remote).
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
                                     double * y_coordinates, unsigned num_points,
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

   unsigned results_or_search_request_header; //!< tag for messages that contain the header for a search request or for an answer to a search request
   unsigned search_request;           //!< tag for messages that contain the data for a search request
   unsigned results;                  //!< tag for messages that contain the results of a search request
   unsigned finished;                 //!< tag for messages that is send to inform other processes that a process has finished all its local work
   unsigned global_id_exchange_1[2];  //!< tags for the first global id exchange in \ref do_search_interpolation_method_spmap
   unsigned global_id_exchange_2[2];  //!< tags for the second global id exchange in \ref do_search_continue_spmap
};

struct interpolation_method_spmap {

   struct interpolation_method_vtable * vtable;
   void (*finish_callback)(void * user_data); //!< callback routine that is called once the interpolation is finished
   void * finish_user_data;                   //!< user data that is passed to finish_callback
   struct global_search * search;             //!< global search object used a the basis for the interpolation
   struct domain * domain;
   struct points *** points;
   struct mask *** masks;
   unsigned num_pointsets;
   unsigned points_idx;                       //!< index of the points set of field that is to be used for the interpolation
   struct interpolation_method_data_request ** data_request;
   struct interpolation_method_spmap_tags tags;
   unsigned use_source_mask;
};

/**
 * contain the information for on source point that was found for a target point
 */
struct target_cell_results {

   double distance;           //!< distance between the source and target point in rad
   int source_global_id;      //!< global id of the source point
   int target_global_id;      //!< global id of the target point

   int is_local;              //!< true if the point is available in the local domain
   int remote_rank;           //!< rank if local source cell is in halo
   unsigned local_id;
   unsigned subdomain_id;
} data;          //!< specific information on the source point (depends on
                 //!< whether the point is locally available or not)

struct target_mapping {
  unsigned num_sources;                //!< number of source cells for a particular target
  unsigned source_size;                //!< number of source cells for a particular target
  struct target_cell_results * source; //!< source cells for a particular target
};

struct search_data_spmap {

  struct interpolation_method ** method_stack;
  struct interpolation_plan_element ** plan_stack;

  int * global_ids;                                 //!< global ids of target cells that are to be
                                                    //!< interpolated by the local process
  double * x_coordinates;                           //!< x (centre) coordinates of the target cells
  double * y_coordinates;                           //!< y (centre) coordinates of the target cells
  unsigned num_served_source_cells;                 //!< number of assigned source cells
  unsigned size_of_target_list;                        //!< number of target cells
  struct target_mapping * target_list;              //!<
};

#define RESULTS_MSG_TYPE 0
#define SEARCH_REQUEST_MSG_TYPE 1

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
   char const * str_results_or_search_request_header = "results or search request header";
   char const * str_search_request                   = "search request";
   char const * str_results                          = "results";
   char const * str_global_id_exchange_1_a           = "global id exchange 1 a";
   char const * str_global_id_exchange_1_b           = "global id exchange 1 b";
   char const * str_global_id_exchange_2_a           = "global id exchange 2 a";
   char const * str_global_id_exchange_2_b           = "global id exchange 2 b";
   char const * str_finished                         = "finished";

   struct global_search * search;

   search = get_global_search((struct interpolation_method *)method);

   struct communicator * comm = yac_get_domain_comm(method->domain);

   char const * source_domain_name;
   char const * target_domain_name;

   source_domain_name = yac_get_local_domain_name(search);
   target_domain_name = yac_get_remote_domain_name(search);

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_results_or_search_request_header);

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
                       str_results_or_search_request_header);
   method->tags.results_or_search_request_header = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_search_request);
   method->tags.search_request = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_results);
   method->tags.results = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_global_id_exchange_1_a);
   method->tags.global_id_exchange_1[0] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_global_id_exchange_1_b);
   method->tags.global_id_exchange_1[1] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_global_id_exchange_2_a);
   method->tags.global_id_exchange_2[0] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_global_id_exchange_2_b);
   method->tags.global_id_exchange_2[1] = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, stack_name, method->points_idx,
                       method->use_source_mask,
                       yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                       str_finished);
   method->tags.finished = yac_get_unique_comm_tag(comm, str_buf);

   free(str_buf);
}


/**
 * generates the interpolation plan based on the results \n
 * uses a wpointsum as for the interpolation plan
 */
static struct interpolation_plan_element *
generate_interpolation_plan_spmap(struct search_data_spmap * data) {

   unsigned i, j;

   unsigned points_idx = ((struct interpolation_method_spmap*)(data->method_stack[0]))->points_idx;
   struct target_mapping * target_list = data->target_list;
   unsigned num_pointsets = ((struct interpolation_method_spmap*)(data->method_stack[0]))->num_pointsets;

   unsigned * num_remote_points = malloc(num_pointsets * sizeof(*num_remote_points));
   num_remote_points[points_idx] = 0;

   unsigned total_num_src_per_tgt = 0;

   unsigned * num_src_per_tgt_array = malloc(data->size_of_target_list *
                                  sizeof(*num_src_per_tgt_array));

   for (i = 0; i < data->size_of_target_list; ++i) {
     total_num_src_per_tgt = total_num_src_per_tgt + target_list[i].num_sources;
     num_src_per_tgt_array[i] = 0;
   }
#ifdef VERBOSE
   printf ("generate_interpolation_plan_spmap: number of served sources: %d\n", data->num_served_source_cells);
   printf ("generate_interpolation_plan_spmap: size of target list: %d\n", data->size_of_target_list);
   printf ("generate_interpolation_plan_spmap: total num src per tgt: %d\n", total_num_src_per_tgt);
   printf ("generate_interpolation_plan_spmap: number point sets: %d\n", num_pointsets);
   printf ("generate_interpolation_plan_spmap: number point index: %d\n", points_idx);
#endif
   unsigned * src_indices = malloc(3 * total_num_src_per_tgt * sizeof(*src_indices));
   unsigned * curr_src_indices;

   curr_src_indices = src_indices;

   total_num_src_per_tgt = 0;

   for (i = 0; i < data->size_of_target_list; ++i) {
      for (j = 0; j < target_list[i].num_sources; ++j) {

         if (target_list[i].source[j].is_local) {
            curr_src_indices[0] = target_list[i].source[j].subdomain_id + 1;
            curr_src_indices[1] = points_idx;
            curr_src_indices[2] = target_list[i].source[j].local_id;
            num_src_per_tgt_array[i] += 1;
            total_num_src_per_tgt++;
            curr_src_indices += 3;
         }
      }
   }

   // all data contribute with weight = 1.0
   // equivalent to a sum over all contributing source point values
#ifdef VERBOSE
   printf ("generate_interpolation_plan_spmap: final total num src per tgt: %d\n", total_num_src_per_tgt );
#endif
   double * weights = malloc(total_num_src_per_tgt * sizeof(*weights));

   for (i = 0; i < total_num_src_per_tgt; ++i)
     weights[i] = 1.0;

   // generate a plan to execute the interpolation

   struct interpolation_plan_element * plan = malloc(1 * sizeof(*plan));

   yac_init_interpolation_plan_element_wpointsum(plan, data->size_of_target_list,
                                                 src_indices, num_src_per_tgt_array, weights,
                                                 num_remote_points, num_pointsets);
   free(num_remote_points);
   free(num_src_per_tgt_array);
   free(src_indices);
   free(weights);

   return plan;
}

//! constructor for a nearest neighbour interpolation method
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

   yac_init_interpolation_method((struct interpolation_method *)method, search);

   generate_interpolation_method_spmap_tag(method, stack_name);

   // ensure that the right point data is available

   if (num_pointsets == 0)
      yac_internal_abort_message ("ERROR(new_interpolation_method_spmap): missing "
                                  "data points.", __FILE__, __LINE__);

   if ((points_idx >= num_pointsets) || (points_idx < 0))
      yac_internal_abort_message ("ERROR(new_interpolation_method_spmap): invalid "
                                  "points_idx.", __FILE__, __LINE__);

   if (points == NULL || points[0] == NULL || points[0][points_idx] == NULL)
      yac_internal_abort_message ("ERROR(new_interpolation_method_spmap): no point set "
                                  "data available", __FILE__, __LINE__);

   return (struct interpolation_method *)method;
}

//! constructor for a nearest neighbour interpolation method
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

static void
do_search_interpolation_method_spmap(struct interpolation_method ** method,
                                     struct interpolation_plan_element ** plan_stack,
                                     int * global_ids, double * x_coordinates,
                                     double * y_coordinates, unsigned size_of_target_list,
                                     unsigned * num_mapped_target_cells,
                                     struct interpolation_method_data_request ** data_request) {

  if ( ( x_coordinates == NULL || y_coordinates == NULL ) && size_of_target_list > 0 )
    yac_internal_abort_message("ERROR: missing target point coordinates "
                  "(x_coordinates == NULL || y_coordinates == NULL)",
                  __FILE__, __LINE__);

  num_mapped_target_cells[0] = 0;

  struct target_mapping * target_list = malloc ( size_of_target_list * sizeof(*target_list));
  for ( unsigned n = 0; n < size_of_target_list; ++n ) {
      target_list[n].num_sources = 0;
      target_list[n].source = NULL;
      target_list[n].source_size = 0;
  }

  struct interpolation_method_spmap * method_spmap;
  method_spmap = (struct interpolation_method_spmap*)(method[0]);
  method_spmap->data_request = data_request;

  struct domain * domain = method_spmap->domain;
  unsigned num_subdomains = yac_get_num_subdomains(domain);

  struct points *** points = method_spmap->points;
  struct mask *** masks = method_spmap->masks;

  unsigned points_idx = method_spmap->points_idx;
  unsigned use_source_mask = method_spmap->use_source_mask;
  unsigned num_source_cells;
  unsigned num_served_source_cells = 0;

  // for all source points
  for ( unsigned subdomain_id = 0; subdomain_id < num_subdomains; ++subdomain_id ) {

      if ( points[subdomain_id][points_idx] == NULL )
        yac_internal_abort_message("ERROR (spmap local search):"
            " source points required\n", __FILE__, __LINE__);

      if ( points[subdomain_id][points_idx]->coordinates_x == NULL ||
          points[subdomain_id][points_idx]->coordinates_y == NULL )
        yac_internal_abort_message("ERROR (spmap local search):"
            " source point coordinates required\n", __FILE__, __LINE__);

      enum yac_location location = points[subdomain_id][points_idx]->location;

      int const * global_ids = yac_get_global_ids(domain, subdomain_id, location);

      struct grid * grid = yac_get_subdomain_grid ( *domain, subdomain_id );
      num_source_cells = yac_get_num_grid_cells ( grid );

      struct mask * mask;
      struct target_cell_results src_cell;

      if (masks != NULL)
        mask = masks[subdomain_id][points_idx];
      else
        mask = NULL;

      for ( unsigned i = 0; i < num_source_cells; ++i ) {

          unsigned cell_id = i;
          unsigned num_data_points = get_num_cell_data_points ( grid, i, location );

          if ( num_data_points > 1 ) printf ("WARNING: more than one point per cell is defined!\n");

          unsigned const * local_point_idx = get_local_point_ids ( grid, &cell_id, location );

          unsigned index = local_point_idx[0];

          // if the point is masked and if we have to ignore masked points
          if (mask != NULL && mask->mask[index] && use_source_mask) continue;

          unsigned rank;

          // if current source cell is in halo
          if (yac_is_halo_value(domain, subdomain_id, location,
                                index, &rank)) {

              src_cell.is_local = 0;
              src_cell.remote_rank = rank;
          } else {
              src_cell.is_local = 1;
              src_cell.local_id = index;
              src_cell.subdomain_id = subdomain_id;
              src_cell.source_global_id = global_ids[index];
          }

          // do this only if source cell is local
          if ( src_cell.is_local ) {

              double lonlat[2], source_xyz[3];

              yac_get_point_coordinates(points[subdomain_id][points_idx],
                                        index, lonlat);

              LLtoXYZ(lonlat[0], lonlat[1], source_xyz);

              src_cell.distance = 9.0;

              // Loop over all target cells

             for (unsigned l = 0; l < size_of_target_list; ++l ) {

                  // get this out of the loop and make an array target_xyz
                  double target_xyz[3];
                  LLtoXYZ( x_coordinates[l], y_coordinates[l], target_xyz );

                  double distance = get_vector_angle(source_xyz, target_xyz);

                  if ( distance < src_cell.distance ) {
                      src_cell.distance = distance;
                      src_cell.target_global_id = global_ids[l];
                  } else if ( distance == src_cell.distance &&
                      src_cell.target_global_id < global_ids[l] ) {
                      src_cell.distance = distance;
                      src_cell.target_global_id = global_ids[l];
                  }

                  if ( distance < 9.0 ) {
                     target_list[l].num_sources++;
                     ENSURE_ARRAY_SIZE ( target_list[l].source, target_list[l].source_size, target_list[l].num_sources );
                     target_list[l].source[target_list[l].num_sources-1] = src_cell;
                  }
             } // size_of_target_list
             if ( src_cell.distance < 9.0 ) num_served_source_cells++;
          } // is_local
      } // num_source_cells
  } // subdomain_id

  for (unsigned l = 0; l < size_of_target_list; ++l )
    if ( target_list[l].num_sources > 0 ) num_mapped_target_cells[0] += 1;

  struct search_data_spmap * user_data;
  user_data = malloc(1 * sizeof(*user_data));

  // store data that is to be passed to do_search_final_spmap
  // (via recv_callback_spmap_cells)
  user_data->method_stack                        = method;
  user_data->plan_stack                          = plan_stack;
  user_data->global_ids                          = global_ids;
  user_data->x_coordinates                       = x_coordinates;
  user_data->y_coordinates                       = y_coordinates;
  user_data->size_of_target_list                 = size_of_target_list;
  user_data->num_served_source_cells             = num_served_source_cells;
  user_data->target_list                         = target_list;

  //----------------------------------------------------------
  // generate a interpolation plan based on the collected data
  //----------------------------------------------------------

  plan_stack[0] = generate_interpolation_plan_spmap ( user_data );

}

/**
 * blocking routine that ensures that the search is finished and everything
 * is cleaned up
 */
static void
enddef_interpolation_method_spmap(struct interpolation_method ** method) {

   struct interpolation_method_spmap * method_spmap;

   method_spmap = (struct interpolation_method_spmap*)(method[0]);

   struct communicator * domain_comm = yac_get_domain_comm(method_spmap->domain);

   while(yac_comm_wait(domain_comm, method_spmap->tags.global_id_exchange_1[0]) ||
         yac_comm_wait(domain_comm, method_spmap->tags.global_id_exchange_1[1]) ||
         yac_comm_wait(domain_comm, method_spmap->tags.global_id_exchange_2[0]) ||
         yac_comm_wait(domain_comm, method_spmap->tags.global_id_exchange_2[1]) ||
         yac_comm_wait(domain_comm,
                           method_spmap->tags.results_or_search_request_header) ||
         yac_comm_wait(domain_comm, method_spmap->tags.search_request) ||
         yac_comm_wait(domain_comm, method_spmap->tags.results) ||
         yac_comm_wait(domain_comm, method_spmap->tags.finished));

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

   free(method);
}

 static struct global_search *
 get_global_search(struct interpolation_method * method) {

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

