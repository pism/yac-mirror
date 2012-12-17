/**
 * @file grid_packed_cell.c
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

#include "grid.h"
#include "grid_packed_cell.h"
#include "dep_list.h"
#include "geometry.h"

struct packed_cell_grid {
   enum edge_type * edge_type;
   unsigned *  num_cell_corners;
   unsigned num_cells;
   unsigned * prescan;
};

static unsigned get_num_cell_corners_packed(struct grid const grid, unsigned cell_index) {

   struct packed_cell_grid * packed_cell_grid;

   packed_cell_grid = grid.child_data;

   return packed_cell_grid->num_cell_corners[cell_index];
}

static unsigned const * get_cell_x_coord_indices_packed(struct grid const grid,
                                                        unsigned cell_index) {

   struct packed_cell_grid * packed_cell_grid;

   packed_cell_grid = grid.child_data;

   static unsigned * cell_corners = NULL;
   static unsigned curr_cell_corners_size = 0;

   if (packed_cell_grid->num_cell_corners[cell_index] >
       curr_cell_corners_size) {

      curr_cell_corners_size = packed_cell_grid->num_cell_corners[cell_index];
      cell_corners = realloc(cell_corners, curr_cell_corners_size * sizeof(*cell_corners));
   }

   unsigned i;

   cell_corners[0] = packed_cell_grid->prescan[cell_index];

   for (i = 1; i < packed_cell_grid->num_cell_corners[cell_index]; ++i) {

      cell_corners[i] = cell_corners[i-1];
   }

   return cell_corners;
}

static unsigned const * get_cell_y_coord_indices_packed(struct grid const grid,
                                                        unsigned cell_index) {

   return get_cell_x_coord_indices_packed(grid, cell_index);
}

static unsigned get_size_x_coords_packed(struct grid const grid) {

   struct packed_cell_grid * packed_cell_grid;

   packed_cell_grid = grid.child_data;

   return packed_cell_grid->prescan[packed_cell_grid->num_cells-1] +
          packed_cell_grid->num_cell_corners[packed_cell_grid->num_cells-1];
}

static unsigned get_size_y_coords_packed(struct grid const grid) {

   return get_size_x_coords_packed(grid);
}

static double const * get_x_coords_packed(struct grid * grid) {

   return grid->cell_corners_x;
}

static double const * get_y_coords_packed(struct grid * grid) {

   return grid->cell_corners_y;
}

static void set_x_coords_packed(struct grid * grid, double * x_coords) {

   grid->cell_corners_x = x_coords;
}

static void set_y_coords_packed(struct grid * grid, double * y_coords) {

   grid->cell_corners_y = y_coords;
}

static unsigned get_num_grid_cells_packed(struct grid const grid) {

   struct packed_cell_grid * packed_cell_grid;

   packed_cell_grid = grid.child_data;

   return packed_cell_grid->num_cells;
}

static void get_grid_cell_packed(struct grid const grid, unsigned cell_index,
                                 struct grid_cell * cell) {

   struct packed_cell_grid * packed_cell_grid;

   packed_cell_grid = grid.child_data;
                           
   unsigned num_corners;

   num_corners = get_num_cell_corners_packed(grid, cell_index);

   // if the memory for the coordintes needs to be reallocated
   if (num_corners != cell->num_corners) {
      cell->coordinates_x = realloc (cell->coordinates_x, num_corners * sizeof(cell->coordinates_x[0]));
      cell->coordinates_y = realloc (cell->coordinates_y, num_corners * sizeof(cell->coordinates_y[0]));
      cell->edge_type = realloc (cell->edge_type, num_corners * sizeof(cell->edge_type[0]));
   }

   cell->num_corners = num_corners;

   unsigned i;

   // set the corners for of the cell
   for (i = 0; i < num_corners; ++i) {

      cell->coordinates_x[i] =
         grid.cell_corners_x[packed_cell_grid->prescan[cell_index]+i];
      cell->coordinates_y[i] =
         grid.cell_corners_y[packed_cell_grid->prescan[cell_index]+i];
   }

   // set the edge type for the cell
   for (i = 0; i < num_corners; ++i)
      cell->edge_type[i] =
         packed_cell_grid->edge_type[packed_cell_grid->prescan[cell_index]+i];
}

static void copy_grid_packed(struct grid const source, struct grid * target) {

   struct packed_cell_grid * tgt_packed_cell_grid, * src_packed_cell_grid;

   tgt_packed_cell_grid = malloc(1 * sizeof(*tgt_packed_cell_grid));

   target->child_data = tgt_packed_cell_grid;

   src_packed_cell_grid = source.child_data;

   *tgt_packed_cell_grid = *src_packed_cell_grid;
}

static void free_grid_packed(struct grid * grid) {

   struct packed_cell_grid * packed_cell_grid;

   packed_cell_grid = grid->child_data;

   free(grid->cell_corners_x);
   free(grid->cell_corners_y);
   free(packed_cell_grid->edge_type);
   free(packed_cell_grid->num_cell_corners);
   free(packed_cell_grid->prescan);

   free(packed_cell_grid);
   free(grid->child_callback);
}

static void set_child_callback(struct child_grid_data * child) {

   child->copy_grid                   = copy_grid_packed;
   child->get_2d_grid_extent          = NULL; // not implemented
   child->get_grid_cell               = get_grid_cell_packed;
   child->get_size_x_coords           = get_size_x_coords_packed;
   child->get_size_y_coords           = get_size_y_coords_packed;
   child->get_x_coords                = get_x_coords_packed;
   child->get_y_coords                = get_y_coords_packed;
   child->set_x_coords                = set_x_coords_packed;
   child->set_y_coords                = set_y_coords_packed;
   child->get_size_cell_grid_x_coords = NULL; // not implemented
   child->get_size_cell_grid_y_coords = NULL; // not implemented
   child->get_num_grid_cells          = get_num_grid_cells_packed;
   child->get_num_grid_corners        = NULL; // not implemented
   child->get_num_cell_corners        = get_num_cell_corners_packed;
   child->get_num_grid_edges          = NULL; // not implemented
   child->get_num_corner_edges        = NULL; // not implemented
   child->get_corner_edges            = NULL; // not implemented
   child->get_cell_edge_indices       = NULL; // not implemented
   child->get_edge_type               = NULL; // not implemented
   child->get_cell_edge_indices       = NULL; // not implemented
   child->get_cell_corner_indices     = NULL; // not implemented
   child->get_cell_x_coord_indices    = get_cell_x_coord_indices_packed;
   child->get_cell_y_coord_indices    = get_cell_y_coord_indices_packed;
   child->get_corner_x_coord_index    = NULL; // not implemented
   child->get_corner_y_coord_index    = NULL; // not implemented
   child->get_corner_x_coord          = NULL; // not implemented
   child->get_corner_y_coord          = NULL; // not implemented
   child->get_aux_grid_cell           = NULL; // not implemented
   child->get_cell_neigh_dep_list     = NULL; // not implemented
   child->get_boundary_corners        = NULL; // not implemented
   child->generate_cell_grid          = NULL; // not implemented
   child->generate_subgrid            = NULL; // not implemented
   child->pack_grid                   = NULL; // not implemented
   child->free_grid                   = free_grid_packed;
}

void init_packed_cell_grid(struct grid * grid, double * dble_buf,
                           unsigned * uint_buf, unsigned num_cells) {

   init_grid(grid);

   grid->child_callback = malloc(1 * sizeof(struct child_grid_data));

   set_child_callback(grid->child_callback);

   grid->status = DECLARED;

   struct packed_cell_grid * packed_cell_grid;

   packed_cell_grid = malloc(1 * sizeof(*packed_cell_grid));

   grid->child_data = packed_cell_grid;

   packed_cell_grid->prescan = malloc(num_cells * sizeof(packed_cell_grid->prescan[0]));
   packed_cell_grid->num_cell_corners = malloc(num_cells * sizeof(packed_cell_grid->num_cell_corners[0]));
   packed_cell_grid->num_cells = num_cells;

   unsigned i, j, num_corners, * curr_num_corners;

   num_corners = 0;

   packed_cell_grid->prescan[0] = 0;
   curr_num_corners = uint_buf;

   for (i = 1; i < num_cells; ++i) {

      packed_cell_grid->num_cell_corners[i-1] = *curr_num_corners;
      packed_cell_grid->prescan[i] =
         packed_cell_grid->prescan[i-1] + *curr_num_corners;

      curr_num_corners += *curr_num_corners + 1;
   }

   packed_cell_grid->num_cell_corners[num_cells-1] = *curr_num_corners;

   unsigned total_num_corners;

   total_num_corners = packed_cell_grid->prescan[num_cells-1] + *curr_num_corners;

   packed_cell_grid->edge_type = malloc(total_num_corners * sizeof(packed_cell_grid->edge_type[0]));
   grid->cell_corners_x = malloc(total_num_corners * sizeof(grid->cell_corners_x[0]));
   grid->cell_corners_y = malloc(total_num_corners * sizeof(grid->cell_corners_y[0]));

   enum edge_type * curr_edge_type;
   double * curr_cell_corners_x;
   double * curr_cell_corners_y;
   double * curr_dble_buf;

   curr_num_corners = uint_buf;
   curr_edge_type = packed_cell_grid->edge_type;
   curr_cell_corners_x = grid->cell_corners_x;
   curr_cell_corners_y = grid->cell_corners_y;
   curr_dble_buf = dble_buf;

   for (i = 0; i < num_cells; ++i) {

      for (j = 0; j < *curr_num_corners; ++j) {

         curr_edge_type[j] = (enum edge_type) curr_num_corners[j+1];
         curr_cell_corners_x[j] = curr_dble_buf[j];
         curr_cell_corners_y[j] = curr_dble_buf[j+*curr_num_corners];
      }

      curr_edge_type += packed_cell_grid->num_cell_corners[i];
      curr_cell_corners_x += packed_cell_grid->num_cell_corners[i];
      curr_cell_corners_y += packed_cell_grid->num_cell_corners[i];
      curr_num_corners += packed_cell_grid->num_cell_corners[i] + 1;
      curr_dble_buf += 2*(packed_cell_grid->num_cell_corners[i]);
   }
}
