//#define VERBOSE

/**
 * @file test_clipping.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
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

#include "grid.h"
#include "clipping.h"
#include "tests.h"

int main (void) {

  unsigned i;

  struct polygons polygons;

  struct grid_cell *SourceCell, *TriSourceCell;
  struct grid_cell  TargetCell,  TriTargetCell;

  int ncs  = 4;
  int nct  = 4;
  int nctt = 3;
  int ncts = 3;

  SourceCell    = malloc ( 1 * sizeof(SourceCell[0]));
  TriSourceCell = malloc ( 1 * sizeof(TriSourceCell[0]));

  SourceCell[0].coordinates_x = malloc ( ncs * sizeof(SourceCell[0].coordinates_x[0]) );
  SourceCell[0].coordinates_y = malloc ( ncs * sizeof(SourceCell[0].coordinates_y[0]) );

  TriSourceCell[0].coordinates_x = malloc ( ncts * sizeof(TriSourceCell[0].coordinates_x[0]) );
  TriSourceCell[0].coordinates_y = malloc ( ncts * sizeof(TriSourceCell[0].coordinates_y[0]) );

  TargetCell.coordinates_x = malloc ( nct * sizeof(TargetCell.coordinates_x[0]) );
  TargetCell.coordinates_y = malloc ( nct * sizeof(TargetCell.coordinates_y[0]) );

  TriTargetCell.coordinates_x = malloc ( nctt * sizeof(TriTargetCell.coordinates_x[0]) );
  TriTargetCell.coordinates_y = malloc ( nctt * sizeof(TriTargetCell.coordinates_y[0]) );

  enum edge_type quad_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};
  enum edge_type tri_type[]  = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

  SourceCell[0].num_corners    = ncs;
  SourceCell[0].edge_type      = quad_type;
  TargetCell.num_corners       = nct;
  TargetCell.edge_type         = quad_type;
  TriSourceCell[0].num_corners = ncts;
  TriSourceCell[0].edge_type   = tri_type;
  TriTargetCell.num_corners    = nctt;
  TriTargetCell.edge_type      = tri_type;

#ifdef VERBOSE
  printf ("\n 1.) Clockwise element test ( same as ex. 2.b )\n\n");
#endif
  /* 1.) Clockwise element test

         source cell test data

              0.0 (lon) [2]
              0.7 (lat)
              / \
             /   \
   -0.5 [1] /     \  0.5  [3]
    0.0     \     /  0.0
             \   /
              \ /
              0.0  [0]
             -0.5         
  */

  SourceCell[0].coordinates_x[0] =  0.0*rad;
  SourceCell[0].coordinates_y[0] = -0.5*rad;
  SourceCell[0].coordinates_x[1] = -0.5*rad;
  SourceCell[0].coordinates_y[1] =  0.0*rad;
  SourceCell[0].coordinates_x[2] =  0.0*rad;
  SourceCell[0].coordinates_y[2] =  0.7*rad;
  SourceCell[0].coordinates_x[3] =  0.5*rad;
  SourceCell[0].coordinates_y[3] =  0.0*rad;

  /* target cell test data

            0.0 (lon)  [0]
            0.6 (lat)
             / \
            /   \
  -0.6 [3] /     \  0.6  [1]
   0.0     \     /  0.0
            \   /
             \ /
             0.0  [2]
            -0.6  
  */

  TargetCell.coordinates_x[0] =  0.0*rad;
  TargetCell.coordinates_y[0] =  0.6*rad;
  TargetCell.coordinates_x[1] =  0.6*rad;
  TargetCell.coordinates_y[1] =  0.0*rad;
  TargetCell.coordinates_x[2] =  0.0*rad;
  TargetCell.coordinates_y[2] = -0.6*rad;
  TargetCell.coordinates_x[3] = -0.6*rad;
  TargetCell.coordinates_y[3] =  0.0*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 6)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

  /* 2.) Anticlockwise elements */

#ifdef VERBOSE
  printf ("\n 2.a) Anticlockwise elements \n\n");
