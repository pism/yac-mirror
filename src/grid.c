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
#include <stdio.h>

#include "grid.h"
#include "dep_list.h"
#include "math.h"
#include "geometry.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "bucket_search.h"

void init_grid_cell(struct grid_cell * cell) {

   cell->coordinates_x = NULL;
   cell->coordinates_y = NULL;
   cell->edge_type = NULL;
   cell->num_corners = 0;
}

void convert_grid_cell_edges_to_gc(struct grid_cell * cell) {

   double const tol = 1e-10;
   unsigned const num_corners_per_lat_circle = 20;

   int flag = 0;

   for (unsigned i = 0; i < cell->num_corners; ++i) {
      if (cell->edge_type[i] == LON_CIRCLE) cell->edge_type[i] = GREAT_CIRCLE;
      else if (cell->edge_type[i] == LAT_CIRCLE) flag = 1;
   }

   // check whether there is at least on circle of latitude that needs to be converted
   if (!flag) return;

   unsigned new_num_corners = 0;

   // compute the number of points we will require for the new cell
   for (unsigned i = 0; i < cell->num_corners; ++i) {

      if (cell->edge_type[i] == GREAT_CIRCLE) {

         new_num_corners++;
         continue;

      } else if (cell->edge_type[i] != LAT_CIRCLE)
         abort_message("ERROR: unknown edge type\n", __FILE__, __LINE__);

      // if the circle of latitude is on the equator (is a greate circle)
      if (fabs(cell->coordinates_y[i]) < tol) {

         new_num_corners++;
         cell->edge_type[i] = GREAT_CIRCLE;
         continue;
      }

      // if the circle of latitude is on a pole -> skip this edge
      if (fabs(90.0 - fabs(cell->coordinates_y[i])) < tol)
         continue;

      new_num_corners += num_corners_per_lat_circle;
   }

   // if we have an invalid number of corners
   if (new_num_corners < 3)
      abort_message("ERROR: invalid number of cell corners\n", __FILE__, __LINE__);

   double * new_coordinates_x = malloc(new_num_corners * sizeof(*new_coordinates_x));
   double * new_coordinates_y = malloc(new_num_corners * sizeof(*new_coordinates_y));
   enum edge_type * new_edge_types = malloc(new_num_corners * sizeof(*new_edge_types));

   for (unsigned i = 0; i < new_num_corners; ++i)
      new_edge_types[i] = GREAT_CIRCLE;

   unsigned curr_edge_index = 0;

   for (unsigned i = 0; i < cell->num_corners; ++i) {

      if ((cell->edge_type[i] == GREAT_CIRCLE) ||
          (fabs(cell->coordinates_y[i]) < tol)) {

         new_coordinates_x[curr_edge_index] = cell->coordinates_x[i];
         new_coordinates_y[curr_edge_index] = cell->coordinates_y[i];
         curr_edge_index++;

      // if the circle of latitude is on a pole -> skip this edge
      } else if (fabs(90.0 - fabs(cell->coordinates_y[i])) < tol) {

         // continue without adding a new corner
         continue;

      } else {

         // approximate the current circle of latitude
         double part_angle = -get_angle_deg(cell->coordinates_x[i],
                                            cell->coordinates_x[(i+1)%cell->num_corners]) /
                             (double) num_corners_per_lat_circle;

         for (unsigned j = 0; j < num_corners_per_lat_circle; ++j) {

            new_coordinates_x[curr_edge_index+j] = cell->coordinates_x[i] +
                                       (double)j * part_angle;
            new_coordinates_y[curr_edge_index+j] = cell->coordinates_y[i];
         }
         curr_edge_index += num_corners_per_lat_circle;
      }
   }

   free(cell->coordinates_x);
   free(cell->coordinates_y);
   free(cell->edge_type);
   cell->coordinates_x = new_coordinates_x;
   cell->coordinates_y = new_coordinates_y;
   cell->edge_type = new_edge_types;
   cell->num_corners = new_num_corners;
}

void free_grid_cell(struct grid_cell * cell) {

   if (cell->coordinates_x != NULL) free(cell->coordinates_x);
   if (cell->coordinates_y != NULL) free(cell->coordinates_y);
   if (cell->edge_type != NULL) free(cell->edge_type);

   init_grid_cell(cell);
}

void grid_is_undeclared() {

   abort_message ( "ERROR: The grid is undeclared.", __FILE__, __LINE__ );

}

void copy_grid(struct grid const source, struct grid * target) {

   if (source.status == UNDECLARED)
      grid_is_undeclared();

   *target = source;

   target->child_callback = malloc(1 * sizeof(struct child_grid_data));

   memcpy(target->child_callback, source.child_callback, sizeof(struct child_grid_data));

   copy_dep_list(source.cell_to_neigh, &(target->cell_to_neigh));

   if (source.child_callback->copy_grid != NULL)
      source.child_callback->copy_grid(source, target);
   else
      abort_message ( "ERROR: copy_grid: source grid declaration is missing.", __FILE__, __LINE__ );
}

