#include <stdlib.h>
#include <string.h>

#include "domain.h"
#include "communicator.h"
#include "utils.h"

struct halo_recv_callback_data {

   struct dep_list * send_data;
   unsigned const * global_ids;
   unsigned data_size;
};

void get_matching_local_points(struct global_mapping mapping,
                               unsigned num_local_points,
                               unsigned * global_ids,
                               unsigned num_global_ids,
                               unsigned * found_local_ids,
                               unsigned * num_found_points,
                               unsigned * buffer_position) {

   unsigned i, j;
   unsigned point_count;

   point_count = 0;

   for (i = 0; i < num_global_ids; ++i) {

      for (j = 0; j < num_local_points; ++j) {

         if (global_ids[i] == mapping.global_ids[j] &&
             !dependency_contains_element(mapping.halo_points, j)) {

            found_local_ids[point_count] = j;
            buffer_position[point_count++] = i;
         }
      }
   }

   *num_found_points = point_count;
}

void get_matching_local_corners(struct subdomain subdomain,
                                unsigned * global_ids,
                                unsigned num_global_ids,
                                unsigned * found_local_ids,
                                unsigned * num_found_points,
                                unsigned * buffer_position) {

   get_matching_local_points(subdomain.corner,
                             get_num_grid_corners(*(subdomain.grid)),
                             global_ids, num_global_ids, found_local_ids,
                             num_found_points, buffer_position);
}

void get_matching_local_cells(struct subdomain subdomain,
                              unsigned * global_ids,
                              unsigned num_global_ids,
                              unsigned * found_local_ids,
                              unsigned * num_found_points,
                              unsigned * buffer_position) {

   get_matching_local_points(subdomain.cell,
                             get_num_grid_cells(*(subdomain.grid)), global_ids,
                             num_global_ids, found_local_ids, num_found_points,
                             buffer_position);
}

void get_matching_local_edges(struct subdomain subdomain,
                              unsigned * global_ids,
                              unsigned num_global_ids,
                              unsigned * found_local_ids,
                              unsigned * num_found_points,
                              unsigned * buffer_position) {

   get_matching_local_points(subdomain.edge, get_num_grid_edges(subdomain.grid),
                             global_ids, num_global_ids, found_local_ids,
                             num_found_points, buffer_position);
}

void data_exchange_recv_callback(struct communicator * comm,
                                 struct comm_message msg, void * user_data) {

   struct domain * domain;

   domain = user_data;

   unsigned src_rank = msg.src_rank;

   unsigned * local_ids;

   local_ids = malloc(msg.count * sizeof(*local_ids));

   unsigned * buffer_position;

   buffer_position = malloc(msg.count * sizeof(*buffer_position));

   unsigned * num_points_per_subdomain;

   num_points_per_subdomain = malloc(domain->num_subdomains *
                                     sizeof(*num_points_per_subdomain));

   unsigned offset = 0;

   unsigned i, num_points, data_size, ack_tag;

   data_size = 0;

   if (msg.tag == domain->tags.halo_corner_exchange_init) {

      for (i = 0; i < domain->num_subdomains; ++i) {

         get_matching_local_corners(*(domain->subdomains[i]),
                                    msg.buffer, msg.count,
                                    local_ids+offset, &num_points,
                                    buffer_position + offset);
         offset += num_points;
         num_points_per_subdomain[i] = num_points;
         data_size += get_num_grid_corners(*(domain->subdomains[i]->grid));
      }

      domain->halo_exchange_data[src_rank].corners.send_buffer_position =
         buffer_position;
      set_dependencies(&(domain->halo_exchange_data[src_rank].corners.send_points_per_subdomain),
                       domain->num_subdomains, num_points_per_subdomain, local_ids);

      ack_tag = domain->tags.halo_corner_exchange_init_ack;

   } else if (msg.tag == domain->tags.halo_cell_exchange_init) {

      for (i = 0; i < domain->num_subdomains; ++i) {

         get_matching_local_cells(*(domain->subdomains[i]),
                                  msg.buffer, msg.count,
                                  local_ids+offset, &num_points,
                                  buffer_position + offset);
         offset += num_points;
         num_points_per_subdomain[i] = num_points;
         data_size += get_num_grid_cells(*(domain->subdomains[i]->grid));
      }

      domain->halo_exchange_data[src_rank].cells.send_buffer_position =
         buffer_position;
      set_dependencies(&(domain->halo_exchange_data[src_rank].cells.send_points_per_subdomain),
                       domain->num_subdomains, num_points_per_subdomain, local_ids);

      ack_tag = domain->tags.halo_cell_exchange_init_ack;

   } else if (msg.tag == domain->tags.halo_edge_exchange_init) {

      for (i = 0; i < domain->num_subdomains; ++i) {

         get_matching_local_edges(*(domain->subdomains[i]), msg.buffer, msg.count,
                                  local_ids+offset, &num_points,
                                  buffer_position + offset);
         offset += num_points;
         num_points_per_subdomain[i] = num_points;
         data_size += get_num_grid_edges(domain->subdomains[i]->grid);
      }

      domain->halo_exchange_data[src_rank].edges.send_buffer_position = buffer_position;
      set_dependencies(&(domain->halo_exchange_data[src_rank].edges.send_points_per_subdomain),
                       domain->num_subdomains, num_points_per_subdomain, local_ids);

      ack_tag = domain->tags.halo_edge_exchange_init_ack;

   }

   // send acknowledgment message
   unsigned dummy = 0;
   comm_bsend(&dummy, 1, COMM_UINT, msg.src_rank, ack_tag, comm);

   // set up new request in case there are other data exchange messages
   comm_recv_callback(data_size, COMM_UINT, COMM_ANYSOURCE, msg.tag,
                      comm, domain, data_exchange_recv_callback, NULL);
}

