#include <stdlib.h>
#include <string.h>

#include "field_interpolation.h"
#include "interpolation_method.h"
#include "interpolation_plan.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "global_search.h"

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
generate_field_interpolation_tag(struct field_interpolation * interpolation) {

   char const * str_base_str          = "field interpolation";
   char const * str_results           = "results";
   char const * str_point_data_header = "point data header";
   char const * str_halo              = "halo init header";
   char const * str_halo_data         = "halo init data";
   char const * str_halo_exchange     = "halo exchange data";
   char const * str_point_data        = "point data";
   char const * str_point_put_get     = "point put get";

   struct global_search const * search;

   search = interpolation->search;

   struct communicator * search_comm, * domain_comm;

   search_comm = get_communicator(*search);
   domain_comm = get_domain_comm(interpolation->field->domain);

   char const * local_domain_name;
   char const * remote_domain_name;

   local_domain_name  = get_local_domain_name(*search);
   remote_domain_name = get_remote_domain_name(*search);

   char const * local_field_name;
   char const * remote_field_name;

   local_field_name  = interpolation->field->name;
   remote_field_name = interpolation->other_field_name;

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
   interpolation->tags.interpolation_results_send = get_unique_comm_tag(*search_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_results);
   interpolation->tags.interpolation_results_recv = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_point_data);
   interpolation->tags.interpolation_point_data_send = get_unique_comm_tag(*search_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_point_data);
   interpolation->tags.interpolation_point_data_recv = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_point_data_header);
   interpolation->tags.interpolation_point_data_header_send = get_unique_comm_tag(*search_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_point_data_header);
   interpolation->tags.interpolation_point_data_header_recv = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_halo);
   interpolation->tags.interpolation_halo_send = get_unique_comm_tag(*domain_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_halo);
   interpolation->tags.interpolation_halo_recv = get_unique_comm_tag(*domain_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_data);
   interpolation->tags.interpolation_halo_data_send = get_unique_comm_tag(*domain_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_data);
   interpolation->tags.interpolation_halo_data_recv = get_unique_comm_tag(*domain_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_exchange);
   interpolation->tags.interpolation_halo_exchange_send = get_unique_comm_tag(*domain_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_halo_exchange);
   interpolation->tags.interpolation_halo_exchange_recv = get_unique_comm_tag(*domain_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_point_put_get);
   interpolation->tags.interpolation_put = get_unique_comm_tag(*search_comm, str_buf);
   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_point_put_get);
   interpolation->tags.interpolation_get = get_unique_comm_tag(*search_comm, str_buf);

   free(str_buf);
}

/**
 * merges all collected target requests (coordinates and global ids) and
 * applies the intepolation method stack to this information
 */
static void
process_collected_target_requests(struct field_interpolation * interpolation) {

   unsigned i;

   interpolation->total_num_points = 0;

   for (i = 0; i < interpolation->num_target_requests; ++i)
      interpolation->total_num_points += interpolation->target_requests[i].num_points;

   interpolation->collected_global_ids = malloc(interpolation->total_num_points *
      sizeof(*(interpolation->collected_global_ids)));
   interpolation->collected_x_coordinates = malloc(interpolation->total_num_points *
      sizeof(*(interpolation->collected_x_coordinates)));
   interpolation->collected_y_coordinates = malloc(interpolation->total_num_points *
      sizeof(*(interpolation->collected_y_coordinates)));

   unsigned offset = 0;

   // merge information of all target requests
   for (i = 0; i < interpolation->num_target_requests; ++i) {

      memcpy(interpolation->collected_global_ids+offset,
             interpolation->target_requests[i].global_ids,
             interpolation->target_requests[i].num_points *
             sizeof(*(interpolation->collected_global_ids)));
      memcpy(interpolation->collected_x_coordinates+offset,
             interpolation->target_requests[i].x_coordinates,
             interpolation->target_requests[i].num_points *
             sizeof(*(interpolation->collected_x_coordinates)));
      memcpy(interpolation->collected_y_coordinates+offset,
             interpolation->target_requests[i].y_coordinates,
             interpolation->target_requests[i].num_points *
             sizeof(*(interpolation->collected_y_coordinates)));

      offset += interpolation->target_requests[i].num_points;
   }

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(interpolation->field));

   // apply method stack to collected target information
   do_search_interpolation_method(interpolation->methods, interpolation->plans,
                                  interpolation->collected_global_ids,
                                  interpolation->collected_x_coordinates,
                                  interpolation->collected_y_coordinates,
                                  interpolation->total_num_points,
                                  interpolation->num_interpolated_points_per_method,
                                  num_points_per_subdomain);
}