#endif
  /* 2.a) source cell test data

              0.0 (lon)  [1]
              0.7 (lat)
              / \
             /   \
   -0.5 [2] /     \  0.5 [0]
    0.0     \     /  0.0
             \   /
              \ /
              0.0  [3]
             -0.5         
  */

  SourceCell[0].coordinates_x[0] =  0.5*rad;
  SourceCell[0].coordinates_y[0] =  0.0*rad;
  SourceCell[0].coordinates_x[1] =  0.0*rad;
  SourceCell[0].coordinates_y[1] =  0.7*rad;
  SourceCell[0].coordinates_x[2] = -0.5*rad;
  SourceCell[0].coordinates_y[2] =  0.0*rad;
  SourceCell[0].coordinates_x[3] =  0.0*rad;
  SourceCell[0].coordinates_y[3] = -0.5*rad;

  /* target cell test data

            0.0 (lon)
            0.6 (lat)
             / \
            /   \
  -0.6     /     \  0.6
   0.0     \     /  0.0
            \   /
             \ /
             0.0
            -0.6  
  */

  TargetCell.coordinates_x[0] =  0.6*rad;
  TargetCell.coordinates_y[0] =  0.0*rad;
  TargetCell.coordinates_x[1] =  0.0*rad;
  TargetCell.coordinates_y[1] =  0.6*rad;
  TargetCell.coordinates_x[2] = -0.6*rad;
  TargetCell.coordinates_y[2] =  0.0*rad;
  TargetCell.coordinates_x[3] =  0.0*rad;
  TargetCell.coordinates_y[3] = -0.6*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 6)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

  /* 2.b) same target cell but with rotated indexing */

#ifdef VERBOSE
  printf ("\n 2.b) Anticlockwise elements \n\n");
#endif

  TargetCell.coordinates_x[2] =  0.6*rad;
  TargetCell.coordinates_y[2] =  0.0*rad;
  TargetCell.coordinates_x[3] =  0.0*rad;
  TargetCell.coordinates_y[3] =  0.6*rad;
  TargetCell.coordinates_x[0] = -0.6*rad;
  TargetCell.coordinates_y[0] =  0.0*rad;
  TargetCell.coordinates_x[1] =  0.0*rad;
  TargetCell.coordinates_y[1] = -0.6*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 6)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 2.c) Anticlockwise elements \n\n");
#endif
  /* 2.c) set the target cell test data

            0.0 (lon)
            0.6 (lat)
             / \
            /   \
  -0.6     /     \   0.6
   0.0    /_______\  0.0

  */

  TriTargetCell.coordinates_x[0] =  0.6*rad;
  TriTargetCell.coordinates_y[0] =  0.0*rad;
  TriTargetCell.coordinates_x[1] =  0.0*rad;
  TriTargetCell.coordinates_y[1] =  0.6*rad;
  TriTargetCell.coordinates_x[2] = -0.6*rad;
  TriTargetCell.coordinates_y[2] =  0.0*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TriTargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TriTargetCell, &polygons );
  if (polygons.partial_cell[0].M != 5)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 2.d) Anticlockwise elements \n\n");
#endif
  /* 2.d) set the target cell test data

            0.5 (lon)
            0.6 (lat)
             / \
            /   \
   0.0     /     \   1.0
   0.1    /_______\  0.1

  */

  TriTargetCell.coordinates_x[0] =  1.0*rad;
  TriTargetCell.coordinates_y[0] =  0.1*rad;
  TriTargetCell.coordinates_x[1] =  0.6*rad;
  TriTargetCell.coordinates_y[1] =  0.6*rad;
  TriTargetCell.coordinates_x[2] =  0.0*rad;
  TriTargetCell.coordinates_y[2] =  0.1*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TriTargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TriTargetCell, &polygons );
  if (polygons.partial_cell[0].M != 3)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 2.e) Anticlockwise elements \n\n");
#endif
  /* 2.e) set the source cell test data

            0.0 (lon)
            0.6 (lat)
             / \
            /   \
  -0.5     /     \   0.5
   0.1    /_______\  0.1

  */

  TriSourceCell[0].coordinates_x[0] =  0.5*rad;
  TriSourceCell[0].coordinates_y[0] =  0.1*rad;
  TriSourceCell[0].coordinates_x[1] =  0.0*rad;
  TriSourceCell[0].coordinates_y[1] =  0.6*rad;
  TriSourceCell[0].coordinates_x[2] = -0.5*rad;
  TriSourceCell[0].coordinates_y[2] =  0.1*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, TriSourceCell, TriTargetCell, &polygons );
  polygon_clipping ( 1, TriSourceCell, TriTargetCell, &polygons );
  if (polygons.partial_cell[0].M != 4)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy ( &polygons );

