/**
 * @file domain.c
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
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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

#include "utils.h"
#include "domain.h"
#include "communicator.h"
#include "dep_list.h"
#include "points.h"
#include "geometry.h"
#include "ensure_array_size.h"

static int compare_uint (const void * a, const void * b) {
  return ( *(unsigned*)a - *(unsigned*)b );
}

// transforms the is_on_rank and global_ids array into a dependency list, which
// contains for each rank the local ids of the halo points on that rank
// this is stored in global_mapping.halo_points
static
void init_halo_data(unsigned const * is_on_rank, unsigned num_total_ranks, 
                    unsigned data_size, struct dep_list * halo_data) {

   unsigned * num_halo_points_per_rank;

   num_halo_points_per_rank = calloc(num_total_ranks,
                                     sizeof(*num_halo_points_per_rank));

   unsigned i;
   unsigned num_total_halo_poins;

   num_total_halo_poins = 0;

   // count the number of halo points per rank
   for (i = 0; i < data_size; ++i) {

      if (is_on_rank[i] != (unsigned)-1) {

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

   rank_to_point_dependency = malloc(num_total_halo_poins *
                                     sizeof(*rank_to_point_dependency));

   // store the local ids for the halo points
   for (i = 0; i < data_size; ++i) {

      if (is_on_rank[i] != (unsigned)-1) {

         rank_to_point_dependency[rank_offsets[is_on_rank[i]]++] = i;
      }
   }

   free(rank_offsets);

   // generate the dependency list
   yac_set_dependencies(halo_data, num_total_ranks,
                        num_halo_points_per_rank, rank_to_point_dependency);
}

static
void init_subdomain_unstruct_data(struct subdomain * subdomain,
                                  struct grid * grid,
                                  int * global_corner_ids,
                                  unsigned * global_corner_ranks,
                                  int * global_cell_ids,
                                  unsigned * global_cell_ranks,
                                  int * global_edge_ids,
                                  unsigned * global_edge_ranks) {

   subdomain->grid = grid;
   subdomain->corner.global_ids = global_corner_ids;
   subdomain->cell.global_ids   = global_cell_ids;
   subdomain->edge.global_ids   = global_edge_ids;
   subdomain->global_ids_by_user = 1;
   subdomain->grid_by_user = 1;
   yac_init_dep_list(&(subdomain->corner.halo_points));
   yac_init_dep_list(&(subdomain->cell.halo_points));
   yac_init_dep_list(&(subdomain->edge.halo_points));
   subdomain->corner.global_ranks = global_corner_ranks;
   subdomain->cell.global_ranks = global_cell_ranks;
   subdomain->edge.global_ranks = global_edge_ranks;
}

void yac_init_subdomain_unstruct(struct subdomain * subdomain,
                                 struct grid * grid,
                                 struct communicator * comm,
                                 int * global_corner_ids,
                                 unsigned * corner_is_on_rank,
                                 int * global_cell_ids,
                                 unsigned * cell_is_on_rank,
                                 int * global_edge_ids,
                                 unsigned * edge_is_on_rank) {

   init_subdomain_unstruct_data(
      subdomain, grid, global_corner_ids, corner_is_on_rank,
      global_cell_ids, cell_is_on_rank, global_edge_ids, edge_is_on_rank);

   // if the global ids of the corners are provided
   if (global_corner_ids != NULL && corner_is_on_rank != NULL)
      init_halo_data(corner_is_on_rank, yac_get_comm_size(comm),
                     yac_get_num_grid_corners(grid),
                     &(subdomain->corner.halo_points));

   // if the global ids of the cells are provided
   if (global_cell_ids != NULL && cell_is_on_rank != NULL)
      init_halo_data(cell_is_on_rank, yac_get_comm_size(comm),
                     yac_get_num_grid_cells(grid),
                     &(subdomain->cell.halo_points));

   // if the global ids of the edges are provided
   if (global_edge_ids != NULL && edge_is_on_rank != NULL)
      init_halo_data(edge_is_on_rank, yac_get_comm_size(comm),
                     yac_get_num_grid_edges(grid),
                     &(subdomain->edge.halo_points));

   yac_get_grid_bounding_circle(grid, &(subdomain->extent));
}

unsigned yac_get_num_total_halo_points(struct domain * domain,
                                       unsigned subdomain_idx,
                                       enum yac_location data_location) {

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   struct dep_list * halo_points;

   switch (data_location) {

      case (CORNER):
         halo_points = &(subdomain->corner.halo_points);
         break;
      case (CELL):
         halo_points = &(subdomain->cell.halo_points);
         break;
      case (EDGE):
         halo_points = &(subdomain->edge.halo_points);
         break;
      default:
         yac_internal_abort_message("ERROR: invalid data location (get_num_halo_points)\n",
                                    __FILE__, __LINE__);
         exit(EXIT_FAILURE);
   };

   if (halo_points->num_elements == 0)
      return 0;

   return yac_get_total_num_dependencies(*halo_points);
}

struct communicator * yac_get_domain_comm(struct domain * domain) {

   return domain->comm;
}

void yac_get_halo_points(struct domain * domain, unsigned subdomain_idx,
                         enum yac_location data_location, int * global_ids,
                         unsigned * local_ids, unsigned rank) {

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   struct global_mapping mapping;

   switch (data_location) {

      case (CORNER):
         mapping = subdomain->corner;
         break;
      case (CELL):
         mapping = subdomain->cell;
         break;
      case (EDGE):
         mapping = subdomain->edge;
         break;
      default:
         yac_internal_abort_message("ERROR: invalid data location "
                                    "(yac_get_halo_points)\n", __FILE__,
                                    __LINE__);
         exit(EXIT_FAILURE);
   };

   unsigned const * halo_points;
   unsigned num_halo_points;

   halo_points = yac_get_dependencies_of_element(mapping.halo_points, rank);
   num_halo_points = mapping.halo_points.num_deps_per_element[rank];

   unsigned i;

   if (local_ids != NULL)
     memcpy(local_ids, halo_points, num_halo_points * sizeof(*local_ids));

   for (i = 0; i < num_halo_points; ++i) {

      if (global_ids != NULL)
         global_ids[i] = mapping.global_ids[halo_points[i]];
   }
}

void yac_get_non_halo_points(struct domain * domain, unsigned subdomain_idx,
                             enum yac_location data_location, int * global_ids) {

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   struct global_mapping mapping;

   switch (data_location) {

      case (CORNER):
         mapping = subdomain->corner;
         break;
      case (CELL):
         mapping = subdomain->cell;
         break;
      case (EDGE):
         mapping = subdomain->edge;
         break;
      default:
         yac_internal_abort_message("ERROR: invalid data location "
                                    "(yac_get_halo_points)\n", __FILE__,
                                    __LINE__);
         exit(EXIT_FAILURE);
   };

   unsigned num_points = yac_get_subdomain_data_size(domain, subdomain_idx,
                                                     data_location);

   for (unsigned i = 0, j = 0; i < num_points; ++i)
      if (mapping.global_ranks[i] == (unsigned)-1)
        global_ids[j++] = mapping.global_ids[i];
}

//void init_subdomain_reg2d(struct subdomain * subdomain,
//                          struct grid * grid;
//                          unsigned global_offsets[2]);

static
void init_domain_data(struct domain * domain, struct communicator * comm,
                      struct subdomain ** subdomains, unsigned num_local_subdomains,
                      char * domain_name) {

   domain->num_subdomains = num_local_subdomains;
   if (num_local_subdomains == 0) {
      domain->subdomains = NULL;
   } else {
      domain->subdomains = malloc(num_local_subdomains * sizeof(domain->subdomains[0]));
      memcpy(domain->subdomains, subdomains, num_local_subdomains * sizeof(domain->subdomains[0]));
   }
   domain->comm = comm;
   if (domain_name != NULL) {
      domain->name = malloc ((strlen(domain_name) + 1) * sizeof(domain->name[0]));
      strncpy(domain->name, domain_name, strlen(domain_name) + 1);
   } else {
      domain->name = NULL;
   }
   domain->subdomains_by_user = 1;
}

void yac_init_domain(struct domain * domain, struct communicator * comm,
                     struct subdomain ** subdomains, unsigned num_local_subdomains,
                     char * domain_name) {

   init_domain_data(domain, comm, subdomains, num_local_subdomains, domain_name);

}

unsigned yac_get_num_subdomains(struct domain * domain) {

   return domain->num_subdomains;
}

unsigned yac_get_subdomain_data_size(struct domain * domain, unsigned subdomain_idx,
                                     enum yac_location data_location) {

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   switch (data_location) {
      case CORNER:
         return yac_get_num_grid_corners(subdomain->grid);
      case CELL:
         return yac_get_num_grid_cells(subdomain->grid);
      case EDGE:
         return yac_get_num_grid_edges(subdomain->grid);
      default:
         return -1;
   };
}

struct grid * yac_get_subdomain_grid(struct domain domain, unsigned subdomain_idx) {

   if (subdomain_idx >= domain.num_subdomains) {

      yac_internal_abort_message ( "ERROR: subdomain index too large", __FILE__, __LINE__ );

   }

   return domain.subdomains[subdomain_idx]->grid;
}

int const * yac_get_global_ids(struct domain * domain, unsigned subdomain_idx,
                               enum yac_location data_location) {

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
         yac_internal_abort_message ( "ERROR: data location must be one of CORNER/EDGE/CELL.", __FILE__, __LINE__ );
         break;
   };

   // routine will never reach this points
   return NULL;
}

unsigned const * yac_get_global_ranks(struct domain * domain,
                                      unsigned subdomain_idx,
                                      enum yac_location data_location) {

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   switch (data_location) {
      case CORNER:
         return subdomain->corner.global_ranks;
      case CELL:
         return subdomain->cell.global_ranks;
      case EDGE:
         return subdomain->edge.global_ranks;
      default:
         yac_internal_abort_message ( "ERROR: data location must be one of CORNER/EDGE/CELL.", __FILE__, __LINE__ );
         break;
   };

   // routine will never reach this points
   return NULL;
}

unsigned yac_is_halo_value(struct domain * domain, unsigned subdomain_idx,
                           enum yac_location location, unsigned local_id,
                           unsigned * rank) {

   if (subdomain_idx >= domain->num_subdomains)
      yac_internal_abort_message("ERROR: subdomain index too large",
                                 __FILE__, __LINE__);

   struct subdomain * subdomain;

   subdomain = domain->subdomains[subdomain_idx];

   unsigned * global_ranks;

   switch (location) {
      case CORNER:
         global_ranks = subdomain->corner.global_ranks;
         break;
      case CELL:
         global_ranks = subdomain->cell.global_ranks;
         break;
      case EDGE:
         global_ranks = subdomain->edge.global_ranks;
         break;
      default:
         yac_internal_abort_message(
            "ERROR: data location must be one of CORNER/EDGE/CELL.",
            __FILE__, __LINE__);
         exit(EXIT_FAILURE);
   }

   if (global_ranks[local_id] == (unsigned)-1) return 0;

   if (rank != NULL) *rank = global_ranks[local_id];
   return 1;
}

static struct dep_list
get_subdomain_halo_points(struct domain * domain, unsigned subdomain_idx,
                          enum yac_location data_location) {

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
         yac_internal_abort_message(
            "ERROR: data location must be one of CORNER/EDGE/CELL.",
            __FILE__, __LINE__ );
         break;
   };

   // routine will never reach this points
   exit(EXIT_FAILURE);
}

void yac_match_global_ids(struct domain * domain, unsigned subdomain_idx,
                          enum yac_location data_location,
                          int const * global_ids, unsigned num_global_ids,
                          int * matching_ids, unsigned * matching_ids_idx,
                          unsigned * num_matching_ids, unsigned * local_ids,
                          unsigned include_remote_points) {

   int const * local_global_ids;
   unsigned const * local_global_ranks;
   unsigned local_num_global_ids;

   local_global_ids = yac_get_global_ids(domain, subdomain_idx, data_location);
   local_global_ranks = yac_get_global_ranks(domain, subdomain_idx,
                                             data_location);
   local_num_global_ids = yac_get_subdomain_data_size(domain, subdomain_idx,
                                                      data_location);

   if (local_global_ids == NULL)
     yac_internal_abort_message ( "ERROR: Invalid global/local ID", __FILE__, __LINE__ );

   *num_matching_ids = 0;

   if (num_global_ids == 0) return;

   // for all local global ids
   for (unsigned j = 0, i = 0; j < local_num_global_ids; ++j) {

      for (; global_ids[i] < local_global_ids[j] && i < num_global_ids-1; ++i);
      for (; global_ids[i] > local_global_ids[j] && i > 0; --i);
      for (; i > 0 && global_ids[i] == global_ids[i-1]; --i);

      if (global_ids[i] == local_global_ids[j]) {
         if (include_remote_points || (local_global_ranks[j] == (unsigned)-1)) {
            do {
               if (matching_ids != NULL)
                  matching_ids[*num_matching_ids] = global_ids[i];
               if (matching_ids_idx != NULL)
                  matching_ids_idx[*num_matching_ids] = i;
               if (local_ids != NULL)
                  local_ids[*num_matching_ids] = j;
               ++*num_matching_ids;
            } while (i < num_global_ids-1 &&
                     global_ids[++i] == local_global_ids[j]);
         }
      }
   }
}

void yac_enddef_domain(struct domain * domain) {

  return;
}

void yac_get_subdomain_extents(struct domain domain,
                               struct bounding_circle * extents) {

   for (unsigned i = 0; i < domain.num_subdomains; ++i)
      extents[i] = domain.subdomains[i]->extent;
}

static
void free_subdomain(struct subdomain * subdomain) {

   yac_free_dep_list(&(subdomain->corner.halo_points));
   yac_free_dep_list(&(subdomain->cell.halo_points));
   yac_free_dep_list(&(subdomain->edge.halo_points));

   if (!subdomain->global_ids_by_user) {

      free(subdomain->corner.global_ranks);
      free(subdomain->cell.global_ranks);
      free(subdomain->edge.global_ranks);

      free(subdomain->corner.global_ids);
      free(subdomain->cell.global_ids);
      free(subdomain->edge.global_ids);
   }

   if (!subdomain->grid_by_user)
      yac_delete_grid(subdomain->grid);
}

void yac_free_domain(struct domain * domain) {

   unsigned i;

   for (i = 0; i < domain->num_subdomains; ++i)
      free_subdomain(domain->subdomains[i]);

   if(!domain->subdomains_by_user && domain->num_subdomains)
      free(domain->subdomains[0]);

   free(domain->subdomains);

   free(domain->name);
}

void yac_get_matching_domain_cells(struct domain domain,
                                   struct bounding_circle extent,
                                   struct grid_cell ** matching_cells,
                                   unsigned * curr_matching_cells_array_size,
                                   int ** global_ids,
                                   unsigned * curr_global_ids_array_size,
                                   unsigned * num_matching_cells,
                                   unsigned offset) {

   unsigned i, j;

   unsigned offset_temp;

   offset_temp = offset;

   for (i = 0; i < domain.num_subdomains; ++i) {

      unsigned curr_num_matching_cells;

      yac_get_matching_grid_cells(domain.subdomains[i]->grid, extent, matching_cells,
                                  curr_matching_cells_array_size, (unsigned**)global_ids,
                                  curr_global_ids_array_size, &curr_num_matching_cells,
                                  offset);

      if (global_ids != NULL) {
         // translate the local ids returned by get_matching_grid_cells into global ones
         for (j = 0; j < curr_num_matching_cells; ++j)
            (*global_ids)[offset+j] =
               domain.subdomains[i]->cell.global_ids[(*(unsigned**)global_ids)[offset+j]];
      }

      offset += curr_num_matching_cells;
   }

   *num_matching_cells = offset - offset_temp;
}

void yac_get_matching_domain_neighbours(struct domain domain,
                                        struct bounding_circle extent,
                                        unsigned ** ranks,
                                        unsigned * curr_ranks_array_size,
                                        unsigned * num_ranks,
                                        unsigned offset) {

  unsigned comm_size = yac_get_comm_size(domain.comm);
  unsigned comm_rank = yac_get_comm_rank(domain.comm);

  unsigned * rank_mask = calloc(comm_size, sizeof(*rank_mask));

  unsigned * local_ids = NULL;
  unsigned curr_local_ids_array_size = 0;
  unsigned num_matching_cells;

  for (unsigned i = 0; i < domain.num_subdomains; ++i) {

    yac_get_matching_grid_cells(domain.subdomains[i]->grid, extent, NULL,
                                0, &local_ids, &curr_local_ids_array_size,
                                &num_matching_cells, 0);

    for (unsigned j = 0; j < num_matching_cells; ++j)
      if (domain.subdomains[i]->cell.global_ranks[local_ids[j]] != -1)
        rank_mask[domain.subdomains[i]->cell.global_ranks[local_ids[j]]] = 1;
  }

  rank_mask[comm_rank] = 0;

  unsigned tmp_num_ranks = 0;
  for (unsigned i = 0; i < comm_size; ++i)
    tmp_num_ranks += rank_mask[i];

  ENSURE_ARRAY_SIZE(*ranks, *curr_ranks_array_size, offset + tmp_num_ranks);
  *num_ranks = 0;

  for (unsigned i = 0; i < comm_size; ++i) {
    if (rank_mask[i] != 0) {
      (*ranks)[offset + *num_ranks] = i;
      ++*num_ranks;
    }
  }

  free(local_ids);
  free(rank_mask);
}

static void
pack_subdomain_data(struct global_mapping mapping,
                    unsigned num_subgrid_points, unsigned * selected_local_ids,
                    int ** int_buf, unsigned int_buf_offset,
                    unsigned * int_buf_data_size, unsigned * int_buf_size) {

   if (mapping.global_ids == NULL) num_subgrid_points = 0;

   ENSURE_ARRAY_SIZE(*int_buf, *int_buf_size,
                     int_buf_offset + 2 * num_subgrid_points + 1);

   // pack the global ids
   (*int_buf)[int_buf_offset++] = num_subgrid_points;
   for (unsigned i = 0; i < num_subgrid_points; ++i)
      (*int_buf)[int_buf_offset++] = mapping.global_ids[selected_local_ids[i]];
   for (unsigned i = 0; i < num_subgrid_points; ++i)
      (*int_buf)[int_buf_offset++] = mapping.global_ranks[selected_local_ids[i]];

   *int_buf_data_size = 1 + 2 * num_subgrid_points;
}

static
void pack_subdomain(struct subdomain * subdomain, unsigned * local_cell_ids,
                    unsigned num_local_cell_ids, double ** dble_buf,
                    unsigned dble_buf_offset, unsigned * dble_buf_data_size,
                    unsigned * dble_buf_size, int ** int_buf,
                    unsigned int_buf_offset, unsigned * int_buf_data_size,
                    unsigned * int_buf_size) {

   struct grid * subgrid;
   unsigned * selected_local_cell_ids;
   unsigned * selected_local_edge_ids;
   unsigned * selected_local_corner_ids;
   // generate a grid that contains all local cell ids but is probably smaller than the
   // original one
   subgrid = yac_generate_subgrid(subdomain->grid, local_cell_ids, num_local_cell_ids,
                                  &selected_local_cell_ids, &selected_local_corner_ids,
                                  &selected_local_edge_ids);

   unsigned dble_buf_subgrid_data_size, int_buf_subgrid_data_size;

   // pack the subgrid into the buffers
   yac_pack_grid(subgrid, dble_buf, dble_buf_offset, &dble_buf_subgrid_data_size, dble_buf_size,
                 (unsigned**)int_buf, int_buf_offset, &int_buf_subgrid_data_size, int_buf_size);

   dble_buf_offset += dble_buf_subgrid_data_size;
   int_buf_offset += int_buf_subgrid_data_size;

   unsigned int_buf_subdomain_corner_data_size;
   pack_subdomain_data(subdomain->corner, yac_get_num_grid_corners(subgrid),
                       selected_local_corner_ids, int_buf, int_buf_offset,
                       &int_buf_subdomain_corner_data_size, int_buf_size);
   int_buf_offset += int_buf_subdomain_corner_data_size;
   unsigned int_buf_subdomain_cell_data_size;
   pack_subdomain_data(subdomain->cell, yac_get_num_grid_cells(subgrid),
                       selected_local_cell_ids, int_buf, int_buf_offset,
                       &int_buf_subdomain_cell_data_size, int_buf_size);
   int_buf_offset += int_buf_subdomain_cell_data_size;
   unsigned int_buf_subdomain_edge_data_size;
   pack_subdomain_data(subdomain->edge, yac_get_num_grid_edges(subgrid),
                       selected_local_edge_ids, int_buf, int_buf_offset,
                       &int_buf_subdomain_edge_data_size, int_buf_size);
   int_buf_offset += int_buf_subdomain_edge_data_size;

   *dble_buf_data_size = dble_buf_subgrid_data_size;
   *int_buf_data_size = int_buf_subgrid_data_size +
                        int_buf_subdomain_corner_data_size +
                        int_buf_subdomain_cell_data_size +
                        int_buf_subdomain_edge_data_size;

   yac_delete_grid(subgrid);
   free(selected_local_cell_ids);
   free(selected_local_corner_ids);
   free(selected_local_edge_ids);
}

void yac_pack_domain(struct domain * domain, int * global_cell_ids,
                     unsigned num_global_cell_ids, double ** dble_buf,
                     unsigned * dble_buf_size, int ** int_buf,
                     unsigned * int_buf_size) {

   unsigned i;
   unsigned * local_cell_ids;
   unsigned num_matching_cells;

   local_cell_ids = malloc(num_global_cell_ids * sizeof(*local_cell_ids));

   unsigned dble_buf_data_size, int_buf_data_size;
   unsigned dble_buf_offset, int_buf_offset;

   *dble_buf = NULL, *int_buf = NULL;
   dble_buf_offset = 0, int_buf_offset = 0;
   *dble_buf_size = 0, *int_buf_size = 0;

   ENSURE_ARRAY_SIZE(*int_buf, *int_buf_size, 1);
   int_buf_offset = 1;

   (*int_buf)[0] = 0;

   // check whether the global_cell_ids are already in ascending order
   for (i = 1; i < num_global_cell_ids; ++i)
      if (global_cell_ids[i-1] > global_cell_ids[i])
         break;

   int * sorted_global_cell_ids;

   if (i != num_global_cell_ids) {

      sorted_global_cell_ids = malloc (num_global_cell_ids * sizeof(*sorted_global_cell_ids));
      memcpy(sorted_global_cell_ids, global_cell_ids, num_global_cell_ids * sizeof(*sorted_global_cell_ids));

      yac_quicksort_index(sorted_global_cell_ids, num_global_cell_ids, NULL);
   } else
      sorted_global_cell_ids = global_cell_ids;

   for (i = 0; i < domain->num_subdomains; ++i) {

      // extract the local ids of the current domain that match the given global ids
      yac_match_global_ids(domain, i, CELL, sorted_global_cell_ids, num_global_cell_ids,
                           NULL, NULL, &num_matching_cells, local_cell_ids, 0);

      if (num_matching_cells > 0) {

         // pack the requested data into the buffers
         pack_subdomain(domain->subdomains[i], local_cell_ids, num_matching_cells,
                        dble_buf, dble_buf_offset, &dble_buf_data_size, dble_buf_size,
                        int_buf, int_buf_offset, &int_buf_data_size, int_buf_size);

         (*int_buf)[0]++;

         dble_buf_offset += dble_buf_data_size;
         int_buf_offset += int_buf_data_size;
      }
   }

   if (sorted_global_cell_ids != global_cell_ids)
      free(sorted_global_cell_ids);
   free(local_cell_ids);

   *dble_buf_size = dble_buf_offset, *int_buf_size = int_buf_offset;
}


void
yac_pack_domain_extent(struct domain * domain, struct bounding_circle * extents,
                       unsigned num_extents, double ** dble_buf,
                       unsigned * dble_buf_size, int ** int_buf,
                       unsigned * int_buf_size, unsigned * num_matching_cells) {

   *dble_buf = NULL;
   *int_buf = NULL;
   *dble_buf_size = 0;
   *int_buf_size = 0;

   int * global_ids = NULL;
   unsigned global_ids_offset = 0;
   unsigned global_ids_array_size = 0;

   for (unsigned i = 0; i < num_extents; ++i) {

      unsigned j;
      for (j = 0; j < domain->num_subdomains; ++j)
         if (yac_extents_overlap(&(domain->subdomains[j]->extent),
             extents+i)) break;

      if (j != domain->num_subdomains) {

         unsigned curr_num_matching_cells;

         yac_get_matching_domain_cells(
            *domain, extents[i], NULL, NULL, &global_ids,
            &global_ids_array_size, &curr_num_matching_cells,
            global_ids_offset);

         global_ids_offset += curr_num_matching_cells;
      }
   }

   *num_matching_cells = global_ids_offset;

   if (global_ids_offset > 1) {

      // sort the found global ids
      yac_quicksort_index(global_ids, *num_matching_cells, NULL);

      // remove double entries
      yac_remove_duplicates_int(global_ids, num_matching_cells);
   }

   yac_pack_domain(domain, global_ids, *num_matching_cells, dble_buf,
                   dble_buf_size, int_buf, int_buf_size);

   free(global_ids);
}

static
void unpack_subdomain(struct subdomain * subdomain, struct communicator * comm,
                      double * dble_buf, unsigned * dble_buf_data_size,
                      int * int_buf, unsigned * int_buf_data_size) {

   struct grid * grid = yac_unpack_grid(dble_buf, dble_buf_data_size,
                                        (unsigned*)int_buf, int_buf_data_size);

   unsigned i;

   int * global_ids[3];
   unsigned * global_ranks[3];
   int num_global_ids[3];

   for (i = 0; i < 3; ++i) {

      num_global_ids[i] = int_buf[(*int_buf_data_size)++];

      if (num_global_ids[i] > 0) {

         global_ids[i] = malloc(num_global_ids[i] * sizeof(*(global_ids[0])));
         global_ranks[i] = malloc(num_global_ids[i] * sizeof(*(global_ranks[0])));

         memcpy(global_ids[i], int_buf + *int_buf_data_size,
                num_global_ids[i] * sizeof(*(global_ids[0])));
         *int_buf_data_size += num_global_ids[i];
         memcpy(global_ranks[i], int_buf + *int_buf_data_size,
                num_global_ids[i] * sizeof(*(global_ranks[0])));
         *int_buf_data_size += num_global_ids[i];

      } else {
         global_ids[i] = NULL;
         global_ranks[i] = NULL;
      }
   }

   yac_init_subdomain_unstruct(
      subdomain, grid, comm, global_ids[0], global_ranks[0], global_ids[1],
      global_ranks[1], global_ids[2], global_ranks[2]);

   subdomain->global_ids_by_user = 0;
   subdomain->grid_by_user = 0;
}

void yac_unpack_domain(struct domain * domain, struct communicator * comm,
                       char * domain_name, double * dble_buf,
                       unsigned * dble_buf_data_size, int * int_buf,
                       unsigned * int_buf_data_size) {

   unsigned num_subdomains;

   num_subdomains = (unsigned)(int_buf[0]);

   unsigned i;

   struct subdomain ** subdomains;

   if (num_subdomains > 0) {

      subdomains = malloc(num_subdomains * sizeof(*subdomains));
      subdomains[0] = malloc(num_subdomains * sizeof(**subdomains));

      for (i = 1; i < num_subdomains; ++i)
         subdomains[i] = subdomains[0] + i;

      unsigned dble_offset, int_offset;

      dble_offset = 0;
      int_offset = 1;

      for (i = 0; i < num_subdomains; ++i) {

         unsigned dble_data_size, int_data_size;

         unpack_subdomain(subdomains[i], comm, dble_buf + dble_offset,
                          &dble_data_size, int_buf + int_offset,
                          &int_data_size);

         dble_offset += dble_data_size;
         int_offset += int_data_size;
      }
   } else
      subdomains = NULL;

   init_domain_data(domain, comm, subdomains, num_subdomains, domain_name);

   free(subdomains);

   domain->subdomains_by_user = 0;
}

const char * yac_get_domain_name(struct domain * domain) {

  return domain->name;
}

void yac_get_domain_neighbours(struct domain domain, enum yac_location location,
                               unsigned ** ranks, unsigned * num_ranks) {

  unsigned num_subdomains = domain.num_subdomains;
  unsigned comm_rank = yac_get_comm_rank(domain.comm);
  unsigned comm_size = yac_get_comm_size(domain.comm);

  unsigned * tmp_ranks = calloc(comm_size, sizeof(*tmp_ranks));
  unsigned tmp_num_ranks = 0;

  for (unsigned i = 0; i < num_subdomains; ++i) {

    struct dep_list * halo_points;
    struct subdomain * subdomain = domain.subdomains[i];

    switch (location) {
      case (CORNER):
        halo_points = &(subdomain->corner.halo_points);
        break;
      case (CELL):
        halo_points = &(subdomain->cell.halo_points);
        break;
      case (EDGE):
        halo_points = &(subdomain->edge.halo_points);
        break;
      default:
        yac_internal_abort_message("ERROR: invalid data location (get_num_halo_points)\n",
                                   __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    };

    if (yac_get_total_num_dependencies(*halo_points) == 0) continue;

    for (unsigned j = 0; j < halo_points->num_elements; ++j)
      if (halo_points->num_deps_per_element[j] > 0) tmp_ranks[j] = 1;
  }

  tmp_ranks[comm_rank] = 0;

  for (unsigned i = 0; i < comm_size; ++i)
    if (tmp_ranks[i]) tmp_ranks[tmp_num_ranks++] = i;

  *num_ranks = tmp_num_ranks;

  if (tmp_num_ranks == 0) {
    *ranks = NULL;
    free(tmp_ranks);
    return;
  } else {
    *ranks = realloc(tmp_ranks, tmp_num_ranks * sizeof(*tmp_ranks));
  }
}