/**
 * receives and collectes the points that have to be interpolated
 * by the target processes (called on source side)
 *
 * once all points are collected an interpolation method stack
 * is applied to the collected data
 */
static void
receive_interpolation_init_header_callback(struct communicator * comm,
                                           struct comm_message msg,
                                           void * user_data) {

   struct field_interpolation * interpolation;

   interpolation = user_data;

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
             interpolation->tags.interpolation_point_data_recv, comm);
   comm_recv(int_buffer, &num_points, COMM_INT, msg.src_rank,
             interpolation->tags.interpolation_point_data_recv, comm);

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
   request = interpolation->target_requests + interpolation->num_target_requests++;
   request->x_coordinates = x_coordinates;
   request->y_coordinates = y_coordinates;
   request->global_ids = int_buffer;
   request->num_points = num_points;
   request->point_location = point_location;
   request->rank = msg.src_rank;

   // if the last message was received
   //! \todo make this operation atomic
   if (!--(interpolation->num_open_target_requests))
      process_collected_target_requests(interpolation);
}

/**
 * receives from source process the global ids of points which are interpolated by it
 * (called on target side)
 */
static void
receive_interpolation_results_callback(struct communicator * comm,
                                       struct comm_message msg,
                                       void * user_data) {

   struct field_interpolation * interpolation;

   interpolation = user_data;

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(interpolation->search->local_domain);

   interpolation->recv_ranks[interpolation->num_recv_messages] = msg.src_rank;

   unsigned * recv_points;
   unsigned * num_recv_points_per_subdomain;

   recv_points = malloc(msg.count * sizeof(*recv_points));
   num_recv_points_per_subdomain = malloc(msg.count * sizeof(*num_recv_points_per_subdomain));

   unsigned i, offset = 0;

   // match the received global ids with the global ids of each
   // local subdomain and generate the receive list
   for (i = 0; i < num_subdomains; ++i) {

      match_global_ids(interpolation->search->local_domain, i,
                       interpolation->field->points[0][0]->location,
                       (int*)(msg.buffer), msg.count, NULL, NULL,
                       num_recv_points_per_subdomain+i,
                       recv_points + offset,0);

      offset += num_recv_points_per_subdomain[i];
   }

   set_dependencies(interpolation->recv_list + interpolation->num_recv_messages,
                    num_subdomains, num_recv_points_per_subdomain, recv_points);

   interpolation->num_recv_messages++;

   if (msg.count > interpolation->max_recv_buffer_size)
      interpolation->max_recv_buffer_size = msg.count;
}

