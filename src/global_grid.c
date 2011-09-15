#include <stdlib.h>
#include <string.h>

#include "global_grid.h"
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

void get_matching_local_corners(struct local_grid_block block,
                                unsigned * global_ids,
                                unsigned num_global_ids,
                                unsigned * found_local_ids,
                                unsigned * num_found_points,
                                unsigned * buffer_position) {

   get_matching_local_points(block.corner, get_num_grid_corners(*(block.grid)),
                             global_ids, num_global_ids, found_local_ids,
                             num_found_points, buffer_position);
}

void get_matching_local_cells(struct local_grid_block block,
                              unsigned * global_ids,
                              unsigned num_global_ids,
                              unsigned * found_local_ids,
                              unsigned * num_found_points,
                              unsigned * buffer_position) {

   get_matching_local_points(block.cell, get_num_grid_cells(*(block.grid)),
                             global_ids, num_global_ids, found_local_ids,
                             num_found_points, buffer_position);
}

void get_matching_local_edges(struct local_grid_block block,
                              unsigned * global_ids,
                              unsigned num_global_ids,
                              unsigned * found_local_ids,
                              unsigned * num_found_points,
                              unsigned * buffer_position) {

   get_matching_local_points(block.edge, get_num_grid_edges(block.grid),
                             global_ids, num_global_ids, found_local_ids,
                             num_found_points, buffer_position);
}

void data_exchange_recv_callback(struct communicator * comm,
                                 struct comm_message msg, void * user_data) {

   struct global_grid * ggrid;

   ggrid = user_data;

   unsigned src_rank = msg.src_rank;

   unsigned * local_ids;

   local_ids = malloc(msg.count * sizeof(*local_ids));

   unsigned * buffer_position;

   buffer_position = malloc(msg.count * sizeof(*buffer_position));

   unsigned * num_points_per_block;

   num_points_per_block = malloc(ggrid->type_dep_data.local.num_local_blocks *
                                 sizeof(*num_points_per_block));

   unsigned offset = 0;

   unsigned i, num_points, data_size, ack_tag;

   data_size = 0;

   if (msg.tag == ggrid->type_dep_data.local.tags.halo_corner_exchange_init) {

      for (i = 0; i < ggrid->type_dep_data.local.num_local_blocks; ++i) {

         get_matching_local_corners(*(ggrid->type_dep_data.local.local_blocks[i]),
                                    msg.buffer, msg.count,
                                    local_ids+offset, &num_points,
                                    buffer_position + offset);
         offset += num_points;
         num_points_per_block[i] = num_points;
         data_size += get_num_grid_corners(*(ggrid->type_dep_data.local.local_blocks[i]->grid));
      }

      ggrid->type_dep_data.local.halo_exchange_data[src_rank].corners.send_buffer_position =
         buffer_position;
      set_dependencies(&(ggrid->type_dep_data.local.halo_exchange_data[src_rank].corners.send_points_per_block),
                       ggrid->type_dep_data.local.num_local_blocks, num_points_per_block, local_ids);

      ack_tag = ggrid->type_dep_data.local.tags.halo_corner_exchange_init_ack;

   } else if (msg.tag == ggrid->type_dep_data.local.tags.halo_cell_exchange_init) {

      for (i = 0; i < ggrid->type_dep_data.local.num_local_blocks; ++i) {

         get_matching_local_cells(*(ggrid->type_dep_data.local.local_blocks[i]),
                                  msg.buffer, msg.count,
                                  local_ids+offset, &num_points,
                                  buffer_position + offset);
         offset += num_points;
         num_points_per_block[i] = num_points;
         data_size += get_num_grid_cells(*(ggrid->type_dep_data.local.local_blocks[i]->grid));
      }

      ggrid->type_dep_data.local.halo_exchange_data[src_rank].cells.send_buffer_position =
         buffer_position;
      set_dependencies(&(ggrid->type_dep_data.local.halo_exchange_data[src_rank].cells.send_points_per_block),
                       ggrid->type_dep_data.local.num_local_blocks, num_points_per_block, local_ids);

      ack_tag = ggrid->type_dep_data.local.tags.halo_cell_exchange_init_ack;

   } else if (msg.tag == ggrid->type_dep_data.local.tags.halo_edge_exchange_init) {

      for (i = 0; i < ggrid->type_dep_data.local.num_local_blocks; ++i) {

         get_matching_local_edges(*(ggrid->type_dep_data.local.local_blocks[i]), msg.buffer, msg.count,
                                  local_ids+offset, &num_points,
                                  buffer_position + offset);
         offset += num_points;
         num_points_per_block[i] = num_points;
         data_size += get_num_grid_edges(ggrid->type_dep_data.local.local_blocks[i]->grid);
      }

      ggrid->type_dep_data.local.halo_exchange_data[src_rank].edges.send_buffer_position = buffer_position;
      set_dependencies(&(ggrid->type_dep_data.local.halo_exchange_data[src_rank].edges.send_points_per_block),
                       ggrid->type_dep_data.local.num_local_blocks, num_points_per_block, local_ids);

      ack_tag = ggrid->type_dep_data.local.tags.halo_edge_exchange_init_ack;

   }

   // send acknowledgment message
   unsigned dummy = 0;
   comm_bsend(&dummy, 1, COMM_UINT, msg.src_rank, ack_tag, comm);

   // set up new request in case there are other data exchange messages
   comm_recv_callback(data_size, COMM_UINT, COMM_ANYSOURCE, msg.tag,
                      comm, ggrid, data_exchange_recv_callback, NULL);
}