#ifdef VERBOSE
  printf ("\n 3.) Two source cells overlapping one target cell\n\n");
#endif
  /* 3.) Two source cells overlapping one target cell

     target cell test data

            0.0 (lon)
            0.7 (lat)
             / \
            1   0 
  -0.5     /     \  0.5
   0.0     \     /  0.0
            2   3
             \ /
             0.0
            -0.7  

  */

  TargetCell.coordinates_x[0] =  0.5*rad;
  TargetCell.coordinates_y[0] =  0.0*rad;
  TargetCell.coordinates_x[1] =  0.0*rad;
  TargetCell.coordinates_y[1] =  0.7*rad;
  TargetCell.coordinates_x[2] = -0.5*rad;
  TargetCell.coordinates_y[2] =  0.0*rad;
  TargetCell.coordinates_x[3] =  0.0*rad;
  TargetCell.coordinates_y[3] = -0.7*rad;

  free (TriSourceCell[0].coordinates_x);
  free (TriSourceCell[0].coordinates_y);
  free (TriSourceCell);

  TriSourceCell = malloc ( 2 * sizeof(TriSourceCell[0]));

  for ( int n = 0; n < 2; n++ ) {
    TriSourceCell[n].num_corners = ncts;
    TriSourceCell[n].edge_type   = tri_type;
    TriSourceCell[n].coordinates_x = malloc ( ncts * sizeof(TriSourceCell[0].coordinates_x[0]) );
    TriSourceCell[n].coordinates_y = malloc ( ncts * sizeof(TriSourceCell[0].coordinates_y[0]) );
  }

  /* source cell test data

            0.0 (lon)
            0.5 (lat)
             / \
            1   0
  -0.6     /     \   0.6
   0.0    /___2___\  0.0
          _________
          \   0   /
           \     /
            1   2
             \ /
             0.0
            -0.5
  */

  TriSourceCell[0].coordinates_x[0] =  0.6*rad;
  TriSourceCell[0].coordinates_y[0] =  0.0*rad;
  TriSourceCell[0].coordinates_x[1] =  0.0*rad;
  TriSourceCell[0].coordinates_y[1] =  0.5*rad;
  TriSourceCell[0].coordinates_x[2] = -0.6*rad;
  TriSourceCell[0].coordinates_y[2] =  0.0*rad;

  TriSourceCell[1].coordinates_x[0] =  0.6*rad;
  TriSourceCell[1].coordinates_y[0] =  0.0*rad;
  TriSourceCell[1].coordinates_x[1] = -0.6*rad;
  TriSourceCell[1].coordinates_y[1] =  0.0*rad;
  TriSourceCell[1].coordinates_x[2] =  0.0*rad;
  TriSourceCell[1].coordinates_y[2] = -0.5*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 2, TriSourceCell, TargetCell, &polygons );
  polygon_clipping ( 2, TriSourceCell, TargetCell, &polygons );
  polygon_destroy  ( &polygons );

  /* 4.) Simple cases: identity, inside, outside, degenerated

     target cell test data

            0.0 (lon)
            0.5 (lat)
             / \
            1   0 
  -0.6     /     \  0.6
   0.0     \     /  0.0
            2   3
             \ /
             0.0
            -0.5

  */

  TargetCell.coordinates_x[0] =  0.0*rad;
  TargetCell.coordinates_y[0] =  0.5*rad;
  TargetCell.coordinates_x[1] = -0.6*rad;
  TargetCell.coordinates_y[1] =  0.0*rad;
  TargetCell.coordinates_x[2] =  0.0*rad;
  TargetCell.coordinates_y[2] = -0.5*rad;
  TargetCell.coordinates_x[3] =  0.6*rad;
  TargetCell.coordinates_y[3] =  0.0*rad;

#ifdef VERBOSE
  printf ("\n 4.a) Identical source and target cell\n\n");