void send_halo_finish_messages(struct domain * domain, struct communicator * comm) {

   unsigned i;
   unsigned total_num_ranks;
   unsigned this_rank;
   unsigned tag;
   unsigned dummy = 0;

   total_num_ranks = get_comm_size(*comm);
   this_rank = get_comm_rank(*comm);
   tag = domain->tags.halo_finish;

   for (i = 0; i < total_num_ranks; ++i)
      if (i != this_rank)
         comm_bsend(&dummy, 1, COMM_UINT, i, tag, comm);
}

void data_exchange_recv_callback_ack(struct communicator * comm,
                                     struct comm_message msg, void * user_data) {

   struct domain * domain;

   domain = user_data;

   if (domain->init_counter.open_halo_acks == 0) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   domain->init_counter.open_halo_acks--;

   if (domain->init_counter.open_halo_acks == 0 &&
       domain->init_counter.local_process_is_finished) {

      // send finish messages
      send_halo_finish_messages(domain, comm);
   }
}

void init_halo_data(unsigned const * is_on_rank, unsigned num_total_ranks, 
                    unsigned const * global_ids, unsigned data_size,
                    struct dep_list * halo_data) {

   unsigned * num_halo_points_per_rank;

   num_halo_points_per_rank = calloc(num_total_ranks, sizeof(*num_halo_points_per_rank));

   unsigned i;
   unsigned num_total_halo_poins;

   num_total_halo_poins = 0;

   for (i = 0; i < data_size; ++i) {

      if (is_on_rank[i] != -1) {

         num_halo_points_per_rank[is_on_rank[i]]++;
         num_total_halo_poins++;
      }
   }

   unsigned * rank_offsets;
   
   rank_offsets = malloc(num_total_ranks * sizeof(*rank_offsets));

   rank_offsets[0] = 0;

   for (i = 1; i < num_total_ranks; ++i) {

      rank_offsets[i] = rank_offsets[i-1] + num_halo_points_per_rank[i-1];
   }

   unsigned * rank_to_point_dependency;

   rank_to_point_dependency = malloc(num_total_halo_poins * sizeof(*rank_to_point_dependency));

   for (i = 0; i < data_size; ++i) {

      if (is_on_rank[i] != -1) {

         rank_to_point_dependency[rank_offsets[is_on_rank[i]]++] = i;
      }
   }

   free(rank_offsets);

   set_dependencies(halo_data, num_total_ranks,
                    num_halo_points_per_rank, rank_to_point_dependency);
}

void init_subdomain_unstruct(struct subdomain * subdomain,
                             struct grid * grid,
                             struct communicator comm,
                             unsigned const * global_corner_ids,
                             unsigned const * corner_is_on_rank,
                             unsigned const * global_cell_ids,
                             unsigned const * cell_is_on_rank,
                             unsigned const * global_edge_ids,
                             unsigned const * edge_is_on_rank) {

   subdomain->grid = grid;
   subdomain->corner.global_ids = global_corner_ids;
   subdomain->cell.global_ids = global_cell_ids;
   subdomain->edge.global_ids = global_edge_ids;

   if (global_corner_ids != NULL && corner_is_on_rank != NULL) {

      init_halo_data(corner_is_on_rank, get_comm_size(comm), global_corner_ids,
                     get_num_grid_corners(*grid),
                     &(subdomain->corner.halo_points));
   } else {
      init_dep_list(&(subdomain->corner.halo_points));
   }

   if (global_cell_ids != NULL && cell_is_on_rank != NULL) {

      init_halo_data(cell_is_on_rank, get_comm_size(comm), global_cell_ids,
                     get_num_grid_cells(*grid), &(subdomain->cell.halo_points));
   } else {
      init_dep_list(&(subdomain->cell.halo_points));
   }

   if (global_edge_ids != NULL && edge_is_on_rank != NULL) {

      init_halo_data(edge_is_on_rank, get_comm_size(comm), global_edge_ids,
                     get_num_grid_edges(grid), &(subdomain->edge.halo_points));
   } else {
      init_dep_list(&(subdomain->edge.halo_points));
   }
}

unsigned get_num_halo_corners(struct subdomain subdomain, unsigned rank) {

   if (subdomain.corner.halo_points.num_elements == 0)
      return 0;
   else
      return subdomain.corner.halo_points.num_deps_per_element[rank];
}

unsigned get_num_halo_cells(struct subdomain subdomain, unsigned rank) {

   if (subdomain.cell.halo_points.num_elements == 0)
      return 0;
   else
      return subdomain.cell.halo_points.num_deps_per_element[rank];
}

unsigned get_num_halo_edges(struct subdomain subdomain, unsigned rank) {

   if (subdomain.edge.halo_points.num_elements == 0)
      return 0;
   else
      return subdomain.edge.halo_points.num_deps_per_element[rank];
}