void send_halo_finish_messages(struct global_grid * ggrid, struct communicator * comm) {

   unsigned i;
   unsigned total_num_ranks;
   unsigned this_rank;
   unsigned tag;
   unsigned dummy = 0;

   total_num_ranks = get_comm_size(*comm);
   this_rank = get_comm_rank(*comm);
   tag = ggrid->type_dep_data.local.tags.halo_finish;

   for (i = 0; i < total_num_ranks; ++i)
      if (i != this_rank)
         comm_bsend(&dummy, 1, COMM_UINT, i, tag, comm);
}

void data_exchange_recv_callback_ack(struct communicator * comm,
                                     struct comm_message msg, void * user_data) {

   struct global_grid * ggrid;

   ggrid = user_data;

   if (ggrid->type_dep_data.local.init_counter.open_halo_acks == 0) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   ggrid->type_dep_data.local.init_counter.open_halo_acks--;

   if (ggrid->type_dep_data.local.init_counter.open_halo_acks == 0 &&
       ggrid->type_dep_data.local.init_counter.local_process_is_finished) {

      // send finish messages
      send_halo_finish_messages(ggrid, comm);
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

void init_local_grid_block_unstruct(struct local_grid_block * block,
                                    struct grid * grid,
                                    struct communicator comm,
                                    unsigned const * global_corner_ids,
                                    unsigned const * corner_is_on_rank,
                                    unsigned const * global_cell_ids,
                                    unsigned const * cell_is_on_rank,
                                    unsigned const * global_edge_ids,
                                    unsigned const * edge_is_on_rank) {

   block->grid = grid;
   block->corner.global_ids = global_corner_ids;
   block->cell.global_ids = global_cell_ids;
   block->edge.global_ids = global_edge_ids;

   if (global_corner_ids != NULL && corner_is_on_rank != NULL) {

      init_halo_data(corner_is_on_rank, get_comm_size(comm), global_corner_ids,
                     get_num_grid_corners(*grid), &(block->corner.halo_points));
   } else {
      init_dep_list(&(block->corner.halo_points));
   }

   if (global_cell_ids != NULL && cell_is_on_rank != NULL) {

      init_halo_data(cell_is_on_rank, get_comm_size(comm), global_cell_ids,
                     get_num_grid_cells(*grid), &(block->cell.halo_points));
   } else {
      init_dep_list(&(block->cell.halo_points));
   }

   if (global_edge_ids != NULL && edge_is_on_rank != NULL) {

      init_halo_data(edge_is_on_rank, get_comm_size(comm), global_edge_ids,
                     get_num_grid_edges(grid), &(block->edge.halo_points));
   } else {
      init_dep_list(&(block->edge.halo_points));
   }
}

unsigned get_num_halo_corners(struct local_grid_block block, unsigned rank) {

   if (block.corner.halo_points.num_elements == 0)
      return 0;
   else
      return block.corner.halo_points.num_deps_per_element[rank];
}

unsigned get_num_halo_cells(struct local_grid_block block, unsigned rank) {

   if (block.cell.halo_points.num_elements == 0)
      return 0;
   else
      return block.cell.halo_points.num_deps_per_element[rank];
}

unsigned get_num_halo_edges(struct local_grid_block block, unsigned rank) {

   if (block.edge.halo_points.num_elements == 0)
      return 0;
   else
      return block.edge.halo_points.num_deps_per_element[rank];
}

void set_recv_points_per_block_corner(struct halo_exchange_data * halo_exchange_data,
                                      unsigned num_blocks,
                                      unsigned * num_halo_points_per_block,
                                      unsigned * local_halo_indices_per_block) {

   set_dependencies(&(halo_exchange_data->corners.recv_points_per_block),
                    num_blocks, num_halo_points_per_block,
                    local_halo_indices_per_block);
}

void set_recv_points_per_block_cell(struct halo_exchange_data * halo_exchange_data,
                                    unsigned num_blocks,
                                    unsigned * num_halo_points_per_block,
                                    unsigned * local_halo_indices_per_block) {

   set_dependencies(&(halo_exchange_data->cells.recv_points_per_block),
                    num_blocks, num_halo_points_per_block,
                    local_halo_indices_per_block);
}

void set_recv_points_per_block_edge(struct halo_exchange_data * halo_exchange_data,
                                    unsigned num_blocks,
                                    unsigned * num_halo_points_per_block,
                                    unsigned * local_halo_indices_per_block) {

   set_dependencies(&(halo_exchange_data->edges.recv_points_per_block),
                    num_blocks, num_halo_points_per_block,
                    local_halo_indices_per_block);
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

void get_halo_corners(struct local_grid_block block, unsigned * global_ids,
                      unsigned * local_ids, unsigned rank) {

   get_halo_points(block.corner, global_ids, local_ids, rank);
}

void get_halo_cells(struct local_grid_block block, unsigned * global_ids,
                    unsigned * local_ids, unsigned rank) {

   get_halo_points(block.cell, global_ids, local_ids, rank);
}

void get_halo_edges(struct local_grid_block block, unsigned * global_ids,
                    unsigned * local_ids, unsigned rank) {

   get_halo_points(block.edge, global_ids, local_ids, rank);
}

void set_up_halo_request_handler(struct global_grid * ggrid, struct communicator * comm) {

   unsigned data_size[3] = {0,0,0};

   unsigned i;

   for (i = 0; i < ggrid->type_dep_data.local.num_local_blocks; ++i) {

      data_size[0] += get_num_grid_corners(*(ggrid->type_dep_data.local.local_blocks[i]->grid));
      data_size[1] += get_num_grid_cells(*(ggrid->type_dep_data.local.local_blocks[i]->grid));
      data_size[2] += get_num_grid_edges(ggrid->type_dep_data.local.local_blocks[i]->grid);
   }

   unsigned tag[3];

   tag[0] = ggrid->type_dep_data.local.tags.halo_corner_exchange_init;
   tag[1] = ggrid->type_dep_data.local.tags.halo_cell_exchange_init;
   tag[2] = ggrid->type_dep_data.local.tags.halo_edge_exchange_init;

   comm_recv_callback(data_size[0], COMM_UINT, COMM_ANYSOURCE, tag[0],
                      comm, ggrid, data_exchange_recv_callback, NULL);
   comm_recv_callback(data_size[1], COMM_UINT, COMM_ANYSOURCE, tag[1],
                      comm, ggrid, data_exchange_recv_callback, NULL);
   comm_recv_callback(data_size[2], COMM_UINT, COMM_ANYSOURCE, tag[2],
                      comm, ggrid, data_exchange_recv_callback, NULL);
}
 
void send_halo_request_to_remote_(struct global_grid * ggrid, struct communicator * comm,
                                  unsigned (*get_num_halo_points)(struct local_grid_block, unsigned),
                                  void (*set_recv_points_per_block)
                                    (struct halo_exchange_data * halo_exchange_data,
                                     unsigned, unsigned *, unsigned *),
                                  unsigned send_tag, unsigned ack_tag,
                                  void (*get_halo_points)(struct local_grid_block,
                                                          unsigned *, unsigned *,
                                                          unsigned)) {

   // generate a list which contains for each rank in comm the global ids of
   // local halo points

   unsigned num_total_ranks;

   num_total_ranks = get_comm_size(*comm);

   unsigned * num_halo_points_per_rank;
   unsigned ** num_halo_points_per_rank_per_block;
   unsigned ** local_halo_points_per_rank_per_block;

   num_halo_points_per_rank = calloc(num_total_ranks, sizeof(*num_halo_points_per_rank));
   num_halo_points_per_rank_per_block = malloc(num_total_ranks * sizeof(*num_halo_points_per_rank_per_block));

   unsigned i, j;

   for (i = 0; i < num_total_ranks; ++i) {

      num_halo_points_per_rank_per_block[i] =
         malloc(ggrid->type_dep_data.local.num_local_blocks *
                sizeof(**num_halo_points_per_rank_per_block));

      for (j = 0; j < ggrid->type_dep_data.local.num_local_blocks; ++j) {

         num_halo_points_per_rank_per_block[i][j] =
            get_num_halo_points(*(ggrid->type_dep_data.local.local_blocks[j]), i);
         num_halo_points_per_rank[i] += num_halo_points_per_rank_per_block[i][j];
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
         free(num_halo_points_per_rank_per_block[i]);
      free(num_halo_points_per_rank_per_block);
      return;
   }

   local_halo_points_per_rank_per_block = malloc(num_total_ranks * sizeof(*local_halo_points_per_rank_per_block));

   for (i = 0; i < num_total_ranks; ++i) {

      if (num_halo_points_per_rank[i] == 0)
         local_halo_points_per_rank_per_block[i] = NULL;
      else
         local_halo_points_per_rank_per_block[i] = malloc(num_halo_points_per_rank[i] * sizeof(**local_halo_points_per_rank_per_block));
   }

   unsigned * buffer;

   buffer = malloc(max_buffer_size * sizeof(*buffer));

   // send the global halo indices to the respective processes

   for (i = 0; i < num_total_ranks; ++i) {

      if (num_halo_points_per_rank[i] == 0) {

         free(num_halo_points_per_rank_per_block[i]);
         continue;
      }

      unsigned offset = 0;

      // collect the global indices

      for (j = 0; j < ggrid->type_dep_data.local.num_local_blocks; ++j) {

         get_halo_points(*(ggrid->type_dep_data.local.local_blocks[j]),
                         buffer+offset,
                         local_halo_points_per_rank_per_block[i]+offset, i);
         offset += num_halo_points_per_rank_per_block[i][j];
      }

      // send list
      comm_bsend(buffer, num_halo_points_per_rank[i], COMM_UINT, i, send_tag, comm);

      // set up a receive to get acknowledgment
      ggrid->type_dep_data.local.init_counter.open_halo_acks++;
      comm_recv_callback(1, COMM_UINT, i, ack_tag, comm, ggrid,
                         data_exchange_recv_callback_ack, NULL);

      // store receive list
      set_recv_points_per_block(ggrid->type_dep_data.local.halo_exchange_data + i,
                                ggrid->type_dep_data.local.num_local_blocks,
                                num_halo_points_per_rank_per_block[i],
                                local_halo_points_per_rank_per_block[i]);
   }

   free(buffer);
   free(num_halo_points_per_rank);
   free(num_halo_points_per_rank_per_block);
   free(local_halo_points_per_rank_per_block);
}

void send_halo_request_to_remote(struct global_grid * ggrid, struct communicator * comm) {

   send_halo_request_to_remote_(ggrid, comm, get_num_halo_corners,
                                set_recv_points_per_block_corner,
                                ggrid->type_dep_data.local.tags.halo_corner_exchange_init, 
                                ggrid->type_dep_data.local.tags.halo_corner_exchange_init_ack,
                                get_halo_corners);
   send_halo_request_to_remote_(ggrid, comm, get_num_halo_cells,
                                set_recv_points_per_block_cell,
                                ggrid->type_dep_data.local.tags.halo_cell_exchange_init, 
                                ggrid->type_dep_data.local.tags.halo_cell_exchange_init_ack,
                                get_halo_cells);
   send_halo_request_to_remote_(ggrid, comm, get_num_halo_edges,
                                set_recv_points_per_block_edge,
                                ggrid->type_dep_data.local.tags.halo_edge_exchange_init, 
                                ggrid->type_dep_data.local.tags.halo_edge_exchange_init_ack,
                                get_halo_edges);
}

//void init_grid_block_reg2d(struct local_grid_block * block,
//                           struct grid * grid;
//                           unsigned global_offsets[2]);

void init_exchange_data(struct exchange_data * data) {

   init_dep_list(&(data->recv_points_per_block));
   init_dep_list(&(data->send_points_per_block));
   data->send_buffer_position = NULL;
   data->recv_buffer_position = NULL;
}

void init_halo_exchange_data(struct halo_exchange_data * data) {

   init_exchange_data(&(data->corners));
   init_exchange_data(&(data->cells));
   init_exchange_data(&(data->edges));
}

void global_grid_init_finished_callback(struct communicator * comm,
                                        struct comm_message msg, void * user_data) {

   struct global_grid * ggrid;

   ggrid = user_data;

   if (ggrid->type_dep_data.local.init_counter.open_halo_fins == 0) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   ggrid->type_dep_data.local.init_counter.open_halo_fins--;
}

void set_up_halo_finish_requests(struct global_grid * ggrid,
                            struct communicator * comm) {

   unsigned i;
   unsigned total_num_ranks;
   unsigned this_rank;
   unsigned tag;

   total_num_ranks = get_comm_size(*comm);
   this_rank = get_comm_rank(*comm);
   tag = ggrid->type_dep_data.local.tags.halo_finish;

   // set up receives for finish messages of other processes
   for (i = 0; i < total_num_ranks; ++i)
      if (i != this_rank)
         comm_recv_callback(1, COMM_UINT, i, tag, comm, ggrid,
                            global_grid_init_finished_callback, NULL);
}

void generate_comm_tags(struct global_grid * ggrid, struct communicator * comm) {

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

   unsigned grid_name_strlen;

   grid_name_strlen = strlen(ggrid->name);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + grid_name_strlen + 1;

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   strncpy(str_buf, ggrid->name, grid_name_strlen);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_corner_exchange_init);
   ggrid->type_dep_data.local.tags.halo_corner_exchange_init = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_cell_exchange_init);
   ggrid->type_dep_data.local.tags.halo_cell_exchange_init = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_edge_exchange_init);
   ggrid->type_dep_data.local.tags.halo_edge_exchange_init = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_corner_exchange_init_ack);
   ggrid->type_dep_data.local.tags.halo_corner_exchange_init_ack = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_cell_exchange_init_ack);
   ggrid->type_dep_data.local.tags.halo_cell_exchange_init_ack = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_edge_exchange_init_ack);
   ggrid->type_dep_data.local.tags.halo_edge_exchange_init_ack = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_corner_exchange);
   ggrid->type_dep_data.local.tags.halo_corner_exchange = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_cell_exchange);
   ggrid->type_dep_data.local.tags.halo_cell_exchange = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_edge_exchange);
   ggrid->type_dep_data.local.tags.halo_edge_exchange = get_unique_comm_tag(*comm, str_buf);

   str_buf[grid_name_strlen] = '\0';
   strcat(str_buf, str_halo_finish);
   ggrid->type_dep_data.local.tags.halo_finish = get_unique_comm_tag(*comm, str_buf);

   free(str_buf);
}

