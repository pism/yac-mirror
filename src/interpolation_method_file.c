/**
 * @file interpolation_method_file.c
 *
 * @copyright Copyright  (C)  2015 Moritz Hanke <hanke@dkrz.de>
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
#include <stdio.h>
#include <string.h>

#include "interpolation_method.h"
#include "interpolation_method_file.h"
#include "interpolation_plan.h"
#include "grid_search.h"
#include "global_search.h"
#include "ensure_array_size.h"
#include "utils.h"

static void
do_search_interpolation_method_file(struct interpolation_method ** method,
                                    struct interpolation_plan_element ** plan_stack,
                                    int * global_ids, double * x_coordinates,
                                    double * y_coordinates, unsigned num_points,
                                    unsigned * num_interpolated_points,
                                    struct interpolation_method_data_request ** data_request);
static void
enddef_interpolation_method_file(struct interpolation_method ** method);
static void
get_source_exchange_data_interpolation_method_file(
   struct interpolation_method ** method,
   struct interpolation_method_data_request *** data_request);
static void
delete_interpolation_method_file(struct interpolation_method * method);
static struct global_search *
get_global_search(struct interpolation_method * method);
static void
set_finish_callback(struct interpolation_method * method,
                    void (*callback)(void * user_data),
                    void * user_data);

static struct interpolation_method_vtable
   interpolation_method_file_vtable = {do_search_interpolation_method_file,
                                       enddef_interpolation_method_file,
                                       get_source_exchange_data_interpolation_method_file,
                                       delete_interpolation_method_file,
                                       get_global_search,
                                       set_finish_callback};

struct search_data_file_tags {

  unsigned global_id_exchange[2];
  unsigned link_data_request;
  unsigned link_data_request_header;
  unsigned link_data;
  unsigned link_data_header;
  unsigned src_indices_request_header;
};

struct interpolation_method_file {

  struct interpolation_method_vtable * vtable;
  void (*finish_callback)(void * user_data);
  void * finish_user_data;
  struct global_search * search;
  struct domain * domain;
  struct interpolation_method_data_request ** data_request;
  unsigned num_pointsets;
  unsigned points_idx;
  enum yac_location location;
  struct search_data_file_tags tags;
};

struct link_data {
  int src_idx, tgt_idx;
  unsigned rank; //!< rank of the source process that owns the source index
  double weight;
};

struct link_request {

  int tgt_idx;
  unsigned orig_pos;
  unsigned num_src_indices;
  unsigned first_match_idx;
};

struct dist_link_data_tags {

  unsigned dist_link_data;
  unsigned dist_link_data_header;
  unsigned link_data_request;
  unsigned link_data_request_header;
  unsigned link_data;
  unsigned link_data_header;
  unsigned ranks;
  unsigned src_indices_request;
  unsigned src_indices_request_header;
};

struct pre_dist_link_data {

  struct dist_link_data_tags tags;
  struct link_data ** links;
  unsigned * num_links;
  unsigned curr_idx, num_open_msgs;
  unsigned link_pack_size;

  unsigned num_io_procs;
  unsigned io_proc_step;
};

struct dist_link_data {

  struct dist_link_data_tags tags;
  struct link_data * links;
  unsigned num_links;
};

struct dist_src_indices_tags {

  unsigned ranks;
  unsigned src_indices_request;
  unsigned src_indices_request_header;
  unsigned dist_src_indices_1;
  unsigned dist_src_indices_1_header;
  unsigned dist_src_indices_2;
  unsigned dist_src_indices_2_header;
};

struct pre_dist_src_indices {

  struct dist_src_indices_tags tags;
  unsigned curr_idx;
  unsigned num_open_msgs;
  unsigned num_io_procs;
  unsigned * num_src_indices_per_rank;
  int ** src_indices_per_rank;
  unsigned ** ranks;
};

struct dist_src_indices {

  struct dist_src_indices_tags tags;
  unsigned num_src_indices;
  int * src_indices;
  unsigned * ranks;
};

struct search_data_file {

   struct interpolation_method ** method_stack;
   struct interpolation_plan_element ** plan_stack;

   int * global_ids;                     //!< global ids of target points that are to be
                                         //!< interpolated by the local process
   double * x_coordinates;               //!< x coordinates of the target points
   double * y_coordinates;               //!< y coordinates of the target points
   unsigned num_points;                  //!< number of target points
   unsigned * num_interpolated_points;   //!< number of points that are interpolated by
                                         //!< the file interpolation method

  struct search_data_file_tags tags;

  unsigned num_src_indices;
  int * src_indices;          //!< list of all source indices
  unsigned * ranks;           //!< owner ranks of each source index
  double * weights;           //!< all weights
  unsigned * num_src_per_tgt; //!< number of source point required for each
                              //!< target points

  unsigned num_io_procs;      //!< number of io processes
  unsigned io_proc_step;      //!< stride between io process ranks (first rank is 0)

  //! \todo put this into intermediate search_data?
  unsigned * local_src_ids;
  unsigned * subdomain_ids;

  void ** recv_buffers;
  unsigned * recv_buffers_size;

  unsigned num_open_msgs;
  unsigned num_link_requests;
};

static void generate_tag_string(char * buf, size_t buffer_size,
                                char const * tag_base_str,
                                char const * source_domain_name,
                                char const * target_domain_name,
                                char const * file_name,
                                char const * stack_name,
                                int points_idx,
                                int unique_interpolation_method_id,
                                char const * tag_str) {

   int ret_val;
   ret_val = snprintf(buf, buffer_size, "%s%s%s%s%s%d%d%s", tag_base_str,
                      source_domain_name, target_domain_name, file_name,
                      stack_name, points_idx, unique_interpolation_method_id,
                      tag_str);

   if (ret_val < 0 || ret_val >= buffer_size)
      yac_internal_abort_message("ERROR(generate_tag_string): truncation",
                                 __FILE__, __LINE__);
}

static void
generate_interpolation_method_file_tag(
  struct interpolation_method_file * method, char const * stack_name,
  char const * file_name, struct dist_link_data_tags * dist_link_data_tags,
  struct dist_src_indices_tags * dist_src_indices_tags,
  struct search_data_file_tags * search_data_file_tags) {

   char const * str_base_str                   = "interpolation method file";

   char const * str_dist_link_data             = "distribute link data";
   char const * str_dist_link_data_header      = "distribute link data header";
   char const * str_link_data_request          = "link data request";
   char const * str_link_data_request_header   = "link data request header";
   char const * str_link_data                  = "link data";
   char const * str_link_data_header           = "link data header";
   char const * str_ranks                      = "ranks";
   char const * str_global_id_exchange_a       = "global id exchange a";
   char const * str_global_id_exchange_b       = "global id exchange b";
   char const * str_src_indices_request        = "source indices request";
   char const * str_src_indices_request_header = "source indices request header";
   char const * str_dist_src_indices_1         = "distribute source indices 1";
   char const * str_dist_src_indices_1_header  = "distribute source indices 1 header";
   char const * str_dist_src_indices_2         = "distribute source indices 2";
   char const * str_dist_src_indices_2_header  = "distribute source indices 2 header";

   struct global_search * search;

   search = get_global_search((struct interpolation_method *)method);

   struct communicator * comm;

   comm = yac_get_domain_comm(yac_get_local_domain(search));

   char const * source_domain_name;
   char const * target_domain_name;

   source_domain_name = yac_get_local_domain_name(search);
   target_domain_name = yac_get_remote_domain_name(search);

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_dist_src_indices_1_header);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(source_domain_name) + strlen(target_domain_name) +
                      strlen(file_name) + strlen(stack_name) + 10 + 10 + 1;
                                                        // (+ 10) for points_idx
                                                        // (+ 10) for unique_method_id
                                                        // (+ 1)  for '\0'

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_dist_link_data);
   dist_link_data_tags->dist_link_data =
     yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_dist_link_data_header);
   dist_link_data_tags->dist_link_data_header =
     yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_link_data_request);
   dist_link_data_tags->link_data_request =
     yac_get_unique_comm_tag(comm, str_buf);
   search_data_file_tags->link_data_request =
     dist_link_data_tags->link_data_request;

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_link_data_request_header);
   dist_link_data_tags->link_data_request_header =
     yac_get_unique_comm_tag(comm, str_buf);
   search_data_file_tags->link_data_request_header =
     dist_link_data_tags->link_data_request_header;

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_link_data);
   dist_link_data_tags->link_data =
     yac_get_unique_comm_tag(comm, str_buf);
   search_data_file_tags->link_data =
     dist_link_data_tags->link_data;

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_link_data_header);
   dist_link_data_tags->link_data_header =
     yac_get_unique_comm_tag(comm, str_buf);
   search_data_file_tags->link_data_header =
     dist_link_data_tags->link_data_header;

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_ranks);
   dist_src_indices_tags->ranks = yac_get_unique_comm_tag(comm, str_buf);
   dist_link_data_tags->ranks = dist_src_indices_tags->ranks;

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_src_indices_request);
   dist_src_indices_tags->src_indices_request =
     yac_get_unique_comm_tag(comm, str_buf);
   dist_link_data_tags->src_indices_request =
     dist_src_indices_tags->src_indices_request;

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_src_indices_request_header);
   dist_src_indices_tags->src_indices_request_header =
     yac_get_unique_comm_tag(comm, str_buf);
   dist_link_data_tags->src_indices_request_header =
     dist_src_indices_tags->src_indices_request_header;
   search_data_file_tags->src_indices_request_header =
     dist_src_indices_tags->src_indices_request_header;

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_dist_src_indices_1);
   dist_src_indices_tags->dist_src_indices_1 =
     yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_dist_src_indices_1_header);
   dist_src_indices_tags->dist_src_indices_1_header =
     yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_dist_src_indices_2);
   dist_src_indices_tags->dist_src_indices_2 =
     yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_dist_src_indices_2_header);
   dist_src_indices_tags->dist_src_indices_2_header =
     yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_global_id_exchange_a);
   search_data_file_tags->global_id_exchange[0] =
     yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str, source_domain_name,
                       target_domain_name, file_name, stack_name, method->points_idx,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_global_id_exchange_b);
   search_data_file_tags->global_id_exchange[1] =
     yac_get_unique_comm_tag(comm, str_buf);

   free(str_buf);
}

static inline unsigned
compute_bucket(int value, unsigned num_buckets) {
  return (value / 128) % num_buckets;
}

static int compare_link_requests_tgt_idx (const void* a, const void* b) {
  return (((struct link_request*)a)->tgt_idx -
          ((struct link_request*)b)->tgt_idx);
}

static int compare_link_requests_orig_pos (const void* a, const void* b) {
  return (((struct link_request*)a)->orig_pos -
          ((struct link_request*)b)->orig_pos);
}

/**
 * this routine is called when the distributed link data is not required any
 * more
 */