void set_recv_points_per_subdomain_corner(struct halo_exchange_data * halo_exchange_data,
                                          unsigned num_subdomains,
                                          unsigned * num_halo_points_per_subdomain,
                                          unsigned * local_halo_indices_per_subdomain) {

   set_dependencies(&(halo_exchange_data->corners.recv_points_per_subdomain),
                    num_subdomains, num_halo_points_per_subdomain,
                    local_halo_indices_per_subdomain);
}

void set_recv_points_per_subdomain_cell(struct halo_exchange_data * halo_exchange_data,
                                        unsigned num_subdomains,
                                        unsigned * num_halo_points_per_subdomain,
                                        unsigned * local_halo_indices_per_subdomain) {

   set_dependencies(&(halo_exchange_data->cells.recv_points_per_subdomain),
                    num_subdomains, num_halo_points_per_subdomain,
                    local_halo_indices_per_subdomain);
}

void set_recv_points_per_subdomain_edge(struct halo_exchange_data * halo_exchange_data,
                                        unsigned num_subdomains,
                                        unsigned * num_halo_points_per_subdomain,
                                        unsigned * local_halo_indices_per_subdomain) {

   set_dependencies(&(halo_exchange_data->edges.recv_points_per_subdomain),
                    num_subdomains, num_halo_points_per_subdomain,
                    local_halo_indices_per_subdomain);
}

void get_halo_points(struct global_mapping mapping, unsigned * global_ids,
                     unsigned * local_ids, unsigned rank) {

   unsigned const * halo_points;
   unsigned num_halo_points;

   halo_points = get_dependencies_of_element(*(struct const_dep_list*)&mapping.halo_points, rank);
   num_halo_points = mapping.halo_points.num_deps_per_element[rank];

   unsigned i;

   for (i = 0; i < num_halo_points; ++i) {

      global_ids[i] = mapping.global_ids[halo_points[i]];
      local_ids[i] = halo_points[i];
   }
}

void get_halo_corners(struct subdomain subdomain, unsigned * global_ids,
                      unsigned * local_ids, unsigned rank) {

   get_halo_points(subdomain.corner, global_ids, local_ids, rank);
}

void get_halo_cells(struct subdomain subdomain, unsigned * global_ids,
                    unsigned * local_ids, unsigned rank) {

   get_halo_points(subdomain.cell, global_ids, local_ids, rank);
}

void get_halo_edges(struct subdomain subdomain, unsigned * global_ids,
                    unsigned * local_ids, unsigned rank) {

   get_halo_points(subdomain.edge, global_ids, local_ids, rank);
}

void set_up_halo_request_handler(struct domain * domain, struct communicator * comm) {

   unsigned data_size[3] = {0,0,0};

   unsigned i;

   for (i = 0; i < domain->num_subdomains; ++i) {

      data_size[0] += get_num_grid_corners(*(domain->subdomains[i]->grid));
      data_size[1] += get_num_grid_cells(*(domain->subdomains[i]->grid));
      data_size[2] += get_num_grid_edges(domain->subdomains[i]->grid);
   }

   unsigned tag[3];

   tag[0] = domain->tags.halo_corner_exchange_init;
   tag[1] = domain->tags.halo_cell_exchange_init;
   tag[2] = domain->tags.halo_edge_exchange_init;

   comm_recv_callback(data_size[0], COMM_UINT, COMM_ANYSOURCE, tag[0],
                      comm, domain, data_exchange_recv_callback, NULL);
   comm_recv_callback(data_size[1], COMM_UINT, COMM_ANYSOURCE, tag[1],
                      comm, domain, data_exchange_recv_callback, NULL);
   comm_recv_callback(data_size[2], COMM_UINT, COMM_ANYSOURCE, tag[2],
                      comm, domain, data_exchange_recv_callback, NULL);
}
 
