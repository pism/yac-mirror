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
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "utils.h"
#include "domain.h"
#include "communicator.h"
#include "communicator_mpi.h"
#include "dep_list.h"
#include "points.h"
#include "geometry.h"
#include "ensure_array_size.h"
#include "dist_grid.h"
#include "yac_mpi.h"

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
   subdomain->global_mapping_cell_generated = 0;
   subdomain->global_mapping_corner_generated = 0;
   subdomain->global_mapping_edge_generated = 0;
   subdomain->grid_by_user = 1;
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

   size_t comm_size = (size_t)yac_get_comm_size(comm);

   init_subdomain_unstruct_data(
      subdomain, grid, global_corner_ids, corner_is_on_rank,
      global_cell_ids, cell_is_on_rank, global_edge_ids, edge_is_on_rank);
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
      domain->subdomains = xmalloc(num_local_subdomains * sizeof(domain->subdomains[0]));
      memcpy(domain->subdomains, subdomains, num_local_subdomains * sizeof(domain->subdomains[0]));
   }
   domain->comm = comm;
   if (domain_name != NULL) {
      domain->name = xmalloc ((strlen(domain_name) + 1) * sizeof(domain->name[0]));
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

void yac_enddef_domain(struct domain * domain) {

  UNUSED(domain);
  return;
}

static
void free_subdomain(struct subdomain * subdomain) {

   if (subdomain->global_mapping_cell_generated) {
      free(subdomain->cell.global_ranks);
      free(subdomain->cell.global_ids);
   }
   if (subdomain->global_mapping_corner_generated) {
      free(subdomain->corner.global_ranks);
      free(subdomain->corner.global_ids);
   }
   if (subdomain->global_mapping_edge_generated) {
      free(subdomain->edge.global_ranks);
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

const char * yac_get_domain_name(struct domain * domain) {

  return domain->name;
}

struct basic_grid_data * yac_get_basic_grid_data(struct domain * domain) {

  if ((domain == NULL) || (domain->num_subdomains == 0))
    return &basic_grid_data_empty;

  if (domain->num_subdomains > 1)
    yac_internal_abort_message(
      "ERROR(yac_get_basic_grid_data): unsupported number of subdomains",
      __FILE__, __LINE__);

  struct subdomain * subdomain = domain->subdomains[0];
  struct grid * grid = subdomain->grid;

  // number of locally stored cells
  size_t num_total_cells = (size_t)yac_get_num_grid_cells(grid);
  // get cell stuff
  size_t total_num_cell_corners = 0;
  int * num_vertices_per_cell =
    xmalloc(num_total_cells * sizeof(*num_vertices_per_cell));
  size_t * cell_to_vertex_offsets =
    xmalloc(num_total_cells * sizeof(*cell_to_vertex_offsets));
  size_t * cell_to_edge_offsets = cell_to_vertex_offsets;
  for (size_t i = 0; i < num_total_cells; ++i) {
    cell_to_vertex_offsets[i] = total_num_cell_corners;
    total_num_cell_corners +=
      (num_vertices_per_cell[i] =
         (size_t)yac_get_num_cell_corners(grid, (unsigned)i));
  }
  // get more cell stuff
  size_t * cell_to_vertex =
    xmalloc(total_num_cell_corners * sizeof(*cell_to_vertex));
  size_t * cell_to_edge =
    xmalloc(total_num_cell_corners * sizeof(*cell_to_edge));
  for (size_t i = 0, j = 0; i < num_total_cells; ++i) {
    unsigned const * corner_indices =
      yac_get_cell_corner_indices(grid, (unsigned)i);
    unsigned const * edge_indices =
      yac_get_cell_edge_indices(grid, (unsigned)i);
    for (int k = 0; k < num_vertices_per_cell[i]; ++k, ++j) {
      cell_to_vertex[j] = (size_t)(corner_indices[k]);
      cell_to_edge[j] = (size_t)(edge_indices[k]);
    }
  }

  // number of locally stored edges
  size_t num_total_edges = (size_t)yac_get_num_grid_edges(grid);
  // get edge stuff
  enum yac_edge_type * edge_type = xmalloc(num_total_edges * sizeof(*edge_type));
  for (size_t i = 0; i < num_total_edges; ++i)
    edge_type[i] = yac_get_edge_type(grid, (unsigned)i);

  // number of locally stored vertices
  size_t num_total_vertices = (size_t)yac_get_num_grid_corners(grid);
  // get vertex stuff
  size_t total_num_corner_cells = 0;
  int * num_cells_per_vertex =
    xmalloc(num_total_vertices * sizeof(*num_cells_per_vertex));
  size_t * vertex_to_cell_offsets =
    xmalloc(num_total_vertices * sizeof(*vertex_to_cell_offsets));
  coordinate_pointer vertex_coordinates =
    xmalloc(num_total_vertices * sizeof(*vertex_coordinates));
  for (size_t i = 0; i < num_total_vertices; ++i) {
    vertex_to_cell_offsets[i] = total_num_corner_cells;
    total_num_corner_cells +=
      (num_cells_per_vertex[i] =
        (size_t)yac_get_num_corner_cells(grid, (unsigned)i));
    LLtoXYZ(yac_get_corner_x_coord(grid, (unsigned)i),
            yac_get_corner_y_coord(grid, (unsigned)i), vertex_coordinates[i]);
  }
  // get more vertex stuff and some edge stuff
  size_t * vertex_to_cell =
    xmalloc(total_num_corner_cells * sizeof(*vertex_to_cell));
  size_t * edge_to_vertex =
    xmalloc(2 * num_total_edges * sizeof(*edge_to_vertex));
  for (size_t i = 0; i < 2 * num_total_edges; ++i)
    edge_to_vertex[i] = SIZE_MAX;
  for (size_t i = 0, j = 0; i < num_total_vertices; ++i) {
    unsigned const * cell_indices =
      yac_get_corner_cell_indices(grid, (unsigned)i);
    for (size_t k = 0; k < num_cells_per_vertex[i]; ++k, ++j)
      vertex_to_cell[j] = (size_t)(cell_indices[k]);
    unsigned num_corner_edges = yac_get_num_corner_edges(grid, (unsigned)i);
    unsigned const * corner_edges =
      yac_get_corner_edge_indices(grid, (unsigned)i);
    for (unsigned k = 0; k < num_corner_edges; ++k) {
      size_t * curr_edge_to_vertex =
        edge_to_vertex + 2 * (size_t)(corner_edges[k]);
      curr_edge_to_vertex[curr_edge_to_vertex[0] != SIZE_MAX] = i;
    }
  }

  yac_int * cell_ids = NULL;
  if (subdomain->cell.global_ids != NULL) {
    cell_ids = xmalloc(num_total_cells * sizeof(*cell_ids));
    int * global_ids = subdomain->cell.global_ids;
    for (size_t i = 0; i < num_total_cells; ++i)
      cell_ids[i] = (yac_int)(global_ids[i]);
  }

  yac_int * vertex_ids = NULL;
  if (subdomain->corner.global_ids != NULL) {
    vertex_ids = xmalloc(num_total_vertices * sizeof(*vertex_ids));
    int * global_ids = subdomain->corner.global_ids;
    for (size_t i = 0; i < num_total_vertices; ++i)
      vertex_ids[i] = (yac_int)(global_ids[i]);
  }

  yac_int * edge_ids = NULL;
  if (subdomain->edge.global_ids != NULL) {
    edge_ids = xmalloc(num_total_edges * sizeof(*edge_ids));
    int * global_ids = subdomain->edge.global_ids;
    for (size_t i = 0; i < num_total_edges; ++i)
      edge_ids[i] = (yac_int)(global_ids[i]);
  }

  int * core_cell_mask = NULL;
  if (subdomain->cell.global_ranks != NULL) {
    core_cell_mask = xmalloc(num_total_cells * sizeof(*core_cell_mask));
    int * global_ranks = (int*)(subdomain->cell.global_ranks);
    for (size_t i = 0; i < num_total_cells; ++i)
      core_cell_mask[i] = global_ranks[i] == (unsigned)-1;
  }

  int * core_vertex_mask = NULL;
  if (subdomain->corner.global_ranks != NULL) {
    core_vertex_mask = xmalloc(num_total_vertices * sizeof(*core_vertex_mask));
    int * global_ranks = (int*)(subdomain->corner.global_ranks);
    for (size_t i = 0; i < num_total_vertices; ++i)
      core_vertex_mask[i] = global_ranks[i] == (unsigned)-1;
  }

  int * core_edge_mask = NULL;
  if (subdomain->edge.global_ranks != NULL) {
    core_edge_mask = xmalloc(num_total_edges * sizeof(*core_edge_mask));
    int * global_ranks = (int*)(subdomain->edge.global_ranks);
    for (size_t i = 0; i < num_total_edges; ++i)
      core_edge_mask[i] = global_ranks[i] == (unsigned)-1;
  }

  struct basic_grid_data * grid_data = xmalloc(1 * sizeof(*grid_data));
  grid_data->vertex_coordinates = vertex_coordinates;
  grid_data->cell_ids = cell_ids;
  grid_data->vertex_ids = vertex_ids;
  grid_data->edge_ids = edge_ids;
  grid_data->num_cells = num_total_cells;
  grid_data->num_vertices = num_total_vertices;
  grid_data->num_edges = num_total_edges;
  grid_data->core_cell_mask = core_cell_mask;
  grid_data->core_vertex_mask = core_vertex_mask;
  grid_data->core_edge_mask = core_edge_mask;
  grid_data->num_vertices_per_cell = num_vertices_per_cell;
  grid_data->num_cells_per_vertex = num_cells_per_vertex;
  grid_data->cell_to_vertex = cell_to_vertex;
  grid_data->cell_to_vertex_offsets = cell_to_vertex_offsets;
  grid_data->cell_to_edge = cell_to_edge;
  grid_data->cell_to_edge_offsets = cell_to_edge_offsets;
  grid_data->vertex_to_cell = vertex_to_cell;
  grid_data->vertex_to_cell_offsets = vertex_to_cell_offsets;
  grid_data->edge_to_vertex = (size_t_2_pointer)&(edge_to_vertex[0]);
  grid_data->edge_type = edge_type;
  grid_data->num_total_cells = num_total_cells;
  grid_data->num_total_vertices = num_total_vertices;
  grid_data->num_total_edges = num_total_edges;

  return grid_data;
}
