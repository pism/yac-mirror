#include <stdlib.h>
#include <string.h>

#include "domain.h"
#include "communicator.h"
#include "utils.h"
#include "data_exchange.h"
#include "halo_data_exchange.h"
#include "points.h"
#include "geometry.h"

// transforms the is_on_rank and global_ids array into a dependency list, which
// contains for each rank the local ids of the halo points on that rank
// this is stored in global_mapping.halo_points
void init_halo_data(unsigned const * is_on_rank, unsigned num_total_ranks, 
                    int const * global_ids, unsigned data_size,
                    struct dep_list * halo_data) {

   unsigned * num_halo_points_per_rank;

   num_halo_points_per_rank = calloc(num_total_ranks, sizeof(*num_halo_points_per_rank));

   unsigned i;
   unsigned num_total_halo_poins;

   num_total_halo_poins = 0;

   // count the number of halo points per rank
   for (i = 0; i < data_size; ++i) {

      if (is_on_rank[i] != -1) {

         num_halo_points_per_rank[is_on_rank[i]]++;
         num_total_halo_poins++;
      }
   }

   unsigned * rank_offsets;
   
   rank_offsets = malloc(num_total_ranks * sizeof(*rank_offsets));

   rank_offsets[0] = 0;

   // compute the offsets for each rank (prescan)
   for (i = 1; i < num_total_ranks; ++i) {

      rank_offsets[i] = rank_offsets[i-1] + num_halo_points_per_rank[i-1];
   }

   unsigned * rank_to_point_dependency;

   rank_to_point_dependency = malloc(num_total_halo_poins * sizeof(*rank_to_point_dependency));

   // store the local ids for the halo points
   for (i = 0; i < data_size; ++i) {

      if (is_on_rank[i] != -1) {

         rank_to_point_dependency[rank_offsets[is_on_rank[i]]++] = i;
      }
   }

   free(rank_offsets);

   // generate the dependency list
   set_dependencies(halo_data, num_total_ranks,
                    num_halo_points_per_rank, rank_to_point_dependency);
}

void init_subdomain_unstruct(struct subdomain * subdomain,
                             struct grid * grid,
                             struct communicator comm,
                             int * global_corner_ids,
                             unsigned * corner_is_on_rank,
                             int * global_cell_ids,
                             unsigned * cell_is_on_rank,
                             int * global_edge_ids,
                             unsigned * edge_is_on_rank) {

   subdomain->grid = grid;
   subdomain->corner.global_ids = global_corner_ids;
   subdomain->cell.global_ids   = global_cell_ids;
   subdomain->edge.global_ids   = global_edge_ids;

   // if the global ids of the corners are provied
   if (global_corner_ids != NULL && corner_is_on_rank != NULL) {

      init_halo_data(corner_is_on_rank, get_comm_size(comm), global_corner_ids,
                     get_num_grid_corners(*grid),
                     &(subdomain->corner.halo_points));
   } else {
      init_dep_list(&(subdomain->corner.halo_points));
   }

   // if the global ids of the cells are provied
   if (global_cell_ids != NULL && cell_is_on_rank != NULL) {

      init_halo_data(cell_is_on_rank, get_comm_size(comm), global_cell_ids,
                     get_num_grid_cells(*grid), &(subdomain->cell.halo_points));
   } else {
      init_dep_list(&(subdomain->cell.halo_points));
   }

   // if the global ids of the edges are provided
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
                     int * global_ids, unsigned * local_ids, unsigned rank) {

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

      if (global_ids != NULL)
         global_ids[i] = mapping.global_ids[halo_points[i]];
      if (local_ids != NULL)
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

   // generate halo exchange data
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
      default:
         return -1;
   };
}

int const * get_global_ids(struct domain * domain, unsigned subdomain_idx,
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
      default:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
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
      default:
         // TODO: requires proper error handling
         exit(EXIT_FAILURE);
   };
}

// returns the min and max of the global ids of the given subdomain
void get_global_id_subdomain_ranges(struct subdomain subdomain, int * range,
                                    enum location data_location) {

   int const * global_ids;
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

void get_global_id_ranges(struct domain * domain, int * ranges,
                          enum location data_location) {

   unsigned i;

   for (i = 0; i < domain->num_subdomains; ++i) {

      get_global_id_subdomain_ranges(*(domain->subdomains[i]),
                                     ranges + 2 * i, data_location);
   }
}

// routine dynamically increases allocated memory if necessary
static void check_array_size(int ** array, unsigned * curr_array_size,
                             unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

void get_matching_global_ids(struct domain * domain, unsigned subdomain_idx,
                             enum location data_location, int * index_range,
                             int ** buffer, unsigned buffer_offset,
                             unsigned * data_size, unsigned * buffer_size,
                             unsigned include_remote_points) {

   int const * global_ids;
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
                      enum location data_location, int const * global_ids,
                      unsigned num_global_ids, int * matching_ids,
                      unsigned * matching_ids_idx, unsigned * num_matching_ids,
                      unsigned * local_ids, unsigned include_remote_points) {

   int const * local_global_ids;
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
               if (local_ids != NULL)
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

void get_subdomain_extents(struct domain domain,
                           struct bounding_circle * extents) {

   unsigned i;

   for (i = 0; i < domain.num_subdomains; ++i) {

      get_grid_bounding_circle(*(domain.subdomains[i]->grid), extents+i);
   }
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

void get_matching_domain_cells(struct domain domain,
                               struct bounding_circle extent,
                               struct grid_cell ** matching_cells,
                               unsigned * curr_matching_cells_array_size,
                               int ** global_ids,
                               unsigned * curr_global_ids_array_size,
                               unsigned * num_matching_cells) {

   unsigned i, j;
   unsigned offset;

   offset = 0;

   for (i = 0; i < domain.num_subdomains; ++i) {

      unsigned curr_num_matching_cells;

      get_matching_grid_cells(domain.subdomains[i]->grid, extent, matching_cells,
                              curr_matching_cells_array_size, (unsigned**)global_ids,
                              curr_global_ids_array_size, &curr_num_matching_cells,
                              offset);

      // translate the local ids returned by get_matching_grid_cells into global ones
      for (j = 0; j < curr_num_matching_cells; ++j)
         (*global_ids)[offset+j] =
            domain.subdomains[i]->cell.global_ids[(*(unsigned**)global_ids)[offset+j]];

      offset += curr_num_matching_cells;
   }

   *num_matching_cells = offset;
}
