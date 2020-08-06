/**
 * @file grid.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 *         Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 *             Thomas Jahns <jahns@dkrz.de>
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
#include <stdio.h>

#include "grid.h"
#include "dep_list.h"
#include "math.h"
#include "geometry.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "grid_cell.h"

// the order must match the entries in enum  yac_location
static char const * yac_location_str[] = {"CELL",
                                          "CORNER",
                                          "EDGE",
                                          "UNDEFINED"};

enum yac_location yac_str2loc(char const * location) {

  if (!strncmp("CELL", location, YAC_MAX_LOC_STR_LEN))
    return CELL;
  else if (!strncmp("CORNER", location, YAC_MAX_LOC_STR_LEN))
    return CORNER;
  else if (!strncmp("EDGE", location, YAC_MAX_LOC_STR_LEN))
    return EDGE;
  else if (!strncmp("UNDEFINED", location, YAC_MAX_LOC_STR_LEN))
    return LOC_UNDEFINED;
  else
      yac_internal_abort_message("ERROR(yac_str2loc): invalid location\n",
                                 __FILE__, __LINE__);

  // routine will never reach this point
  return LOC_UNDEFINED;
}

char const * yac_loc2str(enum yac_location location) {

  switch (location) {
    case (CELL):
    case (CORNER):
    case (EDGE):
    case (LOC_UNDEFINED):
      break;
    default:
      yac_internal_abort_message("ERROR(yac_loc2str): location must be one of "
                                 "CORNER/EDGE/CELL/LOC_UNDEFINED.", __FILE__,
                                 __LINE__ );
  };

  return yac_location_str[location];
}

enum yac_location yac_get_location(int const location) {

  switch (location) {
    case (CELL):
    case (CORNER):
    case (EDGE):
    case (LOC_UNDEFINED):
      return (enum yac_location) location;
    default:
      yac_internal_abort_message("ERROR: get_location: location must be one "
                                 "of CORNER/EDGE/CELL/LOC_UNDEFINED.", __FILE__,
                                 __LINE__ );
  };

  // routine will never reach this point
  return CORNER;
}

struct grid * yac_copy_grid(struct grid * grid) {

   if (grid->vtable->copy != NULL)
      return grid->vtable->copy(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for copy_grid",
                                   __FILE__, __LINE__ );

   return NULL;
}

void yac_get_grid_cell (struct grid * grid, unsigned cell_index,
                        struct grid_cell * cell) {

   if (grid->vtable->get_grid_cell != NULL)
       grid->vtable->get_grid_cell(grid, cell_index, cell);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_grid_cell",
                                   __FILE__, __LINE__ );
}

void yac_get_grid_cell2 (struct grid * grid, unsigned cell_index,
                         struct grid_cell * cell,
                         struct bounding_circle * bnd_circle) {

   if (grid->vtable->get_grid_cell2 != NULL)
       grid->vtable->get_grid_cell2(grid, cell_index, cell, bnd_circle);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_grid_cell2",
                                   __FILE__, __LINE__ );
}

void yac_get_2d_grid_extent(struct grid * grid, double (* extent)[2]) {

   if (grid->vtable->get_2d_extent != NULL)
      grid->vtable->get_2d_extent(grid, extent);
   else
      yac_internal_abort_message ( "ERROR: missing implementation vor get_2d_grid_extent",
                                   __FILE__, __LINE__ );
}

unsigned yac_get_size_x_coords(struct grid * grid) {

   if (grid->vtable->get_size_x_coords != NULL)
      return grid->vtable->get_size_x_coords(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_size_x_coords",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_size_y_coords(struct grid * grid) {

   if (grid->vtable->get_size_y_coords != NULL)
      return grid->vtable->get_size_y_coords(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_size_y_coords",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

double const * yac_get_x_coords(struct grid * grid) {

   if (grid->vtable->get_x_coords != NULL)
      return grid->vtable->get_x_coords(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_x_coords",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

double const * yac_get_y_coords(struct grid * grid) {

   if (grid->vtable->get_y_coords != NULL)
      return grid->vtable->get_y_coords(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_y_coords",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

void yac_set_x_coords(struct grid * grid, double * x_coords) {

   if (grid->vtable->set_x_coords != NULL)
      grid->vtable->set_x_coords(grid, x_coords);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for set_x_coords",
                                   __FILE__, __LINE__ );
}

void yac_set_y_coords(struct grid * grid, double * y_coords) {

   if (grid->vtable->set_y_coords != NULL)
      grid->vtable->set_y_coords(grid, y_coords);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for set_y_coords",
                                   __FILE__, __LINE__ );
}

unsigned yac_get_size_cell_grid_x_coords(struct grid * grid) {

   if (grid->vtable->get_size_cell_grid_x_coords != NULL)
      return grid->vtable->get_size_cell_grid_x_coords(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_size_cell_grid_x_coords",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_size_cell_grid_y_coords(struct grid * grid) {

   if (grid->vtable->get_size_cell_grid_y_coords != NULL)
      return grid->vtable->get_size_cell_grid_y_coords(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_size_cell_grid_y_coords",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_num_grid_cells (struct grid * grid) {

   if (grid->vtable->get_num_grid_cells != NULL)
      return grid->vtable->get_num_grid_cells(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_num_grid_cells",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_num_grid_corners (struct grid * grid) {

   if (grid->vtable->get_num_grid_corners != NULL)
      return grid->vtable->get_num_grid_corners(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_num_grid_corners",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_num_cell_corners (struct grid * grid, unsigned cell_index) {

   if (grid->vtable->get_num_cell_corners != NULL)
      return grid->vtable->get_num_cell_corners(grid, cell_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_num_cell_corners",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_num_corner_cells (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_num_corner_cells != NULL)
      return grid->vtable->get_num_corner_cells(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_num_corner_cells",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_num_cell_edges (struct grid * grid, unsigned cell_index) {

   if (grid->vtable->get_num_cell_edges != NULL)
      return yac_get_num_cell_corners(grid, cell_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_num_cell_edges",
                                   __FILE__, __LINE__);

   return -1;
}

unsigned yac_get_num_grid_edges (struct grid * grid) {

   if (grid->vtable->get_num_grid_edges != NULL)
      return grid->vtable->get_num_grid_edges(grid);
   else
      yac_internal_abort_message ( "ERROR: missing for get_num_grid_edges", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_num_corner_edges (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_num_corner_edges != NULL)
      return grid->vtable->get_num_corner_edges(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_num_corner_edges",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned const * yac_get_corner_neighbours (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_corner_neighbours != NULL)
      return grid->vtable->get_corner_neighbours(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_corner_neighbours",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * yac_get_cell_edge_indices (struct grid * grid, unsigned cell_index) {

   if (grid->vtable->get_cell_edge_indices != NULL)
      return grid->vtable->get_cell_edge_indices(grid, cell_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_cell_edge_indices",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * yac_get_corner_edge_indices (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_corner_edge_indices != NULL)
      return grid->vtable->get_corner_edge_indices(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_corner_edge_indices",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

enum yac_edge_type yac_get_edge_type(struct grid * grid, unsigned edge_index) {

   if (grid->vtable->get_edge_type != NULL)
      return grid->vtable->get_edge_type(grid, edge_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_edge_type",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   exit(EXIT_FAILURE);
}

unsigned const * yac_get_cell_corner_indices (struct grid * grid, unsigned cell_index) {

   if (grid->vtable->get_cell_corner_indices != NULL)
      return grid->vtable->get_cell_corner_indices(grid, cell_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_cell_corner_indices",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * yac_get_corner_cell_indices (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_corner_cell_indices != NULL)
      return grid->vtable->get_corner_cell_indices(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_corner_cell_indices",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * yac_get_cell_x_coord_indices (struct grid * grid, unsigned cell_index) {

   if (grid->vtable->get_cell_x_coord_indices != NULL)
      return grid->vtable->get_cell_x_coord_indices(grid, cell_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_cell_x_coord_indices",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * yac_get_cell_y_coord_indices (struct grid * grid, unsigned cell_index) {

   if (grid->vtable->get_cell_y_coord_indices != NULL)
      return grid->vtable->get_cell_y_coord_indices(grid, cell_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_cell_y_coord_indices",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

double yac_get_corner_x_coord (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_corner_x_coord != NULL)
      return grid->vtable->get_corner_x_coord(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_corner_x_coord",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

double yac_get_corner_y_coord (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_corner_y_coord != NULL)
      return grid->vtable->get_corner_y_coord(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_corner_y_coord",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_corner_x_coord_index (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_corner_x_coord_index != NULL)
      return grid->vtable->get_corner_x_coord_index(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_corner_x_coord_index",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned yac_get_corner_y_coord_index (struct grid * grid, unsigned corner_index) {

   if (grid->vtable->get_corner_y_coord_index != NULL)
      return grid->vtable->get_corner_y_coord_index(grid, corner_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_corner_y_coord_index",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

int yac_get_aux_grid_cell(struct grid * grid, unsigned corner_index,
                          unsigned * cell_indices, enum yac_edge_type * edge_type) {

   if (grid->vtable->get_aux_grid_cell != NULL)
      return grid->vtable->get_aux_grid_cell(grid, corner_index, cell_indices, edge_type);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_aux_grid_cell",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

struct dep_list * yac_get_cell_neigh_dep_list(struct grid * grid) {

   if (grid->vtable->get_cell_neigh_dep_list != NULL)
      return grid->vtable->get_cell_neigh_dep_list(grid);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for get_cell_neigh_dep_list",
                                   __FILE__, __LINE__ );

   // routine will never reach this point
   exit(EXIT_FAILURE);
}

unsigned yac_cell_covers_pole (unsigned num_corners, double * const corners_lon,
                                                     double * const corners_lat) {

   double const tol = 1e-10;

   unsigned i;

   int sense;

   // test if any corner is directly on the pole
   for (i = 0; i < num_corners; ++i)
      if (fabs(M_PI_2 - fabs(corners_lat[i])) < tol ) return 1;
   sense = 0;

   // for all edges

   for (i = 0; i < num_corners-1; ++i) {

      if (get_angle(corners_lon[i+1], corners_lon[i]) >= 0.0)
         ++sense;
      else 
         --sense;
   }

   if (get_angle(corners_lon[0], corners_lon[num_corners-1]) >= 0.0)
      ++sense;
   else 
      --sense;

   return abs(sense) == (int)num_corners;
}

void yac_get_boundary_corners (struct grid * grid, unsigned * bnd_corners,
                               unsigned * num_bnd_corners) {

   if (grid->vtable->get_boundary_corners != NULL)
      grid->vtable->get_boundary_corners(grid, bnd_corners, num_bnd_corners);
   else
      yac_internal_abort_message ( "ERROR: missing implementation get_boundary_corners",
                                   __FILE__, __LINE__ );
}

unsigned const * yac_get_edge_corner_indices (struct grid * grid,
                                              unsigned edge_index) {

   if (grid->vtable->get_edge_corner_indices != NULL)
      return grid->vtable->get_edge_corner_indices(grid, edge_index);
   else
      yac_internal_abort_message ( "ERROR: missing implementation get_edge_corner_indices",
                                   __FILE__, __LINE__ );
   return NULL;
}

struct grid * yac_generate_cell_grid(struct grid * grid, double * coordinates_x, 
                                     double * coordinates_y) {

   if (grid->vtable->generate_cell_grid != NULL)
      return grid->vtable->generate_cell_grid(grid, coordinates_x, coordinates_y);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for generate_cell_grid",
                                   __FILE__, __LINE__ );

   return NULL;
}

struct grid * yac_generate_edge_grid(struct grid * grid, double * coordinates_x, 
                                     double * coordinates_y) {

   if (grid->vtable->generate_edge_grid != NULL)
      return grid->vtable->generate_edge_grid(grid, coordinates_x, coordinates_y);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for generate_edge_grid",
                                   __FILE__, __LINE__ );

   return NULL;
}

void yac_pack_grid(struct grid * grid, void * buffer, int buffer_size,
                   int * position, struct communicator * comm) {

   unsigned temp = (unsigned)(grid->grid_type);
   yac_comm_pack(&temp, 1, COMM_UINT, buffer, buffer_size, position, comm);

   if (grid->vtable->pack_grid != NULL)
      grid->vtable->pack_grid(grid, buffer, buffer_size, position, comm);
   else
      yac_internal_abort_message(
         "ERROR: missing implementation for pack_grid", __FILE__, __LINE__ );
}

int yac_grid_pack_size(struct grid * grid, struct communicator * comm) {

   // for the grid type
   int pack_size = yac_comm_pack_size(1, COMM_UINT, comm);

   if (grid->vtable->grid_pack_size != NULL)
      return pack_size + grid->vtable->grid_pack_size(grid, comm);
   else
      yac_internal_abort_message(
         "ERROR: missing implementation for grid_pack_size", __FILE__, __LINE__);

   return -1;
}

struct grid * yac_generate_subgrid(struct grid * grid, unsigned * selected_local_cell_ids,
                                   unsigned num_local_cells, unsigned ** local_cell_ids,
                                   unsigned ** local_corner_ids, unsigned ** local_edge_ids) {

   if (grid->vtable->generate_subgrid != NULL)
      return grid->vtable->generate_subgrid( grid, selected_local_cell_ids,
                                             num_local_cells, local_cell_ids,
                                             local_corner_ids, local_edge_ids);
   else
      yac_internal_abort_message ( "ERROR: missing implementation for generate_subgrid",
                                   __FILE__, __LINE__ );

   return NULL;
}

int yac_grid_cell_contains_non_gc_edge(
  struct grid * grid, unsigned local_cell_id) {

   if (grid->vtable->cell_contains_non_gc_edge != NULL)
      return grid->vtable->cell_contains_non_gc_edge(grid, local_cell_id);
   else
      yac_internal_abort_message(
        "ERROR: missing implementation for cell_contains_non_gc_edge",
        __FILE__, __LINE__ );

   return 0;
}

void yac_delete_grid(struct grid * grid) {

   if (grid == NULL)
      return;

   if (grid->vtable->grid_delete != NULL)
      grid->vtable->grid_delete(grid);
   else
      yac_internal_abort_message("ERROR: missing implementation for delete_grid", __FILE__, __LINE__);
}

void yac_basic_grid_data_get_cell(
  struct basic_grid_data * grid, size_t cell_idx, struct grid_cell * cell) {

  if (cell_idx >= grid->num_total_cells)
    yac_internal_abort_message(
      "ERROR(yac_basic_grid_data_get_cell): invalid cell_idx",
      __FILE__, __LINE__);

  size_t num_vertices =
    (cell->num_corners = grid->num_vertices_per_cell[cell_idx]);
  if (num_vertices > cell->array_size) {

    free(cell->coordinates_x);
    free(cell->coordinates_y);
    cell->coordinates_x = NULL;
    cell->coordinates_y = NULL;
    cell->coordinates_xyz =
      xrealloc(cell->coordinates_xyz,
               num_vertices * sizeof(*(cell->coordinates_xyz)));
    cell->edge_type =
      xrealloc(cell->edge_type, num_vertices * sizeof(*(cell->edge_type)));
    cell->array_size = num_vertices;
  }

  size_t * vertices =
    grid->cell_to_vertex + grid->cell_to_vertex_offsets[cell_idx];
  for (int j = 0; j < num_vertices; ++j) {
    size_t vertex_idx = vertices[j];
    for (int k = 0; k < 3; ++k)
      cell->coordinates_xyz[j][k] = grid->vertex_coordinates[vertex_idx][k];
  }
}

void yac_basic_grid_data_free(struct basic_grid_data grid) {

  free(grid.vertex_coordinates);
  free(grid.cell_ids);
  free(grid.vertex_ids);
  free(grid.edge_ids);
  free(grid.core_cell_mask);
  free(grid.core_vertex_mask);
  free(grid.core_edge_mask);
  free(grid.num_vertices_per_cell);
  free(grid.num_cells_per_vertex);
  free(grid.cell_to_vertex);
  free(grid.cell_to_vertex_offsets);
  free(grid.cell_to_edge);
  if (grid.cell_to_vertex_offsets != grid.cell_to_edge_offsets)
    free(grid.cell_to_edge_offsets);
  free(grid.vertex_to_cell);
  free(grid.vertex_to_cell_offsets);
  free(grid.edge_to_vertex);
  free(grid.edge_type);
}

void yac_basic_grid_free(struct basic_grid grid) {

  yac_basic_grid_data_free(grid.data);
  free(grid.name);
}