void init_global_grid(struct global_grid * ggrid, struct communicator * comm,
                      struct local_grid_block ** blocks, unsigned num_local_blocks,
                      char * grid_name) {

   ggrid->type = LOCAL_GRID;
   ggrid->type_dep_data.local.num_local_blocks = num_local_blocks;
   ggrid->type_dep_data.local.local_blocks = malloc(num_local_blocks * sizeof(ggrid->type_dep_data.local.local_blocks[0]));
   memcpy(ggrid->type_dep_data.local.local_blocks, blocks, num_local_blocks * sizeof(ggrid->type_dep_data.local.local_blocks[0]));
   ggrid->comm = comm;
   ggrid->type_dep_data.local.init_counter.open_halo_fins = get_comm_size(*comm) - 1;
   ggrid->type_dep_data.local.init_counter.open_halo_acks = 0;
   ggrid->type_dep_data.local.init_counter.local_process_is_finished = 0;
   ggrid->name = malloc ((strlen(grid_name) + 1) * sizeof(ggrid->name[0]));
   strncpy(ggrid->name, grid_name, strlen(grid_name) + 1);

   generate_comm_tags(ggrid, comm);

   unsigned num_total_ranks;

   num_total_ranks = get_comm_size(*comm);

   ggrid->type_dep_data.local.halo_exchange_data = malloc(num_total_ranks *
      sizeof(ggrid->type_dep_data.local.halo_exchange_data[0]));

   unsigned i;

   for (i = 0; i < num_total_ranks; ++i)
      init_halo_exchange_data(ggrid->type_dep_data.local.halo_exchange_data + i);

   set_up_halo_request_handler(ggrid, comm);

   send_halo_request_to_remote(ggrid, comm);

   // indicate that all sends and receives for the halo exchange
   // initialisation are set up
   ggrid->type_dep_data.local.init_counter.local_process_is_finished = 1;

   // if the halo data receive acknowledgment handler
   // will not be able to send out finish messages
   if (ggrid->type_dep_data.local.init_counter.open_halo_acks == 0)
      send_halo_finish_messages(ggrid, comm);

   set_up_halo_finish_requests(ggrid, comm);
}

