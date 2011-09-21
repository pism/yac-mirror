#include <stdlib.h>
#include <string.h>

#include "domain.h"
#include "communicator.h"
#include "utils.h"
#include "data_exchange.h"
#include "halo_data_exchange.h"
#include "points.h"

void get_matching_local_points(struct subdomain subdomain,
                               enum location data_location,
                               unsigned * global_ids,
                               unsigned num_global_ids,
                               unsigned * found_local_ids,
                               unsigned * num_found_points,
                               unsigned * buffer_position) {

   unsigned num_local_points;
   struct global_mapping mapping;

   switch (data_location) {

      case (CORNER):
         num_local_points = get_num_grid_corners(*(subdomain.grid));
         mapping = subdomain.corner;
         break;
      case (CELL):
         num_local_points = get_num_grid_cells(*(subdomain.grid));
         mapping = subdomain.cell;
         break;
      case (EDGE):
         num_local_points = get_num_grid_edges(subdomain.grid);
         mapping = subdomain.edge;
         break;
   };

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

unsigned get_num_halo_points(struct subdomain subdomain, enum location data_location,
                             unsigned rank) {

   struct dep_list * halo_points;

   switch (data_location) {

      case (CORNER):
         halo_points = &(subdomain.corner.halo_points);
         break;
      case (CELL):
         halo_points = &(subdomain.cell.halo_points);
         break;
      case (EDGE):
         halo_points = &(subdomain.edge.halo_points);
         break;
   };

   if (halo_points->num_elements == 0)
      return 0;

   return halo_points->num_deps_per_element[rank];
}

void get_halo_points(struct subdomain subdomain, enum location data_location,
                     unsigned * global_ids, unsigned * local_ids, unsigned rank) {

   struct global_mapping mapping;

   switch (data_location) {

      case (CORNER):
         mapping = subdomain.corner;
         break;
      case (CELL):
         mapping = subdomain.cell;
         break;
      case (EDGE):
         mapping = subdomain.edge;
         break;
   };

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

//void init_subdomain_reg2d(struct subdomain * subdomain,
//                          struct grid * grid;
//                          unsigned global_offsets[2]);

void init_domain(struct domain * domain, struct communicator * comm,
                 struct subdomain ** subdomains, unsigned num_local_subdomains,
                 char * domain_name) {

   domain->num_subdomains = num_local_subdomains;
   domain->subdomains = malloc(num_local_subdomains * sizeof(domain->subdomains[0]));
   memcpy(domain->subdomains, subdomains, num_local_subdomains * sizeof(domain->subdomains[0]));
   domain->comm = comm;
   domain->name = malloc ((strlen(domain_name) + 1) * sizeof(domain->name[0]));
   strncpy(domain->name, domain_name, strlen(domain_name) + 1);

   init_halo_data_exchange(domain, CORNER);
   init_halo_data_exchange(domain, CELL);
   init_halo_data_exchange(domain, EDGE);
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

static void check_array_size(unsigned ** array, unsigned * curr_array_size,
                             unsigned requested_size) {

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

void update_halo_data(struct domain domain, double ** data,
                      enum location data_location) {

   switch (data_location) {
      case CORNER:
         exchange_data_put(domain.halo_exchange.corners, data);
         exchange_data_get(domain.halo_exchange.corners, data);
         break;
      case CELL:
         exchange_data_put(domain.halo_exchange.cells, data);
         exchange_data_get(domain.halo_exchange.cells, data);
         break;
      case EDGE:
         exchange_data_put(domain.halo_exchange.edges, data);
         exchange_data_get(domain.halo_exchange.edges, data);
         break;
   }
}

void update_halo_data_async(struct domain domain, double ** data,
                            enum location data_location) {

   switch (data_location) {
      case CORNER:
         exchange_data_put(domain.halo_exchange.corners, data);
         exchange_data_get_async(domain.halo_exchange.corners, data);
         break;
      case CELL:
         exchange_data_put(domain.halo_exchange.cells, data);
         exchange_data_get_async(domain.halo_exchange.cells, data);
         break;
      case EDGE:
         exchange_data_put(domain.halo_exchange.edges, data);
         exchange_data_get_async(domain.halo_exchange.edges, data);
         break;
   }
}

void update_halo_data_sync(struct domain domain, enum location data_location) {

   switch (data_location) {
      case CORNER:
         exchange_data_sync(domain.halo_exchange.corners);
         break;
      case CELL:
         exchange_data_sync(domain.halo_exchange.cells);
         break;
      case EDGE:
         exchange_data_sync(domain.halo_exchange.edges);
         break;
   }
}

void enddef_domain(struct domain * domain) {

   enddef_data_exchange(&(domain->halo_exchange.corners));
   enddef_data_exchange(&(domain->halo_exchange.cells));
   enddef_data_exchange(&(domain->halo_exchange.edges));
}

void free_subdomain(struct subdomain * subdomain) {

   free_dep_list(&(subdomain->corner.halo_points));
   free_dep_list(&(subdomain->cell.halo_points));
   free_dep_list(&(subdomain->edge.halo_points));
}

void free_domain(struct domain * domain) {

   unsigned i;

   for (i = 0; i < domain->num_subdomains; ++i)
      free_subdomain(domain->subdomains[i]);

   free(domain->subdomains);

   free_data_exchange(&(domain->halo_exchange.corners));
   free_data_exchange(&(domain->halo_exchange.cells));
   free_data_exchange(&(domain->halo_exchange.edges));

   free(domain->name);
}