static void
recv_dist_link_data_request_callback_cancel(struct communicator * comm,
                                            void * user_data) {

  struct dist_link_data * dist_link_data = (struct dist_link_data *)user_data;

  free(dist_link_data->links);
  free(dist_link_data);
}

/**
 * receive request for link data and sends answer containing the data if
 * available
 
 * each target point can be requested only once
 */
static void
recv_dist_link_data_request_callback(struct communicator * comm,
                                     struct comm_message msg, void * user_data){

  struct dist_link_data * dist_link_data = (struct dist_link_data *)user_data;

  unsigned num_global_tgt_ids = *(unsigned*)msg.buffer;

  int * global_tgt_ids = malloc(num_global_tgt_ids * sizeof(*global_tgt_ids));

  yac_comm_recv(global_tgt_ids, &num_global_tgt_ids, COMM_INT, msg.src_rank,
                dist_link_data->tags.link_data_request, comm);

  struct link_request * link_requests = malloc(num_global_tgt_ids *
                                               sizeof(*link_requests));

  for (unsigned i = 0; i < num_global_tgt_ids; ++i) {
    link_requests[i].tgt_idx = global_tgt_ids[i];
    link_requests[i].orig_pos = i;
    link_requests[i].num_src_indices = 0;
    link_requests[i].first_match_idx = -1;
  }

  // sort requests based on global target ids (makes lookup in dist_link_data
  // easier)
  qsort(link_requests, num_global_tgt_ids, sizeof(*link_requests),
        compare_link_requests_tgt_idx);

  // count number of matching links
  unsigned num_matching_links = 0;
  unsigned i = 0, j = 0;
  while ((i < num_global_tgt_ids) && (j < dist_link_data->num_links)) {

    if (link_requests[i].tgt_idx == dist_link_data->links[j].tgt_idx) {

      num_matching_links++;

      if (link_requests[i].first_match_idx == -1) {
        link_requests[i].first_match_idx = j;
      }
      link_requests[i].num_src_indices++;
      ++j;

    } else {
      if (link_requests[i].tgt_idx < dist_link_data->links[j].tgt_idx) ++i;
      else ++j;
    }
  }

  // sort requests based on orig_pos
  qsort(link_requests, num_global_tgt_ids, sizeof(*link_requests),
        compare_link_requests_orig_pos);

  // pack answer to request
  int buffer_size = yac_comm_pack_size(num_global_tgt_ids, COMM_UINT, comm) +
                    yac_comm_pack_size(num_matching_links, COMM_UINT, comm) +
                    yac_comm_pack_size(num_matching_links, COMM_INT, comm) +
                    yac_comm_pack_size(num_matching_links, COMM_DBLE, comm);
  void * buffer = malloc(buffer_size);

  int position = 0;
  for (unsigned i = 0; i < num_global_tgt_ids; ++i) {

    unsigned link_idx = link_requests[i].first_match_idx;
    unsigned num_links = link_requests[i].num_src_indices;

    yac_comm_pack(&num_links, 1, COMM_UINT, buffer, buffer_size,
                  &position, comm);

    for (unsigned j = 0; j < num_links; ++j) {
      yac_comm_pack(&dist_link_data->links[link_idx+j].src_idx, 1, COMM_INT,
                    buffer, buffer_size, &position, comm);
      yac_comm_pack(&dist_link_data->links[link_idx+j].rank, 1, COMM_UINT,
                    buffer, buffer_size, &position, comm);
      yac_comm_pack(&dist_link_data->links[link_idx+j].weight, 1, COMM_DBLE,
                    buffer, buffer_size, &position, comm);
    }
  }

  // send the requested data
  yac_comm_bsend(buffer, buffer_size, COMM_PACKED, msg.src_rank,
                 dist_link_data->tags.link_data, comm);
  yac_comm_bsend(&buffer_size, 1, COMM_INT, msg.src_rank,
                 dist_link_data->tags.link_data_header, comm);

  free(global_tgt_ids);
  free(link_requests);
  free(buffer);

  // set up new receive callback for potential requests
  yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                         dist_link_data->tags.link_data_request_header, comm,
                         dist_link_data, recv_dist_link_data_request_callback,
                         recv_dist_link_data_request_callback_cancel,
                         MSG_PRIO_HIGH);
}

static int compare_link_data_tgt_idx (const void* a, const void* b) {
  return (((struct link_data*)a)->tgt_idx - ((struct link_data*)b)->tgt_idx);
}

static int compare_link_data_src_idx (const void* a, const void* b) {

  return (((struct link_data*)a)->src_idx - ((struct link_data*)b)->src_idx);
}

static void
remove_invalid_links(struct link_data ** link_data, unsigned * num_links){

  unsigned orig_num_links = *num_links;

  for (unsigned i = 0; i < orig_num_links; ++i) {

    if ((*link_data)[i].rank == -1) {

      int tgt_idx = (*link_data)[i].tgt_idx;
      unsigned j = i - 1;

      while ((j < i) && ((*link_data)[j].tgt_idx == tgt_idx))
        (*link_data)[j--].rank = -1;

      j = i + 1;

      while ((j < orig_num_links) &&
             ((*link_data)[j].tgt_idx == tgt_idx))
        (*link_data)[j++].rank = -1;

      i = j - 1;
    }
  }

  unsigned new_num_links = 0;

  for (unsigned i = 0; i < orig_num_links; ++i) {

    if ((*link_data)[i].rank == -1) continue;
    if (new_num_links != i) (*link_data)[new_num_links] = (*link_data)[i];
    new_num_links++;
  }

  if (new_num_links != orig_num_links) {

    *num_links = new_num_links;
    *link_data = realloc(*link_data, new_num_links * sizeof(**link_data));
  }
}

/**
 * finalise the generation of the distributed link data and set up the receive
 * for handling requests
 */
static void
finalise_dist_link_data(struct pre_dist_link_data * pre_dist_link_data,
                        struct communicator * comm) {

    struct dist_link_data * dist_link_data = malloc(1 * sizeof(*dist_link_data));

    dist_link_data->num_links = 0;
    for (unsigned i = 0; i < pre_dist_link_data->num_io_procs; ++i)
      dist_link_data->num_links += pre_dist_link_data->num_links[i];

    dist_link_data->links = pre_dist_link_data->links[0];
    dist_link_data->tags = pre_dist_link_data->tags;

    // sort all links based on target index
    qsort(dist_link_data->links, dist_link_data->num_links,
          sizeof(*dist_link_data->links), compare_link_data_tgt_idx);

    // remove links for target indices for which not all required source indices
    // are available
    remove_invalid_links(&(dist_link_data->links), &(dist_link_data->num_links));

    // set up receive callback for potential requests
    yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                           pre_dist_link_data->tags.link_data_request_header,
                           comm, dist_link_data,
                           recv_dist_link_data_request_callback,
                           recv_dist_link_data_request_callback_cancel,
                           MSG_PRIO_HIGH);

    // clean up pre_dist_link_data
    free(pre_dist_link_data->links);
    free(pre_dist_link_data->num_links);
    free(pre_dist_link_data);
}

/**
 * receives ranks for the owner of the source indices of each link; this is
 * required to finalise the distributed directory of the link data
 */
static void
recv_dist_link_data_ranks_callback(struct communicator * comm,
                                   struct comm_message msg, void * user_data) {

  struct pre_dist_link_data * pre_dist_link_data =
    (struct pre_dist_link_data *)user_data;

  unsigned * ranks = (unsigned *)(msg.buffer);
  unsigned idx = msg.src_rank / pre_dist_link_data->io_proc_step;

  for (unsigned i = 0; i < pre_dist_link_data->num_links[idx]; ++i)
    pre_dist_link_data->links[idx][i].rank = ranks[i];

  if (!(--pre_dist_link_data->num_open_msgs))
    finalise_dist_link_data(pre_dist_link_data, comm);
}

/**
 * sends requests for owner ranks of source index in the list of links
 * once the ranks for all source indices are gathered finalise_dist_link_data
 * is called
 */