#endif
  polygon_create   ( &polygons );
  polygons_init    ( 2, TriSourceCell, TargetCell, &polygons );
  polygon_clipping ( 2, TriSourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 3)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  if (polygons.partial_cell[1].M != 3)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

  for ( i = 0; i < 4; i++ ) {
    SourceCell[0].coordinates_x[i] = TargetCell.coordinates_x[i];
    SourceCell[0].coordinates_y[i] = TargetCell.coordinates_y[i];
  }

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 4)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 4.b) Source inside target cell\n\n");
#endif
  SourceCell[0].coordinates_x[0] =  0.0*rad;
  SourceCell[0].coordinates_y[0] =  0.4*rad;
  SourceCell[0].coordinates_x[1] = -0.5*rad;
  SourceCell[0].coordinates_y[1] =  0.0*rad;
  SourceCell[0].coordinates_x[2] =  0.0*rad;
  SourceCell[0].coordinates_y[2] = -0.4*rad;
  SourceCell[0].coordinates_x[3] =  0.5*rad;
  SourceCell[0].coordinates_y[3] =  0.0*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 4)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 4.c) Target inside source cell\n\n");
#endif
  SourceCell[0].coordinates_x[0] =  0.0*rad;
  SourceCell[0].coordinates_y[0] =  0.6*rad;
  SourceCell[0].coordinates_x[1] = -0.7*rad;
  SourceCell[0].coordinates_y[1] =  0.0*rad;
  SourceCell[0].coordinates_x[2] =  0.0*rad;
  SourceCell[0].coordinates_y[2] = -0.6*rad;
  SourceCell[0].coordinates_x[3] =  0.7*rad;
  SourceCell[0].coordinates_y[3] =  0.0*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 4)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 4.d) Degenerated polygon \n\n");
#endif
  SourceCell[0].coordinates_x[0] =  0.0*rad;
  SourceCell[0].coordinates_y[0] =  0.5*rad;
  SourceCell[0].coordinates_x[1] =  0.6*rad;
  SourceCell[0].coordinates_y[1] =  0.0*rad;
  SourceCell[0].coordinates_x[2] =  1.0*rad;
  SourceCell[0].coordinates_y[2] =  0.0*rad;
  SourceCell[0].coordinates_x[3] =  0.5*rad;
  SourceCell[0].coordinates_y[3] =  0.5*rad;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 0)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

  /* 5.) Special case from ICON_toy */

#ifdef VERBOSE
  printf ("\n 5.) Special case from ICON_toy \n\n");
#endif
  /* 5.) source cell test data

     +------+
     |      |
     |      |
     |      |
     +------+
  */

  SourceCell[0].coordinates_x[0] =  90.0*rad;
  SourceCell[0].coordinates_y[0] = -22.5*rad;
  SourceCell[0].coordinates_x[1] = 112.5*rad;
  SourceCell[0].coordinates_y[1] = -22.5*rad;
  SourceCell[0].coordinates_x[2] = 112.5*rad;
  SourceCell[0].coordinates_y[2] =   0.0*rad;
  SourceCell[0].coordinates_x[3] =  90.0*rad;
  SourceCell[0].coordinates_y[3] =   0.0*rad;

  /* target cell test data

     /|
    / |
   /  |
  /   |
  \   |
   \  |
    \ |
     \|
  */

  TargetCell.coordinates_x[0] = 108.0000*rad;
  TargetCell.coordinates_y[0] =  -7.2167*rad;
  TargetCell.coordinates_x[1] =  88.4979*rad;
  TargetCell.coordinates_y[1] = -19.2921*rad;
  TargetCell.coordinates_x[2] = 108.0000*rad;
  TargetCell.coordinates_y[2] = -26.5650*rad;
  TargetCell.num_corners = 3;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 5)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

  /* 6.) Special case abstracted from ICON_toy */

#ifdef VERBOSE
  printf ("\n 6.) Special case from ICON_toy \n\n");