static void insertion_sort(unsigned element, unsigned * a, unsigned * curr_length) {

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

static void
pack_points_data_cell(double ** point_coords, int ** global_ids,
                      unsigned * num_points_to_send, struct global_search * search,
                      enum location point_location, struct coupling_field * field,
                      unsigned rank) {

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(search->local_domain);

   unsigned i, j;

   struct const_dep_list * search_results;

   search_results = get_matching_local_cell_ids(*search, rank);

   unsigned const * matching_local_cell_ids;
   unsigned num_matching_local_cell_ids;

   // for all subdomains
   for (i = 0; i < num_subdomains; ++i) {

      matching_local_cell_ids = get_dependencies_of_element(*search_results, i);
      num_matching_local_cell_ids = search_results->num_deps_per_element[i];

      *num_points_to_send = num_matching_local_cell_ids;

      int const * subdomain_global_ids;

      subdomain_global_ids = get_global_ids(search->local_domain, i, point_location);

      struct grid * point_grid;

      point_grid = get_point_grid(field->points[i][0]);

      *global_ids = malloc(num_matching_local_cell_ids * sizeof(**global_ids));
      *point_coords = malloc(num_matching_local_cell_ids * sizeof(**point_coords));

      for (j = 0; j < num_matching_local_cell_ids; ++j) {

         unsigned local_id;
         local_id = matching_local_cell_ids[j];

         (*global_ids)[i] = subdomain_global_ids[local_id];
         (*point_coords)[2*i+0] = point_grid->cell_corners_x[get_corner_x_coord(*point_grid, local_id)];
         (*point_coords)[2*i+1] = point_grid->cell_corners_y[get_corner_y_coord(*point_grid, local_id)];
      }
   }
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
pack_points_data_corner_edge(double ** point_coords, int ** global_ids,
                             unsigned * num_points_to_send, struct global_search * search,
                             enum location point_location, struct coupling_field * field,
                             unsigned rank) {

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(search->local_domain);

   unsigned i, j, k;

   unsigned * local_ids = NULL; // local corner or edge ids
   unsigned local_ids_array_size = 0;
   unsigned num_local_ids = 0;

   *global_ids = NULL;
   unsigned global_ids_array_size = 0;
   *num_points_to_send = 0;

   *point_coords = NULL;
   unsigned point_coords_array_size = 0;

   struct const_dep_list * search_results;

   search_results = get_matching_local_cell_ids(*search, rank);

   unsigned const * matching_local_cell_ids;
   unsigned num_matching_local_cell_ids;

   // for all subdomains
   for (i = 0; i < num_subdomains; ++i) {

      matching_local_cell_ids = get_dependencies_of_element(*search_results, i);
      num_matching_local_cell_ids = search_results->num_deps_per_element[i];

      struct grid * grid;

      grid = get_subdomain_grid(*(search->local_domain), i);

      for (j = 0; j < num_matching_local_cell_ids; ++j) {

         unsigned const * curr_local_ids;
         unsigned curr_num_points;

         if (point_location == EDGE) {
            curr_local_ids = get_cell_edge_indices(grid, matching_local_cell_ids[j]);
            curr_num_points = get_num_cell_edges(*grid, matching_local_cell_ids[j]);
         } else {
            curr_local_ids = get_cell_corner_indices(*grid, matching_local_cell_ids[j]);
            curr_num_points = get_num_cell_corners(*grid, matching_local_cell_ids[j]);
         }

         ENSURE_ARRAY_SIZE(local_ids, local_ids_array_size,
                           num_local_ids + curr_num_points);

         for (k = 0; k < curr_num_points; ++k)
            if (!is_halo_point(search->local_domain, i, point_location,
                               curr_local_ids[k], NULL))
               insertion_sort(curr_local_ids[k], local_ids,
                              &num_local_ids);
      }

      ENSURE_ARRAY_SIZE(*global_ids, global_ids_array_size,
                        *num_points_to_send + num_local_ids);
      ENSURE_ARRAY_SIZE(*point_coords, point_coords_array_size,
                        2 * (*num_points_to_send) + 2 * num_local_ids);

      int const * subdomain_global_ids;

      subdomain_global_ids = get_global_ids(search->local_domain, i, point_location);

      struct grid * point_grid;

      point_grid = get_point_grid(field->points[i][0]);

      // pack the corners into the buffers
      for (j = 0; j < num_local_ids; ++j) {

         (*global_ids)[*num_points_to_send] = subdomain_global_ids[local_ids[j]];

         (*point_coords)[2 * (*num_points_to_send) + 0] =
            point_grid->cell_corners_x[get_corner_x_coord(*point_grid,local_ids[j])];
         (*point_coords)[2 * (*num_points_to_send) + 1] =
            point_grid->cell_corners_y[get_corner_y_coord(*point_grid,local_ids[j])];

         ++*num_points_to_send;
      }

      free_grid(point_grid);
   }

   free(local_ids);
}

/**
 * packs point data, of points that might be able to be interpolated by the
 * specified source process (defined by rank), of the local target process
 * into the array point_coords and global_ids
 */
static void
pack_point_data(double ** point_coords, int ** global_ids,
                unsigned * num_points_to_send, struct global_search * search,
                enum location point_location, struct coupling_field * field,
                unsigned rank) {

   switch(point_location) {

      case (CELL):
         pack_points_data_cell(point_coords, global_ids, num_points_to_send,
                               search, point_location, field, rank);
         break;
      case (CORNER):
      case (EDGE):
         pack_points_data_corner_edge(point_coords, global_ids, num_points_to_send,
                                      search, point_location, field, rank);
         break;
      default:
         abort_message("ERROR: invalid point location in pack_point_data\n", __FILE__, __LINE__);
   };
}

/**
 * send the data about points that need to be interpolated to the
 * specified source process and sets up a comm_recv_callback for the results
 */
static void
send_interpolation_data(struct field_interpolation * interpolation, unsigned rank) {

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(interpolation->search->local_domain);

   enum location point_location;

   point_location = interpolation->field->points[0][0]->location;

   double * points;
   int * global_ids;
   unsigned num_points_to_send;

   // generate list of cells/points might be interpolated by the other process
   pack_point_data(&points, &global_ids, &num_points_to_send,
                   interpolation->search, point_location, interpolation->field,
                   rank);

   // set up receive for results
   comm_recv_callback(num_points_to_send, COMM_INT, rank,
                      interpolation->tags.interpolation_results_recv,
                      interpolation->comm, interpolation,
                      receive_interpolation_results_callback, NULL);

   // send point data
   if (num_points_to_send > 0) {
      // send packed data
      comm_bsend(points, 2 * num_points_to_send, COMM_DBLE, rank,
                 interpolation->tags.interpolation_point_data_send,
                 interpolation->comm);
      comm_bsend(global_ids, num_points_to_send, COMM_INT, rank,
                 interpolation->tags.interpolation_point_data_send,
                 interpolation->comm);
   }

   free(points);
   free(global_ids);

   unsigned header[2];

   header[0] = num_points_to_send;
   header[1] = point_location;

   // send header (buffer size, point_location)
   comm_bsend(header, 2, COMM_UINT, rank,
              interpolation->tags.interpolation_point_data_header_send,
              interpolation->comm);
}

/**
 * returns to the target processes the global ids of the points that are interpolated
 * by the local source process
 *
 * in addition the send_list for the put operation is generated
 */
static void
return_interpolation_points(struct field_interpolation * interpolation) {

   unsigned i, j, k;
   unsigned total_num_interpolated_points = 0;

   for (i = 0; i < interpolation->num_interpolation_methods; ++i)
      total_num_interpolated_points +=
         interpolation->num_interpolated_points_per_method[i];

   int * interpolated_points = NULL; // global ids of interpolated points that were
                                     // requested by the current target process
   unsigned interpolated_points_array_size = 0;

   unsigned * send_points = NULL;
   unsigned send_points_array_size = 0;
   unsigned num_send_points = 0;

   unsigned * num_send_points_per_target;

   num_send_points_per_target = malloc(interpolation->num_target_requests *
                                       sizeof(*num_send_points_per_target));

   //---------------------------------------------------------------------
   // return to the target processes the global ids of the points that are
   // interpolated by the local source process
   //---------------------------------------------------------------------

   for (i = 0; i < interpolation->num_target_requests; ++i) {

      unsigned curr_num_interpolated_points = 0;

      ENSURE_ARRAY_SIZE(interpolated_points, interpolated_points_array_size,
                        interpolation->target_requests[i].num_points);

      ENSURE_ARRAY_SIZE(send_points, send_points_array_size, num_send_points +
                        interpolation->target_requests[i].num_points);

      for (j = 0; j < interpolation->target_requests[i].num_points; ++j) {

         for (k = 0; k < total_num_interpolated_points; ++k)
            if (interpolation->collected_global_ids[k] ==
                interpolation->target_requests[i].global_ids[j]) {

               interpolated_points[curr_num_interpolated_points++] =
                  interpolation->collected_global_ids[k];

               send_points[num_send_points++] = k;

               break;
            }
      }

      // return global ids of interpolation points to targets
      comm_bsend(interpolated_points, curr_num_interpolated_points, COMM_INT,
                 interpolation->target_requests[i].rank,
                 interpolation->tags.interpolation_results_send,
                 interpolation->comm);

      num_send_points_per_target[i] = curr_num_interpolated_points;
   }

   //---------------------------------------
   // set up send_list for the put operation
   //---------------------------------------

   interpolation->total_num_interpolated_points = total_num_interpolated_points;

   free(interpolated_points);

   send_points = realloc(send_points, num_send_points * sizeof(*send_points));
   set_dependencies(&(interpolation->send_list), interpolation->num_target_requests,
                    num_send_points_per_target, send_points);
   interpolation->send_ranks = malloc(interpolation->num_target_requests *
                                      sizeof(*(interpolation->send_ranks)));
   for (i = 0; i < interpolation->num_target_requests; ++i) {
      if (num_send_points_per_target[i] > interpolation->max_send_buffer_size)
         interpolation->max_send_buffer_size = num_send_points_per_target[i];
      interpolation->send_ranks[i] = interpolation->target_requests[i].rank;
   }
}

/**
 * send halo requests to other source processes and set up local halo receive list
 */
static void
send_halo_requests(struct field_interpolation * interpolation) {

   unsigned i, j, k;

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(interpolation->field));

   unsigned total_num_halo_points = 0;

   struct interpolation_method_data_request * data_request;

   // get the data_requests of the interpolation methods
   data_request = malloc(num_points_per_subdomain * sizeof(*data_request));
   get_source_exchance_data_interpolation_method(interpolation->methods, &data_request,
                                                 num_points_per_subdomain);

   // get the total number of requested points from all interpolation methods on the
   // interpolation method stack
   for (i = 0; i < num_points_per_subdomain; ++i) {
      total_num_halo_points += data_request[i].num_points;
      interpolation->num_halo_recv_points_per_points_set[i] = data_request[i].num_points;
   }

   struct communicator * domain_comm;
   unsigned domain_comm_size, domain_comm_rank;

   domain_comm = get_domain_comm(interpolation->field->domain);
   domain_comm_size = get_comm_size(*domain_comm);
   domain_comm_rank = get_comm_rank(*domain_comm);

   int * send_buffer = NULL;
   unsigned send_buffer_array_size = 0;
   unsigned num_points_to_send;
   unsigned * num_points_to_send_per_point_set;

   num_points_to_send_per_point_set = malloc(num_points_per_subdomain *
                                             sizeof(*num_points_to_send_per_point_set));

   interpolation->halo_recv_points = malloc(total_num_halo_points *
                                            sizeof(*(interpolation->halo_recv_points)));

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

            interpolation->halo_recv_points[halo_recv_point_id].position = k;
            interpolation->halo_recv_points[halo_recv_point_id].points_set_idx = j;
            halo_recv_point_id++;
         }
      }

      interpolation->halo_recv_ranks[interpolation->num_halo_recv_messages] = i;
      interpolation->num_halo_recv_points_per_msg[interpolation->num_halo_recv_messages] =
         num_points_to_send;

      interpolation->num_halo_recv_messages++;

      if (num_points_to_send > 0)
         comm_bsend(send_buffer, num_points_to_send, COMM_INT, i,
                    interpolation->tags.interpolation_halo_data_send, domain_comm);

      comm_bsend(num_points_to_send_per_point_set, num_points_per_subdomain,
                 COMM_UINT, i, interpolation->tags.interpolation_halo_send,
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

   struct field_interpolation * interpolation;

   interpolation = (struct field_interpolation*)data;

   // return to the target processes the points that can be interpolated by the
   // local process
   // in addition the send_list for the put operation is generated
   return_interpolation_points(interpolation);

   // send halo requests to other source processes and set up local halo receive list
   send_halo_requests(interpolation);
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

   struct field_interpolation * interpolation;

   interpolation = (struct field_interpolation *)user_data;

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(interpolation->field));

   unsigned * num_points_to_recv, total_num_points_to_recv;

   num_points_to_recv = (unsigned*)msg.buffer;

   unsigned i, j, k;

   // calculate the total number of points that are requested
   total_num_points_to_recv = 0;
   for (i = 0; i < num_points_per_subdomain; ++i)
      total_num_points_to_recv += num_points_to_recv[i];

   if (total_num_points_to_recv == 0)  return;

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(interpolation->search->local_domain);

   int * global_ids;

   global_ids = malloc(total_num_points_to_recv * sizeof(*global_ids));

   comm_recv(global_ids, &total_num_points_to_recv, COMM_INT, msg.src_rank,
             interpolation->tags.interpolation_halo_data_recv, comm);

   unsigned curr_num_send_points = 0; // number of points already stored
                                      // in interpolation.halo_send_points

   for (i = 0; i < interpolation->num_halo_send_messages; ++i)
      curr_num_send_points += interpolation->num_halo_send_points_per_msg[i];

   interpolation->halo_send_points = realloc(interpolation->halo_send_points,
      (curr_num_send_points + total_num_points_to_recv) *
      sizeof(*(interpolation->halo_send_points)));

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

            point_location = interpolation->field->points[0][j]->location;

            match_global_ids(interpolation->field->domain, i, point_location,
                             curr_global_ids, num_points_to_recv[j], NULL,
                             matching_global_ids_idx, &num_matching_global_ids,
                             local_ids, 0);

            for (k = 0; k < num_matching_global_ids; ++k) {

               unsigned point_idx;

               point_idx = curr_num_send_points +
                           matching_global_ids_idx[k];
               interpolation->halo_send_points[point_idx].subdomain_idx = i;
               interpolation->halo_send_points[point_idx].local_id = local_ids[k];
               interpolation->halo_send_points[point_idx].points_set_idx = j;
            }
         }
         curr_global_ids += num_points_to_recv[j];
      }
   }

   interpolation->num_halo_send_points_per_msg[interpolation->num_halo_send_messages] =
      total_num_points_to_recv;
   interpolation->halo_send_ranks[interpolation->num_halo_send_messages] =
      msg.src_rank;
   interpolation->num_halo_send_messages++;

   free(local_ids);
   free(matching_global_ids_idx);
   free(global_ids);
}