static void
send_rank_requests(struct pre_dist_link_data * pre_dist_link_data,
                   struct communicator * comm) {

  pre_dist_link_data->num_open_msgs = 0;
  for (unsigned i = 0; i < pre_dist_link_data->num_io_procs; ++i)
    if (pre_dist_link_data->num_links[i] != 0)
      pre_dist_link_data->num_open_msgs++;

  if (pre_dist_link_data->num_open_msgs == 0) {

    finalise_dist_link_data(pre_dist_link_data, comm);
    return;
  }

  int * send_buffer = NULL;
  unsigned send_buffer_size = 0;
  // we need to store num_io_procs and num_links in extra variable, because
  // if the last iterations contain no links, pre_dist_link_data might
  // already be freed
  unsigned num_io_procs = pre_dist_link_data->num_io_procs;
  unsigned * num_links = malloc(num_io_procs * sizeof(*num_links));
  memcpy(num_links, pre_dist_link_data->num_links,
         num_io_procs * sizeof(*num_links));

  for (unsigned i = 0; i < num_io_procs; ++i) {

    if (num_links[i] == 0) continue;

    ENSURE_ARRAY_SIZE(send_buffer, send_buffer_size,
                      pre_dist_link_data->num_links[i]);

    for (unsigned j = 0; j < pre_dist_link_data->num_links[i]; ++j)
      send_buffer[j] = pre_dist_link_data->links[i][j].src_idx;

    unsigned rank = i * pre_dist_link_data->io_proc_step;

    yac_comm_bsend(send_buffer, pre_dist_link_data->num_links[i], COMM_INT,
                   rank, pre_dist_link_data->tags.src_indices_request, comm);
    yac_comm_bsend(pre_dist_link_data->num_links + i, 1, COMM_UINT, rank,
                   pre_dist_link_data->tags.src_indices_request_header, comm);

    // set up receive for requested ranks
    yac_comm_recv_callback(pre_dist_link_data->num_links[i], COMM_UINT,
                           rank, pre_dist_link_data->tags.ranks, comm,
                           pre_dist_link_data,
                           recv_dist_link_data_ranks_callback, NULL,
                           MSG_PRIO_HIGH);
  }

  free(num_links);
  free(send_buffer);
}

/**
 * processes messages from other io processes in order to generate the
 * distributed directory of the link data
 */
static void
recv_dist_link_data_callback(struct communicator * comm,
                             struct comm_message msg, void * user_data) {

  struct pre_dist_link_data * pre_dist_link_data =
    (struct pre_dist_link_data *)user_data;

  unsigned recv_size = *(unsigned*)(msg.buffer);
  unsigned idx = pre_dist_link_data->curr_idx++;

  void * recv_buffer = malloc(recv_size);

  // receive data
  if (recv_size > 0)
    yac_comm_recv(recv_buffer, &recv_size, COMM_PACKED, msg.src_rank,
                  pre_dist_link_data->tags.dist_link_data, comm);

  unsigned num_links = recv_size / pre_dist_link_data->link_pack_size;
  pre_dist_link_data->num_links[idx] = num_links;

  pre_dist_link_data->links[idx] =
    malloc(num_links * sizeof(**pre_dist_link_data->links));

  // unpack data
  int position = 0;
  for (unsigned i = 0; i < num_links; ++i) {

    yac_comm_unpack(recv_buffer, recv_size, &position,
                    &(pre_dist_link_data->links[idx][i].src_idx), 1,
                    COMM_UINT, comm);
    yac_comm_unpack(recv_buffer, recv_size, &position,
                    &(pre_dist_link_data->links[idx][i].tgt_idx), 1,
                    COMM_UINT, comm);
    yac_comm_unpack(recv_buffer, recv_size, &position,
                    &(pre_dist_link_data->links[idx][i].weight), 1, COMM_DBLE,
                    comm);
  }

  free(recv_buffer);

  // if all messages have been received
  if (!(--pre_dist_link_data->num_open_msgs)) {

    unsigned total_num_links = 0;

    for (unsigned i = 0; i < pre_dist_link_data->num_io_procs; ++i)
        total_num_links += pre_dist_link_data->num_links[i];

    struct link_data * link_data = malloc(total_num_links * sizeof(*link_data));

    // gather all data in a single array
    for (unsigned i = 0, offset = 0; i < pre_dist_link_data->num_io_procs; ++i){

      memcpy(link_data + offset, pre_dist_link_data->links[i],
             pre_dist_link_data->num_links[i] * sizeof(*(link_data)));

      free(pre_dist_link_data->links[i]);
      offset += pre_dist_link_data->num_links[i];
    }

    // sort all links based on source index
    qsort(link_data, total_num_links, sizeof(*link_data),
          compare_link_data_src_idx);

    memset(pre_dist_link_data->num_links, 0, pre_dist_link_data->num_io_procs *
           sizeof(*(pre_dist_link_data->num_links)));

    { // reorder links based on buckets

      for (unsigned i = 0; i < total_num_links; ++i)
        ++pre_dist_link_data->num_links[
          compute_bucket(link_data[i].src_idx,
                         pre_dist_link_data->num_io_procs)];

      int * prefix_sum = malloc(pre_dist_link_data->num_io_procs *
                                sizeof(*prefix_sum));

      prefix_sum[0] = 0;
      for (unsigned i = 1; i < pre_dist_link_data->num_io_procs; ++i)
        prefix_sum[i] = prefix_sum[i-1] + pre_dist_link_data->num_links[i-1];

      struct link_data * tmp_links = malloc(total_num_links *
                                            sizeof(*tmp_links));

      for (unsigned i = 0; i < pre_dist_link_data->num_io_procs; ++i)
        pre_dist_link_data->links[i] = tmp_links + prefix_sum[i];

      for (unsigned i = 0; i < total_num_links; ++i)
        tmp_links[prefix_sum[
          compute_bucket(link_data[i].src_idx,
                         pre_dist_link_data->num_io_procs)]++] = link_data[i];

      free(link_data);
      free(prefix_sum);
    }

    send_rank_requests(pre_dist_link_data, comm);
  }
}

/**
 * this routine is called when the distributed source indices are not required
 * any more
 */
static void
recv_dist_src_indices_request_callback_cancel(struct communicator * comm,
                                              void * user_data) {

  struct dist_src_indices * dist_src_indices =
    (struct dist_src_indices *)user_data;

  // free distributed source indices
  free(dist_src_indices->src_indices);
  free(dist_src_indices->ranks);
  free(dist_src_indices);
}

/**
 * receive request for process ranks of source indices
 */
static void
recv_dist_src_indices_request_callback(struct communicator * comm,
                                       struct comm_message msg,
                                       void * user_data) {

  struct dist_src_indices * dist_src_indices =
    (struct dist_src_indices *)user_data;

  unsigned num_src_indices = *(unsigned*)(msg.buffer);

  int * src_indices = malloc(num_src_indices * sizeof(*src_indices));

  // we assume that the source indices are sorted in ascending order
  yac_comm_recv(src_indices, &num_src_indices, COMM_INT, msg.src_rank,
                dist_src_indices->tags.src_indices_request, comm);

  unsigned * ranks = malloc(num_src_indices * sizeof(*ranks));

  unsigned i = 0, j = 0;

  while ((i < dist_src_indices->num_src_indices) && (j < num_src_indices)) {

    if (dist_src_indices->src_indices[i] == src_indices[j])
      ranks[j++] = dist_src_indices->ranks[i];
    else {
      if (dist_src_indices->src_indices[i] > src_indices[j])
        ranks[j++] = -1;
      else
        ++i;
    }
  }

  for (; j < num_src_indices; ++j)
    ranks[j] = -1;

  yac_comm_bsend(ranks, num_src_indices, COMM_UINT, msg.src_rank,
                 dist_src_indices->tags.ranks, comm);

  free(src_indices);
  free(ranks);

  // set up receive for source indices request
  yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                         msg.tag, comm, dist_src_indices,
                         recv_dist_src_indices_request_callback,
                         recv_dist_src_indices_request_callback_cancel,
                         MSG_PRIO_HIGH);
}

/**
 * receive source indices and respective ranks from io processes that gathered
 * them
 */