#endif
  /* 6.) source cell test data

     +------+  0.5
     |      |
     |      |
     |      |
     +------+ -0.5
   -0.5    0.5
  */

  SourceCell[0].coordinates_x[0] = -0.5*rad;
  SourceCell[0].coordinates_y[0] = -0.5*rad;
  SourceCell[0].coordinates_x[1] =  0.5*rad;
  SourceCell[0].coordinates_y[1] = -0.5*rad;
  SourceCell[0].coordinates_x[2] =  0.5*rad;
  SourceCell[0].coordinates_y[2] =  0.5*rad;
  SourceCell[0].coordinates_x[3] = -0.5*rad;
  SourceCell[0].coordinates_y[3] =  0.5*rad;

  /* target cell test data

    -0.75   0.0
        ______  0.0
        \    |
         \   |
          \  |
           \ |
            \| -0.75
  */

  TargetCell.coordinates_x[0] =  0.0 *rad;
  TargetCell.coordinates_y[0] =  0.0 *rad;
  TargetCell.coordinates_x[1] = -0.75*rad;
  TargetCell.coordinates_y[1] =  0.0 *rad;
  TargetCell.coordinates_x[2] =  0.0 *rad;
  TargetCell.coordinates_y[2] = -0.75*rad;
  TargetCell.num_corners = 3;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 5)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

  /* 7.) Special case in which no corner on any square is within the other */

#ifdef VERBOSE
  printf ("\n 7.) Special case in which no corner on any square is within the other \n\n");
#endif
  /* 7.) source cell test data

     +------+  0.5
     |      |
     |      |
     |      |
     +------+ -0.5
   -0.5    0.5
  */

  SourceCell[0].coordinates_x[0] = -0.5*rad;
  SourceCell[0].coordinates_y[0] = -0.5*rad;
  SourceCell[0].coordinates_x[1] =  0.5*rad;
  SourceCell[0].coordinates_y[1] = -0.5*rad;
  SourceCell[0].coordinates_x[2] =  0.5*rad;
  SourceCell[0].coordinates_y[2] =  0.5*rad;
  SourceCell[0].coordinates_x[3] = -0.5*rad;
  SourceCell[0].coordinates_y[3] =  0.5*rad;

  /* target cell test data

   -0.7  0.0  0.7
          /\     0.7
         /  \
        /    \
       /      \  0.0
       \      /
        \    /
         \  /
          \/    -0.7
  */

  TargetCell.coordinates_x[0] =  0.0*rad;
  TargetCell.coordinates_y[0] = -0.7*rad;
  TargetCell.coordinates_x[1] =  0.7*rad;
  TargetCell.coordinates_y[1] =  0.0*rad;
  TargetCell.coordinates_x[2] =  0.0*rad;
  TargetCell.coordinates_y[2] =  0.7*rad;
  TargetCell.coordinates_x[3] = -0.7*rad;
  TargetCell.coordinates_y[3] =  0.0*rad;
  TargetCell.num_corners = 4;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 8)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 8.) Test non intersecting cells \n\n");
#endif
  /* 7.) source cell test data

     +------+ 1
     |      |
     |      |
     |      |
     +------+ 0
     0      1
  */

  SourceCell[0].coordinates_x[0] =  0.0*rad;
  SourceCell[0].coordinates_y[0] =  0.0*rad;
  SourceCell[0].coordinates_x[1] =  1.0*rad;
  SourceCell[0].coordinates_y[1] =  0.0*rad;
  SourceCell[0].coordinates_x[2] =  1.0*rad;
  SourceCell[0].coordinates_y[2] =  1.0*rad;
  SourceCell[0].coordinates_x[3] =  0.0*rad;
  SourceCell[0].coordinates_y[3] =  1.0*rad;
  SourceCell[0].num_corners = 4;

  /* target cell test data

     +------+ 1
     |      |
     |      |
     |      |
     +------+ 0
     2      3
  */

  TargetCell.coordinates_x[0] =  2.0*rad;
  TargetCell.coordinates_y[0] =  0.0*rad;
  TargetCell.coordinates_x[1] =  3.0*rad;
  TargetCell.coordinates_y[1] =  0.0*rad;
  TargetCell.coordinates_x[2] =  3.0*rad;
  TargetCell.coordinates_y[2] =  1.0*rad;
  TargetCell.coordinates_x[3] =  2.0*rad;
  TargetCell.coordinates_y[3] =  1.0*rad;
  TargetCell.num_corners = 4;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 0)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 9.) triangle-square intersection \n\n");