static void
init_field_interpolation_source(struct field_interpolation * interpolation) {

   unsigned i, comm_size;

   comm_size = get_comm_size(*interpolation->comm);

   for (interpolation->num_interpolation_methods = 0;
        interpolation->methods[interpolation->num_interpolation_methods] != NULL;
        interpolation->num_interpolation_methods++);
   interpolation->plans = malloc((interpolation->num_interpolation_methods + 1)*
                                 sizeof(*(interpolation->plans)));
   for (i = 0; i < interpolation->num_interpolation_methods+1; ++i)
      interpolation->plans[i] = NULL;
   interpolation->num_interpolated_points_per_method = calloc(
      interpolation->num_interpolation_methods,
      sizeof(*(interpolation->num_interpolated_points_per_method)));

   set_finish_callback_interpolation_method(interpolation->methods,
                                             method_finish_callback,
                                             interpolation);

   interpolation->num_open_target_requests = 0;
   for (i = 0; i < comm_size; ++i)
      if (source_process_has_overlap_with(*(interpolation->search), i))
         interpolation->num_open_target_requests++;

   interpolation->num_target_requests = 0;

   interpolation->target_requests = malloc(interpolation->num_open_target_requests *
                                           sizeof(*(interpolation->target_requests)));

   interpolation->max_send_buffer_size = 0;

   for (i = 0; i < comm_size; ++i) {
      if (source_process_has_overlap_with(*(interpolation->search), i)) {
         comm_recv_callback(2, COMM_UINT, i,
                            interpolation->tags.interpolation_point_data_header_recv,
                            interpolation->comm, interpolation,
                            receive_interpolation_init_header_callback, NULL);
      }
   }

   struct communicator * domain_comm;
   unsigned domain_comm_size, domain_comm_rank;

   domain_comm = get_domain_comm(interpolation->field->domain);
   domain_comm_size = get_comm_size(*domain_comm);
   domain_comm_rank = get_comm_rank(*domain_comm);

   interpolation->halo_send_points = NULL;
   interpolation->halo_recv_points = NULL;
   interpolation->num_halo_send_points_per_msg = malloc(domain_comm_size *
      sizeof(*(interpolation->num_halo_send_points_per_msg)));
   interpolation->num_halo_recv_points_per_msg = malloc(domain_comm_size *
      sizeof(*(interpolation->num_halo_recv_points_per_msg)));
   interpolation->halo_send_ranks = malloc(domain_comm_size *
      sizeof(*(interpolation->halo_send_ranks)));
   interpolation->halo_recv_ranks = malloc(domain_comm_size *
      sizeof(*(interpolation->halo_recv_ranks)));
   interpolation->num_halo_send_messages = 0;
   interpolation->num_halo_recv_messages = 0;

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(interpolation->field));

   interpolation->num_halo_recv_points_per_points_set =
      malloc(num_points_per_subdomain *
             sizeof(*(interpolation->num_halo_recv_points_per_points_set)));

   for (i = 0; i < domain_comm_size; ++i)
      if (i != domain_comm_rank)
         comm_recv_callback(num_points_per_subdomain, COMM_UINT, i,
                            interpolation->tags.interpolation_halo_recv,
                            domain_comm, interpolation,
                            receive_interpolation_halo_callback, NULL);
}