static void
recv_dist_src_indices_2_callback(struct communicator * comm,
                                 struct comm_message msg, void * user_data) {

  struct pre_dist_src_indices * pre_dist_src_indices =
    (struct pre_dist_src_indices *)user_data;

  unsigned idx = pre_dist_src_indices->curr_idx++;

  unsigned num_src_indices = *(unsigned*)(msg.buffer);

  pre_dist_src_indices->num_src_indices_per_rank[idx] = num_src_indices;
  pre_dist_src_indices->src_indices_per_rank[idx] =
    malloc(num_src_indices *
           sizeof(**pre_dist_src_indices->src_indices_per_rank));
  pre_dist_src_indices->ranks[idx] =
    malloc(num_src_indices * sizeof(**pre_dist_src_indices->ranks));

  if (num_src_indices > 0) {
    yac_comm_recv(pre_dist_src_indices->src_indices_per_rank[idx],
                  &num_src_indices, COMM_INT, msg.src_rank,
                  pre_dist_src_indices->tags.dist_src_indices_2, comm);
    yac_comm_recv(pre_dist_src_indices->ranks[idx],
                  &num_src_indices, COMM_UINT, msg.src_rank,
                  pre_dist_src_indices->tags.dist_src_indices_2, comm);
  }

  if (--(pre_dist_src_indices->num_open_msgs) == 0) {

    struct dist_src_indices * dist_src_indices =
      malloc(1 * sizeof(*dist_src_indices));

    unsigned total_num_src_indices = 0;

    for (unsigned i = 0; i < pre_dist_src_indices->num_io_procs; ++i)
      total_num_src_indices +=
        pre_dist_src_indices->num_src_indices_per_rank[i];

    dist_src_indices->src_indices =
      malloc(total_num_src_indices * sizeof(*dist_src_indices->src_indices));
    dist_src_indices->ranks =
      malloc(total_num_src_indices * sizeof(*dist_src_indices->ranks));
    dist_src_indices->num_src_indices = total_num_src_indices;
    dist_src_indices->tags = pre_dist_src_indices->tags;

    for (unsigned i=0, offset=0; i < pre_dist_src_indices->num_io_procs; ++i) {

      memcpy(dist_src_indices->src_indices + offset,
             pre_dist_src_indices->src_indices_per_rank[i],
             pre_dist_src_indices->num_src_indices_per_rank[i] *
             sizeof(*dist_src_indices->src_indices));
      memcpy(dist_src_indices->ranks + offset, pre_dist_src_indices->ranks[i],
             pre_dist_src_indices->num_src_indices_per_rank[i] *
             sizeof(*dist_src_indices->ranks));

      offset += pre_dist_src_indices->num_src_indices_per_rank[i];

      free(pre_dist_src_indices->src_indices_per_rank[i]);
    }

    free(pre_dist_src_indices->src_indices_per_rank);
    free(pre_dist_src_indices->num_src_indices_per_rank);
    for (unsigned i = 0; i < pre_dist_src_indices->num_io_procs; ++i)
      free(pre_dist_src_indices->ranks[i]);
    free(pre_dist_src_indices->ranks);
    free(pre_dist_src_indices);


    yac_quicksort_index(dist_src_indices->src_indices,
                        dist_src_indices->num_src_indices,
                        (int*)(dist_src_indices->ranks));

    // remove duplicated entries
    if (dist_src_indices->num_src_indices > 1) {

      unsigned new_num_src_indices = 1;

      for (unsigned i = 1; i < dist_src_indices->num_src_indices; ++i) {

        if (dist_src_indices->src_indices[new_num_src_indices-1] !=
             dist_src_indices->src_indices[i]) {

          if (new_num_src_indices != i) {

            dist_src_indices->src_indices[new_num_src_indices] =
              dist_src_indices->src_indices[i];
            dist_src_indices->ranks[new_num_src_indices] =
              dist_src_indices->ranks[i];
          }

          ++new_num_src_indices;

        } else if (dist_src_indices->ranks[new_num_src_indices-1] >
                   dist_src_indices->ranks[i]) {

          dist_src_indices->ranks[new_num_src_indices-1] =
            dist_src_indices->ranks[i];
        }
      }

      dist_src_indices->num_src_indices = new_num_src_indices;
    }

    // set up receive for source indices request
    yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                           dist_src_indices->tags.src_indices_request_header,
                           comm, dist_src_indices,
                           recv_dist_src_indices_request_callback,
                           recv_dist_src_indices_request_callback_cancel,
                           MSG_PRIO_HIGH);

  } else {

    // set up receive for src data
    yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                           pre_dist_src_indices->tags.dist_src_indices_2_header,
                           comm, pre_dist_src_indices,
                           recv_dist_src_indices_2_callback, NULL, MSG_PRIO_HIGH);
  }
}

/**
 * receive source indices from original processes
 */
static void
recv_dist_src_indices_callback(struct communicator * comm,
                               struct comm_message msg, void * user_data) {

  struct pre_dist_src_indices * pre_dist_src_indices =
    (struct pre_dist_src_indices *)user_data;

  unsigned idx = msg.src_rank - msg.dst_rank;

  pre_dist_src_indices->num_src_indices_per_rank[idx] =
    ((unsigned*)(msg.buffer))[0];

  pre_dist_src_indices->src_indices_per_rank[idx] =
    malloc(pre_dist_src_indices->num_src_indices_per_rank[idx] *
           sizeof(*pre_dist_src_indices->src_indices_per_rank));

  if (pre_dist_src_indices->num_src_indices_per_rank[idx] > 0)
    yac_comm_recv(pre_dist_src_indices->src_indices_per_rank[idx],
                  pre_dist_src_indices->num_src_indices_per_rank + idx,
                  COMM_INT, msg.src_rank,
                  pre_dist_src_indices->tags.dist_src_indices_1, comm);

  if (--(pre_dist_src_indices->num_open_msgs) == 0) {

    unsigned comm_rank = yac_get_comm_rank(comm);
    unsigned comm_size = yac_get_comm_size(comm);
    unsigned num_received_message = MIN((unsigned)sqrtf((float)comm_size),
                                        comm_size - comm_rank);
    unsigned * num_src_indices_per_io_proc =
      calloc(pre_dist_src_indices->num_io_procs,
             sizeof(*num_src_indices_per_io_proc));

    for (unsigned i = 0; i < num_received_message; ++i) {
      for (unsigned j = 0;
           j < pre_dist_src_indices->num_src_indices_per_rank[i]; ++j) {

        ++num_src_indices_per_io_proc[
          compute_bucket(pre_dist_src_indices->src_indices_per_rank[i][j],
                         pre_dist_src_indices->num_io_procs)];
      }
    }

    int * prefix_sum = malloc(pre_dist_src_indices->num_io_procs *
                              sizeof(*prefix_sum));

    prefix_sum[0] = 0;
    for (unsigned i = 1; i < pre_dist_src_indices->num_io_procs; ++i)
      prefix_sum[i] = prefix_sum[i-1] + num_src_indices_per_io_proc[i-1];

    unsigned total_num_src_indices =
      prefix_sum[pre_dist_src_indices->num_io_procs-1] +
      num_src_indices_per_io_proc[pre_dist_src_indices->num_io_procs-1];

    int * src_indices = malloc(total_num_src_indices * sizeof(*src_indices));
    unsigned * ranks = malloc(total_num_src_indices * sizeof(*ranks));

    for (unsigned i = 0; i < num_received_message; ++i) {
      for (unsigned j = 0;
           j < pre_dist_src_indices->num_src_indices_per_rank[i]; ++j) {

        unsigned idx = prefix_sum[
          compute_bucket(pre_dist_src_indices->src_indices_per_rank[i][j],
                         pre_dist_src_indices->num_io_procs)]++;

        src_indices[idx] = pre_dist_src_indices->src_indices_per_rank[i][j];
        ranks[idx] = comm_rank + i;
      }
    }

    free(prefix_sum);

    for (unsigned i = 0, offset = 0; i < pre_dist_src_indices->num_io_procs; ++i) {

      unsigned rank = i * (unsigned)sqrtf((float)comm_size);

      if (num_src_indices_per_io_proc[i] > 0) {
        yac_comm_bsend(src_indices + offset, num_src_indices_per_io_proc[i],
                       COMM_INT, rank,
                       pre_dist_src_indices->tags.dist_src_indices_2, comm);
        yac_comm_bsend(ranks + offset, num_src_indices_per_io_proc[i], COMM_UINT,
                       rank, pre_dist_src_indices->tags.dist_src_indices_2, comm);
      }

      yac_comm_bsend(num_src_indices_per_io_proc + i, 1, COMM_UINT, rank,
                     pre_dist_src_indices->tags.dist_src_indices_2_header, comm);

      offset += num_src_indices_per_io_proc[i];
    }

    free(src_indices);
    free(num_src_indices_per_io_proc);
    free(ranks);

    for (unsigned i = 0; i < num_received_message; ++i)
      free(pre_dist_src_indices->src_indices_per_rank[i]);
    pre_dist_src_indices->src_indices_per_rank =
      realloc(pre_dist_src_indices->src_indices_per_rank,
              pre_dist_src_indices->num_io_procs *
              sizeof(*pre_dist_src_indices->src_indices_per_rank));
    pre_dist_src_indices->ranks = calloc(pre_dist_src_indices->num_io_procs,
                                         sizeof(*pre_dist_src_indices->ranks));

    pre_dist_src_indices->curr_idx = 0;
    pre_dist_src_indices->num_open_msgs = pre_dist_src_indices->num_io_procs;
    pre_dist_src_indices->num_src_indices_per_rank =
      realloc(pre_dist_src_indices->num_src_indices_per_rank,
              pre_dist_src_indices->num_open_msgs *
              sizeof(*pre_dist_src_indices->num_src_indices_per_rank));

    // set up receive for src data
    yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                           pre_dist_src_indices->tags.dist_src_indices_2_header,
                           comm, pre_dist_src_indices,
                           recv_dist_src_indices_2_callback, NULL,
                           MSG_PRIO_HIGH);

  } else {
    // set up receive for source indices
    yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE, msg.tag, comm,
                           pre_dist_src_indices, recv_dist_src_indices_callback,
                           NULL, MSG_PRIO_HIGH);
  }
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
#endif