#endif
  /* 9.) source cell test data

    -1.5     1.5
      --------  0.5
      \      /
       \    /
        \  /
         \/    -0.5
  */

  SourceCell[0].coordinates_x[0] =  1.5*rad;
  SourceCell[0].coordinates_y[0] =  0.5*rad;
  SourceCell[0].coordinates_x[1] = -1.5*rad;
  SourceCell[0].coordinates_y[1] =  0.5*rad;
  SourceCell[0].coordinates_x[2] =  0.0*rad;
  SourceCell[0].coordinates_y[2] = -0.5*rad;
  SourceCell[0].num_corners = 3;

  /* target cell test data

     +------+  1
     |      |
     |      |
     |      |
     +------+ -1
    -1      1
  */

  TargetCell.coordinates_x[0] = -1.0*rad;
  TargetCell.coordinates_y[0] = -1.0*rad;
  TargetCell.coordinates_x[1] =  1.0*rad;
  TargetCell.coordinates_y[1] = -1.0*rad;
  TargetCell.coordinates_x[2] =  1.0*rad;
  TargetCell.coordinates_y[2] =  1.0*rad;
  TargetCell.coordinates_x[3] = -1.0*rad;
  TargetCell.coordinates_y[3] =  1.0*rad;
  TargetCell.num_corners = 4;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 5)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 10.1) touching edges of two triangles \n\n");
#endif
  /* 10.1) source cell test data

       /\     1
      /  \
     /    \
    /      \
    --------  0
    0      2
  */

  SourceCell[0].coordinates_x[0] =  0.0*rad;
  SourceCell[0].coordinates_y[0] =  0.0*rad;
  SourceCell[0].coordinates_x[1] =  2.0*rad;
  SourceCell[0].coordinates_y[1] =  0.0*rad;
  SourceCell[0].coordinates_x[2] =  1.0*rad;
  SourceCell[0].coordinates_y[2] =  1.0*rad;
  SourceCell[0].num_corners = 3;

  /* target cell test data

      --------  0.0
      \      /
       \    /
        \  /
         \/    -0.5
     0  0.5  1
  */

  TargetCell.coordinates_x[0] =  0.0*rad;
  TargetCell.coordinates_y[0] =  0.0*rad;
  TargetCell.coordinates_x[1] =  1.0*rad;
  TargetCell.coordinates_y[1] =  0.0*rad;
  TargetCell.coordinates_x[2] =  0.5*rad;
  TargetCell.coordinates_y[2] = -0.5*rad;
  TargetCell.num_corners = 3;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 0)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

#ifdef VERBOSE
  printf ("\n 10.2) touching edges \n\n");
#endif

  SourceCell[0].coordinates_x[0] =  160.0*rad;
  SourceCell[0].coordinates_y[0] =   65.0*rad;
  SourceCell[0].coordinates_x[1] =  180.0*rad;
  SourceCell[0].coordinates_y[1] =   65.0*rad;
  SourceCell[0].coordinates_x[2] =  180.0*rad;
  SourceCell[0].coordinates_y[2] =   90.0*rad;
  SourceCell[0].num_corners = 3;

  TargetCell.coordinates_x[0] =  180.0*rad;
  TargetCell.coordinates_y[0] =   70.0*rad;
  TargetCell.coordinates_x[1] =  200.0*rad;
  TargetCell.coordinates_y[1] =   70.0*rad;
  TargetCell.coordinates_x[2] =    0.0*rad;
  TargetCell.coordinates_y[2] =   90.0*rad;
  TargetCell.num_corners = 3;

  polygon_create   ( &polygons );
  polygons_init    ( 1, SourceCell, TargetCell, &polygons );
  polygon_clipping ( 1, SourceCell, TargetCell, &polygons );
  if (polygons.partial_cell[0].M != 0)
    PUT_ERR("ERROR: wrong number intersection polygon corners\n");
  polygon_destroy  ( &polygons );

  /* Free memory allocated in main */

  for ( i = 0; i < 2; i++ ) {
    free(TriSourceCell[i].coordinates_x);
    free(TriSourceCell[i].coordinates_y);
  }

  free (TriSourceCell);

  free (SourceCell[0].coordinates_x);
  free (SourceCell[0].coordinates_y);
  free (SourceCell);

  free (TargetCell.coordinates_x);
  free (TargetCell.coordinates_y);

  free (TriTargetCell.coordinates_x);
  free (TriTargetCell.coordinates_y);

  return TEST_EXIT_CODE;
}