void send_halo_request_to_remote_(struct domain * domain, struct communicator * comm,
                                  unsigned (*get_num_halo_points)(struct subdomain, unsigned),
                                  void (*set_recv_points_per_subdomain)
                                    (struct halo_exchange_data * halo_exchange_data,
                                     unsigned, unsigned *, unsigned *),
                                  unsigned send_tag, unsigned ack_tag,
                                  void (*get_halo_points)(struct subdomain,
                                                          unsigned *, unsigned *,
                                                          unsigned)) {

   // generate a list which contains for each rank in comm the global ids of
   // local halo points

   unsigned num_total_ranks;

   num_total_ranks = get_comm_size(*comm);

   unsigned * num_halo_points_per_rank;
   unsigned ** num_halo_points_per_rank_per_subdomain;
   unsigned ** local_halo_points_per_rank_per_subdomain;

   num_halo_points_per_rank = calloc(num_total_ranks, sizeof(*num_halo_points_per_rank));
   num_halo_points_per_rank_per_subdomain = malloc(num_total_ranks * sizeof(*num_halo_points_per_rank_per_subdomain));

   unsigned i, j;

   for (i = 0; i < num_total_ranks; ++i) {

      num_halo_points_per_rank_per_subdomain[i] =
         malloc(domain->num_subdomains *
                sizeof(**num_halo_points_per_rank_per_subdomain));

      for (j = 0; j < domain->num_subdomains; ++j) {

         num_halo_points_per_rank_per_subdomain[i][j] =
            get_num_halo_points(*(domain->subdomains[j]), i);
         num_halo_points_per_rank[i] += num_halo_points_per_rank_per_subdomain[i][j];
      }
   }

   unsigned max_buffer_size = 0;

   for (i = 0; i < num_total_ranks; ++i) {

      if (num_halo_points_per_rank[i] > max_buffer_size)
         max_buffer_size = num_halo_points_per_rank[i];
   }

   if (max_buffer_size == 0) {
      free(num_halo_points_per_rank);
      for (i = 0; i < num_total_ranks; ++i)
         free(num_halo_points_per_rank_per_subdomain[i]);
      free(num_halo_points_per_rank_per_subdomain);
      return;
   }

   local_halo_points_per_rank_per_subdomain = malloc(num_total_ranks * sizeof(*local_halo_points_per_rank_per_subdomain));

   for (i = 0; i < num_total_ranks; ++i) {

      if (num_halo_points_per_rank[i] == 0)
         local_halo_points_per_rank_per_subdomain[i] = NULL;
      else
         local_halo_points_per_rank_per_subdomain[i] = malloc(num_halo_points_per_rank[i] * sizeof(**local_halo_points_per_rank_per_subdomain));
   }

   unsigned * buffer;

   buffer = malloc(max_buffer_size * sizeof(*buffer));

   // send the global halo indices to the respective processes

   for (i = 0; i < num_total_ranks; ++i) {

      if (num_halo_points_per_rank[i] == 0) {

         free(num_halo_points_per_rank_per_subdomain[i]);
         continue;
      }

      unsigned offset = 0;

      // collect the global indices

      for (j = 0; j < domain->num_subdomains; ++j) {

         get_halo_points(*(domain->subdomains[j]),
                         buffer+offset,
                         local_halo_points_per_rank_per_subdomain[i]+offset, i);
         offset += num_halo_points_per_rank_per_subdomain[i][j];
      }

      // send list
      comm_bsend(buffer, num_halo_points_per_rank[i], COMM_UINT, i, send_tag, comm);

      // set up a receive to get acknowledgment
      domain->init_counter.open_halo_acks++;
      comm_recv_callback(1, COMM_UINT, i, ack_tag, comm, domain,
                         data_exchange_recv_callback_ack, NULL);

      // store receive list
      set_recv_points_per_subdomain(domain->halo_exchange_data + i,
                                    domain->num_subdomains,
                                    num_halo_points_per_rank_per_subdomain[i],
                                    local_halo_points_per_rank_per_subdomain[i]);
   }

   free(buffer);
   free(num_halo_points_per_rank);
   free(num_halo_points_per_rank_per_subdomain);
   free(local_halo_points_per_rank_per_subdomain);
}

void send_halo_request_to_remote(struct domain * domain, struct communicator * comm) {

   send_halo_request_to_remote_(domain, comm, get_num_halo_corners,
                                set_recv_points_per_subdomain_corner,
                                domain->tags.halo_corner_exchange_init, 
                                domain->tags.halo_corner_exchange_init_ack,
                                get_halo_corners);
   send_halo_request_to_remote_(domain, comm, get_num_halo_cells,
                                set_recv_points_per_subdomain_cell,
                                domain->tags.halo_cell_exchange_init, 
                                domain->tags.halo_cell_exchange_init_ack,
                                get_halo_cells);
   send_halo_request_to_remote_(domain, comm, get_num_halo_edges,
                                set_recv_points_per_subdomain_edge,
                                domain->tags.halo_edge_exchange_init, 
                                domain->tags.halo_edge_exchange_init_ack,
                                get_halo_edges);
}

//void init_subdomain_reg2d(struct subdomain * subdomain,
//                          struct grid * grid;
//                          unsigned global_offsets[2]);

void init_exchange_data(struct exchange_data * data) {

   init_dep_list(&(data->recv_points_per_subdomain));
   init_dep_list(&(data->send_points_per_subdomain));
   data->send_buffer_position = NULL;
   data->recv_buffer_position = NULL;
}

void init_halo_exchange_data(struct halo_exchange_data * data) {

   init_exchange_data(&(data->corners));
   init_exchange_data(&(data->cells));
   init_exchange_data(&(data->edges));
}

void domain_init_finished_callback(struct communicator * comm,
                                        struct comm_message msg, void * user_data) {

   struct domain * domain;

   domain = user_data;

   if (domain->init_counter.open_halo_fins == 0) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   domain->init_counter.open_halo_fins--;
}

void set_up_halo_finish_requests(struct domain * domain,
                            struct communicator * comm) {

   unsigned i;
   unsigned total_num_ranks;
   unsigned this_rank;
   unsigned tag;

   total_num_ranks = get_comm_size(*comm);
   this_rank = get_comm_rank(*comm);
   tag = domain->tags.halo_finish;

   // set up receives for finish messages of other processes
   for (i = 0; i < total_num_ranks; ++i)
      if (i != this_rank)
         comm_recv_callback(1, COMM_UINT, i, tag, comm, domain,
                            domain_init_finished_callback, NULL);
}