static void
read_link_data(struct link_data ** links, unsigned * num_links,
               char const * file_name, unsigned num_io_procs, unsigned io_idx) {

#ifdef HAVE_C_NETCDF

  int ncid, status;
  status = nc_open(file_name, NC_NOWRITE, &ncid);
  if (status != NC_NOERR) handle_error(status);

  int dimid;
  size_t dimlen;
  status = nc_inq_dimid(ncid, "num_wgts", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &dimlen);
  if (status != NC_NOERR) handle_error(status);
  if (dimlen != 1)
      yac_internal_abort_message("ERROR(read_link_data): YAC only supports "
                                 "num_wgts == 1", __FILE__, __LINE__);

  // get number of links from file
  status = nc_inq_dimid(ncid, "num_links", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &dimlen);
  if (status != NC_NOERR) handle_error(status);
  if (dimlen == 0)
      yac_internal_abort_message("ERROR(read_link_data): no links defined",
                                 __FILE__, __LINE__);

  unsigned local_size = (dimlen + num_io_procs - 1) / num_io_procs;

  size_t offset = MIN(local_size * io_idx, dimlen);
  size_t count = MAX(MIN(local_size, dimlen - local_size * io_idx), 0);

  *num_links = count;

  *links = malloc(count * sizeof(**links));

  int * address = malloc(count * sizeof(*address));

  int var_id;
  status = nc_inq_varid(ncid, "src_address", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_vara_int(ncid, var_id, &offset, &count, address);
  if (status != NC_NOERR) handle_error(status);
  for (unsigned i = 0; i < count; ++i)
    (*links)[i].src_idx = address[i] - 1;

  status = nc_inq_varid(ncid, "dst_address", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_vara_int(ncid, var_id, &offset, &count, address);
  if (status != NC_NOERR) handle_error(status);
  for (unsigned i = 0; i < count; ++i)
    (*links)[i].tgt_idx = address[i] - 1;

  free(address);

  double * weights = malloc(count * sizeof(*weights));

  status = nc_inq_varid(ncid, "remap_matrix", &var_id);
  if (status != NC_NOERR) handle_error(status);
  size_t offsets[2] = {offset, 0};
  size_t counts[2] = {count, 1};
  status = nc_get_vara_double(ncid, var_id, offsets, counts, weights);
  if (status != NC_NOERR) handle_error(status);
  for (size_t i = 0; i < count; ++i)
    (*links)[i].weight = weights[i];

  free(weights);

  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);

#else // HAVE_C_NETCDF
  yac_internal_abort_message("ERROR(read_link_data): HAVE_C_NETCDF not defined",
                             __FILE__, __LINE__);
#endif
}

static int compare_int(const void * a, const void * b) {

  return ((*(int*)a) > (*(int*)b)) - (*((int*)a) < (*(int*)b));
}

static void
setup_dist_link_data(struct communicator * comm, char const * file_name,
                     struct dist_link_data_tags tags) {

  unsigned comm_rank = yac_get_comm_rank(comm);
  unsigned comm_size = yac_get_comm_size(comm);

  // compute which procs do io
  unsigned io_proc_step = (unsigned)sqrtf((float)comm_size);
  unsigned num_io_procs = (comm_size + io_proc_step - 1) / io_proc_step;
  unsigned is_io_proc = !(comm_rank % io_proc_step);

  if (!is_io_proc) return;

  // read link data (each IO process has only a section of the global data)
  unsigned num_links;
  struct link_data * links; // size = num_links
  read_link_data(&links, &num_links, file_name, num_io_procs,
                 comm_rank / io_proc_step);

  // compute bucket for each link (based on target global id)
  int * num_links_per_io_proc =
    calloc(num_io_procs, sizeof(*num_links_per_io_proc));

  for (unsigned i = 0; i < num_links; ++i)
    num_links_per_io_proc[compute_bucket(links[i].tgt_idx, num_io_procs)]++;

  { // sort links based on buckets
    int * prefix_sum = malloc(num_io_procs * sizeof(*prefix_sum));

    prefix_sum[0] = 0;
    for (unsigned i = 1; i < num_io_procs; ++i)
      prefix_sum[i] = prefix_sum[i-1] + num_links_per_io_proc[i-1];

    struct link_data * tmp_links = malloc(num_links * sizeof(*tmp_links));

    for (unsigned i = 0; i < num_links; ++i)
      tmp_links[prefix_sum[compute_bucket(links[i].tgt_idx, num_io_procs)]++] =
        links[i];

    free(prefix_sum);

    free(links);
    links = tmp_links;
  }

  { // generate distributed directory for link data
    struct pre_dist_link_data * pre_dist_link_data =
      malloc(1 * sizeof(*pre_dist_link_data));

    pre_dist_link_data->tags = tags;
    pre_dist_link_data->links =
      malloc(num_io_procs * sizeof(*pre_dist_link_data->links));
    pre_dist_link_data->num_links =
      malloc(num_io_procs * sizeof(*pre_dist_link_data->num_links));
    pre_dist_link_data->curr_idx = 0;
    pre_dist_link_data->num_open_msgs = num_io_procs;
    pre_dist_link_data->num_io_procs = num_io_procs;
    pre_dist_link_data->io_proc_step = io_proc_step;
    pre_dist_link_data->link_pack_size = yac_comm_pack_size(2, COMM_UINT, comm)+
                                         yac_comm_pack_size(1, COMM_DBLE, comm);

    char * send_buffer = NULL;
    unsigned send_buffer_size = 0;

    // redistribute data according to buckets
    for (unsigned i = 0, offset = 0; i < num_io_procs; i++) {

      unsigned send_size = pre_dist_link_data->link_pack_size *
                           num_links_per_io_proc[i];

      ENSURE_ARRAY_SIZE(send_buffer, send_buffer_size, send_size);

      int position = 0;

      for (unsigned j = 0; j < num_links_per_io_proc[i]; ++j, ++offset) {

        yac_comm_pack(&(links[offset].src_idx), 1, COMM_UINT, send_buffer,
                      send_buffer_size, &position, comm);
        yac_comm_pack(&(links[offset].tgt_idx), 1, COMM_UINT, send_buffer,
                      send_buffer_size, &position, comm);
        yac_comm_pack(&(links[offset].weight), 1, COMM_DBLE, send_buffer,
                      send_buffer_size, &position, comm);
      }

      unsigned rank = i * io_proc_step;

      if (num_links_per_io_proc[i] > 0)
        yac_comm_bsend(send_buffer, send_size, COMM_PACKED, rank,
                       pre_dist_link_data->tags.dist_link_data, comm);

      yac_comm_bsend(&send_size, 1, COMM_UINT, rank,
                     pre_dist_link_data->tags.dist_link_data_header, comm);

      // set up receive for link data
      yac_comm_recv_callback(1, COMM_UINT, rank,
                             pre_dist_link_data->tags.dist_link_data_header,
                             comm, pre_dist_link_data,
                             recv_dist_link_data_callback, NULL, MSG_PRIO_HIGH);
    }

    free(send_buffer);
    free(links);
    free(num_links_per_io_proc);
  }
}

static void
setup_dist_src_indices(struct domain * domain,
                       enum yac_location location,
                       struct dist_src_indices_tags tags) {

  struct communicator * comm = yac_get_domain_comm(domain);
  unsigned comm_rank = yac_get_comm_rank(comm);
  unsigned comm_size = yac_get_comm_size(comm);

  // compute which procs do io
  unsigned io_proc_step = (unsigned)sqrtf((float)comm_size);
  unsigned num_io_procs = (comm_size + io_proc_step - 1) / io_proc_step;
  unsigned is_io_proc = !(comm_rank % io_proc_step);

  if (is_io_proc) {
    // generate distributed directory for all global source indices
    struct pre_dist_src_indices * pre_dist_src_indices =
      malloc(1 * sizeof(*pre_dist_src_indices));

    pre_dist_src_indices->tags = tags;
    pre_dist_src_indices->num_open_msgs =
      MIN(io_proc_step, comm_size - comm_rank);
    pre_dist_src_indices->num_io_procs = num_io_procs;
    pre_dist_src_indices->num_src_indices_per_rank =
      calloc(pre_dist_src_indices->num_open_msgs,
             sizeof(*pre_dist_src_indices->num_src_indices_per_rank));
    pre_dist_src_indices->src_indices_per_rank =
      calloc(pre_dist_src_indices->num_open_msgs,
             sizeof(*pre_dist_src_indices->src_indices_per_rank));

    // set up receive for source indices
    yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                           tags.dist_src_indices_1_header,
                           comm, pre_dist_src_indices,
                           recv_dist_src_indices_callback, NULL, MSG_PRIO_HIGH);
  }

  // send all non-halo global source indices of the local process to the io
  // process responsible for the local process
  {
    unsigned num_subdomains = yac_get_num_subdomains(domain);
    unsigned total_num_src_indices = 0;

    for (unsigned i = 0; i < num_subdomains; ++i)
      total_num_src_indices += yac_get_subdomain_data_size(domain, i, location) -
                               yac_get_num_total_halo_points(domain, i, location);

    int * src_indices = malloc(total_num_src_indices * sizeof(*src_indices));

    // gather source indices
    for (unsigned i = 0, offset = 0; i < num_subdomains; ++i) {

      yac_get_non_halo_points(domain, i, location, src_indices + offset);
      offset += yac_get_subdomain_data_size(domain, i, location) -
                yac_get_num_total_halo_points(domain, i, location);
    }

    if (total_num_src_indices > 0)
      yac_comm_bsend(src_indices, total_num_src_indices, COMM_INT,
                     comm_rank - (comm_rank%io_proc_step),
                     tags.dist_src_indices_1, comm);
    yac_comm_bsend(&total_num_src_indices, 1, COMM_UINT,
                   comm_rank - (comm_rank%io_proc_step),
                   tags.dist_src_indices_1_header, comm);

    free(src_indices);
  }
}

/**
 * constructor for interpolation method file
 */
