#include <stdlib.h>
#include <string.h>

#include "field_interpolation.h"
#include "field_interpolation_tgt.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "global_search.h"


static void
field_interpolation_tgt_enddef(struct field_interpolation * interpolation);
static void
field_interpolation_tgt_put(struct field_interpolation * interpolation,
                            double *** data);
static void
field_interpolation_tgt_get(struct field_interpolation * interpolation,
                            double ** data);
static void
field_interpolation_tgt_delete(struct field_interpolation * interpolation);

static struct field_interpolation_vtable field_interpolation_tgt_vtable = {
                                       field_interpolation_tgt_enddef,
                                       field_interpolation_tgt_put,
                                       field_interpolation_tgt_get,
                                       field_interpolation_tgt_delete};

struct field_interpolation_tags {

   unsigned results_recv;
   unsigned point_data_send;
   unsigned point_data_header_send;
   unsigned get;
};

struct field_interpolation_tgt {

   struct field_interpolation_vtable * vtable;

   struct communicator * comm;

   struct field_interpolation_tags tags;

   unsigned num_subdomains;
   struct dep_list * recv_list_from; //!< contains for each source process that interpolates
                                     //!< points for the local process the positions in the
                                     //!< receive buffer of data designated for each local
                                     //!< subdomain (dimension [message idx]; element in
                                     //!< recv_list_from = domain)
   struct dep_list * recv_list_to;   //!< contains for each source process that interpolates
                                     //!< points for the local process the positions where to
                                     //!< copy the interpolated points in a get operation
                                     //!< (dimension [message idx]; element in
                                     //!< recv_list_to = domain)
   unsigned num_recv_messages;       //!< number of message to receive in a get operation
   unsigned * recv_ranks;            //!< source process ranks for the messages in recv_list
   unsigned max_recv_buffer_size;
};

struct temp_search_data {

   struct domain * local_domain;
   enum location point_location;
   struct field_interpolation_tgt * inter_tgt;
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
generate_field_interpolation_tag(struct field_interpolation_tgt * inter_tgt,
                                 struct global_search * search,
                                 struct coupling_field * field,
                                 char const * other_field_name) {

   char const * str_base_str          = "field interpolation";
   char const * str_results           = "results";
   char const * str_point_data_header = "point data header";
   char const * str_point_data        = "point data";
   char const * str_point_put_get     = "point put get";

   struct communicator * search_comm, * domain_comm;

   search_comm = get_communicator(*search);
   domain_comm = get_domain_comm(field->domain);

   char const * local_domain_name;
   char const * remote_domain_name;

   local_domain_name  = get_local_domain_name(*search);
   remote_domain_name = get_remote_domain_name(*search);

   char const * local_field_name;
   char const * remote_field_name;

   local_field_name  = field->name;
   remote_field_name = other_field_name;

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_point_data_header);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(local_domain_name) +
                      strlen(remote_domain_name) +
                      strlen(local_field_name) +
                      strlen(remote_field_name) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_results);
   inter_tgt->tags.results_recv = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_point_data);
   inter_tgt->tags.point_data_send = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, local_domain_name, remote_domain_name,
                       local_field_name, remote_field_name, str_point_data_header);
   inter_tgt->tags.point_data_header_send = get_unique_comm_tag(*search_comm, str_buf);

   generate_tag_string(str_buf, str_base_str, remote_domain_name, local_domain_name,
                       remote_field_name, local_field_name, str_point_put_get);
   inter_tgt->tags.get = get_unique_comm_tag(*search_comm, str_buf);

   free(str_buf);
}

/**
 * receives from source process the global ids of points which are interpolated by it
 */