unsigned get_num_blocks(struct global_grid * ggrid) {

   if (ggrid->type == REMOTE_GRID) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   return ggrid->type_dep_data.local.num_local_blocks;
}

unsigned get_block_data_size(struct global_grid * ggrid, unsigned block_idx,
                             enum location data_location) {

   struct local_grid_block * block;

   block = ggrid->type_dep_data.local.local_blocks[block_idx];

   switch (data_location) {
      case CORNER:
         return get_num_grid_corners(*(block->grid));
      case CELL:
         return get_num_grid_cells(*(block->grid));
      case EDGE:
         return get_num_grid_edges(block->grid);
   };
}

unsigned const * get_global_ids(struct global_grid * ggrid, unsigned block_idx,
                                enum location data_location) {

   struct local_grid_block * block;

   block = ggrid->type_dep_data.local.local_blocks[block_idx];

   switch (data_location) {
      case CORNER:
         return block->corner.global_ids;
      case CELL:
         return block->cell.global_ids;
      case EDGE:
         return block->edge.global_ids;
   };
}

struct dep_list get_block_halo_points(struct global_grid * ggrid, unsigned block_idx,
                                      enum location data_location) {

   struct local_grid_block * block;

   block = ggrid->type_dep_data.local.local_blocks[block_idx];

   switch (data_location) {
      case CORNER:
         return block->corner.halo_points;
      case CELL:
         return block->cell.halo_points;
      case EDGE:
         return block->edge.halo_points;
   };
}