struct interpolation_method *
yac_new_interpolation_method_file(struct global_search * search,
                                  struct domain * domain,
                                  char const * stack_name,
                                  unsigned num_pointsets,
                                  unsigned points_idx,
                                  enum yac_location location,
                                  char const * file_name) {

  struct interpolation_method_file * method_file =
    malloc(1 * sizeof(*method_file));

  method_file->vtable = &interpolation_method_file_vtable;
  method_file->finish_callback = NULL;
  method_file->finish_user_data = NULL;
  method_file->search = search;
  method_file->domain = domain;
  method_file->points_idx = points_idx;
  method_file->num_pointsets = num_pointsets;
  method_file->location = location;

  yac_init_interpolation_method((struct interpolation_method *)method_file,
                                search);

  struct dist_link_data_tags dist_link_data_tags;
  struct dist_src_indices_tags dist_src_indices_tags;
  struct search_data_file_tags search_data_file_tags;

  generate_interpolation_method_file_tag(method_file, stack_name, file_name,
                                         &dist_link_data_tags,
                                         &dist_src_indices_tags,
                                         &search_data_file_tags);

  method_file->tags = search_data_file_tags;

  struct communicator * comm = yac_get_domain_comm(domain);

  // set up a distributed directory for all global indices and their owners in
  // the source domain
  setup_dist_src_indices(domain, location, dist_src_indices_tags);

  // set up a distributed directory for all links from the weight files
  setup_dist_link_data(comm, file_name, dist_link_data_tags);

  return (struct interpolation_method *)method_file;
}

/**
 * Removes points from the list of target points (even if they could
 * be interpolated by the local process). This because they are going
 * to be interpolated by another source process, which might later
 * request some data from the local process to do the interpolation.
 * @param[in] num_points_to_be_removed number of points that are interpolated
 *                                     by another source process
 * @param[in] global_ids_to_be_removed array with global ids of target points
 *                                     that are to be removed from the local list
 * @param[in] search_data              basic search data (see \ref search_data)
 */
static void
remove_points (unsigned num_points_to_be_removed, int * global_ids_to_be_removed,
               struct search_data_file * search_data) {

  if (num_points_to_be_removed == 0) return;

  // sort the global ids that need to be removed
  qsort(global_ids_to_be_removed, num_points_to_be_removed,
        sizeof(*global_ids_to_be_removed), compare_int);

  int * tmp_global_ids = malloc(search_data->num_points *
                                sizeof(*tmp_global_ids));
  int * orig_pos = malloc(search_data->num_points * sizeof(*orig_pos));

  memcpy(tmp_global_ids, search_data->global_ids, search_data->num_points *
                                                  sizeof(*tmp_global_ids));
  for (unsigned i = 0; i < search_data->num_points; ++i)
    orig_pos[i] = i;

  // sort global target indices
  yac_quicksort_index(tmp_global_ids, search_data->num_points, orig_pos);

  unsigned * remove_mask = calloc(search_data->num_points, sizeof(*remove_mask));

  unsigned i = 0, j = 0, num_points = search_data->num_points;

  // generate mask with points that need to be removed
  while ((i < num_points) && (j < num_points_to_be_removed)) {

    if (tmp_global_ids[i] == global_ids_to_be_removed[j]) {

      remove_mask[orig_pos[i]] = 1;
      if (search_data->num_src_per_tgt[orig_pos[i]] > 0)
        --*(search_data->num_interpolated_points);

      --(search_data->num_points);
      ++i;
    } else {

      if (tmp_global_ids[i] < global_ids_to_be_removed[j]) ++i;
      else j++;
    }
  }

  free(tmp_global_ids);
  free(orig_pos);

  unsigned have_coordinates = (search_data->x_coordinates != NULL) &&
                              (search_data->y_coordinates != NULL);

  // remove points
  for (unsigned i = 0, j = 0, k = 0, l = 0; i < num_points;
       k += search_data->num_src_per_tgt[i++]) {

    if (!remove_mask[i]) {

      if (i != j) {
        search_data->global_ids[j] = search_data->global_ids[i];
        if (have_coordinates) {
          search_data->x_coordinates[j] = search_data->x_coordinates[i];
          search_data->y_coordinates[j] = search_data->y_coordinates[i];
        }
        memmove(search_data->src_indices + l, search_data->src_indices + k,
                search_data->num_src_per_tgt[i] *
                sizeof(*search_data->src_indices));
        memmove(search_data->weights + l, search_data->weights + k,
                search_data->num_src_per_tgt[i] *
                sizeof(*search_data->weights));
        memmove(search_data->ranks + l, search_data->ranks + k,
                search_data->num_src_per_tgt[i] *
                sizeof(*search_data->ranks));
        search_data->num_src_per_tgt[j] = search_data->num_src_per_tgt[i];
      }
      ++j;
      l += search_data->num_src_per_tgt[i];
    } else {
      search_data->num_src_indices -= search_data->num_src_per_tgt[i];
    }
  }

  search_data->src_indices = realloc(search_data->src_indices,
                                     search_data->num_src_indices *
                                     sizeof(*search_data->src_indices));
  search_data->weights = realloc(search_data->weights,
                                 search_data->num_src_indices *
                                 sizeof(*search_data->weights));
  search_data->ranks = realloc(search_data->ranks,
                               search_data->num_src_indices *
                               sizeof(*search_data->ranks));

  free(remove_mask);
}

/**
 * determines for all given local source indices the matching subdomain id and
 * local id
 * for all local source indices the respective rank is set to -1
 * the subdomain_ids of remote source indices is set to -1
 */
static void
lookup_local_global_src_ids(int * src_indices, unsigned * ranks,
                            unsigned num_src_indices, unsigned rank,
                            struct domain * domain,
                            enum yac_location location,
                            unsigned * subdomain_ids,
                            unsigned * local_src_ids) {

  int * sorted_src_indices = malloc(num_src_indices *
                                    sizeof(*sorted_src_indices));
  int * orig_pos = malloc(num_src_indices * sizeof(*orig_pos));

  unsigned num_local_src_indices = 0;

  for (unsigned i = 0; i < num_src_indices; ++i) {

    if (ranks[i] == rank) {

      sorted_src_indices[num_local_src_indices] = src_indices[i];
      orig_pos[num_local_src_indices] = i;
      num_local_src_indices++;
      ranks[i] = -1;
    } else
      subdomain_ids[i] = -1;
  }

  yac_quicksort_index(sorted_src_indices, num_local_src_indices, orig_pos);

  unsigned num_subdomains = yac_get_num_subdomains(domain);

  unsigned * matching_ids_idx = malloc(num_local_src_indices *
                                       sizeof(*matching_ids_idx));
  unsigned num_matching_ids;
  unsigned * temp_local_ids = malloc(num_local_src_indices *
                                     sizeof(*temp_local_ids));

  for (unsigned i = 0; i < num_subdomains; ++i) {

    yac_match_global_ids(domain, i, location, sorted_src_indices,
                         num_local_src_indices, NULL, matching_ids_idx,
                         &num_matching_ids, temp_local_ids, 0);

    for (unsigned j = 0; j < num_matching_ids; ++j) {

      local_src_ids[orig_pos[matching_ids_idx[j]]] = temp_local_ids[j];
      subdomain_ids[orig_pos[matching_ids_idx[j]]] = i;
    }
  }

  free(matching_ids_idx);
  free(temp_local_ids);
  free(sorted_src_indices);
  free(orig_pos);
}

static void generate_data_request(struct search_data_file * search_data,
                                  unsigned * num_remote_points) {

  unsigned total_remote_src_indices = 0;

  for (unsigned i = 0; i < search_data->num_src_indices; ++i)
    if (search_data->ranks[i] != -1) ++total_remote_src_indices;

  if (total_remote_src_indices == 0) {
    *num_remote_points = 0;
    return;
  }

  // initialise data request
  struct interpolation_method_file * method;
  method = (struct interpolation_method_file *)(search_data->method_stack[0]);
  method->data_request[0] =
    malloc(method->num_pointsets * sizeof(*(method->data_request[0])));
  struct interpolation_method_data_request * data_request =
    method->data_request[0];

  for (unsigned i = 0; i < method->num_pointsets; ++i) {
    data_request[i].num_values = 0;
    data_request[i].global_ids = NULL;
    data_request[i].ranks = NULL;
  }

  data_request += method->points_idx;

  int * remote_src_indices = malloc(total_remote_src_indices *
                                    sizeof(*remote_src_indices));
  unsigned * remote_src_indices_orig_pos =
    malloc(total_remote_src_indices * sizeof(*remote_src_indices_orig_pos));
  unsigned * ranks = malloc(total_remote_src_indices * sizeof(*ranks));

  for (unsigned i = 0, j = 0; i < search_data->num_src_indices; ++i) {
    if (search_data->ranks[i] != -1) {
      remote_src_indices[j] = search_data->src_indices[i];
      remote_src_indices_orig_pos[j] = i;
      ++j;
    }
  }

  yac_quicksort_index(remote_src_indices, total_remote_src_indices,
                      (int*)remote_src_indices_orig_pos);

  unsigned num_unique_src_indices = 1;
  search_data->local_src_ids[remote_src_indices_orig_pos[0]] = 0;
  ranks[0] = search_data->ranks[remote_src_indices_orig_pos[0]];

  for (unsigned i = 1; i < total_remote_src_indices; ++i) {

    if (remote_src_indices[i] != remote_src_indices[i-1]) {

      remote_src_indices[num_unique_src_indices] =  remote_src_indices[i];
      ranks[num_unique_src_indices] =
         search_data->ranks[remote_src_indices_orig_pos[i]];

      search_data->local_src_ids[remote_src_indices_orig_pos[i]] =
        num_unique_src_indices++;
    } else {
      search_data->local_src_ids[remote_src_indices_orig_pos[i]] =
        num_unique_src_indices - 1;
    }
  }

  free(remote_src_indices_orig_pos);

  data_request->num_values = num_unique_src_indices;
  data_request->global_ids = realloc(remote_src_indices,
                                     num_unique_src_indices *
                                     sizeof(*data_request->global_ids));
  data_request->ranks = realloc(ranks, num_unique_src_indices *
                                sizeof(*data_request->global_ids));

  *num_remote_points = num_unique_src_indices;
}