void generate_comm_tags(struct domain * domain, struct communicator * comm) {

   char const * str_halo_corner_exchange_init     = "corner halo data exchange initialisation";
   char const * str_halo_cell_exchange_init       = "cell halo data exchange initialisation";
   char const * str_halo_edge_exchange_init       = "edge halo data exchange initialisation";
   char const * str_halo_corner_exchange_init_ack = "corner halo data exchange acknowledge";
   char const * str_halo_cell_exchange_init_ack   = "cell halo data exchange acknowledge";
   char const * str_halo_edge_exchange_init_ack   = "edge halo data exchange acknowledge";
   char const * str_halo_corner_exchange          = "corner halo data exchange";
   char const * str_halo_cell_exchange            = "cell halo data exchange";
   char const * str_halo_edge_exchange            = "edge halo data exchange";
   char const * str_halo_finish                   = "global grid halo initialisation finished";

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_halo_corner_exchange_init);

   unsigned domain_name_strlen;

   domain_name_strlen = strlen(domain->name);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + domain_name_strlen + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   strncpy(str_buf, domain->name, domain_name_strlen);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_corner_exchange_init);
   domain->tags.halo_corner_exchange_init = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_cell_exchange_init);
   domain->tags.halo_cell_exchange_init = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_edge_exchange_init);
   domain->tags.halo_edge_exchange_init = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_corner_exchange_init_ack);
   domain->tags.halo_corner_exchange_init_ack = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_cell_exchange_init_ack);
   domain->tags.halo_cell_exchange_init_ack = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_edge_exchange_init_ack);
   domain->tags.halo_edge_exchange_init_ack = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_corner_exchange);
   domain->tags.halo_corner_exchange = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_cell_exchange);
   domain->tags.halo_cell_exchange = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_edge_exchange);
   domain->tags.halo_edge_exchange = get_unique_comm_tag(*comm, str_buf);

   str_buf[domain_name_strlen] = '\0';
   strcat(str_buf, str_halo_finish);
   domain->tags.halo_finish = get_unique_comm_tag(*comm, str_buf);

   free(str_buf);
}

void init_domain(struct domain * domain, struct communicator * comm,
                 struct subdomain ** subdomains, unsigned num_local_subdomains,
                 char * domain_name) {

   domain->num_subdomains = num_local_subdomains;
   domain->subdomains = malloc(num_local_subdomains * sizeof(domain->subdomains[0]));
   memcpy(domain->subdomains, subdomains, num_local_subdomains * sizeof(domain->subdomains[0]));
   domain->comm = comm;
   domain->init_counter.open_halo_fins = get_comm_size(*comm) - 1;
   domain->init_counter.open_halo_acks = 0;
   domain->init_counter.local_process_is_finished = 0;
   domain->name = malloc ((strlen(domain_name) + 1) * sizeof(domain->name[0]));
   strncpy(domain->name, domain_name, strlen(domain_name) + 1);

   generate_comm_tags(domain, comm);

   unsigned num_total_ranks;

   num_total_ranks = get_comm_size(*comm);

   domain->halo_exchange_data = malloc(num_total_ranks *
      sizeof(domain->halo_exchange_data[0]));

   unsigned i;

   for (i = 0; i < num_total_ranks; ++i)
      init_halo_exchange_data(domain->halo_exchange_data + i);

   set_up_halo_request_handler(domain, comm);

   send_halo_request_to_remote(domain, comm);

   // indicate that all sends and receives for the halo exchange
   // initialisation are set up
   domain->init_counter.local_process_is_finished = 1;

   // if the halo data receive acknowledgment handler
   // will not be able to send out finish messages
   if (domain->init_counter.open_halo_acks == 0)
      send_halo_finish_messages(domain, comm);

   set_up_halo_finish_requests(domain, comm);
}

unsigned get_num_subdomains(struct domain * domain) {

   return domain->num_subdomains;
}

unsigned get_subdomain_data_size(struct domain * domain, unsigned subdomain_idx,
                             enum location data_location) {

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   switch (data_location) {
      case CORNER:
         return get_num_grid_corners(*(subdomain->grid));
      case CELL:
         return get_num_grid_cells(*(subdomain->grid));
      case EDGE:
         return get_num_grid_edges(subdomain->grid);
   };
}

unsigned const * get_global_ids(struct domain * domain, unsigned subdomain_idx,
                                enum location data_location) {

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   switch (data_location) {
      case CORNER:
         return subdomain->corner.global_ids;
      case CELL:
         return subdomain->cell.global_ids;
      case EDGE:
         return subdomain->edge.global_ids;
   };
}

struct dep_list get_subdomain_halo_points(struct domain * domain, unsigned subdomain_idx,
                                          enum location data_location) {

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   switch (data_location) {
      case CORNER:
         return subdomain->corner.halo_points;
      case CELL:
         return subdomain->cell.halo_points;
      case EDGE:
         return subdomain->edge.halo_points;
   };
}

