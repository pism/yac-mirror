/**
 * @file test_grid.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *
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
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "tests.h"
#include "grid.h"
#include "grid_reg2d.h"
#include "grid_curve2d.h"
#include "grid_unstruct.h"
#include "geometry.h"

enum grid_type {

   REG2D,
   UNSTRUCT,
   CURVE2D,
};

static double const tol = 1.0e-12;

int test_grid_cell_corner(struct grid_cell cell_a, unsigned corner_index_a,
                          struct grid_cell cell_b, unsigned corner_index_b) {

   double temp;

   temp = cell_a.coordinates_x[corner_index_a];

   while (cell_b.coordinates_x[corner_index_b] - temp > M_PI)
      temp += 2*M_PI;
   while (temp - cell_b.coordinates_x[corner_index_b] > M_PI)
      temp -= 2*M_PI;

   return (temp == cell_b.coordinates_x[corner_index_b] &&
           cell_a.coordinates_y[corner_index_a] == cell_b.coordinates_y[corner_index_b]);
}

int test_grid_cell (struct grid_cell cell_a, struct grid_cell cell_b) {

   unsigned i, j;

   if (cell_a.num_corners != cell_b.num_corners) return 0;

   // find the first matching corner (order can be reveresed or start at different corners)
   // this assumes that all corners are different
   for (i = 0; i < cell_a.num_corners; ++i) {

      if (test_grid_cell_corner(cell_a, i, cell_b, 0)) break;
   }

   if (i == cell_a.num_corners) return 0;

   if (test_grid_cell_corner(cell_a, i+1, cell_b, 1)) {

      for (j = 2; j < cell_a.num_corners; ++j) {

         if (!test_grid_cell_corner(cell_a, (i+j)%cell_a.num_corners,
                                    cell_b, j)) return 0;
      }

   } else if (test_grid_cell_corner(cell_a, i+1, cell_b, cell_a.num_corners - 1)) {

      for (j = 2; j < cell_a.num_corners; ++j) {

         if (!test_grid_cell_corner(cell_a, (i+j)%cell_a.num_corners,
                                    cell_b, cell_a.num_corners - j)) return 0;
      }
   } else {
      return 0;
   }

   return 1;
}

int test_corner_indices (unsigned const * indices_a, unsigned const * indices_b,
                         unsigned num_indices) {

   unsigned i, j;

   for (i = 0; i < num_indices; ++i) {

      if (indices_a[i] == indices_b[0]) break;
   }

   if (i == num_indices) return 0;

   if (indices_a[(i+1)%num_indices] == indices_b[1]) {

      for (j = 2; j < num_indices; ++j) {

         if (indices_a[(i+j)%num_indices] !=indices_b[j]) return 0;
      }

   } else if (indices_a[(i+1)%num_indices] == indices_b[num_indices - 1]) {

      for (j = 2; j < num_indices; ++j) {

         if (indices_a[(i+j)%num_indices] != indices_b[num_indices - j]) return 0;
      }
   } else {
      return 0;
   }

   return 1;
}

int test_indices(unsigned const * indices_a, unsigned const * indices_b,
                 unsigned num_indices) {

   unsigned i, j;

   // check that both arrays only contain unique values
   for (i = 0; i < num_indices; ++i) {
      for (j = 0; j < num_indices; ++j) {

         if (i != j && (indices_a[i] == indices_a[j] || indices_b[i] == indices_b[j]))
            return 0;
      }
   }

   unsigned count = 0;

   for (i = 0; i < num_indices; ++i)
      for (j = 0; j < num_indices; ++j)
         if (indices_a[i] == indices_b[j]) count++;

   return count == num_indices;
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with x coords == {0,1,2} and y coord == {0,1,2}
void test_grid_2x2 (struct grid * grid, char * grid_name, enum grid_type type) {

   unsigned i, j, k;

   struct grid_cell cell, ref_cell;

   double ref_cell_coords_x[4][4] = {{0,1,1,0},{1,2,2,1},{0,1,1,0},{1,2,2,1}};
   double ref_cell_coords_y[4][4] = {{0,0,1,1},{0,0,1,1},{1,1,2,2},{1,1,2,2}};

   for ( i = 0; i < 4; ++i ) {
      for ( j = 0; j < 4; ++j ) {
         ref_cell_coords_x[i][j] *= rad;
         ref_cell_coords_y[i][j] *= rad;
      }
   }

   double ref_grid_extent[2][2] = {{0,2*rad},{0,2*rad}};
   double grid_extent[2][2];

   unsigned ref_cell_corner_indices[4][4] = {{0,1,4,3}, {1,2,5,4}, {3,4,7,6}, {4,5,8,7}};
   unsigned const * cell_corner_indices;

   unsigned ref_bnd_corners[8] = {0,1,2,3,5,6,7,8};
   unsigned bnd_corners[9], num_bnd_corners;
   unsigned num_matching_bnd_corners;

   unsigned ref_num_edges[9] = {2,3,2,3,4,3,2,3,2};
   unsigned ref_edge_corners[9][4] = {{1,3,-1,-1},{0,2,4,-1},{1,5,-1,-1},
                                      {0,4,6,-1},{1,3,5,7},{2,4,8,-1},
                                      {3,7,-1,-1},{4,6,8,-1},{5,7,-1,-1}};
   unsigned const * curr_edge_corners;
   unsigned matching_edges;

   unsigned const * curr_cell_edges;
   unsigned ref_cell_edges [4][4] = {{0,3,5,1},{2,4,7,3},{5,8,10,6},{7,9,11,8}};

   unsigned ref_num_corner_cells[9] = {1,2,1,2,4,2,1,2,1};
   unsigned ref_corner_cells[9][4] = {{0,-1,-1,-1},{0,1,-1,-1},{1,-1,-1,-1},
                                      {0,2,-1,-1},{0,1,2,3},{1,3,-1,-1},
                                      {2,-1,-1,-1},{2,3,-1,-1},{3,-1,-1,-1}};
   unsigned ref_aux_grid_cell_indices[9][4] = {{-1},{-1},{-1}, {-1},{0,1,3,2},{-1}, {-1},{-1},{-1}};

#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   if (get_num_grid_corners(grid) != 9) PUT_ERR("error in get_num_grid_corners\n")
   if (get_num_grid_cells(grid) != 4) PUT_ERR("error in get_num_grid_cells\n")
   if (get_num_grid_edges(grid) != 12) PUT_ERR("error in get_num_grid_edges\n")

   get_2d_grid_extent(grid, grid_extent);

   if (ref_grid_extent[0][0] < grid_extent[0][0] ||
       ref_grid_extent[0][1] > grid_extent[0][1] ||
       ref_grid_extent[1][0] < grid_extent[1][0] ||
       ref_grid_extent[1][1] > grid_extent[1][1]) {
      PUT_ERR("error in get_2d_grid_extent\n")
   }
   
   init_grid_cell(&cell);
   ref_cell.num_corners = 4;
   for (i = 0; i < 4; ++i) {

      ref_cell.coordinates_x = ref_cell_coords_x[i];
      ref_cell.coordinates_y = ref_cell_coords_y[i];

      get_grid_cell(grid, i, &cell);

      if (!test_grid_cell (ref_cell, cell))
         PUT_ERR("error in get_grid_cell \n")
   }

   for (i = 0; i < 4; ++i) {

      cell_corner_indices = get_cell_corner_indices(grid, i);

      if (!test_corner_indices(cell_corner_indices, ref_cell_corner_indices[i],4))
         PUT_ERR("error in get_cell_corner_indices\n")
   }

   num_matching_bnd_corners = 0;

   get_boundary_corners (grid, bnd_corners, &num_bnd_corners);

   if (num_bnd_corners != 8)
      PUT_ERR("error in get_boundary_corners (num_bnd_corners)\n")

   for (i = 0; i < 8; ++i) {
   
      for (j = 0; j < 8; ++j) {

         if (bnd_corners[i] == ref_bnd_corners[j]) ++num_matching_bnd_corners;
      }
   }

   if (num_matching_bnd_corners != num_bnd_corners)
      PUT_ERR("error in get_boundary_corners (bnd_corners)\n")

   for (i = 0; i < 9; ++i) {

      if (get_num_corner_edges(grid, i) != ref_num_edges[i])
         PUT_ERR("error in get_num_corner_edges\n")

      curr_edge_corners = get_corner_edges(grid, i);

      matching_edges = 0;

      for (j = 0; j < ref_num_edges[i]; ++j) {
         for (k = 0; k < ref_num_edges[i]; ++k) {

            if (curr_edge_corners[j] == ref_edge_corners[i][k])
               ++matching_edges;
         }
      }

      if (matching_edges != ref_num_edges[i])
         PUT_ERR("error in get_corner_edges\n")
   }

   for (i = 0; i < 4; ++i) {

      if (get_num_cell_edges(grid,i) != 4)
         PUT_ERR("error in get_num_cell_edges\n")

      curr_cell_edges = get_cell_edge_indices(grid, i);

      matching_edges = 0;

      for (j = 0; j < 4; ++j) {
         for (k = 0; k < 4; ++k) {

            if (curr_cell_edges[j] == ref_cell_edges[i][k])
               ++matching_edges;
         }
      }

      if (matching_edges != 4)
         PUT_ERR("error in get_cell_edge_indices\n")
   }

   free_grid_cell(&cell);

   if (type == REG2D) {

      enum edge_type ref_edge_type[12] = {LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LAT_CIRCLE};

      for (i = 0; i < 12; ++i)
         if (get_edge_type(grid, i) != ref_edge_type[i])
            PUT_ERR("error in get_edge_type\n")

   } else if (type == CURVE2D || type == UNSTRUCT) {

      for (i = 0; i < 12; ++i)
         if (get_edge_type(grid, i) != GREAT_CIRCLE)
            PUT_ERR("error in get_edge_type\n")
   }

   for (i = 0; i < 9; ++i)
      if (get_num_corner_cells(grid, i) != ref_num_corner_cells[i])
         PUT_ERR("error in get_num_corner_cells\n");

   for (i = 0; i < 9; ++i) {

      unsigned const * corner_cells = get_corner_cell_indices(grid, i);

      for (j = 0; j < ref_num_corner_cells[i]; ++j)
         if (corner_cells[j] != ref_corner_cells[i][j])
            PUT_ERR("error in get_corner_cell_indices\n");
   }

   for (i = 0; i < 9; ++i) {

      unsigned cell_indices[4];
      enum edge_type edge_type[4];
      int ret_val;

      ret_val = get_aux_grid_cell(grid, i, cell_indices, edge_type);

      if ((ret_val && (ref_num_corner_cells[i] != 4)) ||
          (!ret_val && (ref_num_corner_cells[i] == 4))) {
         PUT_ERR("error in get_aux_grid_cell\n");
      } else if (ret_val) {
         if (!test_corner_indices(ref_aux_grid_cell_indices[i], cell_indices, 4))
            PUT_ERR("error in get_aux_grid_cell\n");
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with x coords == {0,1,2} and y coord == {0,1,2,3}
void test_grid_2x3 (struct grid * grid, char * grid_name, enum grid_type type) {

   unsigned i, j, k;

   struct grid_cell cell, ref_cell;

   double ref_cell_coords_x[6][4] = {{0,1,1,0},{1,2,2,1},{0,1,1,0},{1,2,2,1},{0,1,1,0},{1,2,2,1}};
   double ref_cell_coords_y[6][4] = {{0,0,1,1},{0,0,1,1},{1,1,2,2},{1,1,2,2},{2,2,3,3},{2,2,3,3}};

   for ( i = 0; i < 6; ++i ) {
      for ( j = 0; j < 4; ++j ) {
         ref_cell_coords_x[i][j] *= rad;
         ref_cell_coords_y[i][j] *= rad;
      }
   }

   double ref_grid_extent[2][2] = {{0,2*rad},{0,3*rad}};
   double grid_extent[2][2];

   unsigned ref_cell_corner_indices[6][4] = {{0,1,4,3}, {1,2,5,4}, {3,4,7,6},
                                             {4,5,8,7}, {6,7,10,9}, {7,8,11,10}};
   unsigned const * cell_corner_indices;

   unsigned ref_bnd_corners[10] = {0,1,2,3,5,6,8,9,10,11};
   unsigned bnd_corners[12], num_bnd_corners;
   unsigned num_matching_bnd_corners;

   unsigned ref_num_edges[12] = {2,3,2,3,4,3,3,4,3,2,3,2};
   unsigned ref_edge_corners[12][4] = {{1,3,-1,-1},{0,2,4,-1},{1,5,-1,-1},
                                       {0,4,6,-1},{1,3,5,7},{2,4,8,-1},
                                       {3,7,9,-1},{4,6,8,10},{5,7,11,-1},
                                       {6,10,-1,-1},{7,9,11,-1},{8,10,-1,-1}};
   unsigned const * curr_edge_corners;
   unsigned matching_edges;

   unsigned const * curr_cell_edges;
   unsigned ref_cell_edges [6][4] = {{0,3,5,1},{2,4,7,3},{5,8,10,6},
                                     {7,9,12,8},{10,13,15,11},{12,14,16,13}};

   unsigned ref_num_corner_cells[12] = {1,2,1, 2,4,2, 2,4,2, 1,2,1};
   unsigned ref_corner_cells[12][4] = {{0},{0,1},{1},
                                       {0,2},{0,1,2,3},{1,3},
                                       {2,4},{2,3,4,5},{3,5},
                                       {4},{4,5},{5}};
   unsigned ref_aux_grid_cell_indices[12][4] = {{-1},{-1},{-1}, {-1},{0,1,3,2},{-1},
                                                {-1},{2,3,5,4},{-1}, {-1},{-1},{-1}};

#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   if (get_num_grid_corners(grid) != 12) PUT_ERR("error in get_num_grid_corners\n")
   if (get_num_grid_cells(grid) != 6) PUT_ERR("error in get_num_grid_cells\n")
   if (get_num_grid_edges(grid) != 17) PUT_ERR("error in get_num_grid_edges\n")

   get_2d_grid_extent(grid, grid_extent);
   if (ref_grid_extent[0][0] < grid_extent[0][0] ||
       ref_grid_extent[0][1] > grid_extent[0][1] ||
       ref_grid_extent[1][0] < grid_extent[1][0] ||
       ref_grid_extent[1][1] > grid_extent[1][1]) {
      PUT_ERR("error in get_2d_grid_extent\n")
   }
   
   init_grid_cell(&cell);
   ref_cell.num_corners = 4;
   for (i = 0; i < 6; ++i) {

      ref_cell.coordinates_x = ref_cell_coords_x[i];
      ref_cell.coordinates_y = ref_cell_coords_y[i];

      get_grid_cell(grid, i, &cell);

      if (!test_grid_cell (ref_cell, cell))
         PUT_ERR("error in get_grid_cell \n")
   }

   for (i = 0; i < 6; ++i) {

      cell_corner_indices = get_cell_corner_indices(grid, i);
   
      if (!test_corner_indices(cell_corner_indices, ref_cell_corner_indices[i],4))
         PUT_ERR("error in get_cell_corner_indices\n")
   }

   num_matching_bnd_corners = 0;

   get_boundary_corners (grid, bnd_corners, &num_bnd_corners);

   if (num_bnd_corners != 10)
      PUT_ERR("error in get_boundary_corners (num_bnd_corners)\n")

   for (i = 0; i < 10; ++i) {
   
      for (j = 0; j < 10; ++j) {

         if (bnd_corners[i] == ref_bnd_corners[j]) ++num_matching_bnd_corners;
      }
   }

   if (num_matching_bnd_corners != num_bnd_corners)
      PUT_ERR("error in get_boundary_corners (bnd_corners)\n")

   for (i = 0; i < 11; ++i) {

      if (get_num_corner_edges(grid, i) != ref_num_edges[i])
         PUT_ERR("error in get_num_corner_edges\n")

      curr_edge_corners = get_corner_edges(grid, i);

      matching_edges = 0;

      for (j = 0; j < ref_num_edges[i]; ++j) {
         for (k = 0; k < ref_num_edges[i]; ++k) {

            if (curr_edge_corners[j] == ref_edge_corners[i][k])
               ++matching_edges;
         }
      }

      if (matching_edges != ref_num_edges[i])
         PUT_ERR("error in get_corner_edges\n")
   }

   for (i = 0; i < 6; ++i) {

      if (get_num_cell_edges(grid,i) != 4)
         PUT_ERR("error in get_num_cell_edges\n")

      curr_cell_edges = get_cell_edge_indices(grid, i);

      matching_edges = 0;

      for (j = 0; j < 4; ++j) {
         for (k = 0; k < 4; ++k) {

            if (curr_cell_edges[j] == ref_cell_edges[i][k])
               ++matching_edges;
         }
      }

      if (matching_edges != 4)
         PUT_ERR("error in get_cell_edge_indices\n")
   }

   free_grid_cell(&cell);

   if (type == REG2D) {

      enum edge_type ref_edge_type[17] = {LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LAT_CIRCLE};

      for (i = 0; i < 17; ++i)
         if (get_edge_type(grid, i) != ref_edge_type[i])
            PUT_ERR("error in get_edge_type\n")

   } else if (type == CURVE2D || type == UNSTRUCT) {

      for (i = 0; i < 17; ++i)
         if (get_edge_type(grid, i) != GREAT_CIRCLE)
            PUT_ERR("error in get_edge_type\n")
   }

   for (i = 0; i < 12; ++i)
      if (get_num_corner_cells(grid, i) != ref_num_corner_cells[i])
         PUT_ERR("error in get_num_corner_cells\n");

   for (i = 0; i < 12; ++i) {

      unsigned const * corner_cells = get_corner_cell_indices(grid, i);

      for (j = 0; j < ref_num_corner_cells[i]; ++j)
         if (corner_cells[j] != ref_corner_cells[i][j])
            PUT_ERR("error in get_corner_cell_indices\n");
   }

   for (i = 0; i < 12; ++i) {

      unsigned cell_indices[4];
      enum edge_type edge_type[4];
      int ret_val;

      ret_val = get_aux_grid_cell(grid, i, cell_indices, edge_type);

      if ((ret_val && (ref_num_corner_cells[i] != 4)) ||
          (!ret_val && (ref_num_corner_cells[i] == 4))) {
         PUT_ERR("error in get_aux_grid_cell\n");
      } else if (ret_val) {
         if (!test_corner_indices(ref_aux_grid_cell_indices[i], cell_indices, 4))
            PUT_ERR("error in get_aux_grid_cell\n");
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with x coords == {60,180,300,420} and y coord == {-60,0,60}
void test_grid_3x2_1x0 (struct grid * grid, char * grid_name, enum grid_type type) {

   unsigned i, j, k, l;

   struct grid_cell cell, ref_cell;

   double ref_cell_coords_x[6][4] = {{60,180,180,60},{180,300,300,180},{300,60,60,300},
                                     {60,180,180,60},{180,300,300,180},{300,60,60,300}};
   double ref_cell_coords_y[6][4] = {{-60,-60,0,0},{-60,-60,0,0},{-60,-60,0,0},
                                     {0,0,60,60},{0,0,60,60},{0,0,60,60}};

   for ( i = 0; i < 6; ++i ) {
      for ( j = 0; j < 4; ++j ) {
         ref_cell_coords_x[i][j] *= rad;
         ref_cell_coords_y[i][j] *= rad;
      }
   }

   double grid_extent[2][2];

   unsigned num_matching_cells;

   unsigned ref_cell_corner_indices[6][4] = {{0,1,4,3},{1,2,5,4},{2,0,3,5},
                                             {3,4,7,6},{4,5,8,7},{5,3,6,8}};
   unsigned const * cell_corner_indices;

   unsigned ref_bnd_corners[6] = {0,1,2,6,7,8};
   unsigned bnd_corners[9], num_bnd_corners;
   unsigned num_matching_bnd_corners;

   unsigned ref_num_edges[9] = {3,3,3,4,4,4,3,3,3};
   unsigned ref_edge_corners[9][4] = {{1,2,3,-1},{0,2,4,-1},{0,1,5,-1},
                                      {0,4,5,6},{1,3,5,7},{2,3,4,8},
                                      {3,7,8,-1},{4,6,8,-1},{5,6,7,-1}};
   unsigned const * curr_edge_corners;
   unsigned matching_edges;

   unsigned const * curr_cell_edges;
   unsigned ref_cell_edges [6][4] = {{0,4,6,2},{3,5,9,4},{1,2,7,5},
                                     {6,10,12,8},{9,11,14,10},{7,8,13,11}};

   unsigned ref_num_corner_cells[9] = {2,2,2, 4,4,4, 2,2,2};
   unsigned ref_corner_cells[9][4] = {{2,0},{0,1},{1,2},
                                      {2,0,5,3},{0,1,3,4},{1,2,4,5},
                                      {5,3},{3,4},{4,5}};
   unsigned ref_aux_grid_cell_indices[9][4] = {{-1},{-1},{-1}, {2,0,3,5},{0,1,4,3},{1,2,5,4}, {-1},{-1},{-1}};
   // alternative configuration might happen if grid is automatically generated
   // cell grid of a 3x3 grid
   unsigned ref_corner_cells_[9][4] = {{0,1},{1,2},{2,0},
                                       {0,1,3,4},{1,2,4,5},{2,0,5,3},
                                       {3,4},{4,5},{5,3}};
   unsigned ref_aux_grid_cell_indices_[9][4] = {{-1},{-1},{-1}, {0,1,4,3},{1,2,5,4},{2,0,3,5}, {-1},{-1},{-1}};
#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   if (get_num_grid_corners(grid) != 9) PUT_ERR("error in get_num_grid_corners\n")
   if (get_num_grid_cells(grid) != 6) PUT_ERR("error in get_num_grid_cells\n")
   if (get_num_grid_edges(grid) != 15) PUT_ERR("error in get_num_grid_edges\n")

   get_2d_grid_extent(grid, grid_extent);
   if (((grid_extent[0][1] - grid_extent[0][0]) < 360*rad-tol) ||
        (grid_extent[1][0] > -60*rad) || (grid_extent[1][1] < 60*rad))
      PUT_ERR("error in get_2d_grid_extent\n")

   num_matching_cells = 0;
   init_grid_cell(&cell);
   ref_cell.num_corners = 4;
   for (i = 0; i < 6; ++i) {

      get_grid_cell(grid, i, &cell);

      for (j = 0; j < 6; ++j) {

         ref_cell.coordinates_x = ref_cell_coords_x[j];
         ref_cell.coordinates_y = ref_cell_coords_y[j];

         if (test_grid_cell (ref_cell, cell)) {
            num_matching_cells++;
            break;
         }
      }
   }

   if (num_matching_cells != 6)
      PUT_ERR("error in get_grid_cell \n")

   num_matching_cells = 0;
   for (i = 0; i < 6; ++i) {

      cell_corner_indices = get_cell_corner_indices(grid, i);

      for (j = 0; j < 6; ++j) {

         if (test_corner_indices(cell_corner_indices, ref_cell_corner_indices[j],4))
            num_matching_cells++;
      }
   }

   if (num_matching_cells != 6)
      PUT_ERR("error in get_cell_corner_indices\n")

   num_matching_bnd_corners = 0;

   get_boundary_corners (grid, bnd_corners, &num_bnd_corners);

   if (num_bnd_corners != 6)
      PUT_ERR("error in get_boundary_corners (num_bnd_corners)\n")

   for (i = 0; i < 6; ++i) {
   
      for (j = 0; j < 6; ++j) {

         if (bnd_corners[i] == ref_bnd_corners[j]) ++num_matching_bnd_corners;
      }
   }

   if (num_matching_bnd_corners != num_bnd_corners)
      PUT_ERR("error in get_boundary_corners (bnd_corners)\n")

   for (i = 0; i < 9; ++i) {

      if (get_num_corner_edges(grid, i) != ref_num_edges[i])
         PUT_ERR("error in get_num_corner_edges\n")

      curr_edge_corners = get_corner_edges(grid, i);

      matching_edges = 0;

      for (j = 0; j < ref_num_edges[i]; ++j) {
         for (k = 0; k < ref_num_edges[i]; ++k) {

            if (curr_edge_corners[j] == ref_edge_corners[i][k])
               ++matching_edges;
         }
      }

      if (matching_edges != ref_num_edges[i])
         PUT_ERR("error in get_corner_edges\n")
   }

   num_matching_cells = 0;
   for (i = 0; i < 6; ++i) {

      if (get_num_cell_edges(grid,i) != 4)
         PUT_ERR("error in get_num_cell_edges\n")

      curr_cell_edges = get_cell_edge_indices(grid, i);

      for (j = 0; j < 6; ++j) {

         matching_edges = 0;

         for (k = 0; k < 4; ++k) {
            for (l = 0; l < 4; ++l) {

               if (curr_cell_edges[k] == ref_cell_edges[j][l])
                  ++matching_edges;
            }
         }

         if (matching_edges == 4) {
            ++num_matching_cells;
            break;
         }
      }
   }

   if (num_matching_cells != 6)
      PUT_ERR("error in get_cell_edge_indices\n")

   free_grid_cell(&cell);

   if (type == REG2D) {

      enum edge_type ref_edge_type[15] = {LAT_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LAT_CIRCLE, LAT_CIRCLE};

      for (i = 0; i < 15; ++i)
         if (get_edge_type(grid, i) != ref_edge_type[i])
            PUT_ERR("error in get_edge_type\n")

   } else if (type == CURVE2D || type == UNSTRUCT) {

      for (i = 0; i < 15; ++i)
         if (get_edge_type(grid, i) != GREAT_CIRCLE)
            PUT_ERR("error in get_edge_type\n")
   }

   for (i = 0; i < 9; ++i)
      if (get_num_corner_cells(grid, i) != ref_num_corner_cells[i])
         PUT_ERR("error in get_num_corner_cells\n");

   {
      int error = 0;

      for (i = 0; i < 9; ++i) {

         unsigned const * corner_cells = get_corner_cell_indices(grid, i);

         if (!test_indices(corner_cells, ref_corner_cells[i], ref_num_corner_cells[i]))
            error++;
      }

      // check alternative configuration if error occured
      if (error) {
         for (i = 0; i < 9; ++i) {

            unsigned const * corner_cells = get_corner_cell_indices(grid, i);

            if (!test_indices(corner_cells, ref_corner_cells_[i], ref_num_corner_cells[i]))
               PUT_ERR("error in get_corner_cell_indices\n");
         }
      }

      error = 0;

      for (i = 0; i < 9; ++i) {

         unsigned cell_indices[4];
         enum edge_type edge_type[4];
         int ret_val;

         ret_val = get_aux_grid_cell(grid, i, cell_indices, edge_type);

         if ((ret_val && (ref_num_corner_cells[i] != 4)) ||
             (!ret_val && (ref_num_corner_cells[i] == 4))) {
            error++;
         } else if (ret_val) {
            if (!test_corner_indices(ref_aux_grid_cell_indices[i], cell_indices, 4))
               error++;
         }
      }

      // check alternative configuration if error occured
      if (error) {
         for (i = 0; i < 9; ++i) {

            unsigned cell_indices[4];
            enum edge_type edge_type[4];
            int ret_val;

            ret_val = get_aux_grid_cell(grid, i, cell_indices, edge_type);

            if ((ret_val && (ref_num_corner_cells[i] != 4)) ||
                (!ret_val && (ref_num_corner_cells[i] == 4))) {
               PUT_ERR("error in get_aux_grid_cell\n");
            } else if (ret_val) {
               if (!test_corner_indices(ref_aux_grid_cell_indices_[i], cell_indices, 4))
                  PUT_ERR("error in get_aux_grid_cell\n");
            }
         }
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with x coords == {0,120,240,360} and y coord == {-90,-30,30,90}
void test_grid_3x3_1x0 (struct grid * grid, char * grid_name, enum grid_type type) {

   unsigned i, j, k, l;

   struct grid_cell cell, ref_cell;

   double ref_cell_coords_x[9][4] = {{0,120,120,0},{120,240,240,120},{240,360,360,240},
                                     {0,120,120,0},{120,240,240,120},{240,360,360,240},
                                     {0,120,120,0},{120,240,240,120},{240,360,360,240}};
   double ref_cell_coords_y[9][4] = {{-90,-90,-30,-30},{-90,-90,-30,-30},{-90,-90,-30,-30},
                                     {-30,-30,30,30},{-30,-30,30,30},{-30,-30,30,30},
                                     {30,30,90,90},{30,30,90,90},{30,30,90,90}};

   for ( i = 0; i < 9; ++i ) {
      for ( j = 0; j < 4; ++j ) {
         ref_cell_coords_x[i][j] *= rad;
         ref_cell_coords_y[i][j] *= rad;
      }
   }

   double grid_extent[2][2];

   unsigned num_matching_cells;

   unsigned ref_cell_corner_indices[9][4] = {{0,1,4,3},{1,2,5,4},{2,0,3,5},
                                             {3,4,7,6},{4,5,8,7},{5,3,6,8},
                                             {6,7,10,9},{7,8,11,10},{8,6,9,11}};
   unsigned const * cell_corner_indices;

   unsigned ref_bnd_corners[6] = {0,1,2,9,10,11};
   unsigned bnd_corners[12], num_bnd_corners;
   unsigned num_matching_bnd_corners;

   unsigned ref_num_edges[12] = {3,3,3,4,4,4,4,4,4,3,3,3};
   unsigned ref_edge_corners[12][4] = {{1,2,3,-1},{0,2,4,-1},{0,1,5,-1},
                                       {0,4,5,6},{1,3,5,7},{2,3,4,8},
                                       {3,7,8,9},{4,6,8,10},{5,6,7,11},
                                       {6,10,11,-1},{7,9,11,-1},{8,9,10,-1}};
   unsigned const * curr_edge_corners;
   unsigned matching_edges;

   unsigned const * curr_cell_edges;
   unsigned ref_cell_edges [9][4] = {{0,4,6,2},{3,5,9,4},{1,2,7,5},
                                     {6,10,12,8},{9,11,15,10},{7,8,13,11},
                                     {12,16,18,14},{15,17,20,16},{13,14,19,17}};

   unsigned ref_num_corner_cells[12] = {2,2,2, 4,4,4, 4,4,4, 2,2,2};
   unsigned ref_corner_cells[12][4] = {{2,0},{0,1},{1,2},
                                       {2,0,5,3},{0,1,3,4},{1,2,4,5},
                                       {5,3,8,6},{3,4,6,7},{4,5,7,8},
                                       {8,6},{6,7},{7,8}};
   unsigned ref_aux_grid_cell_indices[12][4] = {{-1},{-1},{-1}, {2,0,3,5},{0,1,4,3},{1,2,5,4},
                                                {5,3,6,8},{3,4,7,6},{4,5,8,7}, {-1},{-1},{-1},};

#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   if (get_num_grid_corners(grid) != 12) PUT_ERR("error in get_num_grid_corners\n")
   if (get_num_grid_cells(grid) != 9) PUT_ERR("error in get_num_grid_cells\n")
   if (get_num_grid_edges(grid) != 21) PUT_ERR("error in get_num_grid_edges\n")

   get_2d_grid_extent(grid, grid_extent);
   if (((grid_extent[0][1] - grid_extent[0][0]) < 360*rad-tol) ||
        (grid_extent[1][0] != -90*rad) || (grid_extent[1][1] != 90*rad))
      PUT_ERR("error in get_2d_grid_extent\n")

   num_matching_cells = 0;
   init_grid_cell(&cell);
   ref_cell.num_corners = 4;
   for (i = 0; i < 9; ++i) {

      get_grid_cell(grid, i, &cell);

      for (j = 0; j < 9; ++j) {

         ref_cell.coordinates_x = ref_cell_coords_x[j];
         ref_cell.coordinates_y = ref_cell_coords_y[j];

         if (test_grid_cell (ref_cell, cell)) {
            num_matching_cells++;
            break;
         }
      }
   }

   if (num_matching_cells != 9)
      PUT_ERR("error in get_grid_cell \n")

   num_matching_cells = 0;
   for (i = 0; i < 9; ++i) {

      cell_corner_indices = get_cell_corner_indices(grid, i);

      for (j = 0; j < 9; ++j) {

         if (test_corner_indices(cell_corner_indices, ref_cell_corner_indices[j],4))
            num_matching_cells++;
      }
   }

   if (num_matching_cells != 9)
      PUT_ERR("error in get_cell_corner_indices\n")

   num_matching_bnd_corners = 0;

   get_boundary_corners (grid, bnd_corners, &num_bnd_corners);

   if (num_bnd_corners != 6)
      PUT_ERR("error in get_boundary_corners (num_bnd_corners)\n")

   for (i = 0; i < 6; ++i) {
   
      for (j = 0; j < 6; ++j) {

         if (bnd_corners[i] == ref_bnd_corners[j]) ++num_matching_bnd_corners;
      }
   }

   if (num_matching_bnd_corners != num_bnd_corners)
      PUT_ERR("error in get_boundary_corners (bnd_corners)\n")

   for (i = 0; i < 12; ++i) {

      if (get_num_corner_edges(grid, i) != ref_num_edges[i])
         PUT_ERR("error in get_num_corner_edges\n")

      curr_edge_corners = get_corner_edges(grid, i);

      matching_edges = 0;

      for (j = 0; j < ref_num_edges[i]; ++j) {
         for (k = 0; k < ref_num_edges[i]; ++k) {

            if (curr_edge_corners[j] == ref_edge_corners[i][k])
               ++matching_edges;
         }
      }

      if (matching_edges != ref_num_edges[i])
         PUT_ERR("error in get_corner_edges\n")
   }

   num_matching_cells = 0;
   for (i = 0; i < 9; ++i) {

      if (get_num_cell_edges(grid,i) != 4)
         PUT_ERR("error in get_num_cell_edges\n")

      curr_cell_edges = get_cell_edge_indices(grid, i);

      for (j = 0; j < 9; ++j) {

         matching_edges = 0;

         for (k = 0; k < 4; ++k) {
            for (l = 0; l < 4; ++l) {

               if (curr_cell_edges[k] == ref_cell_edges[j][l])
                  ++matching_edges;
            }
         }

         if (matching_edges == 4) {
            ++num_matching_cells;
            break;
         }
      }
   }

   if (num_matching_cells != 9)
      PUT_ERR("error in get_cell_edge_indices\n")

   free_grid_cell(&cell);

   if (type == REG2D) {

      enum edge_type ref_edge_type[21] = {LAT_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LAT_CIRCLE, LON_CIRCLE, LON_CIRCLE,
                                          LAT_CIRCLE, LAT_CIRCLE, LAT_CIRCLE};

      for (i = 0; i < 21; ++i)
         if (get_edge_type(grid, i) != ref_edge_type[i])
            PUT_ERR("error in get_edge_type\n")

   } else if (type == CURVE2D || type == UNSTRUCT) {

      for (i = 0; i < 21; ++i)
         if (get_edge_type(grid, i) != GREAT_CIRCLE)
            PUT_ERR("error in get_edge_type\n")
   }

   for (i = 0; i < 12; ++i)
      if (get_num_corner_cells(grid, i) != ref_num_corner_cells[i])
         PUT_ERR("error in get_num_corner_cells\n");

   for (i = 0; i < 12; ++i) {

      unsigned const * corner_cells = get_corner_cell_indices(grid, i);

      if (!test_indices(corner_cells, ref_corner_cells[i], ref_num_corner_cells[i]))
         PUT_ERR("error in get_corner_cell_indices\n");
   }

   for (i = 0; i < 12; ++i) {

      unsigned cell_indices[4];
      enum edge_type edge_type[4];
      int ret_val;

      ret_val = get_aux_grid_cell(grid, i, cell_indices, edge_type);

      if ((ret_val && (ref_num_corner_cells[i] != 4)) ||
          (!ret_val && (ref_num_corner_cells[i] == 4))) {
         PUT_ERR("error in get_aux_grid_cell\n");
      } else if (ret_val) {
         if (!test_corner_indices(ref_aux_grid_cell_indices[i], cell_indices, 4))
            PUT_ERR("error in get_aux_grid_cell\n");
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with x coords == {0,1,2,3} and y coord == {0,1,2,3} and cyclic == {0,0}
// cell indices:
//  6  7  8
//  3  4  5
//  0  1  2
void test_grid_cell_neigh_dep_3x3_0x0 (struct grid * grid, char * grid_name) {

   unsigned cell_neigh_dependencies[9][8] = {{1,4,3,-1,-1,-1,-1,-1}, // neighs of cell 0
                                             {2,5,4,3,0,-1,-1,-1}, // neighs of cell 1
                                             {5,4,1,-1,-1,-1,-1,-1}, // ...
                                             {0,1,4,7,6,-1,-1,-1},
                                             {1,2,5,8,7,6,3,0},
                                             {2,8,7,4,1,-1,-1,-1},
                                             {3,4,7,-1,-1,-1,-1,-1},
                                             {4,5,8,6,3,-1,-1,-1},
                                             {5,7,4,-1,-1,-1,-1,-1}};
   unsigned num_neigh[9] = {3,5,3,5,8,5,3,5,3};

   unsigned ref_num_deps;
   unsigned i, j, k;
   unsigned num_matching_neighs;
   unsigned const * curr_neighs;

   struct dep_list cell_neigh_dep = get_cell_neigh_dep_list(grid);

#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   ref_num_deps = 40;

   if (get_total_num_dependencies(*((struct dep_list*)&cell_neigh_dep)) != ref_num_deps)
      PUT_ERR("error in get_total_num_dependencies\n")

   if (cell_neigh_dep.num_elements != 9)
      PUT_ERR("wrong number of elements in cell_neigh_dep\n")
      
   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      if (cell_neigh_dep.num_deps_per_element[i] != num_neigh[i])
         PUT_ERR("wrong number neighbours in cell_neigh_dep.num_deps_per_element\n")
   }

   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      num_matching_neighs = 0;

      curr_neighs = get_dependencies_of_element(cell_neigh_dep,i);

      for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j) {
         for (k = 0; k < cell_neigh_dep.num_deps_per_element[i]; ++k) {

            if (cell_neigh_dependencies[i][j] == curr_neighs[k]) ++num_matching_neighs;
         }
      }
      if (num_neigh[i] != num_matching_neighs) {

         PUT_ERR("wrong dependency in cell_neigh_dep.dependencies\n")
#ifdef VERBOSE
         printf("cell index: %d\n", i);
         puts("expected neighs :\n");
         for (j = 0; j < num_neigh[i]; ++j)
            printf("%d ", cell_neigh_dependencies[i][j]);
         puts("\nneighs in cell_neigh_dep:\n");
         for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j)
            printf("%d ", curr_neighs[j]);
         puts("\n\n");
#endif
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with x coords == {0,1,2,3} and y coord == {0,1,2} and cyclic == {0,0}
// cell indices:
//  3  4  5
//  0  1  2
void test_grid_cell_neigh_dep_3x2_0x0 (struct grid * grid, char * grid_name) {

   unsigned cell_neigh_dependencies[6][5] = {{1,4,3,-1,-1}, // neighs of cell 0
                                             {2,5,4,3,0}, // neighs of cell 1
                                             {5,4,1,-1,-1}, // ...
                                             {0,1,4,-1,-1},
                                             {1,2,5,3,0},
                                             {2,4,1,-1,-1}};
   unsigned num_neigh[6] = {3,5,3,3,5,3};

   unsigned ref_num_deps;
   unsigned i, j, k;
   unsigned num_matching_neighs;
   unsigned const * curr_neighs;

   struct dep_list cell_neigh_dep = get_cell_neigh_dep_list(grid);

#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   ref_num_deps = 22;

   if (get_total_num_dependencies(*((struct dep_list*)&cell_neigh_dep)) != ref_num_deps)
      PUT_ERR("error in get_total_num_dependencies\n")

   if (cell_neigh_dep.num_elements != 6)
      PUT_ERR("wrong number of elements in cell_neigh_dep\n")
      
   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      if (cell_neigh_dep.num_deps_per_element[i] != num_neigh[i])
         PUT_ERR("wrong number neighbours in cell_neigh_dep.num_deps_per_element\n")
   }

   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      num_matching_neighs = 0;

      curr_neighs = get_dependencies_of_element(cell_neigh_dep,i);

      for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j) {
         for (k = 0; k < cell_neigh_dep.num_deps_per_element[i]; ++k) {

            if (cell_neigh_dependencies[i][j] == curr_neighs[k]) ++num_matching_neighs;
         }
      }
      if (num_neigh[i] != num_matching_neighs) {

         PUT_ERR("wrong dependency in cell_neigh_dep.dependencies\n")
#ifdef VERBOSE
         printf("cell index: %d\n", i);
         puts("expected neighs :\n");
         for (j = 0; j < num_neigh[i]; ++j)
            printf("%d ", cell_neigh_dependencies[i][j]);
         puts("\nneighs in cell_neigh_dep:\n");
         for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j)
            printf("%d ", curr_neighs[j]);
         puts("\n\n");
#endif
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with 3x3 cells and cyclic == {1,0}
// cell indices:
//  6  7  8
//  3  4  5
//  0  1  2
void test_grid_cell_neigh_dep_3x3_1x0 (struct grid * grid, char * grid_name) {

   unsigned cell_neigh_dependencies[9][8] = {{1,4,3,5,2,-1,-1,-1}, // neighs of cell 0
                                             {2,5,4,3,0,-1,-1,-1}, // neighs of cell 1
                                             {5,4,1,0,3,-1,-1,-1}, // ...
                                             {0,1,4,7,6,8,5,2},
                                             {1,2,5,8,7,6,3,0},
                                             {2,8,7,4,1,6,3,0},
                                             {3,4,7,8,5,-1,-1,-1},
                                             {4,5,8,6,3,-1,-1,-1},
                                             {5,7,4,3,6,-1,-1,-1}};
   unsigned num_neigh[9] = {5,5,5,8,8,8,5,5,5};

   unsigned ref_num_deps;
   unsigned i, j, k;
   unsigned num_matching_neighs;
   unsigned const * curr_neighs;

   struct dep_list cell_neigh_dep = get_cell_neigh_dep_list(grid);

#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   ref_num_deps = 54;

   if (get_total_num_dependencies(*((struct dep_list*)&cell_neigh_dep)) != ref_num_deps)
      PUT_ERR("error in get_total_num_dependencies\n")

   if (cell_neigh_dep.num_elements != 9)
      PUT_ERR("wrong number of elements in cell_neigh_dep\n")
      
   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      if (cell_neigh_dep.num_deps_per_element[i] != num_neigh[i])
         PUT_ERR("wrong number neighbours in cell_neigh_dep.num_deps_per_element\n")
   }

   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      num_matching_neighs = 0;

      curr_neighs = get_dependencies_of_element(cell_neigh_dep,i);

      for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j) {
         for (k = 0; k < cell_neigh_dep.num_deps_per_element[i]; ++k) {

            if (cell_neigh_dependencies[i][j] == curr_neighs[k]) ++num_matching_neighs;
         }
      }
      if (num_neigh[i] != num_matching_neighs) {

         PUT_ERR("wrong dependency in cell_neigh_dep.dependencies\n")
#ifdef VERBOSE
         printf("cell index: %d\n", i);
         puts("expected neighs :\n");
         for (j = 0; j < num_neigh[i]; ++j)
            printf("%d ", cell_neigh_dependencies[i][j]);
         puts("\nneighs in cell_neigh_dep:\n");
         for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j)
            printf("%d ", curr_neighs[j]);
         puts("\n\n");
#endif
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with 3x2 cells and cyclic == {0,0}
// cell indices:
//  3  4  5
//  0  1  2
void test_grid_cell_neigh_dep_3x2_1x0 (struct grid * grid, char * grid_name) {

   unsigned cell_neigh_dependencies[6][5] = {{  1,2,3,4,5}, // neighs of cell 0
                                             {0,  2,3,4,5}, // neighs of cell 1
                                             {0,1,  3,4,5}, // ...
                                             {0,1,2,  4,5},
                                             {0,1,2,3,  5},
                                             {0,1,2,3,4, }};
   unsigned num_neigh[6] = {5,5,5,5,5,5};

   unsigned ref_num_deps;
   unsigned i, j, k;
   unsigned num_matching_neighs;
   unsigned const * curr_neighs;

   struct dep_list cell_neigh_dep = get_cell_neigh_dep_list(grid);

#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   ref_num_deps = 30;

   if (get_total_num_dependencies(*((struct dep_list*)&cell_neigh_dep)) != ref_num_deps)
      PUT_ERR("error in get_total_num_dependencies\n")

   if (cell_neigh_dep.num_elements != 6)
      PUT_ERR("wrong number of elements in cell_neigh_dep\n")
      
   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      if (cell_neigh_dep.num_deps_per_element[i] != num_neigh[i])
         PUT_ERR("wrong number neighbours in cell_neigh_dep.num_deps_per_element\n")
   }

   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      num_matching_neighs = 0;

      curr_neighs = get_dependencies_of_element(cell_neigh_dep,i);

      for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j) {
         for (k = 0; k < cell_neigh_dep.num_deps_per_element[i]; ++k) {

            if (cell_neigh_dependencies[i][j] == curr_neighs[k]) ++num_matching_neighs;
         }
      }
      if (num_neigh[i] != num_matching_neighs) {

         PUT_ERR("wrong dependency in cell_neigh_dep.dependencies\n")
#ifdef VERBOSE
         printf("cell index: %d\n", i);
         puts("expected neighs :\n");
         for (j = 0; j < num_neigh[i]; ++j)
            printf("%d ", cell_neigh_dependencies[i][j]);
         puts("\nneighs in cell_neigh_dep:\n");
         for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j)
            printf("%d ", curr_neighs[j]);
         puts("\n\n");
#endif
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with 4x1 cells and cyclic == {0,0}
// cell indices:
//  0  1  2  3
void test_grid_cell_neigh_dep_4x1_0x0 (struct grid * grid, char * grid_name) {

   unsigned cell_neigh_dependencies[4][2] = {{   1}, // neighs of cell 0
                                             {0, 2}, // neighs of cell 1
                                             {1, 3}, // ...
                                             {2   }};
   unsigned num_neigh[4] = {1,2,2,1};

   unsigned ref_num_deps;
   unsigned i, j, k;
   unsigned num_matching_neighs;
   unsigned const * curr_neighs;

   struct dep_list cell_neigh_dep = get_cell_neigh_dep_list(grid);

#ifdef VERBOSE
   printf("testing grid: %s\n", grid_name);
#endif

   ref_num_deps = 6;

   if (get_total_num_dependencies(*((struct dep_list*)&cell_neigh_dep)) != ref_num_deps)
      PUT_ERR("error in get_total_num_dependencies\n")

   if (cell_neigh_dep.num_elements != 4)
      PUT_ERR("wrong number of elements in cell_neigh_dep\n")
      
   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      if (cell_neigh_dep.num_deps_per_element[i] != num_neigh[i])
         PUT_ERR("wrong number neighbours in cell_neigh_dep.num_deps_per_element\n")
   }

   for (i = 0; i < cell_neigh_dep.num_elements; ++i) {

      num_matching_neighs = 0;

      curr_neighs = get_dependencies_of_element(cell_neigh_dep,i);

      for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j) {
         for (k = 0; k < cell_neigh_dep.num_deps_per_element[i]; ++k) {

            if (cell_neigh_dependencies[i][j] == curr_neighs[k]) ++num_matching_neighs;
         }
      }
      if (num_neigh[i] != num_matching_neighs) {

         PUT_ERR("wrong dependency in cell_neigh_dep.dependencies\n")
#ifdef VERBOSE
         printf("cell index: %d\n", i);
         puts("expected neighs :\n");
         for (j = 0; j < num_neigh[i]; ++j)
            printf("%d ", cell_neigh_dependencies[i][j]);
         puts("\nneighs in cell_neigh_dep:\n");
         for (j = 0; j < cell_neigh_dep.num_deps_per_element[i]; ++j)
            printf("%d ", curr_neighs[j]);
         puts("\n\n");
#endif
      }
   }
}

// this test assumes that the underlying grid data is based on a regular
// 2d grid with 1x4 cells and cyclic == {0,0}
// cell indices:
//  3
//  2
//  1
//  0
void test_grid_cell_neigh_dep_1x4_0x0 (struct grid * grid, char * grid_name) {

   test_grid_cell_neigh_dep_4x1_0x0(grid, grid_name);
}

int main (void) {

   struct grid * grid_copy;

   struct grid * grid_unpacked[2];
   double * pack_dble_buf;
   unsigned * pack_uint_buf;
   unsigned pack_dble_buf_data_size, pack_uint_buf_data_size;
   unsigned pack_dble_buf_size, pack_uint_buf_size;

   { // test setting up of 2d regular 2x2 grids

      double coord_x[3] = {0,1,2};
      double coord_y[3] = {0,1,2};

      for ( unsigned i = 0; i < 3 ; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_cells[2] = {2,2};
      unsigned cyclic[2] = {0,0};
      struct grid * reg_grid;

      reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_2x2(reg_grid, "regular 2d grid", REG2D);

      if (get_size_cell_grid_x_coords(reg_grid) != 2)
         PUT_ERR("error in get_size_cell_grid_x_coords\n")
      if (get_size_cell_grid_y_coords(reg_grid) != 2)
         PUT_ERR("error in get_size_cell_grid_y_coords\n")

      grid_copy = copy_grid(reg_grid);

      test_grid_2x2(grid_copy, "regular 2d grid", REG2D);

      delete_grid(grid_copy);
      delete_grid(reg_grid);
   }

   { // test setting up of unstructured 2x2 grids

      double coord_x[9] = {0,1,2,0,1,2,0,1,2};
      double coord_y[9] = {0,0,0,1,1,1,2,2,2};

      for ( unsigned i = 0; i < 9 ; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_corners = 9;
      unsigned num_cells = 4;
      unsigned num_corners_per_cell[4] = {4,4,4,4};
      unsigned cell_to_corner_dep[16] = {0,1,4,3, 1,2,5,4, 3,4,7,6, 4,5,8,7};
      struct dep_list cell_to_vertex;
      struct grid * unstruct_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

      test_grid_2x2(unstruct_grid, "unstructured grid", UNSTRUCT);

      if (get_size_cell_grid_x_coords(unstruct_grid) != 4)
         PUT_ERR("error in get_size_cell_grid_x_coords\n")
      if (get_size_cell_grid_y_coords(unstruct_grid) != 4)
         PUT_ERR("error in get_size_cell_grid_y_coords\n")

      grid_copy = copy_grid(unstruct_grid);

      test_grid_2x2(grid_copy, "unstructured grid", UNSTRUCT);

      delete_grid(unstruct_grid);
      delete_grid(grid_copy);
   }

   { // test setting up of curvilinear 2x2 grids

      double coord_x[9] = {0,1,2,0,1,2,0,1,2};
      double coord_y[9] = {0,0,0,1,1,1,2,2,2};

      for ( unsigned i = 0; i < 9; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_cells[2] = {2,2};
      unsigned cyclic[2] = {0,0};
      struct grid * curvi_grid;

      curvi_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_2x2(curvi_grid, "curvilinear grid", CURVE2D);

      if (get_size_cell_grid_x_coords(curvi_grid) != 4)
         PUT_ERR("error in get_size_cell_grid_x_coords\n")
      if (get_size_cell_grid_y_coords(curvi_grid) != 4)
         PUT_ERR("error in get_size_cell_grid_y_coords\n")

      grid_copy = copy_grid(curvi_grid);

      test_grid_2x2(grid_copy, "curvilinear grid", CURVE2D);

      delete_grid(curvi_grid);
      delete_grid(grid_copy);
   }

   { // test setting up of 2d regular 2x2 grids

      double coord_x[3] = {0,1*rad,2*rad};
      double coord_y[4] = {0,1*rad,2*rad,3*rad};
      unsigned num_cells[2] = {2,3};
      unsigned cyclic[2] = {0,0};
      struct grid * reg_grid;

      reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_2x3(reg_grid, "regular 2d grid", REG2D);

      if (get_size_cell_grid_x_coords(reg_grid) != 2)
         PUT_ERR("error in get_size_cell_grid_x_coords\n")
      if (get_size_cell_grid_y_coords(reg_grid) != 3)
         PUT_ERR("error in get_size_cell_grid_y_coords\n")

      grid_copy = copy_grid(reg_grid);

      test_grid_2x3(grid_copy, "regular 2d grid", REG2D);

      delete_grid(reg_grid);
      delete_grid(grid_copy);
   }

   { // test setting up of unstructured 2x2 grids

      double coord_x[12] = {0,1,2,0,1,2,0,1,2,0,1,2};
      double coord_y[12] = {0,0,0,1,1,1,2,2,2,3,3,3};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_corners = 12;
      unsigned num_cells = 6;
      unsigned num_corners_per_cell[6] = {4,4,4,4,4,4};
      unsigned cell_to_corner_dep[24] = {0,1,4,3, 1,2,5,4, 3,4,7,6, 4,5,8,7, 6,7,10,9, 7,8,11,10};
      struct dep_list cell_to_vertex;
      struct grid * unstruct_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

      test_grid_2x3(unstruct_grid, "unstructured grid", UNSTRUCT);

      if (get_size_cell_grid_x_coords(unstruct_grid) != 6)
         PUT_ERR("error in get_size_cell_grid_x_coords\n")
      if (get_size_cell_grid_y_coords(unstruct_grid) != 6)
         PUT_ERR("error in get_size_cell_grid_y_coords\n")

      grid_copy = copy_grid(unstruct_grid);

      test_grid_2x3(grid_copy, "unstructured grid", UNSTRUCT);

      delete_grid(unstruct_grid);
      delete_grid(grid_copy);
   }

   { // test setting up of curvilinear 2x2 grids

      double coord_x[12] = {0,1,2,0,1,2,0,1,2,0,1,2};
      double coord_y[12] = {0,0,0,1,1,1,2,2,2,3,3,3};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_cells[2] = {2,3};
      unsigned cyclic[2] = {0,0};
      struct grid * curvi_grid;

      curvi_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_2x3(curvi_grid, "curvilinear grid", CURVE2D);

      if (get_size_cell_grid_x_coords(curvi_grid) != 6)
         PUT_ERR("error in get_size_cell_grid_x_coords\n")
      if (get_size_cell_grid_y_coords(curvi_grid) != 6)
         PUT_ERR("error in get_size_cell_grid_y_coords\n")

      grid_copy = copy_grid(curvi_grid);

      test_grid_2x3(grid_copy, "curvilinear grid", CURVE2D);

      delete_grid(curvi_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of 2d regular grids

      double coord_x[] = {0,1,2,3};
      double coord_y[] = {0,1,2,3};

      for ( unsigned i = 0; i < 4; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_cells[] = {3,3};
      unsigned cyclic[] = {0,0};
      struct grid * reg_grid;

      reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_cell_neigh_dep_3x3_0x0(reg_grid, "regular 2d grid");

      grid_copy = copy_grid(reg_grid);

      test_grid_cell_neigh_dep_3x3_0x0(grid_copy, "regular 2d grid");

      delete_grid(reg_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of unstructured grids

      double coord_x[16] = {0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3};
      double coord_y[16] = {0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3};

      for ( unsigned i = 0; i < 16; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_corners = 16;
      unsigned num_cells = 9;
      unsigned num_corners_per_cell[9] = {4,4,4,4,4,4,4,4,4};
      unsigned cell_to_corner_dep[36] = {0,1,5,4, 1,2,6,5, 2,3,7,6,
                                         4,5,9,8, 5,6,10,9, 6,7,11,10,
                                         8,9,13,12, 9,10,14,13, 10,11,15,14};
      struct dep_list cell_to_vertex;
      struct grid * unstruct_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

      test_grid_cell_neigh_dep_3x3_0x0(unstruct_grid, "unstructured grid");

      grid_copy = copy_grid(unstruct_grid);

      test_grid_cell_neigh_dep_3x3_0x0(grid_copy, "unstructured grid");

      delete_grid(unstruct_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of curvilinear grids

      double coord_x[16] = {0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3};
      double coord_y[16] = {0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3};

      for ( unsigned i = 0; i < 16; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_cells[] = {3,3};
      unsigned cyclic[] = {0,0};
      struct grid * curvi_grid;

      curvi_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_cell_neigh_dep_3x3_0x0(curvi_grid, "curvilinear grid");

      grid_copy = copy_grid(curvi_grid);

      test_grid_cell_neigh_dep_3x3_0x0(grid_copy, "curvilinear grid");

      delete_grid(curvi_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of 2d regular grids

      double coord_x[] = {0,1*rad,2*rad,3*rad};
      double coord_y[] = {0,1*rad,2*rad};
      unsigned num_cells[] = {3,2};
      unsigned cyclic[] = {0,0};
      struct grid * reg_grid;

      reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_cell_neigh_dep_3x2_0x0(reg_grid, "regular 2d grid");

      grid_copy = copy_grid(reg_grid);

      test_grid_cell_neigh_dep_3x2_0x0(grid_copy, "regular 2d grid");

      delete_grid(reg_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of unstructured grids

      double coord_x[12] = {0,1,2,3,0,1,2,3,0,1,2,3};
      double coord_y[12] = {0,0,0,0,1,1,1,1,2,2,2,2};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_corners = 12;
      unsigned num_cells = 6;
      unsigned num_corners_per_cell[6] = {4,4,4,4,4,4};
      unsigned cell_to_corner_dep[36] = {0,1,5,4, 1,2,6,5, 2,3,7,6,
                                         4,5,9,8, 5,6,10,9, 6,7,11,10};
      struct dep_list cell_to_vertex;
      struct grid * unstruct_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

      test_grid_cell_neigh_dep_3x2_0x0(unstruct_grid, "unstructured grid");

      grid_copy = copy_grid(unstruct_grid);

      test_grid_cell_neigh_dep_3x2_0x0(grid_copy, "unstructured grid");

      delete_grid(unstruct_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of curvilinear grids

      double coord_x[12] = {0,1,2,3,0,1,2,3,0,1,2,3};
      double coord_y[12] = {0,0,0,0,1,1,1,1,2,2,2,2};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_cells[] = {3,2};
      unsigned cyclic[] = {0,0};
      struct grid * curvi_grid;

      curvi_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_cell_neigh_dep_3x2_0x0(curvi_grid, "curvilinear grid");

      grid_copy = copy_grid(curvi_grid);

      test_grid_cell_neigh_dep_3x2_0x0(grid_copy, "curvilinear grid");

      delete_grid(curvi_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of 2d regular grids

      double coord_x[] = {0,1*rad,2*rad,3*rad,4*rad};
      double coord_y[] = {0,1*rad};
      unsigned num_cells[] = {4,1};
      unsigned cyclic[] = {0,0};
      struct grid * reg_grid;

      reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_cell_neigh_dep_4x1_0x0(reg_grid, "regular 2d grid");

      grid_copy = copy_grid(reg_grid);

      test_grid_cell_neigh_dep_4x1_0x0(grid_copy, "regular 2d grid");

      delete_grid(reg_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of unstructured grids

      double coord_x[12] = {0,1,2,3,4,0,1,2,3,4};
      double coord_y[12] = {0,0,0,0,0,1,1,1,1,1};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_corners = 10;
      unsigned num_cells = 4;
      unsigned num_corners_per_cell[4] = {4,4,4,4};
      unsigned cell_to_corner_dep[4*4] = {0,1,6,5, 1,2,7,6, 2,3,8,7, 3,4,9,8};
      struct dep_list cell_to_vertex;
      struct grid * unstruct_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

      test_grid_cell_neigh_dep_4x1_0x0(unstruct_grid, "unstructured grid");

      grid_copy = copy_grid(unstruct_grid);

      test_grid_cell_neigh_dep_4x1_0x0(grid_copy, "unstructured grid");

      delete_grid(unstruct_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of curvilinear grids

      double coord_x[12] = {0,1,2,3,4,0,1,2,3,4};
      double coord_y[12] = {0,0,0,0,0,1,1,1,1,1};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_cells[] = {4,1};
      unsigned cyclic[] = {0,0};
      struct grid * curvi_grid;

      curvi_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_cell_neigh_dep_4x1_0x0(curvi_grid, "curvilinear grid");

      grid_copy = copy_grid(curvi_grid);

      test_grid_cell_neigh_dep_4x1_0x0(grid_copy, "curvilinear grid");

      delete_grid(curvi_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of 2d regular grids

      double coord_x[] = {0,1*rad};
      double coord_y[] = {0,1*rad,2*rad,3*rad,4*rad};
      unsigned num_cells[] = {1,4};
      unsigned cyclic[] = {0,0};
      struct grid * reg_grid;

      reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_cell_neigh_dep_1x4_0x0(reg_grid, "regular 2d grid");

      grid_copy = copy_grid(reg_grid);

      test_grid_cell_neigh_dep_1x4_0x0(grid_copy, "regular 2d grid");

      delete_grid(reg_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of unstructured grids

      double coord_x[12] = {0,1,0,1,0,1,0,1,0,1};
      double coord_y[12] = {0,0,1,1,2,2,3,3,4,4};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_corners = 10;
      unsigned num_cells = 4;
      unsigned num_corners_per_cell[4] = {4,4,4,4};
      unsigned cell_to_corner_dep[4*4] = {0,1,3,2, 2,3,5,4, 4,5,7,6, 6,7,9,8};
      struct dep_list cell_to_vertex;
      struct grid * unstruct_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

      test_grid_cell_neigh_dep_1x4_0x0(unstruct_grid, "unstructured grid");

      grid_copy = copy_grid(unstruct_grid);

      test_grid_cell_neigh_dep_1x4_0x0(grid_copy, "unstructured grid");

      delete_grid(unstruct_grid);
      delete_grid(grid_copy);
   }

   { // test neighbour dependencies of curvilinear grids

      double coord_x[12] = {0,1,0,1,0,1,0,1,0,1};
      double coord_y[12] = {0,0,1,1,2,2,3,3,4,4};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      unsigned num_cells[] = {1,4};
      unsigned cyclic[] = {0,0};
      struct grid * curvi_grid;

      curvi_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_cell_neigh_dep_1x4_0x0(curvi_grid, "curvilinear grid");

      grid_copy = copy_grid(curvi_grid);

      test_grid_cell_neigh_dep_1x4_0x0(grid_copy, "curvilinear grid");

      delete_grid(curvi_grid);
      delete_grid(grid_copy);
   }

   { // test cell grid generation for 2d regular grids

      double coord_x[] = {0,1,2,3};
      double coord_y[] = {0,1,2,3};

      for ( unsigned i = 0; i < 4; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      double point_coord_x[] = {0,1,2};
      double point_coord_y[] = {0,1,2};

      for ( unsigned i = 0; i < 3; ++i ) {
         point_coord_x[i] *= rad;
         point_coord_y[i] *= rad;
      }

      unsigned num_cells[] = {3,3};
      unsigned cyclic[] = {0,0};
      struct grid * reg_grid;
      struct grid * cell_grid;

      reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      cell_grid = generate_cell_grid(reg_grid, point_coord_x, point_coord_y);

      test_grid_2x2(cell_grid, "regular 2d grid", REG2D);

      delete_grid(reg_grid);
      delete_grid(cell_grid);
   }

   { // test cell grid generation for unstructured grids

      double coord_x[16] = {0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3};
      double coord_y[16] = {0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3};

      for ( unsigned i = 0; i < 16; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      double point_coord_x[] = {0,1,2,0,1,2,0,1,2};
      double point_coord_y[] = {0,0,0,1,1,1,2,2,2};

      for ( unsigned i = 0; i < 9; ++i ) {
         point_coord_x[i] *= rad;
         point_coord_y[i] *= rad;
      }

      unsigned num_corners = 16;
      unsigned num_cells = 9;
      unsigned num_corners_per_cell[9] = {4,4,4,4,4,4,4,4,4};
      unsigned cell_to_corner_dep[36] = {0,1,5,4, 1,2,6,5, 2,3,7,6,
                                         4,5,9,8, 5,6,10,9, 6,7,11,10,
                                         8,9,13,12, 9,10,14,13, 10,11,15,14};
      struct dep_list cell_to_vertex;
      struct grid * unstruct_grid;
      struct grid * cell_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

      cell_grid = generate_cell_grid(unstruct_grid, point_coord_x, point_coord_y);

      test_grid_2x2(cell_grid, "unstructured grid", UNSTRUCT);

      delete_grid(unstruct_grid);
      delete_grid(cell_grid);
   }

   { // test cell grid generation for curvilinear grids

      double coord_x[16] = {0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3};
      double coord_y[16] = {0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3};

      for ( unsigned i = 0; i < 16; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      double point_coord_x[] = {0,1,2,0,1,2,0,1,2};
      double point_coord_y[] = {0,0,0,1,1,1,2,2,2};

      for ( unsigned i = 0; i < 9; ++i ) {
         point_coord_x[i] *= rad;
         point_coord_y[i] *= rad;
      }

      unsigned num_cells[] = {3,3};
      unsigned cyclic[] = {0,0};
      struct grid * curvi_grid;
      struct grid * cell_grid;

      curvi_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      cell_grid = generate_cell_grid(curvi_grid, point_coord_x, point_coord_y);

      test_grid_2x2(cell_grid, "curvilinear grid", CURVE2D);

      delete_grid(curvi_grid);
      delete_grid(cell_grid);
   }

   { // test a cyclic behaviour for 2d regular grids and packing feature

      double coord_x[] = {0,120*rad,240*rad};
      double coord_y[] = {-90*rad,-30*rad,30*rad,90*rad};
      double point_coord_x[] = {60*rad,180*rad,300*rad};
      double point_coord_y[] = {-60*rad,0,60*rad};
      unsigned num_cells[] = {3,3};
      unsigned cyclic[] = {1,0};
      struct grid * reg_grid;
      struct grid * cell_grid;

      reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_3x3_1x0(reg_grid, "regular 2d grid", REG2D);
      test_grid_cell_neigh_dep_3x3_1x0(reg_grid, "regular 2d grid");

      cell_grid = generate_cell_grid(reg_grid, point_coord_x, point_coord_y);

      test_grid_3x2_1x0(cell_grid, "regular 2d grid", REG2D);
      test_grid_cell_neigh_dep_3x2_1x0(cell_grid, "regular 2d grid");

      pack_dble_buf = NULL, pack_uint_buf = NULL;
      pack_dble_buf_size = 0, pack_uint_buf_size = 0;

      pack_grid(reg_grid, &pack_dble_buf, 0, &pack_dble_buf_data_size, &pack_dble_buf_size,
                          &pack_uint_buf, 0, &pack_uint_buf_data_size, &pack_uint_buf_size);
      pack_grid(cell_grid, &pack_dble_buf, pack_dble_buf_data_size, &pack_dble_buf_data_size, &pack_dble_buf_size,
                           &pack_uint_buf, pack_uint_buf_data_size, &pack_uint_buf_data_size, &pack_uint_buf_size);

      grid_unpacked[0] = unpack_grid(pack_dble_buf, &pack_dble_buf_data_size,
                                     pack_uint_buf, &pack_uint_buf_data_size);
      grid_unpacked[1] = unpack_grid(pack_dble_buf+pack_dble_buf_data_size,
                                     &pack_dble_buf_data_size,
                                     pack_uint_buf+pack_uint_buf_data_size,
                                     &pack_uint_buf_data_size);

      test_grid_3x3_1x0(grid_unpacked[0], "regular 2d grid", REG2D);
      test_grid_3x2_1x0(grid_unpacked[1], "regular 2d grid", REG2D);

      delete_grid(grid_unpacked[0]);
      delete_grid(grid_unpacked[1]);
      free(pack_dble_buf);
      free(pack_uint_buf);
      delete_grid(cell_grid);
      delete_grid(reg_grid);
   }

   { // test a cyclic behaviour for unstructured grids and packing feature

      double coord_x[12] = {0,120,240,0,120,240,0,120,240,0,120,240};
      double coord_y[12] = {-90,-90,-90,-30,-30,-30,30,30,30,90,90,90};

      for ( unsigned i = 0; i < 12; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      double point_coord_x[] = {60,180,300,60,180,300,60,180,300};
      double point_coord_y[] = {-60,-60,-60,0,0,0,60,60,60};

      for ( unsigned i = 0; i < 9; ++i ) {
         point_coord_x[i] *= rad;
         point_coord_y[i] *= rad;
      }

      unsigned num_corners = 12;
      unsigned num_cells = 9;
      unsigned num_corners_per_cell[9] = {4,4,4,4,4,4,4,4,4};
      unsigned cell_to_corner_dep[36] = {0,1,4,3, 1,2,5,4, 2,0,3,5,
                                         3,4,7,6, 4,5,8,7, 5,3,6,8,
                                         6,7,10,9, 7,8,11,10, 8,6,9,11};
      struct dep_list cell_to_vertex;
      struct grid * unstruct_grid;
      struct grid * cell_grid;

      init_dep_list(&cell_to_vertex);
      set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                       cell_to_corner_dep);

      unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

      test_grid_3x3_1x0(unstruct_grid, "unstructured grid", UNSTRUCT);
      test_grid_cell_neigh_dep_3x3_1x0(unstruct_grid, "unstructured grid");

      cell_grid = generate_cell_grid(unstruct_grid, point_coord_x, point_coord_y);

      test_grid_3x2_1x0(cell_grid, "unstructured grid", UNSTRUCT);
      test_grid_cell_neigh_dep_3x2_1x0(cell_grid, "unstructured grid");

      pack_dble_buf = NULL, pack_uint_buf = NULL;
      pack_dble_buf_size = 0, pack_uint_buf_size = 0;

      pack_grid(unstruct_grid, &pack_dble_buf, 0, &pack_dble_buf_data_size, &pack_dble_buf_size,
                               &pack_uint_buf, 0, &pack_uint_buf_data_size, &pack_uint_buf_size);
      pack_grid(cell_grid, &pack_dble_buf, pack_dble_buf_data_size, &pack_dble_buf_data_size, &pack_dble_buf_size,
                           &pack_uint_buf, pack_uint_buf_data_size, &pack_uint_buf_data_size, &pack_uint_buf_size);

      grid_unpacked[0] = unpack_grid(pack_dble_buf, &pack_dble_buf_data_size,
                                     pack_uint_buf, &pack_uint_buf_data_size);
      grid_unpacked[1] = unpack_grid(pack_dble_buf+pack_dble_buf_data_size,
                                     &pack_dble_buf_data_size,
                                     pack_uint_buf+pack_uint_buf_data_size,
                                     &pack_uint_buf_data_size);

      test_grid_3x3_1x0(grid_unpacked[0], "unstructured grid", UNSTRUCT);
      test_grid_3x2_1x0(grid_unpacked[1], "unstructured grid", UNSTRUCT);

      delete_grid(grid_unpacked[0]);
      delete_grid(grid_unpacked[1]);
      free(pack_dble_buf);
      free(pack_uint_buf);
      delete_grid(unstruct_grid);
      delete_grid(cell_grid);
   }

   { // test a cyclic behaviour for curvilinear grids and packing feature

      double coord_x[16] = {0,120,240,0,120,240,0,120,240,0,120,240};
      double coord_y[16] = {-90,-90,-90,-30,-30,-30,30,30,30,90,90,90};

      for ( unsigned i = 0; i < 16; ++i ) {
         coord_x[i] *= rad;
         coord_y[i] *= rad;
      }

      double point_coord_x[] = {60,180,300,60,180,300,60,180,300};
      double point_coord_y[] = {-60,-60,-60,0,0,0,60,60,60};

      for ( unsigned i = 0; i < 9; ++i ) {
         point_coord_x[i] *= rad;
         point_coord_y[i] *= rad;
      }

      unsigned num_cells[] = {3,3};
      unsigned cyclic[] = {1,0};
      struct grid * curvi_grid;
      struct grid * cell_grid;

      curvi_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

      test_grid_3x3_1x0(curvi_grid, "curvilinear grid", CURVE2D);
      test_grid_cell_neigh_dep_3x3_1x0(curvi_grid, "curvilinear grid");


      cell_grid = generate_cell_grid(curvi_grid, point_coord_x, point_coord_y);

      test_grid_3x2_1x0(cell_grid, "curvilinear grid", CURVE2D);
      test_grid_cell_neigh_dep_3x2_1x0(cell_grid, "curvilinear grid");

      pack_dble_buf = NULL, pack_uint_buf = NULL;
      pack_dble_buf_size = 0, pack_uint_buf_size = 0;

      pack_grid(curvi_grid, &pack_dble_buf, 0, &pack_dble_buf_data_size, &pack_dble_buf_size,
                            &pack_uint_buf, 0, &pack_uint_buf_data_size, &pack_uint_buf_size);
      pack_grid(cell_grid, &pack_dble_buf, pack_dble_buf_data_size, &pack_dble_buf_data_size, &pack_dble_buf_size,
                           &pack_uint_buf, pack_uint_buf_data_size, &pack_uint_buf_data_size, &pack_uint_buf_size);

      grid_unpacked[0] = unpack_grid(pack_dble_buf, &pack_dble_buf_data_size,
                                     pack_uint_buf, &pack_uint_buf_data_size);
      grid_unpacked[1] = unpack_grid(pack_dble_buf+pack_dble_buf_data_size,
                                     &pack_dble_buf_data_size,
                                     pack_uint_buf+pack_uint_buf_data_size,
                                     &pack_uint_buf_data_size);

      test_grid_3x3_1x0(grid_unpacked[0], "unstructured grid", UNSTRUCT);
      test_grid_3x2_1x0(grid_unpacked[1], "unstructured grid", UNSTRUCT);

      delete_grid(grid_unpacked[0]);
      delete_grid(grid_unpacked[1]);
      free(pack_dble_buf);
      free(pack_uint_buf);
      delete_grid(curvi_grid);
      delete_grid(cell_grid);
   }

   { // test get_2d_grid_extent on some mean cases

      {
         double coord_x[3] = {0,120*rad,240*rad};
         double coord_y[3] = {85*rad,85*rad,85*rad};
         unsigned num_corners = 3;
         unsigned num_cells = 1;
         unsigned num_corners_per_cell[1] = {3};
         unsigned cell_to_corner_dep[3] = {0,1,2};
         struct dep_list cell_to_vertex;
         struct grid * unstruct_grid;

         set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                          cell_to_corner_dep);

         unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

         double grid_extent[2][2];

         get_2d_grid_extent(unstruct_grid, grid_extent);

         if (grid_extent[0][1] - grid_extent[0][0] < 360.0*rad - tol ||
             grid_extent[1][0] > 85.0*rad + tol ||
             grid_extent[1][1] != 90.0*rad)
            PUT_ERR("error in get_2d_grid_extent\n")

         delete_grid(unstruct_grid);
      }

      {
         double coord_x[4] = {0,0,120,240};
         double coord_y[4] = {85,89,85,85};

         for ( unsigned i = 0; i < 4; ++i ) {
            coord_x[i] *= rad;
            coord_y[i] *= rad;
         }

         unsigned num_corners = 4;
         unsigned num_cells = 3;
         unsigned num_corners_per_cell[3] = {3,3,3};
         unsigned cell_to_corner_dep[9] = {0,1,2, 1,2,3, 0,1,3};
         struct dep_list cell_to_vertex;
         struct grid * unstruct_grid;

         set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                          cell_to_corner_dep);

         unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

         double grid_extent[2][2];

         get_2d_grid_extent(unstruct_grid, grid_extent);

         if (grid_extent[0][1] - grid_extent[0][0] < 360*rad - tol ||
             grid_extent[1][0] > 85.0*rad + tol ||
             grid_extent[1][1] != 90*rad)
            PUT_ERR("error in get_2d_grid_extent\n")

         delete_grid(unstruct_grid);
      }
   }

   { // test subgrid generation

      unsigned i;

      unsigned ref_included_cells[] = {7,8,9,10,13,14,15,16};
      unsigned ref_included_corners[] = {7,8,9,10,11,13,14,15,16,17,19,20,21,22,23};
      unsigned ref_included_edges[] = {15,16,17,18,19,20,21,22,23,27,28,29,30,31,32,33,34,35,39,41,43,45};

      unsigned cells_to_include[] = {7,8,9,10,13,14,15,16};

      { // regular 2d grids

         double coord_x[] = {0,60*rad,120*rad,180*rad,240*rad,300*rad};
         double coord_y[] = {-90*rad,-45*rad,0,45*rad,90*rad};
         unsigned num_cells[] = {6,4};
         unsigned cyclic[] = {1,0};
         struct grid * reg_grid;
         struct grid * subgrid;

         reg_grid = reg2d_grid_new(coord_x, coord_y, num_cells, cyclic);

         unsigned *included_cells, *included_corners, *included_edges;

         subgrid = generate_subgrid(reg_grid, cells_to_include, 8, &included_cells,
                                    &included_corners, &included_edges);

         for (i = 0; i < 8; ++i)
            if (included_cells[i] != ref_included_cells[i])
               PUT_ERR("error in generate_subgrid\n")

         for (i = 0; i < 15; ++i)
            if (included_corners[i] != ref_included_corners[i])
               PUT_ERR("error in generate_subgrid\n")

         for (i = 0; i < 22; ++i)
            if (included_edges[i] != ref_included_edges[i])
               PUT_ERR("error in generate_subgrid\n")

         free(included_cells);
         free(included_corners);
         free(included_edges);
         delete_grid(subgrid);
         delete_grid(reg_grid);
      }

      { // unstructured grids

         double coord_x[30] = {0,60,120,180,240,300,0,60,120,180,240,300,0,60,120,180,240,300,0,60,120,180,240,300,0,60,120,180,240,300,};
         double coord_y[30] = {-90,-90,-90,-90,-90,-90,-45,-45,-45,-45,-45,-45,0,0,0,0,0,0,45,45,45,45,45,45,90,90,90,90,90,90};

         for ( i = 0; i < 30; ++i ) {
            coord_x[i] *= rad;
            coord_y[i] *= rad;
         }

         unsigned num_corners = 30;
         unsigned num_cells = 24;
         unsigned num_corners_per_cell[30] = {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4};
         unsigned cell_to_corner_dep[96] = {0,1,7,6, 1,2,8,7, 2,3,9,8, 3,4,10,9, 4,5,11,10, 5,0,6,11,
                                            6,7,13,12, 7,8,14,13, 8,9,15,14, 9,10,16,15, 10,11,17,16, 11,6,12,17,
                                            12,13,19,18, 13,14,20,19, 14,15,21,20, 15,16,22,21, 16,17,23,22, 17,12,18,23,
                                            18,19,25,24, 19,20,26,25, 20,21,27,26, 21,22,28,27, 22,23,29,28, 23,18,24,29};
         struct dep_list cell_to_vertex;
         struct grid * unstruct_grid;
         struct grid * subgrid;

         init_dep_list(&cell_to_vertex);
         set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                          cell_to_corner_dep);

         unstruct_grid = unstruct_grid_new(coord_x, coord_y, num_corners, cell_to_vertex);

         unsigned *included_cells, *included_corners, *included_edges;

         subgrid = generate_subgrid(unstruct_grid, cells_to_include, 8, &included_cells,
                                    &included_corners, &included_edges);

         for (i = 0; i < 8; ++i)
            if (included_cells[i] != ref_included_cells[i])
               PUT_ERR("error in generate_subgrid\n")

         for (i = 0; i < 15; ++i)
            if (included_corners[i] != ref_included_corners[i])
               PUT_ERR("error in generate_subgrid\n")

         for (i = 0; i < 22; ++i)
            if (included_edges[i] != ref_included_edges[i])
               PUT_ERR("error in generate_subgrid\n")

         free(included_cells);
         free(included_corners);
         free(included_edges);
         delete_grid(subgrid);
         delete_grid(unstruct_grid);
      }

      { // curve2d grids

         double coord_x[30] = {0,60,120,180,240,300,0,60,120,180,240,300,0,60,120,180,240,300,0,60,120,180,240,300,0,60,120,180,240,300,};
         double coord_y[30] = {-90,-90,-90,-90,-90,-90,-45,-45,-45,-45,-45,-45,0,0,0,0,0,0,45,45,45,45,45,45,90,90,90,90,90,90};

         for ( i = 0; i < 30; ++i ) {
            coord_x[i] *= rad;
            coord_y[i] *= rad;
         }

         unsigned num_cells[] = {6,4};
         unsigned cyclic[] = {1,0};
         struct grid * curve2d_grid;
         struct grid * subgrid;

         curve2d_grid = curve2d_grid_new(coord_x, coord_y, num_cells, cyclic);

         unsigned *included_cells, *included_corners, *included_edges;

         subgrid = generate_subgrid(curve2d_grid, cells_to_include, 8, &included_cells,
                                    &included_corners, &included_edges);

         for (i = 0; i < 8; ++i)
            if (included_cells[i] != ref_included_cells[i])
               PUT_ERR("error in generate_subgrid\n")

         for (i = 0; i < 15; ++i)
            if (included_corners[i] != ref_included_corners[i])
               PUT_ERR("error in generate_subgrid\n")

         for (i = 0; i < 22; ++i)
            if (included_edges[i] != ref_included_edges[i])
               PUT_ERR("error in generate_subgrid\n")

         free(included_cells);
         free(included_corners);
         free(included_edges);
         delete_grid(subgrid);
         delete_grid(curve2d_grid);
      }
   }

   { // test convert_grid_cell_edges_to_gc

      { // one lat circle on the aquator
         double * coords_x = malloc(4 * sizeof(*coords_x));
         double * coords_y = malloc(4 * sizeof(*coords_y));
         enum edge_type * edge_type = malloc(4 * sizeof(*edge_type));
         unsigned num_corners = 4;

         coords_x[0] = 0, coords_x[1] = 10, coords_x[2] = 10, coords_x[3] = 0;
         coords_y[0] = 0, coords_y[1] = 0, coords_y[2] = 10, coords_y[3] = 10;

         for ( unsigned i = 0; i < 4; ++i ) {
            coords_x[i] *= rad;
            coords_y[i] *= rad;
         }

         edge_type[0] = LAT_CIRCLE, edge_type[1] = LON_CIRCLE;
         edge_type[2] = LAT_CIRCLE, edge_type[3] = LON_CIRCLE;

         struct grid_cell cell = {coords_x, coords_y, edge_type, num_corners};

         convert_grid_cell_edges_to_gc(&cell);

         double ref_coords_x[23] = {0,10,10,9.5,9,8.5,8,7.5,7,6.5,6,5.5,5,4.5,4,3.5,3,2.5,2,1.5,1,0.5,0};
         double ref_coords_y[23] = {0,0,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10};

         for ( unsigned i = 0; i < 23; ++i ) {
            ref_coords_x[i] *= rad;
            ref_coords_y[i] *= rad;
         }

         enum edge_type ref_edge_type = GREAT_CIRCLE;
         unsigned ref_num_corners = 23;

         if (cell.num_corners != ref_num_corners) {
            PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong number of cell corners\n");
         } else {
         
            for (unsigned i = 0; i < ref_num_corners; ++i) {

               if (get_angle_rad(ref_coords_x[i], cell.coordinates_x[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong x coordinate\n");
               if (fabs(ref_coords_y[i] - cell.coordinates_y[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong y coordinate\n");
               if (ref_edge_type != cell.edge_type[i])
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong edge type\n");
            }
         }

         free_grid_cell(&cell);
      }

      { // two lat circles in different directions
         double * coords_x = malloc(4 * sizeof(*coords_x));
         double * coords_y = malloc(4 * sizeof(*coords_y));
         enum edge_type * edge_type = malloc(4 * sizeof(*edge_type));
         unsigned num_corners = 4;

         coords_x[0] = -5, coords_x[1] = 5, coords_x[2] = 5, coords_x[3] = -5;
         coords_y[0] = -5, coords_y[1] = -5, coords_y[2] = 5, coords_y[3] = 5;

         for ( unsigned i = 0; i < 4; ++i ) {
            coords_x[i] *= rad;
            coords_y[i] *= rad;
         }

         edge_type[0] = LAT_CIRCLE, edge_type[1] = LON_CIRCLE;
         edge_type[2] = LAT_CIRCLE, edge_type[3] = LON_CIRCLE;

         struct grid_cell cell = {coords_x, coords_y, edge_type, num_corners};

         convert_grid_cell_edges_to_gc(&cell);

         double ref_coords_x[42] = {-5,-4.5,-4,-3.5,-3,-2.5,-2,-1.5,-1,-0.5,0,0.5,1,1.5,2,2.5,3,3.5,4,4.5,5,5,4.5,4,3.5,3,2.5,2,1.5,1,0.5,0,-0.5,-1,-1.5,-2,-2.5,-3,-3.5,-4,-4.5,-5};
         double ref_coords_y[42] = {-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5};

         for ( unsigned i = 0; i < 42; ++i ) {
            ref_coords_x[i] *= rad;
            ref_coords_y[i] *= rad;
         }

         enum edge_type ref_edge_type = GREAT_CIRCLE;
         unsigned ref_num_corners = 42;

         if (cell.num_corners != ref_num_corners) {
            PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong number of cell corners\n");
         } else {
         
            for (unsigned i = 0; i < ref_num_corners; ++i) {

               if (get_angle_rad(ref_coords_x[i], cell.coordinates_x[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong x coordinate\n");
               if (fabs(ref_coords_y[i] - cell.coordinates_y[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong y coordinate\n");
               if (ref_edge_type != cell.edge_type[i])
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong edge type\n");
            }
         }

         free_grid_cell(&cell);
      }

      { // one lat circle on north pole

         double * coords_x = malloc(4 * sizeof(*coords_x));
         double * coords_y = malloc(4 * sizeof(*coords_y));
         enum edge_type * edge_type = malloc(4 * sizeof(*edge_type));
         unsigned num_corners = 4;

         coords_x[0] = -5, coords_x[1] = 5, coords_x[2] = 5, coords_x[3] = -5;
         coords_y[0] = 85, coords_y[1] = 85, coords_y[2] = 90, coords_y[3] = 90;

         for ( unsigned i = 0; i < 4; ++i ) {
            coords_x[i] *= rad;
            coords_y[i] *= rad;
         }

         edge_type[0] = LAT_CIRCLE, edge_type[1] = LON_CIRCLE;
         edge_type[2] = LAT_CIRCLE, edge_type[3] = LON_CIRCLE;

         struct grid_cell cell = {coords_x, coords_y, edge_type, num_corners};

         convert_grid_cell_edges_to_gc(&cell);

         double ref_coords_x[22] = {-5,-4.5,-4,-3.5,-3,-2.5,-2,-1.5,-1,-0.5,0,0.5,1,1.5,2,2.5,3,3.5,4,4.5,5,-5};
         double ref_coords_y[22] = {85,85,85,85,85,85,85,85,85,85,85,85,85,85,85,85,85,85,85,85,85,90};

         for ( unsigned i = 0; i < 22; ++i ) {
            ref_coords_x[i] *= rad;
            ref_coords_y[i] *= rad;
         }

         enum edge_type ref_edge_type = GREAT_CIRCLE;
         unsigned ref_num_corners = 22;

         if (cell.num_corners != ref_num_corners) {
            PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong number of cell corners\n");
         } else {
         
            for (unsigned i = 0; i < ref_num_corners; ++i) {

               if (get_angle_rad(ref_coords_x[i], cell.coordinates_x[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong x coordinate\n");
               if (fabs(ref_coords_y[i] - cell.coordinates_y[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong y coordinate\n");
               if (ref_edge_type != cell.edge_type[i])
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong edge type\n");
            }
         }

         free_grid_cell(&cell);
      }

      { // one lat circle on south pole

         double * coords_x = malloc(4 * sizeof(*coords_x));
         double * coords_y = malloc(4 * sizeof(*coords_y));
         enum edge_type * edge_type = malloc(4 * sizeof(*edge_type));
         unsigned num_corners = 4;

         coords_x[0] = -5, coords_x[1] = 5, coords_x[2] = 5, coords_x[3] = -5;
         coords_y[0] = -85, coords_y[1] = -85, coords_y[2] = -90, coords_y[3] = -90;

         for ( unsigned i = 0; i < 4; ++i ) {
            coords_x[i] *= rad;
            coords_y[i] *= rad;
         }

         edge_type[0] = LAT_CIRCLE, edge_type[1] = LON_CIRCLE;
         edge_type[2] = LAT_CIRCLE, edge_type[3] = LON_CIRCLE;

         struct grid_cell cell = {coords_x, coords_y, edge_type, num_corners};

         convert_grid_cell_edges_to_gc(&cell);

         double ref_coords_x[22] = {-5,-4.5,-4,-3.5,-3,-2.5,-2,-1.5,-1,-0.5,0,0.5,1,1.5,2,2.5,3,3.5,4,4.5,5,-5};
         double ref_coords_y[22] = {-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-85,-90};

         for ( unsigned i = 0; i < 22; ++i ) {
            ref_coords_x[i] *= rad;
            ref_coords_y[i] *= rad;
         }

         enum edge_type ref_edge_type = GREAT_CIRCLE;
         unsigned ref_num_corners = 22;

         if (cell.num_corners != ref_num_corners) {
            PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong number of cell corners\n");
         } else {
         
            for (unsigned i = 0; i < ref_num_corners; ++i) {

               if (get_angle_rad(ref_coords_x[i], cell.coordinates_x[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong x coordinate\n");
               if (fabs(ref_coords_y[i] - cell.coordinates_y[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong y coordinate\n");
               if (ref_edge_type != cell.edge_type[i])
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong edge type\n");
            }
         }

         free_grid_cell(&cell);
      }

      { // test with periodic coordinates
         double * coords_x = malloc(4 * sizeof(*coords_x));
         double * coords_y = malloc(4 * sizeof(*coords_y));
         enum edge_type * edge_type = malloc(4 * sizeof(*edge_type));
         unsigned num_corners = 4;

         coords_x[0] = 355, coords_x[1] = 5, coords_x[2] = 5, coords_x[3] = 355;
         coords_y[0] = -5, coords_y[1] = -5, coords_y[2] = 5, coords_y[3] = 5;

         for ( unsigned i = 0; i < 4; ++i ) {
            coords_x[i] *= rad;
            coords_y[i] *= rad;
         }

         edge_type[0] = LAT_CIRCLE, edge_type[1] = LON_CIRCLE;
         edge_type[2] = LAT_CIRCLE, edge_type[3] = LON_CIRCLE;

         struct grid_cell cell = {coords_x, coords_y, edge_type, num_corners};

         convert_grid_cell_edges_to_gc(&cell);

         double ref_coords_x[42] = {355,355.5,356,356.5,357,357.5,358,358.5,359,359.5,360,360.5,361,361.5,362,362.5,363,363.5,364,364.5,5,5,4.5,4,3.5,3,2.5,2,1.5,1,0.5,0,-0.5,-1,-1.5,-2,-2.5,-3,-3.5,-4,-4.5,355};
         double ref_coords_y[42] = {-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,-5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5};

         for ( unsigned i = 0; i < 42; ++i ) {
            ref_coords_x[i] *= rad;
            ref_coords_y[i] *= rad;
         }

         enum edge_type ref_edge_type = GREAT_CIRCLE;
         unsigned ref_num_corners = 42;

         if (cell.num_corners != ref_num_corners) {
            PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong number of cell corners\n");
         } else {
         
            for (unsigned i = 0; i < ref_num_corners; ++i) {

               if (get_angle_rad(ref_coords_x[i], cell.coordinates_x[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong x coordinate\n");
               if (fabs(ref_coords_y[i] - cell.coordinates_y[i]) > tol)
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong y coordinate\n");
               if (ref_edge_type != cell.edge_type[i])
                  PUT_ERR("ERROR(convert_grid_cell_edges_to_gc): wrong edge type\n");
            }
         }

         free_grid_cell(&cell);
      }
   }

   return TEST_EXIT_CODE;
}