static void
init_field_interpolation_target(struct field_interpolation * interpolation) {

   unsigned i, comm_size;

   comm_size = get_comm_size(*interpolation->comm);

   interpolation->plans = NULL;
   interpolation->num_interpolated_points_per_method = NULL;

   int * has_overlap;

   has_overlap = malloc(comm_size * sizeof(*has_overlap));
   interpolation->num_open_result_requests = 0;

   for (i = 0; i < comm_size; ++i) {
      has_overlap[i] = target_process_has_overlap_with(*(interpolation->search), i);
      if (has_overlap[i])
         interpolation->num_open_result_requests++;
   }

   interpolation->recv_ranks = malloc(interpolation->num_open_result_requests *
                                      sizeof(*(interpolation->recv_ranks)));
   interpolation->recv_list = malloc(interpolation->num_open_result_requests *
                                     sizeof(*(interpolation->recv_list)));
   interpolation->num_recv_messages = 0;
   interpolation->max_recv_buffer_size = 0;

   for (i = 0; i < comm_size; ++i)
      if (has_overlap[i])
         // send points to be interpolated to the source processes
         send_interpolation_data(interpolation, i);

   free(has_overlap);
}

/**
 * initialisation routines for target and source processes
 */
void init_field_interpolation(struct field_interpolation * interpolation,
                              struct coupling_field * field,
                              struct global_search * search,
                              char * other_field_name,
                              unsigned is_source, unsigned is_target,
                              struct interpolation_method ** methods) {

   interpolation->is_source = is_source;
   interpolation->is_target = is_target;
   interpolation->search = search;
   interpolation->other_field_name = other_field_name;
   interpolation->methods = methods;
   interpolation->field = field;
   interpolation->comm = get_communicator(*search);
   generate_field_interpolation_tag(interpolation);

   if (interpolation->is_source)
      init_field_interpolation_source(interpolation);

   if (interpolation->is_target)
      init_field_interpolation_target(interpolation);
}