void get_global_id_subdomain_ranges(struct subdomain subdomain, unsigned * range,
                                    enum location data_location) {

   unsigned const * global_ids;
   unsigned num_global_ids;

   switch (data_location) {
      case CORNER:
         num_global_ids = get_num_grid_corners(*(subdomain.grid));
         global_ids = subdomain.corner.global_ids;
         break;
      case CELL:
         num_global_ids = get_num_grid_cells(*(subdomain.grid));
         global_ids = subdomain.cell.global_ids;
         break;
      case EDGE:
         num_global_ids = get_num_grid_edges(subdomain.grid);
         global_ids = subdomain.edge.global_ids;
         break;
   };

   unsigned i;

   range[0] = global_ids[0], range[1] = global_ids[0];

   for (i = 1; i < num_global_ids; ++i) {

      if (global_ids[i] > range[1]) range[1] = global_ids[i];
      else if (global_ids[i] < range[0]) range[0] = global_ids[i];
   }
}

void get_global_id_ranges(struct domain * domain, unsigned * ranges,
                          enum location data_location) {

   unsigned i;

   for (i = 0; i < domain->num_subdomains; ++i) {

      get_global_id_subdomain_ranges(*(domain->subdomains[i]),
                                     ranges + 2 * i, data_location);
   }
}

static void check_array_size(unsigned ** array, unsigned * curr_array_size, unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

void get_matching_global_ids(struct domain * domain, unsigned subdomain_idx,
                             enum location data_location, unsigned * index_range,
                             unsigned ** buffer, unsigned buffer_offset,
                             unsigned * data_size, unsigned * buffer_size,
                             unsigned include_remote_points) {

   unsigned const * global_ids;
   struct dep_list halo_points;
   unsigned num_global_ids;

   global_ids = get_global_ids(domain, subdomain_idx, data_location);
   halo_points = get_subdomain_halo_points(domain, subdomain_idx, data_location);
   num_global_ids = get_subdomain_data_size(domain, subdomain_idx, data_location);

   unsigned i, num_matching_indices;

   num_matching_indices = 0;

   for (i = 0; i < num_global_ids; ++i) {

      if (include_remote_points ||
          !dependency_contains_element(halo_points, i)) {
   
         if (global_ids[i] >= index_range[0] && global_ids[i] <= index_range[1]) {

            check_array_size(buffer, buffer_size, buffer_offset + num_matching_indices + 1);

            (*buffer)[buffer_offset + num_matching_indices++] = global_ids[i];
         }
      }
   }

   *data_size = num_matching_indices;
}

void match_global_ids(struct domain * domain, unsigned subdomain_idx,
                      enum location data_location, unsigned const * global_ids,
                      unsigned num_global_ids, unsigned * matching_ids,
                      unsigned * matching_ids_idx, unsigned * num_matching_ids,
                      unsigned * local_ids, unsigned include_remote_points) {

   unsigned const * local_global_ids;
   struct dep_list halo_points;
   unsigned local_num_global_ids;

   local_global_ids = get_global_ids(domain, subdomain_idx, data_location);
   halo_points = get_subdomain_halo_points(domain, subdomain_idx, data_location);
   local_num_global_ids = get_subdomain_data_size(domain, subdomain_idx, data_location);

   *num_matching_ids = 0;

   unsigned i, j;

   for (i = 0; i < num_global_ids; ++i) {

      for (j = 0; j < local_num_global_ids; ++j) {

         if (include_remote_points ||
          !dependency_contains_element(halo_points, j)) {

            if (global_ids[i] == local_global_ids[j]) {

               if (matching_ids != NULL)
                  matching_ids[*num_matching_ids] = global_ids[i];
               if (matching_ids_idx != NULL)
                  matching_ids_idx[*num_matching_ids] = i;
               local_ids[*num_matching_ids] = j;
               ++*num_matching_ids;

               break;
            }
         }
      }
   }
}

unsigned get_halo_exchange_tag(struct domain domain, 
                               enum location data_location) {

   switch (data_location) {
      case CORNER:
         return domain.tags.halo_corner_exchange;
      case CELL:
         return domain.tags.halo_cell_exchange;
      case EDGE:
         return domain.tags.halo_edge_exchange;
   }

   // TODO: requires proper error handling
   exit(EXIT_FAILURE);
   return -1;
}

void send_halo_data(struct domain domain, double ** data,
                    enum location data_location) {

   unsigned i, j, k;

   unsigned tag;

   tag = get_halo_exchange_tag(domain, data_location);

   unsigned max_send_buffer_size;

   max_send_buffer_size = 0;

   // for all processes in the communicator
   for (i = 0; i < get_comm_size(*(domain.comm)); ++i) {

      unsigned curr_buffer_size;

      switch (data_location) {
         case CORNER:
            curr_buffer_size = get_total_num_dependencies(
               domain.halo_exchange_data[i].corners.send_points_per_subdomain);
            break;
         case CELL:
            curr_buffer_size = get_total_num_dependencies(
               domain.halo_exchange_data[i].cells.send_points_per_subdomain);
            break;
         case EDGE:
            curr_buffer_size = get_total_num_dependencies(
               domain.halo_exchange_data[i].edges.send_points_per_subdomain);
            break;
      }

      if (curr_buffer_size > max_send_buffer_size)
         max_send_buffer_size = curr_buffer_size;
   }

   if (max_send_buffer_size > 0) {

      double * send_buffer;
      unsigned offset;

      send_buffer = malloc(max_send_buffer_size * sizeof(*send_buffer));

      // for all processes in the communicator
      for (i = 0; i < get_comm_size(*(domain.comm)); ++i) {

         offset = 0;

         // for all local subdomains
         for (j = 0; j < domain.num_subdomains; ++j) {

            // collect the respective data of the current subdomain

            unsigned num_curr_points;
            unsigned const * curr_points;
            unsigned * send_buffer_position;

            switch (data_location) {
               case CORNER:
                  send_buffer_position = domain.halo_exchange_data[i].corners.send_buffer_position;
                  if (send_buffer_position == NULL)
                     continue;
                  num_curr_points = domain.halo_exchange_data[i].corners.send_points_per_subdomain.num_deps_per_element[j];
                  curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(domain.halo_exchange_data[i].corners.send_points_per_subdomain), j);
                  break;
               case CELL:
                  send_buffer_position = domain.halo_exchange_data[i].cells.send_buffer_position;
                  if (send_buffer_position == NULL)
                     continue;
                  num_curr_points = domain.halo_exchange_data[i].cells.send_points_per_subdomain.num_deps_per_element[j];
                  curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(domain.halo_exchange_data[i].cells.send_points_per_subdomain), j);
                  break;
               case EDGE:
                  send_buffer_position = domain.halo_exchange_data[i].edges.send_buffer_position;
                  if (send_buffer_position == NULL)
                     continue;
                  num_curr_points = domain.halo_exchange_data[i].edges.send_points_per_subdomain.num_deps_per_element[j];
                  curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(domain.halo_exchange_data[i].edges.send_points_per_subdomain), j);
                  break;
            }
            
            // for all points of the current subdomain that need to be sent
            for (k = 0; k < num_curr_points; ++k) {

               send_buffer[send_buffer_position[offset+k]] = data[j][curr_points[k]];
            }

            offset += num_curr_points;
         }

         // send respective data
         if (offset != 0)
            comm_bsend(send_buffer, offset, COMM_DBLE, i, tag, domain.comm);
      }

      free(send_buffer);
   }
}

