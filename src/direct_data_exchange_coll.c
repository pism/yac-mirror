/**
 * @file direct_data_exchange_coll.c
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

#include "data_exchange.h"
#include "direct_data_exchange_coll.h"
#include "domain.h"
#include "points.h"
#include "communicator.h"
#include "utils.h"
#include "dep_list.h"
#include "ensure_array_size.h"

// local routine:
// tags used for setting up the data_exchange structure for a direct exchange between
// identical grids
struct direct_exchange_coll_tags {

   unsigned send_intersection_data_header;
   unsigned recv_intersection_data_header;
   unsigned send_intersection_data;
   unsigned recv_intersection_data;
   unsigned send_search_results;
   unsigned recv_search_results;
};

// additional data stored for each data_exchange object
struct direct_data_exchange_coll {

   enum location location;

   struct domain * local_domain;
   char * remote_domain_name;

   struct direct_exchange_coll_tags tags;
};

static void generate_tag_string(char * buf, char const * domain_a,
                                char const * domain_b, char const * type,
                                char const * location, char const * tag_str) {

   strcpy(buf, domain_a);
   strcat(buf, domain_b);
   strcat(buf, type);
   strcat(buf, location);
   strcat(buf, tag_str);
}

// local routine:
// generates unique tags for the direct exchange initialisation process
// via function call get_unique_comm_tag which delivers a hash value
// based on the (hopefully) unique tag string ( str_global_ids_exchange_*_tag ).
void generate_direct_exchange_coll_tags(struct data_exchange * exchange) {

   struct direct_data_exchange_coll * direct_exchange;

   direct_exchange = exchange->child.child_data;

   char const * str_intersection_data_header = "intersection data header";
   char const * str_intersection_data        = "intersection data";
   char const * str_search_results           = "search results";

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_intersection_data_header);

   char const * str_direct_coll = "direct collective";

   char const * str_location_corner = "corn";
   char const * str_location_cell   = "cell";
   char const * str_location_edge   = "edge";

   char const * location;

   switch (direct_exchange->location) {
      case CORNER:
         location = str_location_corner;
         break;
      case CELL:
         location = str_location_cell;
         break;
      case EDGE:
         location = str_location_edge;
         break;
      default:
         abort_message("ERROR: invalid data location (generate_direct_exchange_coll_tags)\n",
                       __FILE__, __LINE__);
         exit(EXIT_FAILURE);
   };

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(direct_exchange->local_domain->name) +
                      strlen(direct_exchange->remote_domain_name) +
                      strlen(str_direct_coll) + strlen(str_location_corner) + 1;

   char * domain_a, * domain_b;

   domain_a = direct_exchange->local_domain->name;
   domain_b = direct_exchange->remote_domain_name;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, domain_a, domain_b, str_direct_coll,
                       location, str_intersection_data_header);
   direct_exchange->tags.send_intersection_data_header = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, domain_b, domain_a, str_direct_coll,
                       location, str_intersection_data_header);
   direct_exchange->tags.recv_intersection_data_header = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, domain_a, domain_b, str_direct_coll,
                       location, str_intersection_data);
   direct_exchange->tags.send_intersection_data = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, domain_b, domain_a, str_direct_coll,
                       location, str_intersection_data);
   direct_exchange->tags.recv_intersection_data = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, domain_a,
                       domain_b, str_direct_coll,
                       location, str_search_results);
   direct_exchange->tags.send_search_results = get_unique_comm_tag(exchange->comm, str_buf);

   generate_tag_string(str_buf, domain_b, domain_a, str_direct_coll,
                       location, str_search_results);
   direct_exchange->tags.recv_search_results = get_unique_comm_tag(exchange->comm, str_buf);

   free(str_buf);
}

// local routine:
void merge_overlapping_ranges(int * ranges, unsigned num_ranges,
                              unsigned * new_num_ranges) {

   unsigned i, j;
   int intersection[2];

   for (i = 0; i < num_ranges - 1; ++i) {

      for (j = i+1; j < num_ranges; ++j) {

         intersection[0] = MAX(ranges[i*2+0], ranges[j*2+0]);
         intersection[1] = MIN(ranges[i*2+1], ranges[j*2+1]);

         if (intersection[0] <= intersection[1]) {

            ranges[i*2+0] = MIN(ranges[i*2+0], ranges[j*2+0]);
            ranges[i*2+1] = MAX(ranges[i*2+1], ranges[j*2+1]);

            if (j < num_ranges - 1) {

               ranges[j*2+0] = ranges[(num_ranges-1)*2+0];
               ranges[j*2+1] = ranges[(num_ranges-1)*2+1];
            }
            i--;
            num_ranges--;
            break;
         }
      }
   }

   *new_num_ranges = num_ranges;
}

// local routine:
void remove_ranges_from_same_domain(unsigned domain_name_hash, unsigned num_ranks,
                                    unsigned * all_init_header,
                                    int * all_global_id_ranges,
                                    unsigned * num_ranges_per_rank) {

   unsigned i, j;
   unsigned old_offset, new_offset;

   old_offset = new_offset = 0;

   for (i = 0; i < num_ranks; ++i) {

      if (all_init_header[2*i+1] == domain_name_hash) {

         num_ranges_per_rank[i] = 0;

      } else {

         num_ranges_per_rank[i] = all_init_header[2*i];

         if (old_offset != new_offset) {

            for (j = 0; j < 2*all_init_header[2*i]; ++j) {

               all_global_id_ranges[new_offset+j] = all_global_id_ranges[old_offset+j];
            }
         }

         new_offset += 2*all_init_header[2*i];
      }
      old_offset += 2*all_init_header[2*i];
   }
}

// local routine:
// determines intersections between of the local ranges with those of the remote domains. 
void get_intersections(int * local_ranges, unsigned num_local_ranges,
                       unsigned local_rank, unsigned num_ranks, int * all_ranges,
                       unsigned * num_ranges_per_rank, int ** intersections,
                       unsigned * num_intersections_per_rank) {

   unsigned i, j, k;
   unsigned offset;
   unsigned num_total_intersections;
   unsigned intersections_array_size;

   offset = 0;
   num_total_intersections = 0;
   *intersections = NULL;
   intersections_array_size = 0;

   for (i = 0; i < num_ranks; ++i) {

      if (i != local_rank) {

         for (j = 0; j < num_local_ranges; ++j) {

            for (k = 0; k < num_ranges_per_rank[i]; ++k) {

               int intersection[2];

               intersection[0] = MAX(local_ranges[j*2  ], all_ranges[offset+2*k  ]);
               intersection[1] = MIN(local_ranges[j*2+1], all_ranges[offset+2*k+1]);

               if (intersection[0] <= intersection[1]) {

                  num_intersections_per_rank[i]++;

                  ENSURE_ARRAY_SIZE(*intersections, intersections_array_size,
                                    2 * (num_total_intersections + 1));

                  (*intersections)[2 * num_total_intersections    ] = intersection[0];
                  (*intersections)[2 * num_total_intersections + 1] = intersection[1];
                                   
                  num_total_intersections++;
               }
            }
         }
      }
      offset += 2 * num_ranges_per_rank[i];
   }
}

// local routine:
void receive_results(struct communicator * comm, struct comm_message msg,
                     void * user_data) {

   struct data_exchange * exchange;
   struct direct_data_exchange_coll * direct_exchange;

   exchange = user_data;
   direct_exchange = exchange->child.child_data;

   int * global_ids;
   unsigned num_total_matching_global_ids;

   global_ids = msg.buffer;
   num_total_matching_global_ids = msg.count;

   int * old_buffer_position;

   old_buffer_position = malloc(num_total_matching_global_ids * sizeof(*old_buffer_position));

   unsigned i;

   for (i = 0; i < num_total_matching_global_ids; ++i)
      old_buffer_position[i] = i;

   // sort global ids (required by match_global_ids)
   quicksort_index(global_ids, num_total_matching_global_ids, old_buffer_position);

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(direct_exchange->local_domain);

   unsigned * num_matching_global_ids_per_subdomain;
   unsigned * local_ids;
   unsigned * recv_buffer_position;
   unsigned offset;

   num_matching_global_ids_per_subdomain = malloc(num_subdomains * sizeof(*num_matching_global_ids_per_subdomain));
   local_ids = malloc(num_total_matching_global_ids * sizeof(*local_ids));
   recv_buffer_position = malloc(num_total_matching_global_ids * sizeof(*recv_buffer_position));

   offset = 0;

   for (i = 0; i < num_subdomains; ++i) {

      // get local_ids
      match_global_ids(direct_exchange->local_domain, i, direct_exchange->location,
                       global_ids, num_total_matching_global_ids, NULL,
                       recv_buffer_position + offset,
                       num_matching_global_ids_per_subdomain + i,
                       local_ids + offset, 0);

      offset += num_matching_global_ids_per_subdomain[i];
   }

   for (i = 0; i < offset; ++i)
      recv_buffer_position[i] = old_buffer_position[recv_buffer_position[i]];

   free(old_buffer_position);

   // check whether we got everything
   if (offset != num_total_matching_global_ids)
      abort_message ( "ERROR: Subdomains are incomplete.", __FILE__, __LINE__ );

   // generate send and receive lists
   set_dependencies(&(exchange->data[msg.src_rank].send_points_per_subdomain),
                    num_subdomains, num_matching_global_ids_per_subdomain,
                    local_ids);
   copy_dep_list(exchange->data[msg.src_rank].send_points_per_subdomain,
                 &(exchange->data[msg.src_rank].recv_points_per_subdomain));

   exchange->data[msg.src_rank].send_buffer_position = recv_buffer_position;
   exchange->data[msg.src_rank].recv_buffer_position = recv_buffer_position;
}

// local routine:
void send_intersection_data(struct data_exchange * exchange, int * intersections,
                            unsigned * num_intersections_per_rank) {

   struct direct_data_exchange_coll * direct_exchange;

   direct_exchange = exchange->child.child_data;

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*(exchange->comm));
   comm_rank = get_comm_rank(*(exchange->comm));

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(direct_exchange->local_domain);

   unsigned i, j, k, offset;
   int * buffer;
   unsigned buffer_offset, data_size, buffer_size;

   offset = 0;
   buffer = NULL;
   buffer_size = 0;

   for (i = 0; i < comm_size; ++i) {

      buffer_offset = 0;

      if (i != comm_rank && num_intersections_per_rank[i] > 0) {

         // get the global ids of the local domain that match the found intersections
         for (j = 0; j < num_intersections_per_rank[i]; ++j) {

            for (k = 0; k < num_subdomains; ++k) {

               get_matching_global_ids(direct_exchange->local_domain, k,
                                       direct_exchange->location,
                                       intersections + offset + 2*j, &buffer,
                                       buffer_offset, &data_size, &buffer_size, 0);
               buffer_offset += data_size;
            }
         }

         // send header
         comm_bsend(&buffer_offset, 1, COMM_UINT, i,
                    direct_exchange->tags.send_intersection_data_header, exchange->comm);

         if (buffer_offset > 0) {

            // send data
            comm_bsend(buffer, buffer_offset, COMM_INT, i,
                       direct_exchange->tags.send_intersection_data, exchange->comm);

            // set up receive for results
            comm_recv_callback(buffer_offset, COMM_INT, i,
                               direct_exchange->tags.recv_search_results, exchange->comm,
                               exchange, receive_results, NULL, MSG_PRIO_HIGH);
         }
      }

      offset += 2 * num_intersections_per_rank[i];
   }

   free(buffer);
}

// local routine:
void receive_intersection_data(struct communicator * comm, struct comm_message msg,
                               void * user_data) {

   struct data_exchange * exchange;
   struct direct_data_exchange_coll * direct_exchange;

   exchange = user_data;
   direct_exchange = exchange->child.child_data;

   unsigned num_global_ids;

   num_global_ids = *(unsigned*)(msg.buffer);

   if (num_global_ids > 0) {

      unsigned i, num_subdomains, offset;

      num_subdomains = get_num_subdomains(direct_exchange->local_domain);

      int * global_ids;
      int * matching_global_ids;
      unsigned * local_ids;
      unsigned * num_matchting_ids_per_subdomain;

      global_ids = malloc(num_global_ids * sizeof(*global_ids));
      matching_global_ids = malloc(num_global_ids * sizeof(*matching_global_ids));
      local_ids = malloc(num_global_ids * sizeof(*local_ids));
      num_matchting_ids_per_subdomain = malloc(num_subdomains * sizeof(*num_matchting_ids_per_subdomain));

      // receive global ids from other process
      comm_recv(global_ids, &num_global_ids, COMM_INT, msg.src_rank,
                direct_exchange->tags.recv_intersection_data, comm);


      // sort global ids (required by match_global_ids)
      quicksort_index(global_ids, num_global_ids, NULL);

      offset = 0;

      for (i = 0; i < num_subdomains; ++i) {

         // match received global ids with local domain
         match_global_ids(direct_exchange->local_domain, i, direct_exchange->location,
                          global_ids, num_global_ids, matching_global_ids + offset, NULL,
                          num_matchting_ids_per_subdomain + i, local_ids + offset, 0);

         offset += num_matchting_ids_per_subdomain[i];
      }

      free(global_ids);

      // return results of matching
      comm_bsend(matching_global_ids, offset, COMM_INT, msg.src_rank,
                 direct_exchange->tags.send_search_results, comm);

      free(matching_global_ids);

      local_ids = realloc(local_ids, offset * sizeof(*local_ids));

      // set up exchange lists
      set_dependencies(&(exchange->data[msg.src_rank].send_points_per_subdomain),
                       num_subdomains, num_matchting_ids_per_subdomain, local_ids);
      copy_dep_list(exchange->data[msg.src_rank].send_points_per_subdomain,
                    &(exchange->data[msg.src_rank].recv_points_per_subdomain));

      exchange->data[msg.src_rank].send_buffer_position = malloc(offset * sizeof(unsigned));
      for (i = 0; i < offset; ++i)
         exchange->data[msg.src_rank].send_buffer_position[i] = i;
      exchange->data[msg.src_rank].recv_buffer_position =
         exchange->data[msg.src_rank].send_buffer_position;
   }
}

// local routine:
void init_receive_intersection_data(struct data_exchange * exchange,
                                    unsigned * num_intersections_per_rank) {

   struct direct_data_exchange_coll * direct_exchange;

   direct_exchange = exchange->child.child_data;

   unsigned i, comm_size, comm_rank;

   comm_size = get_comm_size(*(exchange->comm));
   comm_rank = get_comm_rank(*(exchange->comm));

   for (i = 0; i < comm_size; ++i) {

      if (num_intersections_per_rank[i] == 0) continue;

      comm_recv_callback(1, COMM_UINT, i,
                         direct_exchange->tags.recv_intersection_data_header,
                         exchange->comm, exchange, receive_intersection_data,
                         NULL, MSG_PRIO_HIGH);
   }
}

// local routine:
void enddef_direct_data_exchange_coll(void * p_exchange) {

   struct data_exchange * exchange;
   struct direct_data_exchange_coll * direct_exchange;

   exchange = p_exchange;
   direct_exchange = exchange->child.child_data;

   // wait until everything is finished
   comm_wait(exchange->comm, direct_exchange->tags.send_intersection_data_header);
   comm_wait(exchange->comm, direct_exchange->tags.recv_intersection_data_header);
   comm_wait(exchange->comm, direct_exchange->tags.send_intersection_data);
   comm_wait(exchange->comm, direct_exchange->tags.recv_intersection_data);
   comm_wait(exchange->comm, direct_exchange->tags.send_search_results);   
   comm_wait(exchange->comm, direct_exchange->tags.recv_search_results);
}

// local routine:
void free_direct_data_exchange_coll(void * p_exchange) {

   struct data_exchange * exchange;

   exchange = p_exchange;

   free(exchange->child.child_data);
}

void init_direct_data_exchange_coll(struct data_exchange * exchange,
                                    struct domain * local_domain,
                                    char * remote_domain_name,
                                    struct communicator * comm,
                                    enum location data_location) {

   unsigned i, comm_size, comm_rank;

   comm_size = get_comm_size(*comm);
   comm_rank = get_comm_rank(*comm);

   struct direct_data_exchange_coll * direct_exchange;

   direct_exchange = malloc (1 * sizeof(*direct_exchange));

   direct_exchange->local_domain = local_domain;
   direct_exchange->remote_domain_name = remote_domain_name;
   direct_exchange->location = data_location;

   init_data_exchange(exchange, comm, local_domain->name, remote_domain_name,
                      enddef_direct_data_exchange_coll, free_direct_data_exchange_coll,
                      direct_exchange);

   generate_direct_exchange_coll_tags(exchange);

   unsigned num_subdomains, domain_name_hash;

   num_subdomains = get_num_subdomains(local_domain);
   domain_name_hash = hash(local_domain->name);

   int * global_id_ranges;

   global_id_ranges = malloc(num_subdomains * 2 * sizeof(*global_id_ranges));
   get_global_id_ranges(local_domain, global_id_ranges, data_location);

   unsigned num_ranges;
   merge_overlapping_ranges(global_id_ranges, num_subdomains, &num_ranges);

   unsigned init_header[2];
   unsigned * all_init_header;

   init_header[0] = num_ranges;
   init_header[1] = domain_name_hash;
   all_init_header = malloc(comm_size * 2 * sizeof(*all_init_header));

   // exchange num subdomains and domain name hash
   comm_allgather(init_header, 2, all_init_header, 2, COMM_UINT, comm);

   unsigned * recv_counts;
   unsigned total_num_ranges;

   recv_counts = malloc(comm_size * sizeof(*recv_counts));
   total_num_ranges = 0;
   for (i = 0; i < comm_size; ++i) {
      recv_counts[i] = 2 * all_init_header[i * 2];
      total_num_ranges += all_init_header[i * 2];
   }

   int * all_global_id_ranges;

   all_global_id_ranges = malloc(2 * total_num_ranges * sizeof(*all_global_id_ranges));

   // exchange ranges
   comm_allgatherv(global_id_ranges, num_ranges * 2,
                   all_global_id_ranges, recv_counts, COMM_INT, comm);

   unsigned * num_ranges_per_rank;

   num_ranges_per_rank = malloc(comm_size * sizeof(*recv_counts));

   remove_ranges_from_same_domain(domain_name_hash, comm_size, all_init_header,
                                  all_global_id_ranges, num_ranges_per_rank);
                   
   unsigned remote_domain_name_hash;

   remote_domain_name_hash = hash(remote_domain_name);

   unsigned this_is_target;

   // the role of target and source is determined arbitrary and has nearly no effect on
   // the final result
   this_is_target = remote_domain_name_hash < domain_name_hash;

   unsigned * num_intersections_per_rank;
   int * intersections;

   num_intersections_per_rank = calloc(comm_size, sizeof(*num_intersections_per_rank));

   get_intersections(global_id_ranges, num_ranges, comm_rank, comm_size,
                     all_global_id_ranges, num_ranges_per_rank,
                     &intersections, num_intersections_per_rank);

   if (this_is_target) {

      // send matching data to source and sets up receives for results if necessary
      send_intersection_data(exchange, intersections, num_intersections_per_rank);

   } else { // this is source

      // set up receive for detailed intersection data
      // once the data is received, it is processed and the results are returned
      // to the target
      init_receive_intersection_data(exchange, num_intersections_per_rank);
   }

   free(recv_counts);
   free(num_ranges_per_rank);
   free(global_id_ranges);
   free(all_global_id_ranges);
   free(num_intersections_per_rank);
   free(intersections);
   free(all_init_header);
}