/**
 * enddef routine for source an target processes
 */
void enddef_field_interpolation(struct field_interpolation * interpolation) {

   if (interpolation->is_source) {

      comm_wait(interpolation->comm,
                interpolation->tags.interpolation_point_data_header_recv);

      enddef_interpolation_method(interpolation->methods);

      comm_wait(get_domain_comm(interpolation->field->domain),
                interpolation->tags.interpolation_halo_recv);
   }

   if (interpolation->is_target) {

      comm_wait(interpolation->comm, interpolation->tags.interpolation_results_recv);

      interpolation->recv_ranks = realloc(interpolation->recv_ranks,
                                          interpolation->num_recv_messages *
                                          sizeof(*(interpolation->recv_ranks)));
      interpolation->recv_list = realloc(interpolation->recv_list,
                                         interpolation->num_recv_messages *
                                         sizeof(*(interpolation->recv_list)));
   }
}

/**
 * exchanges required halo data between source processes in the put operation
 */
void exchange_halo_data(struct field_interpolation * interpolation,
                        double *** extended_data) {

   unsigned i, j;

   unsigned num_points_per_subdomain;

   num_points_per_subdomain = get_num_points_per_subdomain(*(interpolation->field));

   double * send_buffer;
   unsigned max_send_buffer_size = 0;
   double * recv_buffer;
   unsigned max_recv_buffer_size = 0;

   for (i = 0; i < interpolation->num_halo_send_messages; ++i)
      if (interpolation->num_halo_send_points_per_msg[i] > max_send_buffer_size)
         max_send_buffer_size = interpolation->num_halo_send_points_per_msg[i];

   for (i = 0; i < interpolation->num_halo_recv_messages; ++i)
      if (interpolation->num_halo_recv_points_per_msg[i] > max_recv_buffer_size)
         max_recv_buffer_size = interpolation->num_halo_recv_points_per_msg[i];

   send_buffer = malloc(max_send_buffer_size * sizeof(*send_buffer));
   recv_buffer = malloc(max_recv_buffer_size * sizeof(*recv_buffer));

   unsigned halo_send_point_id = 0;

   struct communicator * domain_comm;

   domain_comm = get_domain_comm(interpolation->field->domain);

   // send halo data

   for (i = 0; i < interpolation->num_halo_send_messages; ++i) {

      for (j = 0; j < interpolation->num_halo_send_points_per_msg[i]; ++j) {

         unsigned subdomain_idx = interpolation->halo_send_points[halo_send_point_id].subdomain_idx;
         unsigned local_id = interpolation->halo_send_points[halo_send_point_id].local_id;
         unsigned points_set_idx = interpolation->halo_send_points[halo_send_point_id].points_set_idx;
         halo_send_point_id++;

         send_buffer[j] = extended_data[1 + subdomain_idx][points_set_idx][local_id];
      }

      comm_bsend(send_buffer, interpolation->num_halo_send_points_per_msg[i], COMM_DBLE,
                 interpolation->halo_send_ranks[i],
                 interpolation->tags.interpolation_halo_exchange_send,
                 domain_comm);
   }

   unsigned halo_recv_point_id = 0;

   // recv halo data

   for (i = 0; i < interpolation->num_halo_recv_messages; ++i) {

      unsigned num_points_to_recv = interpolation->num_halo_recv_points_per_msg[i];

      comm_recv(recv_buffer, &num_points_to_recv, COMM_DBLE,
                interpolation->halo_recv_ranks[i],
                interpolation->tags.interpolation_halo_exchange_recv,
                domain_comm);

      for (j = 0; j < interpolation->num_halo_recv_points_per_msg[i]; ++j) {

         unsigned position = interpolation->halo_recv_points[halo_recv_point_id].position;
         unsigned points_set_idx = interpolation->halo_recv_points[halo_recv_point_id].points_set_idx;
         halo_recv_point_id++;

         extended_data[0][points_set_idx][position] = recv_buffer[j];
      }
   }

   free(send_buffer);
   free(recv_buffer);
}