void unpack_halo_data (struct domain domain, unsigned src_rank,
                       double * recv_buffer, double ** data,
                       enum location data_location) {

   unsigned offset, i, j;

   // for all local subdomains
   for (i = 0, offset = 0; i < domain.num_subdomains; ++i) {

      unsigned num_curr_points;
      unsigned const * curr_points;

      switch (data_location) {
         case CORNER:
            if (domain.halo_exchange_data[src_rank].corners.recv_points_per_subdomain.num_elements == 0)
               continue;
            num_curr_points = domain.halo_exchange_data[src_rank].corners.recv_points_per_subdomain.num_deps_per_element[i];
            curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(domain.halo_exchange_data[src_rank].corners.recv_points_per_subdomain), i);
            break;
         case CELL:
            if (domain.halo_exchange_data[src_rank].cells.recv_points_per_subdomain.num_elements == 0)
               continue;
            num_curr_points = domain.halo_exchange_data[src_rank].cells.recv_points_per_subdomain.num_deps_per_element[i];
            curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(domain.halo_exchange_data[src_rank].cells.recv_points_per_subdomain), i);
            break;
         case EDGE:
            if (domain.halo_exchange_data[src_rank].edges.recv_points_per_subdomain.num_elements == 0)
               continue;
            num_curr_points = domain.halo_exchange_data[src_rank].edges.recv_points_per_subdomain.num_deps_per_element[i];
            curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(domain.halo_exchange_data[src_rank].edges.recv_points_per_subdomain), i);
            break;
      }

      for (j = 0; j < num_curr_points; ++j) {

         data[i][curr_points[j]] = recv_buffer[offset + j];
      }

      offset += num_curr_points;
   }
}

unsigned get_max_recv_buffer_size(struct domain domain,
                                  enum location data_location) {

   unsigned i, max_recv_buffer_size;

   max_recv_buffer_size = 0;

   // for all processes in the communicator
   for (i = 0; i < get_comm_size(*(domain.comm)); ++i) {

      unsigned curr_buffer_size;

      switch (data_location) {
         case CORNER:
            curr_buffer_size = get_total_num_dependencies(domain.halo_exchange_data[i].corners.recv_points_per_subdomain);
            break;
         case CELL:
            curr_buffer_size = get_total_num_dependencies(domain.halo_exchange_data[i].cells.recv_points_per_subdomain);
            break;
         case EDGE:
            curr_buffer_size = get_total_num_dependencies(domain.halo_exchange_data[i].edges.recv_points_per_subdomain);
            break;
      }

      if (curr_buffer_size > max_recv_buffer_size)
         max_recv_buffer_size = curr_buffer_size;
   }

   return max_recv_buffer_size;
}

