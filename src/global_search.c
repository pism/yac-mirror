/**
 * @file global_search.c
 *
 *  \msc
 *    Target,Source;
 *    |||;
 *    Target rbox Target [label="init_global_search", URL="\ref init_global_search", ID="1"],
 *    Source rbox Source [label="init_global_search", URL="\ref init_global_search", ID="1"];
 *    #Target->Source [label="extents header", arcskip="2", ID="1.1"],
 *    #Target<-Source [label="extents header", arcskip="2", ID="1.1"];
 *    #Target<-Source [label="domain extents", arcskip="2", ID="1.2"];
 *    Target->Source [label="extents header", ID="1.1"];
 *    Target<-Source [label="extents header", ID="1.1"];
 *    Target<-Source [label="domain extents", ID="1.2"];
 *    #|||;
 *    Source rbox Source [label="global_search_receive_extents_callback", URL="\ref global_search_receive_extents_callback", ID="2.1"];
 *    Target rbox Target [label="global_search_receive_extents_callback", URL="\ref global_search_receive_extents_callback", ID="2.2"];
 *    #Target->Source [label="matching cells", arcskip="1"];
 *    Target->Source [label="matching cells"];
 *    #|||;
 *    Source rbox Source [label="global_search_receive_grid_callback", URL="\ref global_search_receive_grid_callback", ID="3"];
 *    #Target<-Source [label="global ids of matching cells", arcskip="1"];
 *    Target<-Source [label="global ids of matching cells"];
 *    #|||;
 *    Target rbox Target [label="global_search_receive_results_callback", URL="\ref global_search_receive_results_callback", ID="4"];
 *
 * \endmsc
 *
 * <ol>
 *    <li>The routine \ref init_global_search computes the extents of the local domain and sends them to all other processes.<br>Messages being send by this routine are:
 *       <ol>
 *          <li>"extents header": the hash value of the name of the local domain and the number of its extents
 *          <li>"domain extents": the actual extents of the local domain (this message is only sent by target processes)
 *       </ol>
 *    </li>
 *    <li>The routine \ref global_search_receive_extents_callback processes the messages sent by \ref init_global_search.<br> The behavior of this routine depends on whether the process has the role of source or target:
 *       <ol>
 *          <li> source: the receive for the data sent by \ref global_search_receive_extents_callback (on target process) is set up. Once the message is received the communication layer will call \ref global_search_receive_grid_callback.
 *          <li> target: the process matches the received extents of the source with the local domain data and send the matching cells including their global ids to the source.
 *       </ol>
 *    </li>
 *    <li> The routine \ref global_search_receive_grid_callback receives the target cells that match the extents previously sent by this process. It matches these target cells agains the local data and returns the global ids of the target cells that actually have an overlap with local data.
 *    <li> \ref global_search_receive_results_callback receives the global ids of its local cells that have an overlap with the data of the source process.
 * </ol>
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
 * along with YAC.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdlib.h>
#include <string.h>

#include "search.h"
#include "global_search.h"
#include "domain.h"
#include "communicator.h"
#include "geometry.h"
#include "utils.h"
#include "ensure_array_size.h"

static void generate_tag_string(char * buf, char const * domain_a,
                                char const * domain_b, char const * type,
                                char const * tag_str) {

   strcpy(buf, domain_a);
   strcat(buf, domain_b);
   strcat(buf, type);
   strcat(buf, tag_str);
}

void generate_global_search_tags(struct global_search_tags * tags,
                                 char const * domain_a_name,
                                 char const * domain_b_name,
                                 struct communicator * comm) {

   char const * str_global_search_extents_header   = "global search extents header";
   char const * str_global_search_extents          = "global search extents";
   char const * str_global_search_grid_data_header = "global search grid data header";
   char const * str_global_search_grid_data        = "global search grid data";
   char const * str_global_search_results_header   = "global search results header";
   char const * str_global_search_results          = "global search results";


   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_global_search_grid_data_header);

   char const * str_global_search = "global search";

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(domain_a_name) + strlen(domain_b_name) +
                      strlen(str_global_search) + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   if (hash(domain_a_name) > hash(domain_b_name)) {

      char const * swap;
      swap = domain_a_name;
      domain_a_name = domain_b_name;
      domain_b_name = swap;
   }

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_extents_header);
   tags->global_search_extents_header = get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_extents);
   tags->global_search_extents = get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_grid_data_header);
   tags->global_search_grid_data_header = get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_grid_data);
   tags->global_search_grid_data = get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_results_header);
   tags->global_search_results_header = get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_results);
   tags->global_search_results = get_unique_comm_tag(comm, str_buf);

   free(str_buf);
}

void global_search_receive_results_callback(struct communicator * comm,
                                            struct comm_message msg, void * user_data) {

   struct global_search * search;

   search = user_data;

   unsigned num_matching_cells;

   num_matching_cells = *((unsigned *)(msg.buffer));

   int * matching_global_cell_ids;

   matching_global_cell_ids = malloc(num_matching_cells * sizeof(*matching_global_cell_ids));

   unsigned num_subdomains, i, offset;

   num_subdomains = get_num_subdomains(search->local_domain);

   unsigned * matching_local_cell_ids;
   unsigned * num_matching_cells_per_subdomain;

   matching_local_cell_ids = malloc(num_matching_cells * sizeof(*matching_local_cell_ids));
   num_matching_cells_per_subdomain = malloc(num_subdomains * sizeof(*num_matching_cells_per_subdomain));

   // receive results
   comm_recv(matching_global_cell_ids, &num_matching_cells, COMM_INT, msg.src_rank,
             search->tags.global_search_results, comm);

   // the input data to match_global_ids needs to sorted
   quicksort_index (matching_global_cell_ids, num_matching_cells, NULL);

   // convert global to local cell ids
   for (i = 0, offset = 0; i < num_subdomains; ++i) {

      match_global_ids(search->local_domain, i, CELL, matching_global_cell_ids,
                       num_matching_cells, NULL, NULL, num_matching_cells_per_subdomain+i,
                       matching_local_cell_ids + offset, 0);
      offset += num_matching_cells_per_subdomain[i];
   }

   // store results
   set_dependencies(search->matching_local_cell_ids+msg.src_rank, num_subdomains,
                    num_matching_cells_per_subdomain, matching_local_cell_ids);
   free(matching_global_cell_ids);
}

static int compare_int(const void * a, const void * b) {

  return ((*(int*)a) > (*(int*)b)) - (*((int*)a) < (*(int*)b));
}

void global_search_receive_grid_callback(struct communicator * comm,
                                         struct comm_message msg, void * user_data) {

   struct global_search * search;

   search = user_data;

   unsigned num_matching_cells;
   
   num_matching_cells = ((unsigned *)(msg.buffer))[0];

   // if there is grid data
   if (num_matching_cells > 0) {

      unsigned recv_buffer_dble_size;
      unsigned recv_buffer_int_size;

      recv_buffer_dble_size = ((unsigned *)(msg.buffer))[1];
      recv_buffer_int_size = ((unsigned *)(msg.buffer))[2];

      double * recv_buffer_dble;
      int * recv_buffer_int;

      recv_buffer_dble = malloc(recv_buffer_dble_size * sizeof(*recv_buffer_dble));
      recv_buffer_int = malloc(recv_buffer_int_size * sizeof(*recv_buffer_int));

      // receive grid data
      comm_recv(recv_buffer_dble, &recv_buffer_dble_size, COMM_DBLE, msg.src_rank,
                search->tags.global_search_grid_data, comm);
      comm_recv(recv_buffer_int, &recv_buffer_int_size, COMM_INT, msg.src_rank,
                search->tags.global_search_grid_data, comm);

      // generate a domain containing the grid data of the other process
      unpack_domain(search->remote_domains+msg.src_rank, NULL, NULL, recv_buffer_dble,
                    &recv_buffer_dble_size, recv_buffer_int, &recv_buffer_int_size);
      search->remote_domain_is_initialised[msg.src_rank] = 1 == 1;

      free(recv_buffer_dble);
      free(recv_buffer_int);

      unsigned num_subdomains, num_remote_subdomains;

      num_subdomains = get_num_subdomains(search->local_domain);
      num_remote_subdomains = get_num_subdomains(search->remote_domains+msg.src_rank);

      search->cell_search_results[msg.src_rank] = malloc(num_subdomains * sizeof(**(search->cell_search_results)));

      struct dep_list * temp_cell_search_results;

      temp_cell_search_results = malloc(num_remote_subdomains * sizeof(*temp_cell_search_results));

      int * matching_remote_global_ids;
      unsigned matching_remote_global_ids_array_size;
      unsigned num_matching_remote_global_ids;

      matching_remote_global_ids = NULL;
      matching_remote_global_ids_array_size = 0;
      num_matching_remote_global_ids = 0;

      unsigned i, j, k, l;

      int * global_tgt_ids = NULL;
      unsigned global_tgt_ids_array_size = 0;
      unsigned num_global_tgt_ids = 0;

      struct source_search_results * search_results;
      unsigned num_remote_grid_cells = 0;

      // count number of remote grid cells
      for (i = 0; i < num_subdomains; ++i)
         for (j = 0; j < num_remote_subdomains; ++j)
            num_remote_grid_cells +=
               get_num_grid_cells(
                  *get_subdomain_grid(search->remote_domains[msg.src_rank], j));

      search_results = malloc(num_remote_grid_cells * sizeof(*search_results));

      {
         unsigned offset = 0;

         // get all global tgt ids
         for (i = 0; i < num_subdomains; ++i)
            for (j = 0; j < num_remote_subdomains; ++j) {

               unsigned curr_num_global_ids = get_num_grid_cells(
                  *get_subdomain_grid(search->remote_domains[msg.src_rank], j));
               int const * curr_global_ids = get_global_ids(search->remote_domains+msg.src_rank,j, CELL);

               for (k = 0; k < curr_num_global_ids; ++k) {
                  search_results[k + offset].global_id = curr_global_ids[k];
                  search_results[k + offset].tgt_rank = msg.src_rank;
                  search_results[k + offset].tgt_domain = search->remote_domains +
                                                          msg.src_rank;
                  search_results[k + offset].local_cell_id = k;
                  search_results[k + offset].overlapping_src_cells =
                     calloc(num_subdomains,
                            sizeof(*(search_results[k + offset].overlapping_src_cells)));
                  search_results[k + offset].num_overlapping_src_cells_per_subdomain =
                     calloc(num_subdomains,
                            sizeof(*(search_results[k + offset].num_overlapping_src_cells_per_subdomain)));
               }

               offset += curr_num_global_ids;
            }
      }

      // do search
      for (i = 0; i < num_subdomains; ++i) {

         // search the remote points on the local process
         for (j = 0; j < num_remote_subdomains; ++j)
            do_cell_search(*get_subdomain_grid(search->remote_domains[msg.src_rank], j),
                           search->search_ids[i], temp_cell_search_results+j);

         {
            unsigned offset = 0;

            for (j = 0; j < num_remote_subdomains; ++j) {

               unsigned curr_num_cells = get_num_grid_cells(
                  *get_subdomain_grid(search->remote_domains[msg.src_rank], j));

               for (k = 0; k < curr_num_cells; ++k) {

                  if (temp_cell_search_results[j].num_deps_per_element[k] != 0 &&
                      search_results[offset + k].num_overlapping_src_cells_per_subdomain[i] == 0) {

                     search_results[offset + k].overlapping_src_cells[i] =
                        malloc(temp_cell_search_results[j].num_deps_per_element[k] *
                           sizeof(*(search_results[offset + k].overlapping_src_cells[i])));

                     const unsigned * matching_cell_ids =
                        get_dependencies_of_element(temp_cell_search_results[j], k);
                     unsigned num_matching_cells = 0;

                     for (l = 0; l < temp_cell_search_results[j].num_deps_per_element[k]; ++l)
                        if (!is_halo_value(search->local_domain, i, CELL, matching_cell_ids[l], NULL))
                           search_results[offset + k].overlapping_src_cells[i][num_matching_cells++] =
                              matching_cell_ids[l];

                     if (num_matching_cells == 0) {
                        free(search_results[offset + k].overlapping_src_cells[i]);
                        search_results[offset + k].overlapping_src_cells[i] = NULL;
                     }
                     search_results[offset + k].num_overlapping_src_cells_per_subdomain[i] =
                        num_matching_cells;
                  }
               }

               offset += get_num_grid_cells(
                  *get_subdomain_grid(search->remote_domains[msg.src_rank], j));
            }
         }

         unsigned * cell_search_results_dependencies = NULL;
         unsigned num_cell_search_results_dependencies = 0;

         unsigned * num_deps_per_tgt_cell = NULL;
         unsigned num_matching_tgt_cells = 0;

         for (j = 0; j < num_remote_subdomains; ++j) {

            int const *curr_global_tgt_ids;
            unsigned curr_num_cell_search_results_dependencies = 0;
            unsigned curr_num_matching_tgt_cells = 0;

            curr_global_tgt_ids = get_global_ids(search->remote_domains+msg.src_rank,
                                                 j, CELL);

            // count the number of target cells that have an overlap with the local domain
            // and the total number of dependencies
            for (k = 0; k < temp_cell_search_results[j].num_elements; ++k)
               if (temp_cell_search_results[j].num_deps_per_element[k] > 0) {

                  curr_num_cell_search_results_dependencies +=
                     temp_cell_search_results[j].num_deps_per_element[k];
                  curr_num_matching_tgt_cells++;
               }

            cell_search_results_dependencies = realloc(cell_search_results_dependencies,
                                                       (num_cell_search_results_dependencies +
                                                        curr_num_cell_search_results_dependencies)*
                                                       sizeof(*cell_search_results_dependencies));
            num_deps_per_tgt_cell = realloc(num_deps_per_tgt_cell,
                                            (num_matching_tgt_cells + curr_num_matching_tgt_cells) *
                                            sizeof(*num_deps_per_tgt_cell));

            for (k = num_matching_tgt_cells;
                 k < num_matching_tgt_cells + curr_num_matching_tgt_cells;
                 ++k)
               num_deps_per_tgt_cell[k] = 0;

            // for all target cells in the current subdomain
            for (k = 0; k < temp_cell_search_results[j].num_elements; ++k) {

               // if the target cell has an overlap
               if (temp_cell_search_results[j].num_deps_per_element[k] > 0) {

                  const unsigned * matching_cell_ids;

                  matching_cell_ids =
                     get_dependencies_of_element(temp_cell_search_results[j], k);

                  // store respective local source cell ids
                  for (l = 0; l < temp_cell_search_results[j].num_deps_per_element[k]; ++l)
                     if (!is_halo_value(search->local_domain, i, CELL, matching_cell_ids[l], NULL)) {
                        cell_search_results_dependencies[num_cell_search_results_dependencies++] =
                           matching_cell_ids[l];
                        num_deps_per_tgt_cell[num_matching_tgt_cells]++;
                  }

                  if (num_deps_per_tgt_cell[num_matching_tgt_cells] > 0) {
                     num_matching_tgt_cells++;

                     // get respective global tgt ids -> global_tgt_ids
                     ENSURE_ARRAY_SIZE(global_tgt_ids, global_tgt_ids_array_size,
                                       num_global_tgt_ids + 1);
                     global_tgt_ids[num_global_tgt_ids++] = curr_global_tgt_ids[k];
                  }
               }
            }
         }

         cell_search_results_dependencies = realloc(cell_search_results_dependencies,
                                                    num_cell_search_results_dependencies *
                                                    sizeof(*cell_search_results_dependencies));
         num_deps_per_tgt_cell = realloc(num_deps_per_tgt_cell, num_matching_tgt_cells *
                                         sizeof(*num_deps_per_tgt_cell));

         // generate dependency list cell_search_results
         set_dependencies(search->cell_search_results[msg.src_rank]+i,
                          num_matching_tgt_cells, num_deps_per_tgt_cell,
                          cell_search_results_dependencies);

         for (j = 0; j < num_remote_subdomains; ++j)
            free_dep_list(temp_cell_search_results + j);
      }

      // sort by global target ids
      qsort(search_results, num_remote_grid_cells,
            sizeof(*search_results), compare_int);

      // extract cells for which no source cells were found
      {
         unsigned new_num_remote_grid_cells = 0;

         // find remaining valid entries and remove double entries
         for (i = 0; i < num_remote_grid_cells; ++i) {

            if ((i != 0) && (search_results[i].global_id == search_results[i-1].global_id)) {

               for (j = 0; j < num_subdomains; ++j)
                  free(search_results[i].overlapping_src_cells[j]);
               free(search_results[i].overlapping_src_cells);
               free(search_results[i].num_overlapping_src_cells_per_subdomain);
               continue;
            }

            for (j = 0; j < num_subdomains; ++j)
               if (search_results[i].num_overlapping_src_cells_per_subdomain[j] != 0)
                  break;

            if (j != num_subdomains) {

               if (new_num_remote_grid_cells != i)
                  search_results[new_num_remote_grid_cells] = search_results[i];

               ++new_num_remote_grid_cells;

            } else {

               free(search_results[i].overlapping_src_cells);
               free(search_results[i].num_overlapping_src_cells_per_subdomain);
            }
         }

         search->search_results = realloc(search->search_results,
                                          (search->num_search_results +
                                           new_num_remote_grid_cells) *
                                          sizeof(*(search->search_results)));

         memcpy(search->search_results + search->num_search_results,
                search_results, new_num_remote_grid_cells *
                sizeof(*search_results));

         free(search_results);
         search->num_search_results += new_num_remote_grid_cells;

         if (new_num_remote_grid_cells > 0) {

            search->overlapping_tgt_ranks = realloc(search->overlapping_tgt_ranks,
                                                    (search->num_overlapping_tgt_processes + 1) *
                                                    sizeof(*(search->overlapping_tgt_ranks)));

            search->overlapping_tgt_ranks[search->num_overlapping_tgt_processes++] = msg.src_rank;
         }
      }

      global_tgt_ids = realloc(global_tgt_ids, num_global_tgt_ids * sizeof(*global_tgt_ids));

      search->global_tgt_ids[msg.src_rank] = malloc(num_subdomains * sizeof(**(search->global_tgt_ids)));

      // set pointers of search->global_tgt_ids[msg.src_rank] into global_tgt_ids
      search->global_tgt_ids[msg.src_rank][0] = global_tgt_ids;
      for (i = 1; i < num_subdomains; ++i) {
         search->global_tgt_ids[msg.src_rank][i] =
            search->global_tgt_ids[msg.src_rank][i-1] +
            search->cell_search_results[msg.src_rank][i-1].num_elements;
      }

      // send global_tgt_ids to target
      comm_bsend(global_tgt_ids, num_global_tgt_ids, COMM_INT,
                 msg.src_rank, search->tags.global_search_results, comm);

      // send header
      comm_bsend(&num_global_tgt_ids, 1, COMM_UINT, msg.src_rank,
                 search->tags.global_search_results_header, comm);

      free(temp_cell_search_results);
   }
}

void get_matching_local_data(struct global_search * search,
                             struct bounding_circle * extents, unsigned num_extents,
                             double ** buffer_dble, unsigned * buffer_dble_size,
                             int ** buffer_int, unsigned * buffer_int_size,
                             unsigned * num_matching_cells) {

   unsigned i, j;

   *buffer_dble = NULL;
   *buffer_int = NULL;
   *buffer_dble_size = 0;
   *buffer_int_size = 0;

   int * global_ids;
   unsigned global_ids_offset;
   unsigned global_ids_array_size;

   global_ids = NULL;
   global_ids_offset = 0;
   global_ids_array_size = 0;

   for (i = 0; i < num_extents; ++i) {

      for (j = 0; j < search->local_domain->num_subdomains; ++j)
         if (extents_overlap(search->local_extents+j, extents+i)) break;

      if (j != search->local_domain->num_subdomains) {

         unsigned curr_num_matching_cells;

         get_matching_domain_cells(*(search->local_domain), extents[i],
                                   NULL, NULL, &global_ids, &global_ids_array_size,
                                   &curr_num_matching_cells, global_ids_offset);

         global_ids_offset += curr_num_matching_cells;
      }
   }

   *num_matching_cells = global_ids_offset;

   if (global_ids_offset > 1) {

      // sort the found global ids
      quicksort_index(global_ids, *num_matching_cells, NULL);

      // remove double entries
      for (i = 0, j = 0; i < *num_matching_cells; ++i)
         if ((global_ids[i] != global_ids[j]) && (i != j))
            global_ids[++j] = global_ids[i];

      *num_matching_cells = j + 1;
   }

   pack_domain(search->local_domain, global_ids, *num_matching_cells, buffer_dble,
               buffer_dble_size, buffer_int, buffer_int_size);

   free(global_ids);
}

void pack_extents(double * buf, struct bounding_circle * extents,
                  unsigned num_extents) {

   unsigned i;

   for (i = 0; i < num_extents; ++i) {

      buf[0] = extents[i].base_point[0];
      buf[1] = extents[i].base_point[1];
      buf[2] = extents[i].base_vector[0];
      buf[3] = extents[i].base_vector[1];
      buf[4] = extents[i].base_vector[2];
      buf[5] = extents[i].inc_angle;
      buf += 6;
   }
}

void unpack_extents(double * buf, struct bounding_circle * extents,
                    unsigned num_extents) {

   unsigned i;

   for (i = 0; i < num_extents; ++i) {

      extents[i].base_point[0]  = buf[i*6+0];
      extents[i].base_point[1]  = buf[i*6+1];
      extents[i].base_vector[0] = buf[i*6+2];
      extents[i].base_vector[1] = buf[i*6+3];
      extents[i].base_vector[2] = buf[i*6+4];
      extents[i].inc_angle      = buf[i*6+5];
   }
}

void global_search_receive_extents_callback(struct communicator * comm,
                                            struct comm_message msg, void * user_data) {

   struct global_search * search;

   search = user_data;

   unsigned remote_domain_name_hash, num_remote_extents;

   remote_domain_name_hash = ((unsigned *)(msg.buffer))[0];
   num_remote_extents = ((unsigned *)(msg.buffer))[1];

   if (search->local_domain_name_hash != remote_domain_name_hash) {

      search->other_domain_ranks[search->num_other_domain_processes++] = msg.src_rank;

      if (search->local_domain_is_source) {

         // set up receive for header of cell data matching local extents
         // from the source
         comm_recv_callback(3, COMM_UINT, msg.src_rank,
                            search->tags.global_search_grid_data_header, comm,
                            search, global_search_receive_grid_callback, NULL);
      }

      if (search->local_domain_is_target) {

         double * buffer;
         unsigned buffer_size;

         buffer_size = 6 * num_remote_extents;
         buffer = malloc(buffer_size * sizeof(*buffer));

         comm_recv(buffer, &buffer_size, COMM_DBLE, msg.src_rank,
                   search->tags.global_search_extents, comm);

         struct bounding_circle * extents;

         extents = malloc(num_remote_extents * sizeof(*extents));

         // unpack extents received from source
         unpack_extents(buffer, extents, num_remote_extents);

         free(buffer);

         double * send_buffer_dble;
         int * send_buffer_int;
         unsigned send_buffer_dble_size, send_buffer_int_size;
         unsigned num_matching_cells;

         send_buffer_dble = NULL, send_buffer_int = NULL;
         send_buffer_dble_size = 0, send_buffer_int_size = 0;

         // match local data with received extents
         get_matching_local_data(search, extents, num_remote_extents,
                                 &send_buffer_dble, &send_buffer_dble_size,
                                 &send_buffer_int, &send_buffer_int_size,
                                 &num_matching_cells);

         free(extents);

         unsigned cell_data_header[3];

         cell_data_header[0] = num_matching_cells;
         cell_data_header[1] = send_buffer_dble_size;
         cell_data_header[2] = send_buffer_int_size;

         // send matching cell data to source process
         if (num_matching_cells > 0) {
            comm_bsend(send_buffer_dble, send_buffer_dble_size, COMM_DBLE,
                       msg.src_rank, search->tags.global_search_grid_data, comm);
            comm_bsend(send_buffer_int, send_buffer_int_size, COMM_INT,
                       msg.src_rank, search->tags.global_search_grid_data, comm);

            // set up receive for results of the detailed search on the source
            comm_recv_callback(1, COMM_UINT, msg.src_rank,
                               search->tags.global_search_results_header, comm,
                               search, global_search_receive_results_callback,
                               NULL);
         }
         comm_bsend(cell_data_header, 3, COMM_UINT, msg.src_rank,
                    search->tags.global_search_grid_data_header, comm);

         free(send_buffer_dble);
         free(send_buffer_int);
      }
   } else if (search->local_domain_is_source) {

      search->same_domain_ranks[search->num_same_domain_processes++] = msg.src_rank;

      double * buffer;
      unsigned buffer_size;

      buffer_size = 6 * num_remote_extents;
      buffer = malloc(buffer_size * sizeof(*buffer));

      comm_recv(buffer, &buffer_size, COMM_DBLE, msg.src_rank,
                search->tags.global_search_extents, comm);

      free(buffer);
   }
}

void init_global_search(struct global_search * search,
                        struct domain * local_domain, char * remote_domain_name,
                        struct communicator * comm,
                        unsigned local_domain_is_source,
                        unsigned local_domain_is_target) {

   unsigned comm_size, comm_rank;

   comm_size = get_comm_size(*comm);
   comm_rank = get_comm_rank(*comm);

   // generate tags
   generate_global_search_tags(&(search->tags), local_domain->name, remote_domain_name,
                               comm);

   search->local_domain = local_domain;
   search->remote_domains = NULL;
   search->remote_domain_is_initialised = NULL;
   search->local_domain_is_source = local_domain_is_source;
   search->local_domain_is_target = local_domain_is_target;
   search->local_domain_name_hash = hash(local_domain->name);
   search->num_local_extents = 0;
   search->comm = comm;
   search->matching_local_cell_ids = NULL;
   search->search_ids = NULL;
   search->cell_search_results = NULL;
   search->num_same_domain_processes = 1;
   search->num_other_domain_processes = 0;
   search->same_domain_ranks = malloc(comm_size * sizeof(*(search->same_domain_ranks)));
   search->other_domain_ranks = malloc(comm_size * sizeof(*(search->other_domain_ranks)));
   search->overlapping_tgt_ranks = NULL;
   search->num_overlapping_tgt_processes = 0;
   search->search_results = NULL;
   search->num_search_results = 0;

   unsigned remote_domain_name_length;

   remote_domain_name_length = strlen(remote_domain_name);
   search->remote_domain_name = malloc((1 + remote_domain_name_length) *
                                       sizeof(*(search->remote_domain_name)));
   strcpy(search->remote_domain_name, remote_domain_name);

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(local_domain);

   struct bounding_circle * extents;
   extents = malloc(num_subdomains * sizeof(*extents));
   get_subdomain_extents(*local_domain, extents);
   search->local_extents = extents;
   search->num_local_extents = num_subdomains;

   unsigned i;

   if (local_domain_is_source) {

      double * send_buffer;

      send_buffer = malloc(num_subdomains * 6 * sizeof(*send_buffer));

      pack_extents(send_buffer, extents, num_subdomains);

      // send extents
      for (i = 0; i < comm_size; ++i) {
         if (i != comm_rank) {
            comm_bsend(send_buffer, 6 * num_subdomains, COMM_DBLE, i,
                       search->tags.global_search_extents, comm);
         }
      }

      free(send_buffer);

      search->search_ids = malloc(num_subdomains * sizeof(*(search->search_ids)));
      search->global_tgt_ids = calloc(comm_size, sizeof(*(search->global_tgt_ids)));
      search->cell_search_results = calloc(comm_size, sizeof(*(search->cell_search_results)));

      for (i = 0; i < num_subdomains; ++i)
         search->search_ids[i] = search_init(local_domain->subdomains[i]->grid);

      search->remote_domains = malloc(comm_size * sizeof(*(search->remote_domains)));
      search->remote_domain_is_initialised = calloc(comm_size, sizeof(*(search->remote_domain_is_initialised)));
   }

   unsigned extents_header[2];

   extents_header[0] = search->local_domain_name_hash;
   extents_header[1] = num_subdomains;

   // send extents
   for (i = 0; i < comm_size; ++i) {
      if (i != comm_rank) {

         comm_bsend(extents_header, 2, COMM_UINT, i,
                    search->tags.global_search_extents_header, comm);
      }
   }

   if (local_domain_is_target) {

      if (get_global_ids(local_domain, 0, CELL) == NULL)
         abort_message("ERROR: global cell ids are not defined for the local domain",
                       __FILE__, __LINE__);

      search->matching_local_cell_ids = malloc(comm_size * sizeof(*(search->matching_local_cell_ids)));
      for (i = 0; i < comm_size; ++i)
         init_dep_list(search->matching_local_cell_ids+i);
   }

   // set up receive callback for extents
   for (i = 0; i < comm_size; ++i)
      if (i != comm_rank)
         comm_recv_callback(2, COMM_UINT, i, search->tags.global_search_extents_header,
                            comm, search, global_search_receive_extents_callback, NULL);
}

void enddef_global_search(struct global_search * search) {

   // wait until all requests are handled
   comm_wait(search->comm, search->tags.global_search_extents_header);
   comm_wait(search->comm, search->tags.global_search_extents);
   comm_wait(search->comm, search->tags.global_search_grid_data_header);
   comm_wait(search->comm, search->tags.global_search_grid_data);
   comm_wait(search->comm, search->tags.global_search_results_header);
   comm_wait(search->comm, search->tags.global_search_results);

   // sort the search results by global tgt_ids
   qsort(search->search_results, search->num_search_results,
         sizeof(*(search->search_results)), compare_int);
   // sort ranks of all processes that have an overlap with the local rank
   qsort(search->overlapping_tgt_ranks, search->num_overlapping_tgt_processes,
         sizeof(*(search->overlapping_tgt_ranks)), compare_int);
}

unsigned get_search_id(struct global_search const search,
                       unsigned subdomain_idx) {

   if (!search.local_domain_is_source)
      abort_message ( "ERROR: local domain is not registered as a souce.", __FILE__, __LINE__ );

   if (subdomain_idx >= search.local_domain->num_subdomains)
      abort_message ( "ERROR: subdomain index out of range.", __FILE__, __LINE__ );

   return search.search_ids[subdomain_idx];
}

int source_process_has_overlap_with(struct global_search search,
                                    int rank) {

   if (!search.local_domain_is_source)
      abort_message ( "ERROR: local domain is not registered as a souce.", __FILE__, __LINE__ );

   unsigned i;

   for (i = 0; i < search.num_overlapping_tgt_processes; ++i)
      if (search.overlapping_tgt_ranks[i] == rank)
         break;

   return (i != search.num_overlapping_tgt_processes);
   unsigned num_subdomains;
}

int target_process_has_overlap_with(struct global_search search,
                                    int rank) {

   if (!search.local_domain_is_target)
      abort_message ( "ERROR: local domain is not registered as a target.", __FILE__, __LINE__ );

   return (0 < get_total_num_dependencies(search.matching_local_cell_ids[rank]));
}

struct dep_list * get_search_results(struct global_search const search,
                                     unsigned subdomain_idx,
                                     unsigned rank) {

   if (!search.local_domain_is_source)
      abort_message ( "ERROR: local domain is not registered as a source.", __FILE__, __LINE__ );

   if (subdomain_idx >= search.local_domain->num_subdomains)
      abort_message ( "ERROR: subdomain index out of range.", __FILE__, __LINE__ );

   if (rank >= get_comm_size(*(search.comm)))
      abort_message ( "ERROR: rank does not fit.", __FILE__, __LINE__ );

   return search.cell_search_results[rank] + subdomain_idx;
}

int const * get_matching_global_tgt_ids(struct global_search const search,
                                        unsigned subdomain_idx,
                                        unsigned rank) {

   if (!search.local_domain_is_source)
      abort_message ( "ERROR: local domain is not registered as a source.", __FILE__, __LINE__ );

   if (subdomain_idx >= search.local_domain->num_subdomains)
      abort_message ( "ERROR: subdomain index out of range.", __FILE__, __LINE__ );

   if (rank >= get_comm_size(*(search.comm)))
      abort_message ( "ERROR: rank does not fit.", __FILE__, __LINE__ );

   if (search.global_tgt_ids[rank] == NULL)
      return NULL;
   else
      return search.global_tgt_ids[rank][subdomain_idx];
}

struct dep_list * get_matching_local_cell_ids(struct global_search const search,
                                                    unsigned rank) {

   if (!search.local_domain_is_target)
      abort_message ( "ERROR: local domain is not registered as a target.", __FILE__, __LINE__ );

   if (rank >= get_comm_size(*(search.comm))) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   return search.matching_local_cell_ids + rank;
}

struct source_search_results const * get_search_results_for_tgt_cell (
   struct global_search search, int global_cell_id) {

   for (unsigned i = 0; i < search.num_search_results; ++i)
      if (search.search_results[i].global_id == global_cell_id)
         return search.search_results+i;

   return NULL;
}

struct communicator * get_communicator(struct global_search search) {

   return search.comm;
}

unsigned get_lowest_same_domain_rank(struct global_search search) {

   unsigned i, lowest;

   lowest = search.same_domain_ranks[0];
   for (i = 1; i < search.num_same_domain_processes; ++i)
      if (lowest > search.same_domain_ranks[i])
         lowest = search.same_domain_ranks[i];

   return lowest;
}

unsigned get_lowest_other_domain_rank(struct global_search search) {

   unsigned i, lowest;

   lowest = search.other_domain_ranks[0];
   for (i = 1; i < search.num_other_domain_processes; ++i)
      if (lowest > search.other_domain_ranks[i])
         lowest = search.other_domain_ranks[i];

   return lowest;
}

char const * get_local_domain_name(struct global_search search) {

   return search.local_domain->name;
}

struct domain * get_local_domain(struct global_search search) {

   return search.local_domain;
}

char const * get_remote_domain_name(struct global_search search) {

   return search.remote_domain_name;
}

struct domain * get_remote_domain(struct global_search search,
                                  unsigned remote_domain_rank) {

   if (!search.remote_domain_is_initialised[remote_domain_rank])
      return NULL;

   return search.remote_domains+remote_domain_rank;
}

void free_global_search(struct global_search * search) {

   unsigned comm_size;
   unsigned num_subdomains;

   comm_size = get_comm_size(*(search->comm));
   num_subdomains = get_num_subdomains(search->local_domain);

   unsigned i, j;

   free(search->local_extents);
   free(search->remote_domain_name);

   if (search->local_domain_is_target) {

      for (i = 0; i < comm_size; ++i)
         free_dep_list(search->matching_local_cell_ids+i);
      free(search->matching_local_cell_ids);
   }

   if (search->local_domain_is_source) {

      for (i = 0; i < num_subdomains; ++i)
         free_search(search->search_ids[i]);
      free(search->search_ids);

      for (i = 0; i < comm_size; ++i)
         if (search->global_tgt_ids[i] != NULL) {
            free(search->global_tgt_ids[i][0]);
            free(search->global_tgt_ids[i]);
         }
      free(search->global_tgt_ids);

      for (i = 0; i < comm_size; ++i) {

         if (search->cell_search_results[i] != NULL) {

            for (j = 0; j < num_subdomains; ++j)
               free_dep_list(search->cell_search_results[i]+j);
            free(search->cell_search_results[i]);
         }
      }
      free(search->cell_search_results);

      for (i = 0; i < comm_size; ++i)
         if (search->remote_domain_is_initialised[i])
            free_domain(search->remote_domains+i);
      free(search->remote_domains);
      free(search->remote_domain_is_initialised);
   }

   free(search->overlapping_tgt_ranks);

   for (i = 0; i < search->num_search_results; ++i) {

      for (j = 0; j < num_subdomains; ++j)
         free(search->search_results[i].overlapping_src_cells[j]);
      free(search->search_results[i].overlapping_src_cells);
      free(search->search_results[i].num_overlapping_src_cells_per_subdomain);
   }
   free(search->search_results);

   free(search->same_domain_ranks);
   free(search->other_domain_ranks);
}