static void
receive_interpolation_results_callback(struct communicator * comm,
                                       struct comm_message msg,
                                       void * user_data) {

   struct temp_search_data * search_data;

   search_data = (struct temp_search_data*)user_data;
                                       
   struct field_interpolation_tgt * inter_tgt;

   inter_tgt = search_data->inter_tgt;

   inter_tgt->recv_ranks[inter_tgt->num_recv_messages] = msg.src_rank;

   unsigned * recv_points;
   unsigned * num_recv_points_per_subdomain;
   unsigned * matching_ids_idx_sorted;

   recv_points = malloc(msg.count * sizeof(*recv_points));
   num_recv_points_per_subdomain = malloc(msg.count * sizeof(*num_recv_points_per_subdomain));
   matching_ids_idx_sorted = malloc(msg.count * sizeof(*matching_ids_idx_sorted));

   unsigned i, offset = 0;

   int * global_ids_search_idx;
   global_ids_search_idx = malloc(msg.count * sizeof(*global_ids_search_idx));
   for (i = 0; i < msg.count; ++i)
      global_ids_search_idx[i] = i;

   // sort the received global ids (required by match_global_ids)
   quicksort_index((int*)(msg.buffer), msg.count, global_ids_search_idx);

   // match the received global ids with the global ids of each
   // local subdomain and generate the receive list
   for (i = 0; i < inter_tgt->num_subdomains; ++i) {

      match_global_ids(search_data->local_domain, i, search_data->point_location,
                       (int*)(msg.buffer), msg.count, NULL, matching_ids_idx_sorted + offset,
                       num_recv_points_per_subdomain+i, recv_points + offset,0);

      offset += num_recv_points_per_subdomain[i];
   }

   if (offset != msg.count)
      abort_message("ERROR: could not find all received global ids in local "
                    "data (receive_interpolation_results_callback)\n",
                    __FILE__, __LINE__);

   unsigned * matching_ids_idx;
   matching_ids_idx = malloc(msg.count * sizeof(*matching_ids_idx));
   for (i = 0; i < msg.count; ++i)
      matching_ids_idx[i] = global_ids_search_idx[matching_ids_idx_sorted[i]];

   free(global_ids_search_idx);
   free(matching_ids_idx_sorted);

   set_dependencies(inter_tgt->recv_list_from + inter_tgt->num_recv_messages,
                    inter_tgt->num_subdomains, num_recv_points_per_subdomain,
                    matching_ids_idx);
   unsigned * num_recv_points_per_subdomain_;
   num_recv_points_per_subdomain_ = malloc(msg.count * sizeof(*num_recv_points_per_subdomain_));
   memcpy(num_recv_points_per_subdomain_, num_recv_points_per_subdomain,
          msg.count * sizeof(*num_recv_points_per_subdomain_));
   set_dependencies(inter_tgt->recv_list_to + inter_tgt->num_recv_messages,
                    inter_tgt->num_subdomains, num_recv_points_per_subdomain_,
                    recv_points);

   inter_tgt->num_recv_messages++;

   if (msg.count > inter_tgt->max_recv_buffer_size)
      inter_tgt->max_recv_buffer_size = msg.count;

   free(search_data);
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

//! \todo - routine needs some testing, because it is probably wrong
//!       - support for target masks is missing
static void
pack_points_data_cell(double ** point_coords, int ** global_ids,
                      unsigned * num_points_to_send, struct global_search * search,
                      enum location point_location, struct points *** points,
                      struct mask *** masks, unsigned points_idx, unsigned rank) {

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

      point_grid = get_point_grid(points[i][points_idx]);

      // this is most probably wrong...this only stores data from the last subdomain
      *global_ids = malloc(num_matching_local_cell_ids * sizeof(**global_ids));
      *point_coords = malloc(num_matching_local_cell_ids * sizeof(**point_coords));

      for (j = 0; j < num_matching_local_cell_ids; ++j) {

         unsigned local_id;
         local_id = matching_local_cell_ids[j];

         (*global_ids)[j] = subdomain_global_ids[local_id];
         (*point_coords)[2*j+0] = point_grid->cell_corners_x[get_corner_x_coord(*point_grid, local_id)];
         (*point_coords)[2*j+1] = point_grid->cell_corners_y[get_corner_y_coord(*point_grid, local_id)];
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
                             enum location point_location, struct points *** points,
                             struct mask *** masks, unsigned points_idx, unsigned rank) {

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(search->local_domain);

   unsigned i, j, k;

   unsigned * local_ids = NULL; // local corner or edge ids
   unsigned local_ids_array_size = 0;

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

      unsigned num_local_ids = 0;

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

      point_grid = get_point_grid(points[i][points_idx]);

      // pack the corners into the buffers
      for (j = 0; j < num_local_ids; ++j) {

         if (masks != NULL &&
             masks[i][points_idx]->mask[local_ids[j]] == 1)
            continue;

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
                enum location point_location, struct points *** points,
                struct mask *** masks, unsigned points_idx, unsigned rank) {

   switch(point_location) {

      case (CELL):
         pack_points_data_cell(point_coords, global_ids, num_points_to_send,
                               search, point_location, points, masks,
                               points_idx, rank);
         break;
      case (CORNER):
      case (EDGE):
         pack_points_data_corner_edge(point_coords, global_ids, num_points_to_send,
                                      search, point_location, points, masks,
                                      points_idx, rank);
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
send_interpolation_data(struct field_interpolation_tgt * inter_tgt, unsigned rank,
                        struct global_search * search, struct coupling_field * field,
                        unsigned points_idx,
                        enum field_interpolation_tgt_mask_handling mask_handling) {

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(search->local_domain);

   enum location point_location;

   point_location = field->points[0][points_idx]->location;

   double * points;
   int * global_ids;
   unsigned num_points_to_send;
   struct mask *** masks;

   if (mask_handling == TGT_NO_INTERP)
      masks = field->masks;
   else
      masks = NULL;

   // generate list of cells/points might be interpolated by the other process
   pack_point_data(&points, &global_ids, &num_points_to_send,
                   search, point_location, field->points, masks, points_idx, rank);

   struct temp_search_data * search_data;

   search_data = malloc(1 * sizeof(*search_data));

   search_data->local_domain = search->local_domain;
   search_data->point_location = point_location;
   search_data->inter_tgt = inter_tgt;

   // set up receive for results
   comm_recv_callback(num_points_to_send, COMM_INT, rank,
                      inter_tgt->tags.results_recv,
                      inter_tgt->comm, search_data,
                      receive_interpolation_results_callback, NULL);

   // send point data
   if (num_points_to_send > 0) {
      // send packed data
      comm_bsend(points, 2 * num_points_to_send, COMM_DBLE, rank,
                 inter_tgt->tags.point_data_send, inter_tgt->comm);
      comm_bsend(global_ids, num_points_to_send, COMM_INT, rank,
                 inter_tgt->tags.point_data_send, inter_tgt->comm);
   }

   free(points);
   free(global_ids);

   unsigned header[2];

   header[0] = num_points_to_send;
   header[1] = point_location;

   // send header (buffer size, point_location)
   comm_bsend(header, 2, COMM_UINT, rank, inter_tgt->tags.point_data_header_send,
              inter_tgt->comm);
}

struct field_interpolation *
new_field_interpolation_tgt_mask(struct coupling_field * field,
                                 struct global_search * search,
                                 char * other_field_name,
                                 unsigned points_idx,
                                 enum field_interpolation_tgt_mask_handling mask_handling) {

   struct field_interpolation_tgt * inter_tgt;

   inter_tgt = malloc(1 * sizeof(*inter_tgt));

   inter_tgt->vtable = &field_interpolation_tgt_vtable;
   inter_tgt->num_subdomains = get_num_subdomains(search->local_domain);
   inter_tgt->comm = get_communicator(*search);
   generate_field_interpolation_tag(inter_tgt, search, field, other_field_name);

   unsigned i, comm_size;

   comm_size = get_comm_size(*inter_tgt->comm);

   int * has_overlap;
   unsigned num_result_requests;

   has_overlap = malloc(comm_size * sizeof(*has_overlap));
   num_result_requests = 0;

   for (i = 0; i < comm_size; ++i) {
      has_overlap[i] = target_process_has_overlap_with(*search, i);
      if (has_overlap[i])
         num_result_requests++;
   }

   inter_tgt->recv_ranks = malloc(num_result_requests * sizeof(*(inter_tgt->recv_ranks)));
   inter_tgt->recv_list_from = malloc(num_result_requests * sizeof(*(inter_tgt->recv_list_from)));
   inter_tgt->recv_list_to = malloc(num_result_requests * sizeof(*(inter_tgt->recv_list_to)));
   inter_tgt->num_recv_messages = 0;
   inter_tgt->max_recv_buffer_size = 0;

   for (i = 0; i < comm_size; ++i)
      if (has_overlap[i])
         // send points to be interpolated to the source processes
         send_interpolation_data(inter_tgt, i, search, field,
                                 points_idx, mask_handling);

   free(has_overlap);

   return (struct field_interpolation*)inter_tgt;
}

struct field_interpolation *
new_field_interpolation_tgt(struct coupling_field * field,
                            struct global_search * search,
                            char * other_field_name,
                            unsigned points_idx) {

   return new_field_interpolation_tgt_mask(field, search, other_field_name,
                                           points_idx, TGT_IGNORE_MASK);
}

static void
field_interpolation_tgt_enddef(struct field_interpolation * interpolation) {

   struct field_interpolation_tgt * inter_tgt;

   inter_tgt = (struct field_interpolation_tgt*)interpolation;

   comm_wait(inter_tgt->comm, inter_tgt->tags.results_recv);

   inter_tgt->recv_ranks = realloc(inter_tgt->recv_ranks,
                                   inter_tgt->num_recv_messages *
                                   sizeof(*(inter_tgt->recv_ranks)));
   inter_tgt->recv_list_from = realloc(inter_tgt->recv_list_from,
                                    inter_tgt->num_recv_messages *
                                    sizeof(*(inter_tgt->recv_list_from)));
   inter_tgt->recv_list_to = realloc(inter_tgt->recv_list_to,
                                    inter_tgt->num_recv_messages *
                                    sizeof(*(inter_tgt->recv_list_to)));
}

static void
field_interpolation_tgt_put(struct field_interpolation * interpolation,
                            double *** data) {

   abort_message("ERROR: put operation is not defined for a target field interpolation\n",
                 __FILE__, __LINE__);
}

static void
field_interpolation_tgt_get(struct field_interpolation * interpolation,
                            double ** data) {

   struct field_interpolation_tgt * inter_tgt;

   inter_tgt = (struct field_interpolation_tgt*)interpolation;

   double * recv_buffer;

   recv_buffer = malloc(inter_tgt->max_recv_buffer_size * sizeof(*recv_buffer));

   unsigned i, j, k;

   for (i = 0; i < inter_tgt->num_recv_messages; ++i) {

      //----------------
      // receive results
      //----------------

      unsigned num_points_to_recv;

      num_points_to_recv = get_total_num_dependencies(inter_tgt->recv_list_to[i]);

      comm_recv(recv_buffer, &num_points_to_recv, COMM_DBLE, inter_tgt->recv_ranks[i], 
                inter_tgt->tags.get, inter_tgt->comm);

      //---------------------------
      // copy results to data array
      //---------------------------

      for (j = 0; j < inter_tgt->num_subdomains; ++j) {

         unsigned const * copy_points_to;
         unsigned const * copy_points_from;
         unsigned num_points_to_copy;

         copy_points_to = get_dependencies_of_element(*(struct const_dep_list*)(inter_tgt->recv_list_to+i), j);
         copy_points_from = get_dependencies_of_element(*(struct const_dep_list*)(inter_tgt->recv_list_from+i), j);
         num_points_to_copy = inter_tgt->recv_list_to[i].num_deps_per_element[j];

         for (k = 0; k < num_points_to_copy; ++k)
            data[j][copy_points_to[k]] = recv_buffer[copy_points_from[k]];
      }
   }

   free(recv_buffer);
}

static void
field_interpolation_tgt_delete(struct field_interpolation * interpolation) {

   struct field_interpolation_tgt * inter_tgt;

   inter_tgt = (struct field_interpolation_tgt*)interpolation;

   unsigned i;

   int comm_size;

   comm_size = get_comm_size(*inter_tgt->comm);

   for (i = 0; i < inter_tgt->num_recv_messages; ++i) {
      free_dep_list(inter_tgt->recv_list_from+i);
      free_dep_list(inter_tgt->recv_list_to+i);
   }
   free(inter_tgt->recv_list_from);
   free(inter_tgt->recv_list_to);
   free(inter_tgt->recv_ranks);

   free(interpolation);
}