void recv_halo_data(struct domain domain, double ** data,
                    enum location data_location) {

   unsigned i;

   unsigned tag;

   tag = get_halo_exchange_tag(domain, data_location);

   unsigned max_recv_buffer_size;

   max_recv_buffer_size = get_max_recv_buffer_size(domain, data_location);

   if (max_recv_buffer_size > 0) {

      double * recv_buffer;

      recv_buffer = malloc(max_recv_buffer_size * sizeof(*recv_buffer));

      // for all processes in the communicator
      for (i = 0; i < get_comm_size(*(domain.comm)); ++i) {

         unsigned curr_num_halo_points;

         switch (data_location) {
            case CORNER:
               curr_num_halo_points = get_total_num_dependencies(domain.halo_exchange_data[i].corners.recv_points_per_subdomain);
               break;
            case CELL:
               curr_num_halo_points = get_total_num_dependencies(domain.halo_exchange_data[i].cells.recv_points_per_subdomain);
               break;
            case EDGE:
               curr_num_halo_points = get_total_num_dependencies(domain.halo_exchange_data[i].edges.recv_points_per_subdomain);
               break;
         }
      
         if (0 == curr_num_halo_points)
            continue;

         // receive data
         comm_recv(recv_buffer, &curr_num_halo_points, COMM_DBLE, i, tag, domain.comm);

         // unpack data
         unpack_halo_data(domain, i, recv_buffer, data, data_location);
      }

      free(recv_buffer);
   }
}

struct recv_halo_data_async_callback_data {

   struct domain domain;
   double ** data;
   enum location data_location;
};

void recv_halo_data_async_callback(struct communicator * comm,
                                   struct comm_message msg,
                                   void * user_data) {

   struct recv_halo_data_async_callback_data * data;

   data = user_data;

   unpack_halo_data(data->domain, msg.src_rank, msg.buffer,
                    data->data, data->data_location);

   free(data);
}

void recv_halo_data_async_callback_cancel(struct communicator * comm,
                                          void * user_data) {

   free(user_data);
}

void recv_halo_data_async(struct domain domain, double ** data,
                    enum location data_location) {

   unsigned i;

   unsigned tag;

   tag = get_halo_exchange_tag(domain, data_location);

   // for all processes in the communicator
   for (i = 0; i < get_comm_size(*(domain.comm)); ++i) {

      unsigned curr_num_halo_points;

      switch (data_location) {
         case CORNER:
            curr_num_halo_points = get_total_num_dependencies(
               domain.halo_exchange_data[i].corners.recv_points_per_subdomain);
            break;
         case CELL:
            curr_num_halo_points = get_total_num_dependencies(
               domain.halo_exchange_data[i].cells.recv_points_per_subdomain);
            break;
         case EDGE:
            curr_num_halo_points = get_total_num_dependencies(
               domain.halo_exchange_data[i].edges.recv_points_per_subdomain);
            break;
      }
   
      if (0 == curr_num_halo_points)
         continue;

      struct recv_halo_data_async_callback_data * user_data;

      user_data = malloc(1 * sizeof(*user_data));

      user_data->domain = domain;
      user_data->data = data;
      user_data->data_location = data_location;

      // receive data
      comm_recv_callback(curr_num_halo_points, COMM_DBLE, i,
                         tag, domain.comm, user_data,
                         recv_halo_data_async_callback,
                         recv_halo_data_async_callback_cancel);
   }
}

void update_halo_data(struct domain domain, double ** data,
                      enum location data_location) {

   send_halo_data(domain, data, data_location);

   recv_halo_data(domain, data, data_location);
}

void update_halo_data_async(struct domain domain, double ** data,
                            enum location data_location) {

   send_halo_data(domain, data, data_location);
   recv_halo_data_async(domain, data, data_location);
}

void update_halo_data_sync(struct domain domain, enum location data_location) {

   comm_wait(domain.comm, get_halo_exchange_tag(domain, data_location));
}

void enddef_domain(struct domain domain) {

   // wait until all local initialisation processes are finished
   comm_wait(domain.comm, domain.tags.halo_corner_exchange_init_ack);
   comm_wait(domain.comm, domain.tags.halo_cell_exchange_init_ack);
   comm_wait(domain.comm, domain.tags.halo_edge_exchange_init_ack);
   
   // wait until all processes are finished
   comm_wait(domain.comm, domain.tags.halo_finish);

   // cancel request set up by "set_up_halo_request_handler"
   comm_cancel_recv(domain.comm, domain.tags.halo_corner_exchange_init);
   comm_cancel_recv(domain.comm, domain.tags.halo_cell_exchange_init);
   comm_cancel_recv(domain.comm, domain.tags.halo_edge_exchange_init);
}

void free_subdomain(struct subdomain * subdomain) {

   free_dep_list(&(subdomain->corner.halo_points));
   free_dep_list(&(subdomain->cell.halo_points));
   free_dep_list(&(subdomain->edge.halo_points));
}

void free_exchange_data(struct exchange_data * data) {

   free_dep_list(&(data->recv_points_per_subdomain));
   free_dep_list(&(data->send_points_per_subdomain));
   if (data->send_buffer_position != data->recv_buffer_position)
      free(data->recv_buffer_position);
   free(data->send_buffer_position);
}

void free_halo_exchange_data(struct halo_exchange_data * data,
                             unsigned size) {

   unsigned i;

   for (i = 0; i < size; ++i) {

      free_exchange_data(&(data[i].corners));
      free_exchange_data(&(data[i].cells));
      free_exchange_data(&(data[i].edges));
   }
}

void free_domain(struct domain * domain) {

   unsigned i;

   for (i = 0; i < domain->num_subdomains; ++i)
      free_subdomain(domain->subdomains[i]);

   free(domain->subdomains);

   free_halo_exchange_data(domain->halo_exchange_data,
                           get_comm_size(*(domain->comm)));
   free(domain->halo_exchange_data);

   free(domain->name);
}