void init_grid(struct grid * grid) {

   grid->child_callback = NULL;
   grid->child_data = NULL;

   init_dep_list(&grid->cell_to_neigh);

   grid->status = UNDECLARED;
   grid->cell_corners_x = NULL;
   grid->cell_corners_y = NULL;
}

void get_grid_cell (struct grid const grid, unsigned cell_index,
                    struct grid_cell * cell) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_grid_cell != NULL)
      grid.child_callback->get_grid_cell(grid, cell_index, cell);
   else
      abort_message ( "ERROR: copy_grid: grid declaration is missing.", __FILE__, __LINE__ );
}

void get_2d_grid_extent(struct grid * grid, double (* extent)[2]) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_2d_grid_extent != NULL)
      grid->child_callback->get_2d_grid_extent(grid, extent);
   else
      abort_message ( "ERROR: get_2d_grid_extent: grid declaration is missing.", __FILE__, __LINE__ );
}

unsigned get_size_x_coords(struct grid const grid) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_size_x_coords != NULL)
      return grid.child_callback->get_size_x_coords(grid);
   else
      abort_message ( "ERROR: get_size_x_coords: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_size_y_coords(struct grid const grid) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_size_y_coords != NULL)
      return grid.child_callback->get_size_y_coords(grid);
   else
      abort_message ( "ERROR: get_size_y_coords: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

double const * get_x_coords(struct grid * grid) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_x_coords != NULL)
      return grid->child_callback->get_x_coords(grid);
   else
      abort_message ( "ERROR: get_x_coords: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

double const * get_y_coords(struct grid * grid) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_y_coords != NULL)
      return grid->child_callback->get_y_coords(grid);
   else
      abort_message ( "ERROR: get_y_coords: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

void set_x_coords(struct grid * grid, double * x_coords) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->set_x_coords != NULL)
      grid->child_callback->set_x_coords(grid, x_coords);
   else
      abort_message ( "ERROR: set_x_coords: grid declaration is missing.", __FILE__, __LINE__ );
}

void set_y_coords(struct grid * grid, double * y_coords) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->set_y_coords != NULL)
      grid->child_callback->set_y_coords(grid, y_coords);
   else
      abort_message ( "ERROR: set_y_coords: grid declaration is missing.", __FILE__, __LINE__ );
}