/**
 * generates the interpolation plan based on the results \n
 * uses a wpointsum as for the interpolation plan
 */
static struct interpolation_plan_element *
generate_interpolation_plan(struct search_data_file * search_data,
                            unsigned num_remote_points) {

  if (*(search_data->num_interpolated_points) == 0) return NULL;

  struct interpolation_method_file * method_file =
    (struct interpolation_method_file *)(search_data->method_stack[0]);

  unsigned * src_indices = malloc(3 * search_data->num_src_indices *
                                  sizeof(*src_indices));

  for (unsigned i = 0; i < search_data->num_src_indices; ++i) {

    // for remote points subdomain_ids is -1 and local_src_ids contains
    // an entry matching the data_request
    src_indices[3 * i + 0] = search_data->subdomain_ids[i] + 1;
    src_indices[3 * i + 1] = method_file->points_idx;
    src_indices[3 * i + 2] = search_data->local_src_ids[i];
  }

  struct interpolation_plan_element * plan = malloc(1 * sizeof(*plan));

  unsigned num_remote_points_per_points_set[method_file->num_pointsets];

  for (unsigned i = 0; i < method_file->num_pointsets; ++i)
    num_remote_points_per_points_set[i] = 0;
  num_remote_points_per_points_set[method_file->points_idx] = num_remote_points;

  yac_init_interpolation_plan_element_wpointsum(
    plan, *(search_data->num_interpolated_points), src_indices,
    search_data->num_src_per_tgt, search_data->weights,
    num_remote_points_per_points_set, method_file->num_pointsets);

  free(src_indices);

  return plan;
}

/**
 * callback routine passed to exchange_results_init by
 * do_search_interpolation_method_file
 */
static void do_search_continue_file(void * user_data,
                                    int * global_ids_to_remove,
                                    unsigned num_global_ids) {

  struct search_data_file * search_data = user_data;
  struct interpolation_method_file * method_file =
    (struct interpolation_method_file*)(search_data->method_stack[0]);
  struct communicator * comm = yac_get_domain_comm(method_file->domain);
  unsigned comm_rank = yac_get_comm_rank(comm);
  unsigned is_io_proc = !(comm_rank % search_data->io_proc_step);

  // since exchange_results_init is collective, there will be no requests to the
  // distributed link or source indices data once we are in this routine
  if (is_io_proc) {
    yac_comm_cancel_recv(comm, search_data->tags.link_data_request_header);
    yac_comm_cancel_recv(comm, search_data->tags.src_indices_request_header);
  }
  //--------------------------------------------------------------
  // remove the points that are to be interpolated by another process
  //--------------------------------------------------------------
  remove_points(num_global_ids, global_ids_to_remove, search_data);

  // subdomain id for each source point required for the interpolation
  search_data->subdomain_ids = malloc(search_data->num_src_indices *
                                      sizeof(*search_data->subdomain_ids));
  // local index for each source point required for the interpolation
  search_data->local_src_ids = malloc(search_data->num_src_indices *
                                      sizeof(*search_data->local_src_ids));

  //--------------------------------------------------------------------
  // the link data contains only global ids
  // we now determine which source data is locally available and which
  // is on remote source processes
  //--------------------------------------------------------------------
  lookup_local_global_src_ids(search_data->src_indices, search_data->ranks,
                              search_data->num_src_indices, comm_rank,
                              method_file->domain, method_file->location,
                              search_data->subdomain_ids,
                              search_data->local_src_ids);

  //--------------------------------------------------------------------
  // generate data request and prepare local indices
  //--------------------------------------------------------------------
  unsigned num_remote_points;
  generate_data_request(search_data, &num_remote_points);
  //--------------------------------------------------------------------
  // generate interpolation plan
  //--------------------------------------------------------------------
  search_data->plan_stack[0] =
    generate_interpolation_plan(search_data, num_remote_points);
  if (search_data->plan_stack[0] != NULL) search_data->plan_stack++;


  //--------------------------------------------------------------------
  // call next interpolation in interpolation stack
  //--------------------------------------------------------------------
  struct interpolation_method ** method_stack = search_data->method_stack+1;
  struct interpolation_plan_element ** plan_stack = search_data->plan_stack;
  unsigned * num_interpolated_points = search_data->num_interpolated_points+1;
  double * x_coordinates = search_data->x_coordinates;
  double * y_coordinates = search_data->y_coordinates;
  int * global_ids = search_data->global_ids +
                     *(search_data->num_interpolated_points);
  unsigned num_points = search_data->num_points -
                        *(search_data->num_interpolated_points);
  struct interpolation_method_file * method =
    (struct interpolation_method_file *)(search_data->method_stack[0]);

  if (x_coordinates != NULL)
     x_coordinates += *(search_data->num_interpolated_points);
  if (y_coordinates != NULL)
     y_coordinates += *(search_data->num_interpolated_points);

  // call next interpolation method on stack
  if (*method_stack != NULL)
     (*method_stack)->vtable->do_search(
        method_stack, plan_stack, global_ids, x_coordinates, y_coordinates,
        num_points, num_interpolated_points, method->data_request+1);

  // clean up

  free(search_data->src_indices);
  free(search_data->ranks);
  free(search_data->weights);
  free(search_data->num_src_per_tgt);
  free(search_data->subdomain_ids);
  free(search_data->local_src_ids);
  free(search_data);

  if (method_file->finish_callback != NULL)
     method_file->finish_callback(method_file->finish_user_data);
}

/**
 * receive link data from the distributed link data
 */
static void recv_link_data_callback(struct communicator * comm,
                                    struct comm_message msg,
                                    void * user_data) {

  struct search_data_file * search_data = (struct search_data_file *)user_data;

  unsigned buffer_size = *(unsigned *)msg.buffer;

  void * buffer = malloc(buffer_size);

  yac_comm_recv(buffer, &buffer_size, COMM_PACKED, msg.src_rank,
                search_data->tags.link_data, comm);

  unsigned idx = msg.src_rank / (unsigned)sqrtf((float)yac_get_comm_size(comm));

  search_data->recv_buffers[idx] = buffer;
  search_data->recv_buffers_size[idx] = buffer_size;

  if (--(search_data->num_open_msgs) == 0) {

    unsigned * num_src_per_tgt = calloc(search_data->num_points,
                                        sizeof(*search_data->num_src_per_tgt));

    int * src_indices = NULL;
    unsigned num_src_indices = 0;
    unsigned src_indices_array_size = 0;

    unsigned * ranks = NULL;
    unsigned ranks_array_size = 0;

    double * weights = NULL;
    unsigned weights_array_size = 0;

    unsigned num_interpolated_points = 0;

    for (unsigned i = 0, j = 0; i < search_data->num_link_requests; ++i) {

      int position = 0;

      while (position < search_data->recv_buffers_size[i]) {

        yac_comm_unpack(search_data->recv_buffers[i],
                        search_data->recv_buffers_size[i], &position,
                        &num_src_per_tgt[j], 1, COMM_INT, comm);

        unsigned num_points = num_src_per_tgt[j++];

        if (num_points == 0) continue;

        ++num_interpolated_points;

        ENSURE_ARRAY_SIZE(src_indices, src_indices_array_size,
                          num_src_indices + num_points);
        ENSURE_ARRAY_SIZE(ranks, ranks_array_size,
                          num_src_indices + num_points);
        ENSURE_ARRAY_SIZE(weights, weights_array_size,
                          num_src_indices + num_points);

        for (unsigned k = 0; k < num_points; ++k, ++num_src_indices) {

          yac_comm_unpack(search_data->recv_buffers[i],
                          search_data->recv_buffers_size[i], &position,
                          &src_indices[num_src_indices], 1, COMM_INT, comm);
          yac_comm_unpack(search_data->recv_buffers[i],
                          search_data->recv_buffers_size[i], &position,
                          &ranks[num_src_indices], 1, COMM_UINT, comm);
          yac_comm_unpack(search_data->recv_buffers[i],
                          search_data->recv_buffers_size[i], &position,
                          &weights[num_src_indices], 1, COMM_DBLE, comm);
        }
      }

      free(search_data->recv_buffers[i]);
    }

    free(search_data->recv_buffers);
    free(search_data->recv_buffers_size);

    search_data->num_src_per_tgt = num_src_per_tgt;
    search_data->num_src_indices = num_src_indices;
    search_data->src_indices = realloc(src_indices, num_src_indices *
                                       sizeof(*src_indices));
    search_data->ranks = realloc(ranks, num_src_indices * sizeof(*weights));
    search_data->weights = realloc(weights, num_src_indices * sizeof(*weights));
    search_data->num_interpolated_points[0] = num_interpolated_points;

    { // reorder target points (points that can be interpolated to the front)

      unsigned have_coordinates = (search_data->x_coordinates != NULL) &&
                                  (search_data->y_coordinates != NULL);

      int * tmp_global_ids = malloc(search_data->num_points *
                                    sizeof(*tmp_global_ids));
      memcpy(tmp_global_ids, search_data->global_ids,
             search_data->num_points * sizeof(*tmp_global_ids));
      int * tmp_num_src_per_tgt =
        malloc(search_data->num_points * sizeof(*tmp_num_src_per_tgt));
      memcpy(tmp_num_src_per_tgt, num_src_per_tgt,
             search_data->num_points * sizeof(*tmp_num_src_per_tgt));

      double * tmp_x_coordinates = NULL;
      double * tmp_y_coordinates = NULL;

      if (have_coordinates) {
        tmp_x_coordinates = malloc(search_data->num_points *
                                   sizeof(*tmp_x_coordinates));
        tmp_y_coordinates = malloc(search_data->num_points *
                                   sizeof(*tmp_y_coordinates));

        memcpy(tmp_x_coordinates, search_data->x_coordinates,
               search_data->num_points * sizeof(*tmp_x_coordinates));
        memcpy(tmp_y_coordinates, search_data->y_coordinates,
               search_data->num_points * sizeof(*tmp_y_coordinates));
      }

      for (unsigned i = 0, j = 0, k = num_interpolated_points;
           i < search_data->num_points; ++i) {

        if (tmp_num_src_per_tgt[i] > 0) {

          if (i != j) {
            search_data->global_ids[j] = tmp_global_ids[i];
            if (have_coordinates) {
              search_data->x_coordinates[j] = tmp_x_coordinates[i];
              search_data->y_coordinates[j] = tmp_y_coordinates[i];
            }
            num_src_per_tgt[j] = tmp_num_src_per_tgt[i];
          }
          j++;
        } else {
          if (i != k) {
            search_data->global_ids[k] = tmp_global_ids[i];
            if (have_coordinates) {
              search_data->x_coordinates[k] = tmp_x_coordinates[i];
              search_data->y_coordinates[k] = tmp_y_coordinates[i];
            }
            num_src_per_tgt[k] = 0;
          }
          k++;
        }
      }

      free(tmp_num_src_per_tgt);
      free(tmp_global_ids);
      free(tmp_x_coordinates);
      free(tmp_y_coordinates);
    }

    struct interpolation_method_file * method_file =
      (struct interpolation_method_file *)(search_data->method_stack[0]);

    // exchange results with other source processes
    // (processing continues asynchronously at do_search_continue_file
    // once the results are exchanged between the source processes)
    yac_exchange_results((struct interpolation_method *)method_file,
                         search_data->global_ids, num_interpolated_points,
                         search_data->num_points,
                         method_file->tags.global_id_exchange, comm,
                         do_search_continue_file, search_data);
  }
}