/**
 * put operation routine
 */
void put_field(struct field_interpolation * interpolation, double *** data) {

   double * interpolated_data;

   interpolated_data = malloc(interpolation->total_num_interpolated_points *
                              sizeof(*interpolated_data));

   unsigned i, j;
   unsigned num_subdomains;
   unsigned num_points_per_subdomain;
   double *** extended_data; // data array extended by additional data from
                             // other source processes

   num_points_per_subdomain = get_num_points_per_subdomain(*(interpolation->field));
   num_subdomains = get_num_subdomains(interpolation->search->local_domain);

   extended_data = malloc((num_subdomains + 1) * sizeof(*extended_data));
   extended_data[0] = malloc(num_points_per_subdomain * sizeof(**extended_data));
   for (i = 0; i < num_points_per_subdomain; ++i)
      if (interpolation->num_halo_recv_points_per_points_set[i])
         extended_data[0][i] = malloc(interpolation->num_halo_recv_points_per_points_set[i] *
                                      sizeof(***extended_data));
      else
         extended_data[0][i] = NULL;

   for (i = 0; i < num_subdomains; ++i)
      extended_data[i+1] = data[i];

   // do pre interpolation communication
   exchange_halo_data(interpolation, extended_data);

   // execute interpolation plan
   execute_interpolation_plan_element(interpolation->plans, extended_data,
                                      interpolated_data);

   //-------------------
   // distribute results
   //-------------------

   double * send_buffer;

   send_buffer = malloc(interpolation->max_send_buffer_size * sizeof(*send_buffer));

   for (i = 0; i < interpolation->send_list.num_elements; ++i) {

      if (interpolation->send_list.num_deps_per_element[i] == 0)
         continue;

      unsigned const * send_points;
      unsigned num_points_to_send;

      send_points = get_dependencies_of_element(*(struct const_dep_list*)&(interpolation->send_list), i);
      num_points_to_send = interpolation->send_list.num_deps_per_element[i];

      for (j = 0; j < num_points_to_send; ++j)
         send_buffer[j] = interpolated_data[send_points[j]];

      comm_bsend(send_buffer, num_points_to_send, COMM_DBLE, interpolation->send_ranks[i],
                 interpolation->tags.interpolation_put, interpolation->comm);
   }

   free(send_buffer);
   for (i = 0; i < num_points_per_subdomain; ++i)
      free(extended_data[0][i]);
   free(extended_data[0]);
   free(extended_data);
   free(interpolated_data);
}

