/**
 * @file grid_curve2d.c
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
#include <math.h>

#include "grid.h"
#include "grid_curve2d.h"
#include "utils.h"
#include "dep_list.h"
#include "geometry.h"
#include "ensure_array_size.h"
#include "sphere_part.h"
#include "bucket_search.h"

// routine declarations

static struct grid * copy_grid_curve2d(struct grid * grid);
static void get_2d_grid_extent_curve2d(struct grid * grid, double (* extent)[2]);
static void get_grid_cell_curve2d(struct grid * grid, unsigned cell_index,
                                  struct grid_cell * cell);
static void get_grid_cell2_curve2d(struct grid * grid, unsigned cell_index,
                                   struct grid_cell * cell,
                                   struct bounding_circle * bnd_circle);
static unsigned get_size_x_coords_curve2d(struct grid * grid);
static unsigned get_size_y_coords_curve2d(struct grid * grid);
static void set_x_coords_curve2d(struct grid * grid, double * x_coords);
static void set_y_coords_curve2d(struct grid * grid, double * y_coords);
static double const * get_x_coords_curve2d(struct grid * grid);
static double const * get_y_coords_curve2d(struct grid * grid);
static unsigned get_size_cell_grid_x_coords_curve2d(struct grid * grid);
static unsigned get_size_cell_grid_y_coords_curve2d(struct grid * grid);
static unsigned get_num_grid_cells_curve2d(struct grid * grid);
static unsigned get_num_grid_corners_curve2d(struct grid * grid);
static unsigned get_num_cell_corners_curve2d(struct grid * grid, unsigned cell_index);
static unsigned get_num_corner_cells_curve2d(struct grid * grid, unsigned corner_index);
static unsigned get_num_grid_edges_curve2d(struct grid * grid);
static unsigned get_num_corner_edges_curve2d(struct grid * grid, unsigned corner_index);
static unsigned get_num_cell_edges_curve2d(struct grid * grid, unsigned cell_index);
static unsigned const * get_corner_edges_curve2d(struct grid * grid, unsigned corner_index);
static unsigned const * get_cell_edge_indices_curve2d(struct grid * grid,
                                                      unsigned cell_index);
static enum yac_edge_type get_edge_type_curve2d(struct grid * grid, unsigned edge_index);
static unsigned const * get_cell_corner_indices_curve2d(struct grid * grid,
                                                        unsigned cell_index);
static unsigned const * get_corner_cell_indices_curve2d(struct grid * grid,
                                                        unsigned corner_index);
static unsigned const * get_cell_x_coord_indices_curve2d(struct grid * grid,
                                                         unsigned cell_index);
static unsigned const * get_cell_y_coord_indices_curve2d(struct grid * grid,
                                                         unsigned cell_index);
static unsigned get_corner_x_coord_index_curve2d(struct grid * grid, unsigned corner_index);
static unsigned get_corner_y_coord_index_curve2d(struct grid * grid, unsigned corner_index);
static double get_corner_x_coord_curve2d(struct grid * grid, unsigned corner_index);
static double get_corner_y_coord_curve2d(struct grid * grid, unsigned corner_index);
static int get_aux_grid_cell_curve2d(struct grid * grid, unsigned corner_index,
                                     unsigned * cell_indices, enum yac_edge_type * edge_type);
static struct dep_list get_cell_neigh_dep_list_curve2d(struct grid * grid);
static void get_boundary_corners_curve2d(struct grid * grid, unsigned * bnd_corners,
                                         unsigned * num_bnd_corners);
static struct grid * generate_cell_grid_curve2d(struct grid * grid,
                                                double * coordinates_x, 
                                                double * coordinates_y);
static struct grid * generate_subgrid_curve2d(struct grid * grid,
                                              unsigned * selected_local_cell_ids,
                                              unsigned num_local_cells,
                                              unsigned ** local_cell_ids,
                                              unsigned ** local_corner_ids,
                                              unsigned ** local_edge_ids);
static void pack_grid_curve2d(struct grid * grid, double ** dble_buf,
                              unsigned dble_buf_offset, unsigned * dble_buf_data_size,
                              unsigned * dble_buf_size, unsigned ** uint_buf,
                              unsigned uint_buf_offset, unsigned * uint_buf_data_size,
                              unsigned * uint_buf_size);
static struct grid_search * get_grid_search_curve2d(struct grid * grid);
static void delete_grid_curve2d(struct grid * grid);

static struct grid_vtable curve2d_grid_vtable = {

   .copy                        = copy_grid_curve2d,
   .get_2d_extent               = get_2d_grid_extent_curve2d,
   .get_grid_cell               = get_grid_cell_curve2d,
   .get_grid_cell2              = get_grid_cell2_curve2d,
   .get_size_x_coords           = get_size_x_coords_curve2d,
   .get_size_y_coords           = get_size_y_coords_curve2d,
   .get_x_coords                = get_x_coords_curve2d,
   .get_y_coords                = get_y_coords_curve2d,
   .set_x_coords                = set_x_coords_curve2d,
   .set_y_coords                = set_y_coords_curve2d,
   .get_size_cell_grid_x_coords = get_size_cell_grid_x_coords_curve2d,
   .get_size_cell_grid_y_coords = get_size_cell_grid_y_coords_curve2d,
   .get_num_grid_cells          = get_num_grid_cells_curve2d,
   .get_num_grid_corners        = get_num_grid_corners_curve2d,
   .get_num_cell_corners        = get_num_cell_corners_curve2d,
   .get_num_corner_cells        = get_num_corner_cells_curve2d,
   .get_num_grid_edges          = get_num_grid_edges_curve2d,
   .get_num_corner_edges        = get_num_corner_edges_curve2d,
   .get_num_cell_edges          = get_num_cell_edges_curve2d,
   .get_corner_edges            = get_corner_edges_curve2d,
   .get_cell_edge_indices       = get_cell_edge_indices_curve2d,
   .get_edge_type               = get_edge_type_curve2d,
   .get_cell_corner_indices     = get_cell_corner_indices_curve2d,
   .get_corner_cell_indices     = get_corner_cell_indices_curve2d,
   .get_cell_x_coord_indices    = get_cell_x_coord_indices_curve2d,
   .get_cell_y_coord_indices    = get_cell_y_coord_indices_curve2d,
   .get_corner_x_coord          = get_corner_x_coord_curve2d,
   .get_corner_y_coord          = get_corner_y_coord_curve2d,
   .get_corner_x_coord_index    = get_corner_x_coord_index_curve2d,
   .get_corner_y_coord_index    = get_corner_y_coord_index_curve2d,
   .get_aux_grid_cell           = get_aux_grid_cell_curve2d,
   .get_cell_neigh_dep_list     = get_cell_neigh_dep_list_curve2d,
   .get_boundary_corners        = get_boundary_corners_curve2d,
   .generate_cell_grid          = generate_cell_grid_curve2d,
   .generate_subgrid            = generate_subgrid_curve2d,
   .pack_grid                   = pack_grid_curve2d,
   .get_grid_search             = get_grid_search_curve2d,
   .delete                      = delete_grid_curve2d
};

struct curve2d_grid {
   struct grid_vtable * vtable;

   struct dep_list cell_to_neigh; //!< dependency list containing cell neighbourhood
                                  //!< information (automatically generated once it is
                                  //!< needed)

   double * cell_corners_x,       //!< latitude data
          * cell_corners_y,       //!< longitude data
          * cell_corners_xyz;     //!< 3d coordinates

   unsigned cell_corners_x_by_user; //!< indicates whether cell_corners_x was provided by
                                    //!< the user or automatically generated by a grid
                                    //!< routine
   unsigned cell_corners_y_by_user; //!< indicates whether cell_corners_y was provided by
                                    //!< the user or automatically generated by a grid
                                    //!< routine

   unsigned num_cells[2];
   unsigned cyclic[2];

   struct grid_search * grid_search;
};

static unsigned const * get_cell_x_coord_indices_curve2d(struct grid * grid,
                                                         unsigned cell_index) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   static unsigned cell_corners[4];
   unsigned cell_x_index, cell_y_index;
   unsigned num_coords_in_x;
   unsigned offset;

   cell_y_index = cell_index / curve2d_grid->num_cells[0];
   cell_x_index = cell_index - cell_y_index * curve2d_grid->num_cells[0];
   num_coords_in_x = curve2d_grid->num_cells[0] +
                     ((curve2d_grid->cyclic[0])?0:1);

   offset = cell_x_index + cell_y_index * num_coords_in_x;

   cell_corners[0] = offset;
   if (curve2d_grid->cyclic[0] &&
       cell_x_index + 1 == curve2d_grid->num_cells[0]) {
      cell_corners[1] = offset + 1 - num_coords_in_x;
      cell_corners[2] = offset + 1;
   } else {
      cell_corners[1] = offset + 1;
      cell_corners[2] = offset + 1 +num_coords_in_x;
   }
   cell_corners[3] = offset     +num_coords_in_x;

   return cell_corners;
}

static unsigned const * get_cell_y_coord_indices_curve2d(struct grid * grid,
                                                         unsigned cell_index) {

   return get_cell_x_coord_indices_curve2d(grid, cell_index);
}

static double get_corner_x_coord_curve2d(struct grid * grid, unsigned corner_index) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return curve2d_grid->cell_corners_x[corner_index];
}

static double get_corner_y_coord_curve2d(struct grid * grid, unsigned corner_index) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return curve2d_grid->cell_corners_y[corner_index];
}

static unsigned get_corner_x_coord_index_curve2d(struct grid * grid, unsigned corner_index) {

   return corner_index;
}

static unsigned get_corner_y_coord_index_curve2d(struct grid * grid, unsigned corner_index) {

   return corner_index;
}

static int get_aux_grid_cell_curve2d(struct grid * grid, unsigned corner_index,
                                     unsigned * cell_indices, enum yac_edge_type * edge_type) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   unsigned row, column;

   if (!curve2d_grid->cyclic[0]) {

      row = corner_index / (curve2d_grid->num_cells[0] + 1);
      column = corner_index - (curve2d_grid->num_cells[0] + 1) * row;

      if (row == 0 || row == curve2d_grid->num_cells[1] ||
          column == 0 || column == curve2d_grid->num_cells[0])
         return 1 == 0;

      cell_indices[0] = (row - 1) * curve2d_grid->num_cells[0] + column - 1;
      cell_indices[1] = (row - 1) * curve2d_grid->num_cells[0] + column;
      cell_indices[2] = row * curve2d_grid->num_cells[0] + column;
      cell_indices[3] = row * curve2d_grid->num_cells[0] + column - 1;

   } else {

      row = corner_index / curve2d_grid->num_cells[0];
      column = corner_index - curve2d_grid->num_cells[0] * row;

      if (row == 0 || row == curve2d_grid->num_cells[1])
         return 1 == 0;

      if (column == 0)
         cell_indices[0] = corner_index - 1;
      else
         cell_indices[0] = corner_index - curve2d_grid->num_cells[0] - 1;
      cell_indices[1] = corner_index - curve2d_grid->num_cells[0];
      cell_indices[2] = corner_index;
      if (column == 0)
         cell_indices[3] = corner_index + curve2d_grid->num_cells[0] - 1;
      else
         cell_indices[3] = corner_index - 1;
   } // if (!curve2d_grid->cyclic[0])

   edge_type[0] = LAT_CIRCLE;
   edge_type[1] = LON_CIRCLE;
   edge_type[2] = LAT_CIRCLE;
   edge_type[3] = LON_CIRCLE;

   return 1 == 1;
}

static unsigned get_size_x_coords_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return (curve2d_grid->num_cells[0] + ((curve2d_grid->cyclic[0])?0:1)) *
          (curve2d_grid->num_cells[1] + 1);
}

static unsigned get_size_y_coords_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return (curve2d_grid->num_cells[0] + ((curve2d_grid->cyclic[0])?0:1)) *
          (curve2d_grid->num_cells[1] + 1);
}

static double const * get_x_coords_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return curve2d_grid->cell_corners_x;
}

static double const * get_y_coords_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return curve2d_grid->cell_corners_y;
}

static void set_x_coords_curve2d(struct grid * grid, double * x_coords) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   if (!curve2d_grid->cell_corners_x_by_user)
      free(curve2d_grid->cell_corners_x);

   free(curve2d_grid->cell_corners_xyz);
   curve2d_grid->cell_corners_xyz = NULL;

   curve2d_grid->cell_corners_x_by_user = 1 == 1;
   curve2d_grid->cell_corners_x = x_coords;
}

static void set_y_coords_curve2d(struct grid * grid, double * y_coords) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   if (!curve2d_grid->cell_corners_y_by_user)
      free(curve2d_grid->cell_corners_y);

   free(curve2d_grid->cell_corners_xyz);
   curve2d_grid->cell_corners_xyz = NULL;

   curve2d_grid->cell_corners_y_by_user = 1 == 1;
   curve2d_grid->cell_corners_y = y_coords;
}

static unsigned get_size_cell_grid_x_coords_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return (curve2d_grid->num_cells[0] - ((curve2d_grid->cyclic[0])?1:0)) *
          curve2d_grid->num_cells[1];
}

static unsigned get_size_cell_grid_y_coords_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return (curve2d_grid->num_cells[0] - ((curve2d_grid->cyclic[0])?1:0)) *
          curve2d_grid->num_cells[1];
}

static unsigned get_num_grid_cells_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return curve2d_grid->num_cells[0] * curve2d_grid->num_cells[1];
}

static unsigned get_num_grid_corners_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return (curve2d_grid->num_cells[0]+((curve2d_grid->cyclic[0])?0:1)) * 
          (curve2d_grid->num_cells[1]+1);
}

static unsigned get_num_cell_corners_curve2d(struct grid * grid, unsigned cell_index) {

   return 4;
}

static unsigned get_num_cell_edges_curve2d(struct grid * grid, unsigned cell_index) {

   return 4;
}

static unsigned get_num_grid_edges_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   return (curve2d_grid->num_cells[0] + ((curve2d_grid->cyclic[0])?0:1)) *
          curve2d_grid->num_cells[1] + curve2d_grid->num_cells[0] *
          (curve2d_grid->num_cells[1] + 1);
}

static unsigned get_num_corner_edges_curve2d(struct grid * grid, unsigned corner_index) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   unsigned num_edges = 4;

   unsigned temp;

   if (!curve2d_grid->cyclic[0]) {

      temp = corner_index / (curve2d_grid->num_cells[0] + 1);
      if (temp == 0 || temp == curve2d_grid->num_cells[1])
         --num_edges;

      temp = corner_index - (curve2d_grid->num_cells[0] + 1) * temp;
      if (temp == 0 || temp == curve2d_grid->num_cells[0])
         --num_edges;
   } else {

      temp = corner_index / curve2d_grid->num_cells[0];
      if (temp == 0 || temp == curve2d_grid->num_cells[1])
         --num_edges;
   }

   return num_edges;
}

static unsigned get_num_corner_cells_curve2d(struct grid * grid, unsigned corner_index) {

   return 1 << (get_num_corner_edges_curve2d(grid, corner_index) - 2);
}

static void generate_cell_neigh_dep_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   unsigned total_num_neighs;
   unsigned num_cells;
   unsigned * num_neigh_per_cell;
   unsigned * cell_neigh_dependencies;
   unsigned * curr_cell_neigh_dep;
   unsigned curr_cell_index;

   unsigned i, j, k;

   total_num_neighs = 0;

   num_cells = get_num_grid_cells_curve2d(grid);
   num_neigh_per_cell = calloc (num_cells, sizeof (num_neigh_per_cell[0]));

   // compute the number of total neighbours
   total_num_neighs = 0;
   // if there are inner cells (which always have 8 neighbours)
   if (curve2d_grid->num_cells[0] > 2 &&
       curve2d_grid->num_cells[1] > 2)
      total_num_neighs = (curve2d_grid->num_cells[0]-2) *
                         (curve2d_grid->num_cells[1]-2) * 8;
   // if the right and left boundary contains cells
   if (curve2d_grid->num_cells[1] > 2) {

      if (curve2d_grid->num_cells[0] > 1) {
         // if this boundary is cyclic
         if (curve2d_grid->cyclic[0])
            total_num_neighs += 2 * 8 * (curve2d_grid->num_cells[1]-2);
         else
            total_num_neighs += 2 * 5 * (curve2d_grid->num_cells[1]-2);
      } else
         total_num_neighs += 2 * (curve2d_grid->num_cells[1]-2);
   }
   // if the upper and lower boundary contains cells
   if (curve2d_grid->num_cells[0] > 2) {

      if (curve2d_grid->num_cells[1] > 1) {
         // if this boundary is cyclic
         if (curve2d_grid->cyclic[1])
            total_num_neighs += 2 * 8 * (curve2d_grid->num_cells[0]-2);
         else
            total_num_neighs += 2 * 5 * (curve2d_grid->num_cells[0]-2);
      } else
         total_num_neighs += 2 * (curve2d_grid->num_cells[0]-2);
   }
   // add the number of neighbours for the four corners
   if ((curve2d_grid->num_cells[0] > 1) && (curve2d_grid->num_cells[0] > 1)) {
      total_num_neighs += 4 * 3;
      if (curve2d_grid->cyclic[0]) total_num_neighs += 4 * 2;
      if (curve2d_grid->cyclic[1]) total_num_neighs += 4 * 2;
      if (curve2d_grid->cyclic[0] && curve2d_grid->cyclic[1])
         total_num_neighs += 4 * 1;
   } else if (!((curve2d_grid->num_cells[0] == 1) && (curve2d_grid->num_cells[1] == 1))) {
      total_num_neighs += 2;
      if ((curve2d_grid->num_cells[0] == 1) && curve2d_grid->cyclic[1])
         total_num_neighs += 2;
      if ((curve2d_grid->num_cells[1] == 1) && curve2d_grid->cyclic[0])
         total_num_neighs += 2;
   }

   //as an upper estimate we assume that there are 4 neighbours per cell
   cell_neigh_dependencies = malloc (total_num_neighs * sizeof(cell_neigh_dependencies[0]));

   enum position {
      LOW   = 1 << 0,
      LORI  = 1 << 1, // lower right
      RIGHT = 1 << 2,
      UPRI  = 1 << 3, // upper right
      UP    = 1 << 4,
      UPLE  = 1 << 5, // upper left
      LEFT  = 1 << 6, 
      LOLE  = 1 << 7, // lower left
      FULL  = 255
   };

   unsigned valid_neigh, temp_vaid_neigh;
   unsigned neigh_offset[8];

   // set the neighbours
   curr_cell_neigh_dep = cell_neigh_dependencies;
   for (i = 0; i < curve2d_grid->num_cells[1]; ++i) {

      neigh_offset[0] =     - curve2d_grid->num_cells[0];
      neigh_offset[1] =   1 - curve2d_grid->num_cells[0];
      neigh_offset[2] =   1;
      neigh_offset[3] =   1 + curve2d_grid->num_cells[0];
      neigh_offset[4] =       curve2d_grid->num_cells[0];
      neigh_offset[5] = - 1 + curve2d_grid->num_cells[0];
      neigh_offset[6] = - 1;
      neigh_offset[7] = - 1 - curve2d_grid->num_cells[0];

      temp_vaid_neigh = FULL;

      // if the grid is not cyclic in vertical direction
      if (!curve2d_grid->cyclic[1]) {
         // if we are at the lower boundary of the grid
         if (i == 0) temp_vaid_neigh &= ~(LOW + LOLE + LORI); // deactivates the 3 lower neighs
         // if we are at the upper boundary of the grid
         else if (i == curve2d_grid->num_cells[1]-1)
            temp_vaid_neigh &= ~(UP + UPRI + UPLE); // deactivates the 3 upper neighs
      } else {
         // if we are at the lower boundary of the grid
         if (i == 0) {
            neigh_offset[0] += num_cells;
            neigh_offset[1] += num_cells;
            neigh_offset[7] += num_cells;
                // if we are at the upper boundary of the grid
         } else if (i == curve2d_grid->num_cells[0]-1) {
            neigh_offset[1] -= num_cells;
            neigh_offset[2] -= num_cells;
            neigh_offset[3] -= num_cells;
         }
      }

      // if we only have one column of cells
      if ((curve2d_grid->num_cells[0] == 1))
         temp_vaid_neigh &= ~(LORI + RIGHT + UPRI + LOLE + LEFT + UPLE);
            // deactivates left and right neighbours

      // if we only have one row of cells
      if ((curve2d_grid->num_cells[1] == 1))
         temp_vaid_neigh &= ~(UPLE + UP + UPRI + LOLE + LOW + LORI);
            // deactivates lower and upper neighbours

      for (j = 0; j < curve2d_grid->num_cells[0]; ++j) {

         valid_neigh = temp_vaid_neigh;
         // if the grid is not cyclic in horizontal direction
         if (!curve2d_grid->cyclic[0]) {
            // if we are at the left boundary of the grid
            if (j == 0) valid_neigh &= ~(LEFT + LOLE + UPLE); // deactivates the 3 left neighs
            // if we are at the right boundary of the grid
            else if (j == curve2d_grid->num_cells[0]-1)
               valid_neigh &= ~(RIGHT + UPRI + LORI); // deactivates the 3 right neighs
         } else {
            // if we are at the left boundary of the grid
            if (j == 0) {
               neigh_offset[5] += curve2d_grid->num_cells[0];
               neigh_offset[6] += curve2d_grid->num_cells[0];
               neigh_offset[7] += curve2d_grid->num_cells[0];
             // if we are at the right boundary of the grid
            } else if (j == curve2d_grid->num_cells[0]-1) {
               neigh_offset[1] -= curve2d_grid->num_cells[0];
               neigh_offset[2] -= curve2d_grid->num_cells[0];
               neigh_offset[3] -= curve2d_grid->num_cells[0];
            }
         }

         curr_cell_index = j + i * curve2d_grid->num_cells[0];

         // for all neighbours
         for (k = 0; k < 8; ++k) {

            if (valid_neigh & (1 << k)) {

               ++num_neigh_per_cell[curr_cell_index];
               *(curr_cell_neigh_dep++) = curr_cell_index + neigh_offset[k];
            }
         }

         // reset neigh_offset array if necessary
         if (curve2d_grid->cyclic[0]) {
            if (j == 0) {
               neigh_offset[5] -= curve2d_grid->num_cells[0];
               neigh_offset[6] -= curve2d_grid->num_cells[0];
               neigh_offset[7] -= curve2d_grid->num_cells[0];
            } else if (j == curve2d_grid->num_cells[0]-1) {
               neigh_offset[5] += curve2d_grid->num_cells[0];
               neigh_offset[6] += curve2d_grid->num_cells[0];
               neigh_offset[7] += curve2d_grid->num_cells[0];
            }
         }
      }
   }

   yac_set_dependencies (&(curve2d_grid->cell_to_neigh), num_cells, num_neigh_per_cell,
                         cell_neigh_dependencies);
}

static void get_boundary_corners_curve2d(struct grid * grid, unsigned * bnd_corners,
                                         unsigned * num_bnd_corners) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   unsigned i;

   if (!curve2d_grid->cyclic[0]) {

      *num_bnd_corners = 2 * curve2d_grid->num_cells[0] +
                         2 * curve2d_grid->num_cells[1];

      for (i = 0; i <= curve2d_grid->num_cells[0]; ++i) {

         bnd_corners[2*i]   = i;
         bnd_corners[2*i+1] = i + (curve2d_grid->num_cells[0]+1) *
                              curve2d_grid->num_cells[1];
      }

      for (i = 1; i < curve2d_grid->num_cells[1]; ++i) {

         bnd_corners[2*(i+curve2d_grid->num_cells[0])]   = i * (curve2d_grid->num_cells[0]+1);
         bnd_corners[2*(i+curve2d_grid->num_cells[0])+1] =
            i * (curve2d_grid->num_cells[0]+1) + curve2d_grid->num_cells[0];
      }
   } else {

      *num_bnd_corners = 2 * curve2d_grid->num_cells[0];

      for (i = 0; i < curve2d_grid->num_cells[0]; ++i) {

         bnd_corners[i] = i;
         bnd_corners[curve2d_grid->num_cells[0]+i] =
            i + curve2d_grid->num_cells[0] * curve2d_grid->num_cells[1];
      }
   }
}

static struct dep_list get_cell_neigh_dep_list_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   if (curve2d_grid->cell_to_neigh.num_elements == 0)
      generate_cell_neigh_dep_curve2d(grid);
   return curve2d_grid->cell_to_neigh;
}

static void generate_coordinates_xyz(struct curve2d_grid * curve2d_grid) {

   unsigned num_grid_corners =
      get_num_grid_corners_curve2d((struct grid *)curve2d_grid);

   curve2d_grid->cell_corners_xyz =
      malloc(3 * num_grid_corners * sizeof(*(curve2d_grid->cell_corners_xyz)));

   for (unsigned i = 0; i < num_grid_corners; ++i) {

      LLtoXYZ(curve2d_grid->cell_corners_x[i], curve2d_grid->cell_corners_y[i],
              curve2d_grid->cell_corners_xyz + 3 * i);
   }
}

static void get_grid_cell_curve2d(struct grid * grid, unsigned cell_index,
                                  struct grid_cell * cell) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   if (curve2d_grid->cell_corners_xyz == NULL)
      generate_coordinates_xyz(curve2d_grid);

   unsigned num_corners;

   double const tol = 1e-12;

   num_corners = get_num_cell_corners_curve2d(grid, cell_index);

   // if the memory for the coordintes needs to be reallocated
   if (num_corners > cell->array_size) {
      cell->coordinates_x = realloc (cell->coordinates_x, num_corners * sizeof(cell->coordinates_x[0]));
      cell->coordinates_y = realloc (cell->coordinates_y, num_corners * sizeof(cell->coordinates_y[0]));
      cell->coordinates_xyz = realloc (cell->coordinates_xyz, 3 * num_corners * sizeof(cell->coordinates_xyz[0]));
      cell->edge_type = realloc (cell->edge_type, num_corners * sizeof(cell->edge_type[0]));
      cell->array_size = num_corners;
   }

   cell->num_corners = num_corners;

   // set the corners for of the cell
   unsigned const * x_indices, * y_indices;
   unsigned i;

   x_indices = yac_get_cell_x_coord_indices(grid, cell_index);
   y_indices = yac_get_cell_y_coord_indices(grid, cell_index);

   for (i = 0; i < 4; ++i) {
      cell->coordinates_x[i] = curve2d_grid->cell_corners_x[x_indices[i]];
      cell->coordinates_y[i] = curve2d_grid->cell_corners_y[y_indices[i]];
      cell->coordinates_xyz[0+i*3] = curve2d_grid->cell_corners_xyz[0+x_indices[i]*3];
      cell->coordinates_xyz[1+i*3] = curve2d_grid->cell_corners_xyz[1+x_indices[i]*3];
      cell->coordinates_xyz[2+i*3] = curve2d_grid->cell_corners_xyz[2+x_indices[i]*3];
   }

   // set the edge type for the cell
   for (i = 0; i < cell->num_corners-1; ++i)
      if (fabs(get_angle(cell->coordinates_x[i], cell->coordinates_x[i+1])) < tol)
         cell->edge_type[i] = LON_CIRCLE;
      else
         cell->edge_type[i] = GREAT_CIRCLE;

   if (fabs(get_angle(cell->coordinates_x[i], cell->coordinates_x[0])) < tol)
      cell->edge_type[i] = LON_CIRCLE;
   else
      cell->edge_type[i] = GREAT_CIRCLE;
}

static void get_grid_cell2_curve2d(struct grid * grid, unsigned cell_index,
                                   struct grid_cell * cell,
                                   struct bounding_circle * bnd_circle) {

  get_grid_cell_curve2d(grid, cell_index, cell);
  yac_get_cell_bounding_circle(*cell, bnd_circle);
}

static unsigned const * get_corner_edges_curve2d(struct grid * grid, unsigned corner_index) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   static unsigned corners[4];
   unsigned row, column;
   unsigned edge_idx;

   if (!curve2d_grid->cyclic[0]) {

      row = corner_index / (curve2d_grid->num_cells[0] + 1);
      column = corner_index - (curve2d_grid->num_cells[0] + 1) * row;

      edge_idx = 0;

      if (row != 0)
         corners[edge_idx++] = corner_index - curve2d_grid->num_cells[0] - 1;

      if (column != 0)
         corners[edge_idx++] = corner_index - 1;

      if (column != curve2d_grid->num_cells[0])
         corners[edge_idx++] = corner_index + 1;

      if (row != curve2d_grid->num_cells[1])
         corners[edge_idx] = corner_index + curve2d_grid->num_cells[0] + 1;
   } else {

      row = corner_index / curve2d_grid->num_cells[0];
      column = corner_index - curve2d_grid->num_cells[0] * row;

      edge_idx = 0;

      if (row != 0)
         corners[edge_idx++] = corner_index - curve2d_grid->num_cells[0];

      if (column == 0)
         corners[edge_idx++] = corner_index - 1 + curve2d_grid->num_cells[0];
      else
         corners[edge_idx++] = corner_index - 1;

      if (column+1 == curve2d_grid->num_cells[0])
         corners[edge_idx++] = corner_index + 1 - curve2d_grid->num_cells[0];
      else
         corners[edge_idx++] = corner_index + 1;

      if (row != curve2d_grid->num_cells[1])
         corners[edge_idx] = corner_index + curve2d_grid->num_cells[0];
   } // if (!curve2d_grid->cyclic[0])

   return corners;
}

static unsigned const * get_cell_edge_indices_curve2d(struct grid * grid,
                                                      unsigned cell_index) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   static unsigned edges[4];
   unsigned row, column;

   if (!curve2d_grid->cyclic[0]) {

      row = cell_index / curve2d_grid->num_cells[0];
      column = cell_index - curve2d_grid->num_cells[0] * row;

      edges[0] = (2 * curve2d_grid->num_cells[0] + 1) * row + 2 * column;
      if (column+1 == curve2d_grid->num_cells[0])
         edges[1] = edges[0] + 2;
      else
         edges[1] = edges[0] + 3;
      if (row+1 == curve2d_grid->num_cells[1])
         edges[2] = (2 * curve2d_grid->num_cells[0] + 1) * (row + 1) + column;
      else
         edges[2] = edges[0] + 2 * curve2d_grid->num_cells[0] + 1;
      edges[3] = edges[0] + 1;
   } else {

      row = cell_index / curve2d_grid->num_cells[0];
      column = cell_index - curve2d_grid->num_cells[0] * row;

      // left edge
      if (column+1 == curve2d_grid->num_cells[0])
         edges[0] = 1 + 2 * curve2d_grid->num_cells[0] * row + 2 * column;
      else
         edges[0] = 2 + 2 * curve2d_grid->num_cells[0] * row + 2 * column;

      // lower edge
      if (column+1 == curve2d_grid->num_cells[0])
         edges[1] = 1 + 2 * curve2d_grid->num_cells[0] * row;
      else if (column == 0)
         edges[1] = edges[0] - 2;
      else
         edges[1] = edges[0] - 1;

      // right edge
      if (column+1 == curve2d_grid->num_cells[0])
         edges[2] = 2 + 2 * curve2d_grid->num_cells[0] * row;
      else if (column+2 == curve2d_grid->num_cells[0])
         edges[2] = edges[0] + 1;
      else
         edges[2] = edges[0] + 2;

      // upper edge
      if (row+1 == curve2d_grid->num_cells[1]) {
         if (column == 0 || column+1 == curve2d_grid->num_cells[0])
            edges[3] = edges[1] + 2 * curve2d_grid->num_cells[0];
         else
            edges[3] = 2 * curve2d_grid->num_cells[0] * curve2d_grid->num_cells[1] +
                       1 + column;
      } else
         edges[3] = edges[1] + 2 * curve2d_grid->num_cells[0];

   } // if (!curve2d_grid->cyclic[0])

   return edges;
}

static enum yac_edge_type get_edge_type_curve2d(struct grid * grid, unsigned edge_index) {

   return GREAT_CIRCLE;
}

static unsigned const * get_cell_corner_indices_curve2d(struct grid * grid,
                                                        unsigned cell_index) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   static unsigned cell_corners[4];
   unsigned x_index, y_index;

   y_index = cell_index / curve2d_grid->num_cells[0];
   x_index = cell_index - y_index * curve2d_grid->num_cells[0];

   if (!curve2d_grid->cyclic[0]) {

      cell_corners[0] =  y_index      * (curve2d_grid->num_cells[0] + 1) + x_index;
      cell_corners[1] =  y_index      * (curve2d_grid->num_cells[0] + 1) + x_index + 1;
      cell_corners[2] = (y_index + 1) * (curve2d_grid->num_cells[0] + 1) + x_index + 1;
      cell_corners[3] = (y_index + 1) * (curve2d_grid->num_cells[0] + 1) + x_index;
   } else {

      cell_corners[0] =  y_index      * curve2d_grid->num_cells[0] + x_index;
      if (x_index + 1 != curve2d_grid->num_cells[0]) {
         cell_corners[1] =  y_index      * curve2d_grid->num_cells[0] + x_index + 1;
         cell_corners[2] = (y_index + 1) * curve2d_grid->num_cells[0] + x_index + 1;
      } else {
         cell_corners[1] =  y_index      * curve2d_grid->num_cells[0];
         cell_corners[2] = (y_index + 1) * curve2d_grid->num_cells[0];
      }
      cell_corners[3] = (y_index + 1) * curve2d_grid->num_cells[0] + x_index;
   }

   return cell_corners;
}

static unsigned const * get_corner_cell_indices_curve2d(struct grid * grid,
                                                        unsigned corner_index) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   static unsigned corner_cells[4];

   unsigned row, column;
   unsigned cell_idx = 0;

   if (!curve2d_grid->cyclic[0]) {

      row = corner_index / (curve2d_grid->num_cells[0] + 1);
      column = corner_index - (curve2d_grid->num_cells[0] + 1) * row;

      if (row != 0) {

         if (column != 0)
            corner_cells[cell_idx++] = (row - 1) * curve2d_grid->num_cells[0] + column - 1;

         if (column != curve2d_grid->num_cells[0])
            corner_cells[cell_idx++] = (row - 1) * curve2d_grid->num_cells[0] + column;
      }

      if (row != curve2d_grid->num_cells[1]) {

         if (column != 0)
            corner_cells[cell_idx++] = row * curve2d_grid->num_cells[0] + column - 1;

         if (column != curve2d_grid->num_cells[0])
            corner_cells[cell_idx] = row * curve2d_grid->num_cells[0] + column;
      }
   } else {

      row = corner_index / curve2d_grid->num_cells[0];
      column = corner_index - curve2d_grid->num_cells[0] * row;

      if (row != 0) {

         if (column == 0)
            corner_cells[cell_idx++] = corner_index - 1;
         else
            corner_cells[cell_idx++] = corner_index - curve2d_grid->num_cells[0] - 1;

         corner_cells[cell_idx++] = corner_index - curve2d_grid->num_cells[0];
      }

      if (row != curve2d_grid->num_cells[1]) {

         if (column == 0)
            corner_cells[cell_idx++] = corner_index + curve2d_grid->num_cells[0] - 1;
         else
            corner_cells[cell_idx++] = corner_index - 1;

         corner_cells[cell_idx] = corner_index;
      }

   } // if (!curve2d_grid->cyclic[0])

   return corner_cells;
}

static void get_2d_grid_extent_curve2d(struct grid * grid, double (* extent)[2]) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   unsigned i;

   double const tol = 1e-12;

   //--------------------------------
   // compute the extent of the grid
   //--------------------------------

   if (get_num_grid_corners_curve2d(grid) == 0) return;
   if (extent == NULL) return;

   extent[1][0] = extent[1][1] = curve2d_grid->cell_corners_y[0];

   for (i = 1; i < get_size_y_coords_curve2d(grid); ++i) {

      if (extent[1][0] > curve2d_grid->cell_corners_y[i]) extent[1][0] = curve2d_grid->cell_corners_y[i];
      if (extent[1][1] < curve2d_grid->cell_corners_y[i]) extent[1][1] = curve2d_grid->cell_corners_y[i];
   }

   if (curve2d_grid->cyclic[0]) {

      extent[0][0] = 0;
      extent[0][1] = 2*M_PI;
   } else {

      unsigned * checked_corners;

      checked_corners = calloc(get_num_grid_corners_curve2d(grid),
                               sizeof (checked_corners[0]));

      unsigned * corner_stack;
      unsigned corner_stack_size;
      
      corner_stack_size = 0;
      corner_stack = malloc(get_num_grid_corners_curve2d(grid) * sizeof(corner_stack[0]));

      corner_stack[corner_stack_size++] = 0;
      extent[0][0] = extent[0][1] = curve2d_grid->cell_corners_x[yac_get_corner_x_coord_index(grid, 0)];

      unsigned curr_corner;
      unsigned const * curr_neigh_corners;
      unsigned curr_num_neigh_corners;

      while (corner_stack_size > 0) {

         curr_corner = corner_stack[--corner_stack_size];
         curr_num_neigh_corners = get_num_corner_edges_curve2d(grid, curr_corner);
         curr_neigh_corners = get_corner_edges_curve2d(grid, curr_corner);

         double edge_angle;
         double edge_x_coord[2];

         edge_x_coord[0] =curve2d_grid->cell_corners_x[
            get_corner_x_coord_index_curve2d(grid, curr_corner)];

         for (i = 0; i < curr_num_neigh_corners; ++i) {

            // process every edge only once
            if (curr_corner > curr_neigh_corners[i]) continue;
            else if (!checked_corners[curr_neigh_corners[i]]) {
               corner_stack[corner_stack_size++] = curr_neigh_corners[i];
               checked_corners[curr_neigh_corners[i]] = 1 == 1;
            }

            edge_x_coord[1] = curve2d_grid->cell_corners_x[
               get_corner_x_coord_index_curve2d(grid, curr_neigh_corners[i])];
            edge_angle = fabs(get_angle(edge_x_coord[0], edge_x_coord[1]));

            // if the current edge crosses the up boundary of the current extent
            if (fabs(get_angle(edge_x_coord[0], extent[0][1])) <= edge_angle + tol &&
                fabs(get_angle(edge_x_coord[1], extent[0][1])) <= edge_angle + tol &&
                get_angle(extent[0][1], edge_x_coord[1]) <= 0)
               extent[0][1] = edge_x_coord[1];

            // if the current edge crosses the up boundary of the current extent
            if (fabs(get_angle(edge_x_coord[0], extent[0][0])) <= edge_angle + tol &&
                fabs(get_angle(edge_x_coord[1], extent[0][0])) <= edge_angle + tol &&
                get_angle(extent[0][0], edge_x_coord[1]) >= 0)
               extent[0][0] = edge_x_coord[1];

            // if we already have 2*Pi (360 degree)
            if (get_angle(extent[0][1], extent[0][0]) <= tol) {
               extent[0][0] = 0;
               extent[0][1] = 2.0 * M_PI;
               corner_stack_size = 0;
               break;
            }
         }
      }

      free(corner_stack);
      free(checked_corners);
   }

   //----------------------
   // check for pole cells
   //----------------------

   struct grid_cell cell;

   yac_init_grid_cell(&cell);

   // test whether the grid data includes the pole
   for (i = 0; i < get_num_grid_cells_curve2d(grid); ++i) {
        
      // get the current cell
      get_grid_cell_curve2d(grid, i, &cell);

      // check the cell
      if (yac_cell_covers_pole(cell.num_corners, cell.coordinates_x, cell.coordinates_y)) {

         if (cell.coordinates_y[0] > 0)
            extent[1][1] = M_PI_2;
         else
            extent[1][0] = -M_PI_2;
      }
   } // i

   yac_free_grid_cell(&cell);
}

static struct grid * generate_cell_grid_curve2d(struct grid * grid,
                                                double * coordinates_x, 
                                                double * coordinates_y) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   unsigned num_cells[2] = {curve2d_grid->num_cells[0]-1,
                            curve2d_grid->num_cells[1]-1};

   if (curve2d_grid->cyclic[0])
      num_cells[0]++;

   return yac_curve2d_grid_new(coordinates_x, coordinates_y, num_cells,
                               curve2d_grid->cyclic);
}

static struct grid * copy_grid_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   struct curve2d_grid * copy = malloc(1 * sizeof(*copy));

   copy->vtable = &curve2d_grid_vtable;
   yac_init_dep_list(&(copy->cell_to_neigh));

   unsigned x_coords_size = get_size_x_coords_curve2d(grid) * sizeof(*copy->cell_corners_x);
   unsigned y_coords_size = get_size_y_coords_curve2d(grid) * sizeof(*copy->cell_corners_y);

   copy->cell_corners_x = malloc(x_coords_size);
   copy->cell_corners_y = malloc(y_coords_size);
   memcpy(copy->cell_corners_x, curve2d_grid->cell_corners_x, x_coords_size);
   memcpy(copy->cell_corners_y, curve2d_grid->cell_corners_y, y_coords_size);
   copy->cell_corners_xyz = NULL;

   copy->cell_corners_x_by_user = 1 == 0;
   copy->cell_corners_y_by_user = 1 == 0;

   copy->num_cells[0] = curve2d_grid->num_cells[0];
   copy->num_cells[1] = curve2d_grid->num_cells[1];
   copy->cyclic[0] = curve2d_grid->cyclic[0];
   copy->cyclic[1] = curve2d_grid->cyclic[1];

   copy->grid_search = NULL;

   return (struct grid *)copy;
}

static void pack_grid_curve2d(struct grid * grid, double ** dble_buf,
                              unsigned dble_buf_offset, unsigned * dble_buf_data_size,
                              unsigned * dble_buf_size, unsigned ** uint_buf,
                              unsigned uint_buf_offset, unsigned * uint_buf_data_size,
                              unsigned * uint_buf_size) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   unsigned size_x_coords, size_y_coords;

   size_x_coords = get_size_x_coords_curve2d(grid);
   size_y_coords = get_size_y_coords_curve2d(grid);

   unsigned required_dble_buf_size, required_uint_buf_size;

   required_dble_buf_size = size_x_coords + size_y_coords;
   required_uint_buf_size = 5;

   ENSURE_ARRAY_SIZE(*dble_buf, *dble_buf_size, dble_buf_offset+required_dble_buf_size);
   ENSURE_ARRAY_SIZE(*uint_buf, *uint_buf_size, uint_buf_offset+required_uint_buf_size);

   memcpy((*dble_buf)+dble_buf_offset, curve2d_grid->cell_corners_x, size_x_coords * sizeof(**dble_buf));
   dble_buf_offset += size_x_coords;
   memcpy((*dble_buf)+dble_buf_offset, curve2d_grid->cell_corners_y, size_y_coords * sizeof(**dble_buf));

   (*uint_buf)[uint_buf_offset+0] = yac_hash("CURVE2D");
   (*uint_buf)[uint_buf_offset+1] = curve2d_grid->num_cells[0];
   (*uint_buf)[uint_buf_offset+2] = curve2d_grid->num_cells[1];
   (*uint_buf)[uint_buf_offset+3] = curve2d_grid->cyclic[0];
   (*uint_buf)[uint_buf_offset+4] = curve2d_grid->cyclic[1];

   *dble_buf_data_size = required_dble_buf_size;
   *uint_buf_data_size = required_uint_buf_size;
}

struct grid * yac_unpack_curve2d_grid(double * dble_buf, unsigned * dble_buf_data_size,
                                      unsigned * uint_buf, unsigned * uint_buf_data_size) {

   unsigned num_cells[2], cyclic[2];

   num_cells[0] = uint_buf[1];
   num_cells[1] = uint_buf[2];
   cyclic[0] = uint_buf[3];
   cyclic[1] = uint_buf[4];

   unsigned total_num_cells;

   total_num_cells = (num_cells[0] + ((cyclic[0])?0:1)) * (num_cells[1] + 1);

   double * cell_corners_x, * cell_corners_y;

   cell_corners_x = malloc(total_num_cells * sizeof(*cell_corners_x));
   cell_corners_y = malloc(total_num_cells * sizeof(*cell_corners_y));

   memcpy(cell_corners_x, dble_buf, total_num_cells * sizeof(*cell_corners_x));
   memcpy(cell_corners_y, dble_buf+total_num_cells, total_num_cells * sizeof(*cell_corners_y));

   struct grid * grid = yac_curve2d_grid_new(cell_corners_x, cell_corners_y, num_cells, cyclic);

   *dble_buf_data_size = 2 * total_num_cells;
   *uint_buf_data_size = 5;

   ((struct curve2d_grid *)grid)->cell_corners_x_by_user = 1 == 0;
   ((struct curve2d_grid *)grid)->cell_corners_y_by_user = 1 == 0;

   return grid;
}

static void delete_grid_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   yac_free_dep_list(&(curve2d_grid->cell_to_neigh));
   if (!curve2d_grid->cell_corners_x_by_user)
      free(curve2d_grid->cell_corners_x);
   if (!curve2d_grid->cell_corners_y_by_user)
      free(curve2d_grid->cell_corners_y);
   free(curve2d_grid->cell_corners_xyz);

   if (curve2d_grid->grid_search != NULL)
      yac_delete_grid_search(curve2d_grid->grid_search);

   free(curve2d_grid);
}

static struct grid * generate_subgrid_curve2d(struct grid * grid,
                                              unsigned * selected_local_cell_ids,
                                              unsigned num_local_cells,
                                              unsigned ** local_cell_ids,
                                              unsigned ** local_corner_ids,
                                              unsigned ** local_edge_ids) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   if (num_local_cells == 0)
      yac_internal_abort_message ( "ERROR: cells need to be defined.", __FILE__, __LINE__ );

   // compute the index range of the subgrid

   unsigned num_lon_per_lat;

   num_lon_per_lat = curve2d_grid->num_cells[0] + ((curve2d_grid->cyclic[0])?0:1);

   unsigned index_range[2][2];

   index_range[0][0] = index_range[0][1] = get_cell_x_coord_indices_curve2d(grid, selected_local_cell_ids[0])[0]%num_lon_per_lat;
   index_range[1][0] = index_range[1][1] = get_cell_y_coord_indices_curve2d(grid, selected_local_cell_ids[0])[0]/num_lon_per_lat;

   unsigned i, j, k, l; 

   for (i = 0; i < num_local_cells; ++i) {

      unsigned const * cell_x_coords, * cell_y_coords;

      cell_x_coords = get_cell_x_coord_indices_curve2d(grid, selected_local_cell_ids[i]);
      cell_y_coords = get_cell_y_coord_indices_curve2d(grid, selected_local_cell_ids[i]);

      for (j = 0; j < 4; ++j) {

         if (index_range[0][0] > cell_x_coords[j]%num_lon_per_lat)
             index_range[0][0] = cell_x_coords[j]%num_lon_per_lat;
         if (index_range[0][1] < cell_x_coords[j]%num_lon_per_lat)
             index_range[0][1] = cell_x_coords[j]%num_lon_per_lat;
         if (index_range[1][0] > cell_y_coords[j]/num_lon_per_lat)
             index_range[1][0] = cell_y_coords[j]/num_lon_per_lat;
         if (index_range[1][1] < cell_y_coords[j]/num_lon_per_lat)
             index_range[1][1] = cell_y_coords[j]/num_lon_per_lat;
      }
   }

   unsigned index_range_extent[2];

   index_range_extent[0] = index_range[0][1] - index_range[0][0] + 1;
   index_range_extent[1] = index_range[1][1] - index_range[1][0] + 1;

   // generate the subgrid

   unsigned num_cells[2], cyclic[2];

   cyclic[0] = (curve2d_grid->num_cells[0] == index_range_extent[0]) &&
                curve2d_grid->cyclic[0];
   cyclic[1] = 0;

   num_cells[0] = index_range_extent[0] - ((cyclic[0])?0:1);
   num_cells[1] = index_range_extent[1] - 1;

   double * cell_x_coords, * cell_y_coords;
   unsigned cell_coords_size;

   cell_coords_size = (num_cells[0] + ((cyclic[0])?0:1)) * (num_cells[1] + 1);
   cell_x_coords = malloc(cell_coords_size * sizeof(*cell_x_coords));
   cell_y_coords = malloc(cell_coords_size * sizeof(*cell_y_coords));

   unsigned sub_num_lon_per_lat;

   sub_num_lon_per_lat = num_cells[0] + ((cyclic[0])?0:1);

   for (i = 0; i < num_cells[1] + 1; ++i) {
      memcpy(cell_x_coords + i*sub_num_lon_per_lat,
            curve2d_grid->cell_corners_x + index_range[1][0] * num_lon_per_lat + index_range[0][0],
            sub_num_lon_per_lat * sizeof(*cell_x_coords));
      memcpy(cell_y_coords + i*sub_num_lon_per_lat,
            curve2d_grid->cell_corners_y + (index_range[1][0] + i) * num_lon_per_lat + index_range[0][0],
            sub_num_lon_per_lat * sizeof(*cell_y_coords));
   }

   struct grid * subgrid = yac_curve2d_grid_new(cell_x_coords, cell_y_coords, num_cells, cyclic);

   ((struct curve2d_grid *)subgrid)->cell_corners_x_by_user = 1 == 0;
   ((struct curve2d_grid *)subgrid)->cell_corners_y_by_user = 1 == 0;

   //generate the local id mapping between grid and subgrid
   *local_cell_ids = malloc(get_num_grid_cells_curve2d(subgrid) * sizeof(**local_cell_ids));
   *local_corner_ids = malloc(get_num_grid_corners_curve2d(subgrid) * sizeof(**local_corner_ids));
   *local_edge_ids = malloc(get_num_grid_edges_curve2d(subgrid) * sizeof(**local_edge_ids));

   unsigned num_grid_edges;
   unsigned * edge_mask;
   unsigned const * cell_edges;

   num_grid_edges = get_num_grid_edges_curve2d(grid);
   edge_mask = calloc(num_grid_edges, sizeof(*edge_mask));

   k = 0;

   for (i = index_range[1][0]; i < index_range[1][1]; ++i) {

      for (j = index_range[0][0]; j < index_range[0][1] + ((cyclic[0])?1:0); ++j) {

         (*local_cell_ids)[k] = j + i * (num_lon_per_lat - ((curve2d_grid->cyclic[0])?0:1));

         cell_edges = get_cell_edge_indices_curve2d(grid, (*local_cell_ids)[k++]);

         for (l = 0; l < 4; ++l)
            edge_mask[cell_edges[l]] = 1;
      }
   }

   k = 0;

   for (i = 0; i < num_grid_edges; ++i)
      if (edge_mask[i]) (*local_edge_ids)[k++] = i;

   free(edge_mask);

   if (k != get_num_grid_edges_curve2d(subgrid))
      yac_internal_abort_message ( "ERROR: Number of edges does not match.", __FILE__, __LINE__ );

   k = 0;

   for (i = index_range[1][0]; i <= index_range[1][1]; ++i) {

      for (j = index_range[0][0]; j <= index_range[0][1]; ++j) {

         (*local_corner_ids)[k++] = j + i * num_lon_per_lat;
      }
   }

   return subgrid;
}

struct grid * yac_curve2d_grid_new(double * coordinates_x, double * coordinates_y,
                                   unsigned const num_cells[2], unsigned const cyclic[2]) {

   struct curve2d_grid * curve2d_grid = malloc(1 * sizeof(*curve2d_grid));

   curve2d_grid->vtable = &curve2d_grid_vtable;

   yac_init_dep_list(&(curve2d_grid->cell_to_neigh));

   curve2d_grid->cell_corners_x = coordinates_x;
   curve2d_grid->cell_corners_y = coordinates_y;
   curve2d_grid->cell_corners_xyz = NULL;

   curve2d_grid->num_cells[0] = num_cells[0];
   curve2d_grid->num_cells[1] = num_cells[1];
   curve2d_grid->cyclic[0] = cyclic[0];
   curve2d_grid->cyclic[1] = cyclic[1];

   curve2d_grid->cell_corners_x_by_user = 1 == 1;
   curve2d_grid->cell_corners_y_by_user = 1 == 1;

   curve2d_grid->grid_search = NULL;

   return (struct grid *)curve2d_grid;
}

static struct grid_search * get_grid_search_curve2d(struct grid * grid) {

   struct curve2d_grid * curve2d_grid;

   curve2d_grid = (struct curve2d_grid *)grid;

   if (curve2d_grid->grid_search == NULL)
      curve2d_grid->grid_search = yac_sphere_part_search_new(grid);

   return curve2d_grid->grid_search;
}