static void
do_search_interpolation_method_file(struct interpolation_method ** method,
                                    struct interpolation_plan_element ** plan_stack,
                                    int * global_ids, double * x_coordinates,
                                    double * y_coordinates, unsigned num_points,
                                    unsigned * num_interpolated_points,
                                    struct interpolation_method_data_request ** data_request) {

  struct interpolation_method_file * method_file;
  method_file = (struct interpolation_method_file*)(method[0]);

  method_file->data_request = data_request;

  struct communicator * comm = yac_get_domain_comm(method_file->domain);

  unsigned comm_size = yac_get_comm_size(comm);
  unsigned io_proc_step = (unsigned)sqrtf((float)comm_size);
  unsigned num_io_procs = (comm_size + io_proc_step - 1) / io_proc_step;

  //----------------------------------------------
  // lookup target points in distributed link data
  //----------------------------------------------

  // compute the responsible process for each target point
  unsigned * global_id_buckets = malloc(num_points *
                                        sizeof(*global_id_buckets));
  unsigned * num_points_per_bucket = calloc(num_io_procs,
                                            sizeof(*num_points_per_bucket));

  for (unsigned i = 0; i < num_points; ++i) {

    global_id_buckets[i] = compute_bucket(global_ids[i], num_io_procs);
    num_points_per_bucket[global_id_buckets[i]]++;
  }

  { // reorder points according to buckets
    unsigned * prefix_sum = malloc(num_io_procs * sizeof(*prefix_sum));

    prefix_sum[0] = 0;

    for (unsigned i = 1; i < num_io_procs; ++i)
      prefix_sum[i] = prefix_sum[i-1] + num_points_per_bucket[i-1];

    unsigned have_coordinates = (x_coordinates != NULL) &&
                                (y_coordinates != NULL);

    int * tmp_global_ids = malloc(num_points * sizeof(*tmp_global_ids));
    memcpy(tmp_global_ids, global_ids, num_points * sizeof(*global_ids));

    double * tmp_x_coordinates = NULL;
    double * tmp_y_coordinates = NULL;

    if (have_coordinates) {
      tmp_x_coordinates = malloc(num_points * sizeof(*tmp_x_coordinates));
      tmp_y_coordinates = malloc(num_points * sizeof(*tmp_y_coordinates));

      memcpy(tmp_x_coordinates, x_coordinates,
             num_points * sizeof(*x_coordinates));
      memcpy(tmp_y_coordinates, y_coordinates,
             num_points * sizeof(*y_coordinates));
    }

    for (unsigned i = 0; i < num_points; ++i) {

      unsigned idx = prefix_sum[global_id_buckets[i]]++;

      global_ids[idx] = tmp_global_ids[i];
      if (have_coordinates) {
        x_coordinates[idx] = tmp_x_coordinates[i];
        y_coordinates[idx] = tmp_y_coordinates[i];
      }
    }

    free(tmp_global_ids);
    free(tmp_x_coordinates);
    free(tmp_y_coordinates);
    free(prefix_sum);
    free(global_id_buckets);
  }

  struct search_data_file * search_data = malloc(1 * sizeof(*search_data));

  // send request for link data and weights
  search_data->num_link_requests = 0;
  for (unsigned i = 0; i < num_io_procs; ++i)
    if (num_points_per_bucket[i] > 0) search_data->num_link_requests++;

  search_data->num_open_msgs = search_data->num_link_requests;
  search_data->recv_buffers = calloc(num_io_procs,
                                     sizeof(*search_data->recv_buffers));
  search_data->recv_buffers_size =
    calloc(num_io_procs, sizeof(*search_data->recv_buffers_size));
  search_data->num_points = num_points;
  search_data->x_coordinates = x_coordinates;
  search_data->y_coordinates = y_coordinates;
  search_data->global_ids = global_ids;
  search_data->num_interpolated_points = num_interpolated_points;
  search_data->plan_stack = plan_stack;
  search_data->method_stack = method;
  search_data->tags = method_file->tags;
  search_data->io_proc_step = io_proc_step;
  search_data->num_io_procs = num_io_procs;

  for (unsigned i = 0, offset = 0; i < num_io_procs;
       offset += num_points_per_bucket[i++]) {

    unsigned rank = i * (unsigned)sqrtf((float)comm_size);

    if (num_points_per_bucket[i] > 0) {

      // send request for link data
      yac_comm_bsend(global_ids + offset, num_points_per_bucket[i], COMM_INT,
                     rank, search_data->tags.link_data_request, comm);
      yac_comm_bsend(num_points_per_bucket + i, 1, COMM_UINT, rank,
                     search_data->tags.link_data_request_header, comm);

      // set up receive for results
      yac_comm_recv_callback(1, COMM_INT, rank,
                             search_data->tags.link_data_header, comm,
                             search_data, recv_link_data_callback, NULL,
                             MSG_PRIO_MIDDLE);
    }
  }

  free(num_points_per_bucket);
}

static void
enddef_interpolation_method_file(struct interpolation_method ** method) {

  struct interpolation_method_file * method_file;

  method_file = (struct interpolation_method_file*)(method[0]);

  while(yac_comm_wait(yac_get_domain_comm(method_file->domain),
                      method_file->tags.link_data_request_header) ||
        yac_comm_wait(yac_get_domain_comm(method_file->domain),
                      method_file->tags.src_indices_request_header) ||
        yac_comm_wait(yac_get_domain_comm(method_file->domain),
                      method_file->tags.link_data_header) ||
        yac_comm_wait(yac_get_domain_comm(method_file->domain),
                      method_file->tags.global_id_exchange[0]) ||
        yac_comm_wait(yac_get_domain_comm(method_file->domain),
                      method_file->tags.global_id_exchange[1]));

  if (method[1] != NULL)
    method[1]->vtable->enddef(method + 1);
}

static void
get_source_exchange_data_interpolation_method_file(
   struct interpolation_method ** method,
   struct interpolation_method_data_request *** data_request) {

   struct interpolation_method_file * method_file;

   method_file = (struct interpolation_method_file*)(method[0]);

   *data_request = method_file->data_request;
   method_file->data_request = NULL;
}

static
void delete_interpolation_method_file(struct interpolation_method * method) {

   free(method);
}

static struct global_search *
get_global_search(struct interpolation_method * method) {

  return ((struct interpolation_method_file*)(method))->search;
}

static void
set_finish_callback(struct interpolation_method * method,
                    void (*callback)(void * user_data),
                    void * user_data) {

  struct interpolation_method_file * method_file;

  method_file = (struct interpolation_method_file*)method;

  method_file->finish_callback = callback;
  method_file->finish_user_data = user_data;
}