/**
 * get operation routine
 */
void get_field(struct field_interpolation * interpolation, double ** data) {

   double * recv_buffer;

   recv_buffer = malloc(interpolation->max_recv_buffer_size * sizeof(*recv_buffer));

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(interpolation->search->local_domain);

   unsigned i, j, k;

   for (i = 0; i < interpolation->num_recv_messages; ++i) {

      //----------------
      // receive results
      //----------------

      unsigned num_points_to_recv;

      num_points_to_recv = get_total_num_dependencies(interpolation->recv_list[i]);

      comm_recv(recv_buffer, &num_points_to_recv, COMM_DBLE, interpolation->recv_ranks[i], 
                interpolation->tags.interpolation_get, interpolation->comm);

      //---------------------------
      // copy results to data array
      //---------------------------

      for (j = 0; j < num_subdomains; ++j) {

         unsigned const * points_to_copy;
         unsigned num_points_to_copy;

         points_to_copy = get_dependencies_of_element(*(struct const_dep_list*)(interpolation->recv_list+i), j);
         num_points_to_copy = interpolation->recv_list[i].num_deps_per_element[j];

         for (k = 0; k < num_points_to_copy; ++k)
            data[j][points_to_copy[k]] = recv_buffer[k];
      }
   }

   free(recv_buffer);
}

void free_field_interpolation(struct field_interpolation * interpolation) {

   unsigned i;

   if (interpolation->is_source) {

      struct interpolation_plan_element ** plan;
      plan = interpolation->plans;
      while(*plan != NULL) {
         free_interpolation_plan_element(*plan);
         free(*(plan++));
      }
      free(interpolation->plans);

      free(interpolation->num_interpolated_points_per_method);

      for (i = 0; i < interpolation->num_target_requests; ++i) {
         free(interpolation->target_requests[i].x_coordinates);
         free(interpolation->target_requests[i].y_coordinates);
         free(interpolation->target_requests[i].global_ids);
      }
      free(interpolation->target_requests);

      free(interpolation->collected_global_ids);
      free(interpolation->collected_x_coordinates);
      free(interpolation->collected_y_coordinates);

      free_dep_list(&(interpolation->send_list));
      free(interpolation->send_ranks);

      free(interpolation->halo_send_points);
      free(interpolation->halo_recv_points);
      free(interpolation->num_halo_send_points_per_msg);
      free(interpolation->num_halo_recv_points_per_msg);
      free(interpolation->halo_send_ranks);
      free(interpolation->halo_recv_ranks);
      free(interpolation->num_halo_recv_points_per_points_set);
   }

   if (interpolation->is_target) {

      int comm_size;

      comm_size = get_comm_size(*interpolation->comm);

      for (i = 0; i < interpolation->num_recv_messages; ++i)
         free_dep_list(interpolation->recv_list+i);
      free(interpolation->recv_list);
      free(interpolation->recv_ranks);
   }
}