unsigned get_size_cell_grid_x_coords(struct grid const grid) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_size_cell_grid_x_coords != NULL)
      return grid.child_callback->get_size_cell_grid_x_coords(grid);
   else
      abort_message ( "ERROR: get_size_cell_grid_x_coords: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_size_cell_grid_y_coords(struct grid const grid) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_size_cell_grid_y_coords != NULL)
      return grid.child_callback->get_size_cell_grid_y_coords(grid);
   else
      abort_message ( "ERROR: get_size_cell_grid_y_coords: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_num_grid_cells (struct grid const grid) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_num_grid_cells != NULL)
      return grid.child_callback->get_num_grid_cells(grid);
   else
      abort_message ( "ERROR: get_num_grid_cells: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_num_grid_corners (struct grid const grid) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_num_grid_corners != NULL)
      return grid.child_callback->get_num_grid_corners(grid);
   else
      abort_message ( "ERROR: get_num_grid_corners: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_num_cell_corners (struct grid const grid, unsigned cell_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_num_cell_corners != NULL)
      return grid.child_callback->get_num_cell_corners(grid, cell_index);
   else
      abort_message ( "ERROR: get_num_cell_corners: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_num_corner_cells (struct grid const grid, unsigned corner_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_num_corner_cells != NULL)
      return grid.child_callback->get_num_corner_cells(grid, corner_index);
   else
      abort_message ( "ERROR: get_num_corner_cells: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_num_cell_edges (struct grid const grid, unsigned cell_index) {
   return get_num_cell_corners(grid, cell_index);
}

unsigned get_num_grid_edges (struct grid * grid) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_num_grid_edges != NULL)
      return grid->child_callback->get_num_grid_edges(grid);
   else
      abort_message ( "ERROR: get_num_grid_edges: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_num_corner_edges (struct grid * grid, unsigned corner_index) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_num_corner_edges != NULL)
      return grid->child_callback->get_num_corner_edges(grid, corner_index);
   else
      abort_message ( "ERROR: get_num_corner_edges: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned const * get_corner_edges (struct grid * grid, unsigned corner_index) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_corner_edges != NULL)
      return grid->child_callback->get_corner_edges(grid, corner_index);
   else
      abort_message ( "ERROR: get_corner_edges: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * get_cell_edge_indices (struct grid * grid, unsigned cell_index) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_cell_edge_indices != NULL)
      return grid->child_callback->get_cell_edge_indices(grid, cell_index);
   else
      abort_message ( "ERROR: get_cell_edge_indices: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

enum edge_type get_edge_type(struct grid const grid, unsigned edge_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_edge_type != NULL)
      return grid.child_callback->get_edge_type(grid, edge_index);
   else
      abort_message ( "ERROR: get_edge_type: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   exit(EXIT_FAILURE);
}

unsigned const * get_cell_corner_indices (struct grid const grid, unsigned cell_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_cell_corner_indices != NULL)
      return grid.child_callback->get_cell_corner_indices(grid, cell_index);
   else
      abort_message ( "ERROR: get_cell_corner_indices: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * get_corner_cell_indices (struct grid const grid, unsigned corner_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_corner_cell_indices != NULL)
      return grid.child_callback->get_corner_cell_indices(grid, corner_index);
   else
      abort_message ( "ERROR: get_corner_cell_indices: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * get_cell_x_coord_indices (struct grid const grid, unsigned cell_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_cell_x_coord_indices != NULL)
      return grid.child_callback->get_cell_x_coord_indices(grid, cell_index);
   else
      abort_message ( "ERROR: get_cell_x_coord_indices: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

unsigned const * get_cell_y_coord_indices (struct grid const grid, unsigned cell_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_cell_y_coord_indices != NULL)
      return grid.child_callback->get_cell_y_coord_indices(grid, cell_index);
   else
      abort_message ( "ERROR: get_cell_y_coord_indices: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return NULL;
}

double get_corner_x_coord (struct grid const grid, unsigned corner_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_corner_x_coord != NULL)
      return grid.child_callback->get_corner_x_coord(grid, corner_index);
   else
      abort_message ( "ERROR: get_corner_x_coord: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

double get_corner_y_coord (struct grid const grid, unsigned corner_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_corner_y_coord != NULL)
      return grid.child_callback->get_corner_y_coord(grid, corner_index);
   else
      abort_message ( "ERROR: get_corner_y_coord: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_corner_x_coord_index (struct grid const grid, unsigned corner_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_corner_x_coord_index != NULL)
      return grid.child_callback->get_corner_x_coord_index(grid, corner_index);
   else
      abort_message ( "ERROR: get_corner_x_coord_index: grid declaration  is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

unsigned get_corner_y_coord_index (struct grid const grid, unsigned corner_index) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->get_corner_y_coord_index != NULL)
      return grid.child_callback->get_corner_y_coord_index(grid, corner_index);
   else
      abort_message ( "ERROR: get_corner_y_coord_index: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

int get_aux_grid_cell(struct grid * grid, unsigned corner_index,
                      unsigned * cell_indices, enum edge_type * edge_type) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_aux_grid_cell != NULL)
      return grid->child_callback->get_aux_grid_cell(grid, corner_index, cell_indices, edge_type);
   else
      abort_message ( "ERROR: get_aux_grid_cell: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   return -1;
}

struct dep_list get_cell_neigh_dep_list(struct grid * grid) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_cell_neigh_dep_list != NULL)
      return grid->child_callback->get_cell_neigh_dep_list(grid);
   else
      abort_message ( "ERROR: get_cell_neigh_dep_list: grid declaration is missing.", __FILE__, __LINE__ );

   // routine will never reach this point
   exit(EXIT_FAILURE);
}

unsigned cell_covers_pole (unsigned num_corners, double * const corners_lon, 
                                                 double * const corners_lat) {

   unsigned i;

   int sense;

   // test if any corner is directly on the pole
   for (i = 0; i < num_corners; ++i)
      if (fabs(corners_lat[i]) == 90.0) return 1;

   sense = 0;

   // for all edges

   for (i = 0; i < num_corners-1; ++i) {

      if (get_angle_deg(corners_lon[i+1], corners_lon[i]) >= 0.0)
         ++sense;
      else 
         --sense;
   }

   if (get_angle_deg(corners_lon[0], corners_lon[num_corners-1]) >= 0.0)
      ++sense;
   else 
      --sense;

   return abs(sense) == (int)num_corners;
}

void get_boundary_corners (struct grid * grid, unsigned * bnd_corners,
                           unsigned * num_bnd_corners) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->get_boundary_corners != NULL)
      grid->child_callback->get_boundary_corners(grid,
         bnd_corners, num_bnd_corners);
   else
      abort_message ( "ERROR: get_boundary_corners: grid declaration is missing.", __FILE__, __LINE__ );
}

void generate_cell_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, struct grid * cell_grid) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->generate_cell_grid != NULL)
      grid->child_callback->generate_cell_grid(grid, coordinates_x, coordinates_y,
                                               cell_grid);
   else
      abort_message ( "ERROR: generate_cell_grid: grid declaration is missing.", __FILE__, __LINE__ );
}

void pack_grid(struct grid const grid, double ** dble_buf,
               unsigned dble_buf_offset, unsigned * dble_buf_data_size,
               unsigned * dble_buf_size, unsigned ** uint_buf,
               unsigned uint_buf_offset, unsigned * uint_buf_data_size,
               unsigned * uint_buf_size) {

   if (grid.status == UNDECLARED)
      grid_is_undeclared();

   if (grid.child_callback->pack_grid != NULL)
      grid.child_callback->pack_grid(grid, dble_buf,
         dble_buf_offset, dble_buf_data_size, dble_buf_size, uint_buf, uint_buf_offset,
         uint_buf_data_size, uint_buf_size);
   else
      abort_message ( "ERROR: pack_grid: grid declaration is missing.", __FILE__, __LINE__ );
}

void generate_subgrid(struct grid * grid, unsigned * selected_local_cell_ids,
                      unsigned num_local_cells, struct grid * subgrid,
                      unsigned ** local_cell_ids, unsigned ** local_corner_ids,
                      unsigned ** local_edge_ids) {

   if (grid->status == UNDECLARED)
      grid_is_undeclared();

   if (grid->child_callback->generate_subgrid != NULL)
      grid->child_callback->generate_subgrid(
         grid, selected_local_cell_ids, num_local_cells, subgrid, local_cell_ids,
         local_corner_ids, local_edge_ids);
   else
      abort_message ( "ERROR: generate_subgrid: grid declaration is missing.", __FILE__, __LINE__ );
}

void pack_grid_cell(struct grid_cell cell, double ** dble_buf,
                    unsigned dble_buf_offset, unsigned * dble_buf_data_size,
                    unsigned * dble_buf_size, unsigned ** uint_buf,
                    unsigned uint_buf_offset, unsigned * uint_buf_data_size,
                    unsigned * uint_buf_size) {

   unsigned required_dble_buf_size, required_uint_buf_size;

   required_dble_buf_size = 2 * cell.num_corners;
   required_uint_buf_size = cell.num_corners + 1;

   ENSURE_ARRAY_SIZE(*dble_buf, *dble_buf_size, dble_buf_offset+required_dble_buf_size);
   ENSURE_ARRAY_SIZE(*uint_buf, *uint_buf_size, uint_buf_offset+required_uint_buf_size);

   memcpy((*dble_buf)+dble_buf_offset, cell.coordinates_x, cell.num_corners * sizeof(double));
   memcpy((*dble_buf)+dble_buf_offset+cell.num_corners, cell.coordinates_y,
          cell.num_corners * sizeof(double));

   *dble_buf_data_size = required_dble_buf_size;

   (*uint_buf)[uint_buf_offset] = cell.num_corners;

   unsigned i;
   for (i = 1; i <= cell.num_corners; ++i)
      (*uint_buf)[uint_buf_offset+i] = cell.edge_type[i-1];

   *uint_buf_data_size = required_uint_buf_size;
}

void unpack_grid_cell(struct grid_cell * cell, double * dble_buf,
                      unsigned * dble_buf_data_size, unsigned * uint_buf,
                      unsigned * uint_buf_data_size) {

   unsigned num_corners;

   num_corners = uint_buf[0];

   *dble_buf_data_size = 2 * num_corners;
   *uint_buf_data_size = num_corners + 1;

   if (num_corners != cell->num_corners) {
      cell->coordinates_x = realloc (cell->coordinates_x, num_corners * sizeof(cell->coordinates_x[0]));
      cell->coordinates_y = realloc (cell->coordinates_y, num_corners * sizeof(cell->coordinates_y[0]));
      cell->edge_type = realloc (cell->edge_type, num_corners * sizeof(cell->edge_type[0]));
   }

   cell->num_corners = num_corners;
   memcpy(cell->coordinates_x, dble_buf, num_corners * sizeof(double));
   memcpy(cell->coordinates_y, dble_buf+num_corners, num_corners * sizeof(double));

   unsigned i;
   for (i = 1; i <= num_corners; ++i)
     cell->edge_type[i-1] = (enum edge_type)uint_buf[i];
}

struct grid_search * get_grid_search(struct grid * grid) {

   return bucket_search_new(grid);
}

void free_grid(struct grid * grid) {

   if (grid->status == DECLARED &&
       grid->child_callback->free_grid != NULL)
      grid->child_callback->free_grid(grid);

   free_dep_list(&(grid->cell_to_neigh));

   grid->status = UNDECLARED;

   grid->child_data = NULL;
   grid->child_callback = NULL;
}
