#include <stdlib.h>
#include <string.h>

#include "search.h"
#include "global_search.h"
#include "domain.h"
#include "communicator.h"
#include "geometry.h"
#include "utils.h"

/** \file
   \msc
      Source,Target;
      |||;
      Source rbox Source [label="init_global_search", URL="\ref init_global_search", ID="1"],
      Target rbox Target [label="init_global_search", URL="\ref init_global_search", ID="1"];
      #Source->Target [label="extents header", arcskip="2", ID="1.1"],
      #Source<-Target [label="extents header", arcskip="2", ID="1.1"];
      #Source<-Target [label="domain extents", arcskip="2", ID="1.2"];
      Source->Target [label="extents header", ID="1.1"];
      Source<-Target [label="extents header", ID="1.1"];
      Source<-Target [label="domain extents", ID="1.2"];
      #|||;
      Target rbox Target [label="global_search_receive_extents_callback", URL="\ref global_search_receive_extents_callback", ID="2.1"];
      Source rbox Source [label="global_search_receive_extents_callback", URL="\ref global_search_receive_extents_callback", ID="2.2"];
      #Source->Target [label="matching cells", arcskip="1"];
      Source->Target [label="matching cells"];
      #|||;
      Target rbox Target [label="global_search_receive_grid_callback", URL="\ref global_search_receive_grid_callback", ID="3"];
   \endmsc

   <ol>
      <li>The routine \ref init_global_search computes the extents of the local domain and sends them to all other processes.<br>Messages being send by this routine are:
         <ol>
            <li>"extents header": the hash value of the name of the local domain and the number of its extents
            <li>"domain extents": the actual extents of the local domain (this message is only sent by target processes)
         </ol>
      </li>
      <li>The routine \ref global_search_receive_extents_callback processes the messages sent by \ref init_global_search.<br> The behavior of this routine depends on whether the process has the role of source or target:
         <ol>
            <li> target: the receive for the data sent by \ref global_search_receive_extents_callback (on source process) is set up. Once the message is received the communication layer will call \ref global_search_receive_grid_callback.
            <li> source: the process matches the received extents of the target with the local domain data and send the matching cells including their global ids to the target.
         </ol>
      </li>
      <li> The routine \ref global_search_receive_grid_callback receives the source cells that match the extents previously sent by this process. It matches these source cells agains the local data and returns the global ids of the source cells that actually have an overlap with local data.
   </ol>
 */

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
   tags->global_search_extents_header = get_unique_comm_tag(*comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_extents);
   tags->global_search_extents = get_unique_comm_tag(*comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_grid_data_header);
   tags->global_search_grid_data_header = get_unique_comm_tag(*comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_grid_data);
   tags->global_search_grid_data = get_unique_comm_tag(*comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_results_header);
   tags->global_search_results_header = get_unique_comm_tag(*comm, str_buf);

   generate_tag_string(str_buf, domain_a_name, domain_b_name,
                       str_global_search, str_global_search_results);
   tags->global_search_results = get_unique_comm_tag(*comm, str_buf);

   free(str_buf);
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

      unsigned i, j, k, l, offset;

      // do search
      for (i = 0; i < num_subdomains; ++i) {

         unsigned total_num_dependencies;

         total_num_dependencies = 0;

         for (j = 0; j < num_remote_subdomains; ++j) {

            do_cell_search(*get_subdomain_grid(search->remote_domains[msg.src_rank], j),
                           search->search_ids[i],
                           temp_cell_search_results + i);

            total_num_dependencies += get_total_num_dependencies(temp_cell_search_results[i]);
         }

         unsigned num_src_cells;
         unsigned num_tgt_cells;
         unsigned * num_deps_per_tgt_cell;
         unsigned * tgt_to_src_deps;

         num_src_cells = temp_cell_search_results->num_elements;
         num_tgt_cells = get_num_grid_cells(*get_subdomain_grid(*(search->local_domain), i));
         num_deps_per_tgt_cell = calloc(num_tgt_cells, sizeof(*num_deps_per_tgt_cell));
         tgt_to_src_deps = malloc(total_num_dependencies * sizeof(*tgt_to_src_deps));

         for (j = 0; j < num_src_cells; ++j) {

            for (k = 0; k < num_remote_subdomains; ++k) {

               unsigned num_deps_of_cell;
               unsigned const * src_cell_deps;

               num_deps_of_cell = temp_cell_search_results[k].num_deps_per_element[j];
               src_cell_deps = get_dependencies_of_element(*(struct const_dep_list*)(temp_cell_search_results+k), j);

               for (l = 0; l < num_deps_of_cell; ++l)
                  ++num_deps_per_tgt_cell[src_cell_deps[l]];
            }
         }

         unsigned * prescan;

         prescan = malloc(num_tgt_cells * sizeof(*prescan));

         for (j = 1, prescan[0] = 0; j < num_tgt_cells; ++j)
            prescan[j] = prescan[j-1] + num_deps_per_tgt_cell[j-1];
         
         offset = 0;

         for (j = 0; j < num_src_cells; ++j) {

            for (k = 0; k < num_remote_subdomains; ++k) {

               unsigned num_deps_of_cell;
               unsigned const * src_cell_deps;

               num_deps_of_cell = temp_cell_search_results[k].num_deps_per_element[j];
               src_cell_deps = get_dependencies_of_element(*(struct const_dep_list*)(temp_cell_search_results+k), j);

               int const * global_ids;

               global_ids = get_global_ids(search->remote_domains+msg.src_rank,
                                           k, CELL);

               for (l = 0; l < num_deps_of_cell; ++l) {

                  tgt_to_src_deps[prescan[src_cell_deps[l]]++] = global_ids[j];
               }
            }
         }

         set_dependencies(search->cell_search_results[msg.src_rank]+i, num_tgt_cells,
                          num_deps_per_tgt_cell, tgt_to_src_deps);

         free(prescan);

         for (i = 0; i < num_remote_subdomains; ++i)
            free_dep_list(temp_cell_search_results + i);
      }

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

      if (search->local_domain_is_target) {

         // set up receive for header of cell data matching local extents
         // from the target
         comm_recv_callback(3, COMM_UINT, msg.src_rank,
                            search->tags.global_search_grid_data_header, comm,
                            search, global_search_receive_grid_callback, NULL);
      }

      if (search->local_domain_is_source) {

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

            free(send_buffer_dble);
            free(send_buffer_int);
         }
         comm_bsend(cell_data_header, 3, COMM_UINT, msg.src_rank,
                    search->tags.global_search_grid_data_header, comm);
      }
   } else {

      search->same_domain_ranks[search->num_same_domain_processes++] = msg.src_rank;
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
   search->search_ids = NULL;
   search->cell_search_results = NULL;
   search->num_same_domain_processes = 1;
   search->num_other_domain_processes = 0;
   search->same_domain_ranks = malloc(comm_size * sizeof(*(search->same_domain_ranks)));
   search->other_domain_ranks = malloc(comm_size * sizeof(*(search->other_domain_ranks)));

   unsigned num_subdomains;

   num_subdomains = get_num_subdomains(local_domain);

   struct bounding_circle * extents;
   extents = malloc(num_subdomains * sizeof(*extents));
   get_subdomain_extents(*local_domain, extents);
   search->local_extents = extents;
   search->num_local_extents = num_subdomains;

   unsigned i;

   if (local_domain_is_target) {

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
}

unsigned get_search_id(struct global_search const search,
                       unsigned subdomain_idx) {

   if (!search.local_domain_is_target)
      abort_message ( "ERROR: local domain is not registered as a target.", __FILE__, __LINE__ );

   if (subdomain_idx >= search.local_domain->num_subdomains)
      abort_message ( "ERROR: subdomain index out of range.", __FILE__, __LINE__ );

   return search.search_ids[subdomain_idx];
}

struct const_dep_list * get_search_results(struct global_search const search,
                                           unsigned subdomain_idx,
                                           unsigned rank) {

   if (!search.local_domain_is_target)
      abort_message ( "ERROR: local domain is not registered as a target.", __FILE__, __LINE__ );

   if (subdomain_idx >= search.local_domain->num_subdomains)
      abort_message ( "ERROR: subdomain index out of range.", __FILE__, __LINE__ );

   if (rank >= get_comm_size(*(search.comm)))
      abort_message ( "ERROR: rank does not fit.", __FILE__, __LINE__ );

   return (struct const_dep_list *)(search.cell_search_results)[rank] + subdomain_idx;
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

void free_global_search(struct global_search * search) {

   unsigned comm_size;
   unsigned num_subdomains;

   comm_size = get_comm_size(*(search->comm));
   num_subdomains = get_num_subdomains(search->local_domain);

   unsigned i, j;

   free(search->local_extents);

   if (search->local_domain_is_target) {

      for (i = 0; i < num_subdomains; ++i)
         free_search(search->search_ids[i]);
      free(search->search_ids);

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

   free(search->same_domain_ranks);
   free(search->other_domain_ranks);
}