void get_global_id_block_ranges(struct local_grid_block block, unsigned * range,
                                enum location data_location) {

   unsigned const * global_ids;
   unsigned num_global_ids;

   switch (data_location) {
      case CORNER:
         num_global_ids = get_num_grid_corners(*(block.grid));
         global_ids = block.corner.global_ids;
         break;
      case CELL:
         num_global_ids = get_num_grid_cells(*(block.grid));
         global_ids = block.cell.global_ids;
         break;
      case EDGE:
         num_global_ids = get_num_grid_edges(block.grid);
         global_ids = block.edge.global_ids;
         break;
   };

   unsigned i;

   range[0] = global_ids[0], range[1] = global_ids[0];

   for (i = 1; i < num_global_ids; ++i) {

      if (global_ids[i] > range[1]) range[1] = global_ids[i];
      else if (global_ids[i] < range[0]) range[0] = global_ids[i];
   }
}

void get_global_id_ranges(struct global_grid * ggrid, unsigned * ranges,
                          enum location data_location) {

   if (ggrid->type == REMOTE_GRID) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   unsigned i;

   for (i = 0; i < ggrid->type_dep_data.local.num_local_blocks; ++i) {

      get_global_id_block_ranges(*(ggrid->type_dep_data.local.local_blocks[i]),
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

void get_matching_global_ids(struct global_grid * ggrid, unsigned block_idx,
                             enum location data_location, unsigned * index_range,
                             unsigned ** buffer, unsigned buffer_offset,
                             unsigned * data_size, unsigned * buffer_size,
                             unsigned include_remote_points) {

   unsigned const * global_ids;
   struct dep_list halo_points;
   unsigned num_global_ids;

   global_ids = get_global_ids(ggrid, block_idx, data_location);
   halo_points = get_block_halo_points(ggrid, block_idx, data_location);
   num_global_ids = get_block_data_size(ggrid, block_idx, data_location);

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

void match_global_ids(struct global_grid * ggrid, unsigned block_idx,
                      enum location data_location, unsigned const * global_ids,
                      unsigned num_global_ids, unsigned * matching_ids,
                      unsigned * matching_ids_idx, unsigned * num_matching_ids,
                      unsigned * local_ids, unsigned include_remote_points) {

   unsigned const * local_global_ids;
   struct dep_list halo_points;
   unsigned local_num_global_ids;

   local_global_ids = get_global_ids(ggrid, block_idx, data_location);
   halo_points = get_block_halo_points(ggrid, block_idx, data_location);
   local_num_global_ids = get_block_data_size(ggrid, block_idx, data_location);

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

unsigned get_halo_exchange_tag(struct global_grid ggrid, 
                               enum location data_location) {

   switch (data_location) {
      case CORNER:
         return ggrid.type_dep_data.local.tags.halo_corner_exchange;
      case CELL:
         return ggrid.type_dep_data.local.tags.halo_cell_exchange;
      case EDGE:
         return ggrid.type_dep_data.local.tags.halo_edge_exchange;
   }

   // TODO: requires proper error handling
   exit(EXIT_FAILURE);
   return -1;
}

void send_halo_data(struct global_grid ggrid, double ** data,
                    enum location data_location) {

   unsigned i, j, k;

   unsigned tag;

   tag = get_halo_exchange_tag(ggrid, data_location);

   unsigned max_send_buffer_size;

   max_send_buffer_size = 0;

   // for all processes in the communicator
   for (i = 0; i < get_comm_size(*(ggrid.comm)); ++i) {

      unsigned curr_buffer_size;

      switch (data_location) {
         case CORNER:
            curr_buffer_size = get_total_num_dependencies(
               ggrid.type_dep_data.local.halo_exchange_data[i].corners.send_points_per_block);
            break;
         case CELL:
            curr_buffer_size = get_total_num_dependencies(
               ggrid.type_dep_data.local.halo_exchange_data[i].cells.send_points_per_block);
            break;
         case EDGE:
            curr_buffer_size = get_total_num_dependencies(
               ggrid.type_dep_data.local.halo_exchange_data[i].edges.send_points_per_block);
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
      for (i = 0; i < get_comm_size(*(ggrid.comm)); ++i) {

         offset = 0;

         // for all local blocks
         for (j = 0; j < ggrid.type_dep_data.local.num_local_blocks; ++j) {

            // collect the respective data of the current local block

            unsigned num_curr_points;
            unsigned const * curr_points;
            unsigned * send_buffer_position;

            switch (data_location) {
               case CORNER:
                  send_buffer_position = ggrid.type_dep_data.local.halo_exchange_data[i].corners.send_buffer_position;
                  if (send_buffer_position == NULL)
                     continue;
                  num_curr_points = ggrid.type_dep_data.local.halo_exchange_data[i].corners.send_points_per_block.num_deps_per_element[j];
                  curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(ggrid.type_dep_data.local.halo_exchange_data[i].corners.send_points_per_block), j);
                  break;
               case CELL:
                  send_buffer_position = ggrid.type_dep_data.local.halo_exchange_data[i].cells.send_buffer_position;
                  if (send_buffer_position == NULL)
                     continue;
                  num_curr_points = ggrid.type_dep_data.local.halo_exchange_data[i].cells.send_points_per_block.num_deps_per_element[j];
                  curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(ggrid.type_dep_data.local.halo_exchange_data[i].cells.send_points_per_block), j);
                  break;
               case EDGE:
                  send_buffer_position = ggrid.type_dep_data.local.halo_exchange_data[i].edges.send_buffer_position;
                  if (send_buffer_position == NULL)
                     continue;
                  num_curr_points = ggrid.type_dep_data.local.halo_exchange_data[i].edges.send_points_per_block.num_deps_per_element[j];
                  curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(ggrid.type_dep_data.local.halo_exchange_data[i].edges.send_points_per_block), j);
                  break;
            }
            
            // for all points of the current local block that need to be sent
            for (k = 0; k < num_curr_points; ++k) {

               send_buffer[send_buffer_position[offset+k]] = data[j][curr_points[k]];
            }

            offset += num_curr_points;
         }

         // send respective data
         if (offset != 0)
            comm_bsend(send_buffer, offset, COMM_DBLE, i, tag, ggrid.comm);
      }

      free(send_buffer);
   }
}

void unpack_halo_data (struct global_grid ggrid, unsigned src_rank,
                       double * recv_buffer, double ** data,
                       enum location data_location) {

   unsigned offset, i, j;

   // for all local blocks
   for (i = 0, offset = 0; i < ggrid.type_dep_data.local.num_local_blocks; ++i) {

      unsigned num_curr_points;
      unsigned const * curr_points;

      switch (data_location) {
         case CORNER:
            if (ggrid.type_dep_data.local.halo_exchange_data[src_rank].corners.recv_points_per_block.num_elements == 0)
               continue;
            num_curr_points = ggrid.type_dep_data.local.halo_exchange_data[src_rank].corners.recv_points_per_block.num_deps_per_element[i];
            curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(ggrid.type_dep_data.local.halo_exchange_data[src_rank].corners.recv_points_per_block), i);
            break;
         case CELL:
            if (ggrid.type_dep_data.local.halo_exchange_data[src_rank].cells.recv_points_per_block.num_elements == 0)
               continue;
            num_curr_points = ggrid.type_dep_data.local.halo_exchange_data[src_rank].cells.recv_points_per_block.num_deps_per_element[i];
            curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(ggrid.type_dep_data.local.halo_exchange_data[src_rank].cells.recv_points_per_block), i);
            break;
         case EDGE:
            if (ggrid.type_dep_data.local.halo_exchange_data[src_rank].edges.recv_points_per_block.num_elements == 0)
               continue;
            num_curr_points = ggrid.type_dep_data.local.halo_exchange_data[src_rank].edges.recv_points_per_block.num_deps_per_element[i];
            curr_points = get_dependencies_of_element(*(struct const_dep_list*)&(ggrid.type_dep_data.local.halo_exchange_data[src_rank].edges.recv_points_per_block), i);
            break;
      }

      for (j = 0; j < num_curr_points; ++j) {

         data[i][curr_points[j]] = recv_buffer[offset + j];
      }

      offset += num_curr_points;
   }
}

unsigned get_max_recv_buffer_size(struct global_grid ggrid,
                                  enum location data_location) {

   unsigned i, max_recv_buffer_size;

   max_recv_buffer_size = 0;

   // for all processes in the communicator
   for (i = 0; i < get_comm_size(*(ggrid.comm)); ++i) {

      unsigned curr_buffer_size;

      switch (data_location) {
         case CORNER:
            curr_buffer_size = get_total_num_dependencies(ggrid.type_dep_data.local.halo_exchange_data[i].corners.recv_points_per_block);
            break;
         case CELL:
            curr_buffer_size = get_total_num_dependencies(ggrid.type_dep_data.local.halo_exchange_data[i].cells.recv_points_per_block);
            break;
         case EDGE:
            curr_buffer_size = get_total_num_dependencies(ggrid.type_dep_data.local.halo_exchange_data[i].edges.recv_points_per_block);
            break;
      }

      if (curr_buffer_size > max_recv_buffer_size)
         max_recv_buffer_size = curr_buffer_size;
   }

   return max_recv_buffer_size;
}

void recv_halo_data(struct global_grid ggrid, double ** data,
                    enum location data_location) {

   unsigned i;

   unsigned tag;

   tag = get_halo_exchange_tag(ggrid, data_location);

   unsigned max_recv_buffer_size;

   max_recv_buffer_size = get_max_recv_buffer_size(ggrid, data_location);

   if (max_recv_buffer_size > 0) {

      double * recv_buffer;

      recv_buffer = malloc(max_recv_buffer_size * sizeof(*recv_buffer));

      // for all processes in the communicator
      for (i = 0; i < get_comm_size(*(ggrid.comm)); ++i) {

         unsigned curr_num_halo_points;

         switch (data_location) {
            case CORNER:
               curr_num_halo_points = get_total_num_dependencies(ggrid.type_dep_data.local.halo_exchange_data[i].corners.recv_points_per_block);
               break;
            case CELL:
               curr_num_halo_points = get_total_num_dependencies(ggrid.type_dep_data.local.halo_exchange_data[i].cells.recv_points_per_block);
               break;
            case EDGE:
               curr_num_halo_points = get_total_num_dependencies(ggrid.type_dep_data.local.halo_exchange_data[i].edges.recv_points_per_block);
               break;
         }
      
         if (0 == curr_num_halo_points)
            continue;

         // receive data
         comm_recv(recv_buffer, &curr_num_halo_points, COMM_DBLE, i, tag, ggrid.comm);

         // unpack data
         unpack_halo_data(ggrid, i, recv_buffer, data, data_location);
      }

      free(recv_buffer);
   }
}

struct recv_halo_data_async_callback_data {

   struct global_grid ggrid;
   double ** data;
   enum location data_location;
};

void recv_halo_data_async_callback(struct communicator * comm,
                                   struct comm_message msg,
                                   void * user_data) {

   struct recv_halo_data_async_callback_data * data;

   data = user_data;

   unpack_halo_data(data->ggrid, msg.src_rank, msg.buffer,
                    data->data, data->data_location);

   free(data);
}

void recv_halo_data_async_callback_cancel(struct communicator * comm,
                                          void * user_data) {

   free(user_data);
}

void recv_halo_data_async(struct global_grid ggrid, double ** data,
                    enum location data_location) {

   unsigned i;

   unsigned tag;

   tag = get_halo_exchange_tag(ggrid, data_location);

   // for all processes in the communicator
   for (i = 0; i < get_comm_size(*(ggrid.comm)); ++i) {

      unsigned curr_num_halo_points;

      switch (data_location) {
         case CORNER:
            curr_num_halo_points = get_total_num_dependencies(
               ggrid.type_dep_data.local.halo_exchange_data[i].corners.recv_points_per_block);
            break;
         case CELL:
            curr_num_halo_points = get_total_num_dependencies(
               ggrid.type_dep_data.local.halo_exchange_data[i].cells.recv_points_per_block);
            break;
         case EDGE:
            curr_num_halo_points = get_total_num_dependencies(
               ggrid.type_dep_data.local.halo_exchange_data[i].edges.recv_points_per_block);
            break;
      }
   
      if (0 == curr_num_halo_points)
         continue;

      struct recv_halo_data_async_callback_data * user_data;

      user_data = malloc(1 * sizeof(*user_data));

      user_data->ggrid = ggrid;
      user_data->data = data;
      user_data->data_location = data_location;

      // receive data
      comm_recv_callback(curr_num_halo_points, COMM_DBLE, i,
                         tag, ggrid.comm, user_data,
                         recv_halo_data_async_callback,
                         recv_halo_data_async_callback_cancel);
   }
}

void update_halo_data(struct global_grid ggrid, double ** data,
                      enum location data_location) {

   if (ggrid.type == REMOTE_GRID) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   send_halo_data(ggrid, data, data_location);

   recv_halo_data(ggrid, data, data_location);
}

void update_halo_data_async(struct global_grid ggrid, double ** data,
                            enum location data_location) {

   if (ggrid.type == REMOTE_GRID) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   send_halo_data(ggrid, data, data_location);
   recv_halo_data_async(ggrid, data, data_location);
}

void update_halo_data_sync(struct global_grid ggrid, enum location data_location) {

   comm_wait(ggrid.comm, get_halo_exchange_tag(ggrid, data_location));
}

void enddef_global_grid(struct global_grid ggrid) {

   if (ggrid.type == REMOTE_GRID) {

      // TODO: requires proper error handling
      exit(EXIT_FAILURE);
   }

   // wait until all local initialisation processes are finished
   comm_wait(ggrid.comm, ggrid.type_dep_data.local.tags.halo_corner_exchange_init_ack);
   comm_wait(ggrid.comm, ggrid.type_dep_data.local.tags.halo_cell_exchange_init_ack);
   comm_wait(ggrid.comm, ggrid.type_dep_data.local.tags.halo_edge_exchange_init_ack);
   
   // wait until all processes are finished
   comm_wait(ggrid.comm, ggrid.type_dep_data.local.tags.halo_finish);

   // cancel request set up by "set_up_halo_request_handler"
   comm_cancel_recv(ggrid.comm, ggrid.type_dep_data.local.tags.halo_corner_exchange_init);
   comm_cancel_recv(ggrid.comm, ggrid.type_dep_data.local.tags.halo_cell_exchange_init);
   comm_cancel_recv(ggrid.comm, ggrid.type_dep_data.local.tags.halo_edge_exchange_init);
}

void free_local_grid_block(struct local_grid_block * block) {

   free_dep_list(&(block->corner.halo_points));
   free_dep_list(&(block->cell.halo_points));
   free_dep_list(&(block->edge.halo_points));
}

void free_exchange_data(struct exchange_data * data) {

   free_dep_list(&(data->recv_points_per_block));
   free_dep_list(&(data->send_points_per_block));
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

void free_global_grid(struct global_grid * ggrid) {

   if (ggrid->type == LOCAL_GRID) {

      unsigned i;

      for (i = 0; i < ggrid->type_dep_data.local.num_local_blocks; ++i)
         free_local_grid_block(ggrid->type_dep_data.local.local_blocks[i]);

      free(ggrid->type_dep_data.local.local_blocks);

      free_halo_exchange_data(ggrid->type_dep_data.local.halo_exchange_data,
                              get_comm_size(*(ggrid->comm)));
      free(ggrid->type_dep_data.local.halo_exchange_data);
   }

   free(ggrid->name);
}

void init_remote_global_grid(struct global_grid * ggrid, char * grid_name) {

   ggrid->type = REMOTE_GRID;
   ggrid->comm = NULL;
   ggrid->name = malloc ((strlen(grid_name) + 1) * sizeof(ggrid->name[0]));
   strncpy(ggrid->name, grid_name, strlen(grid_name) + 1);
}
