//#define VERBOSE

/**
 * @file test_partial_weights.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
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
#include "utils.h"
#include "area.h"
#include "tests.h"

int main (void) {

  /* For the test at the Equator we cannot get better than 1.0e-11, while
     for the Pole test we are somewhat better.

    tolerance test for the deviation from 1 of  the sum of weights: 1.0e-11

  */

  double area[100];
  double tgt_area, ref_area;
  double weight[100];
  double weight_sum;

  double const epsilon = 1.0e-10; // relative precision 

  struct grid_cell *SourceCell;
  struct grid_cell  TargetCell;

  unsigned nSourceCells = 4;

  unsigned ncs  = 4;
  unsigned nct  = 4;

  unsigned n;

  enum edge_type quad_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

  SourceCell = malloc ( nSourceCells  * sizeof(*SourceCell) );

  for ( n = 0; n <  nSourceCells; n++ ) {
    SourceCell[n].num_corners   = ncs;
    SourceCell[n].edge_type     = quad_type;
    SourceCell[n].coordinates_x = malloc ( ncs * sizeof(SourceCell[n].coordinates_x[0]) );
    SourceCell[n].coordinates_y = malloc ( ncs * sizeof(SourceCell[n].coordinates_y[0]) );
  }

  TargetCell.num_corners   = nct;
  TargetCell.edge_type     = quad_type;

  TargetCell.coordinates_x = malloc ( nct * sizeof(*TargetCell.coordinates_x) );
  TargetCell.coordinates_y = malloc ( nct * sizeof(*TargetCell.coordinates_y) );

#ifdef VERBOSE
  printf (" ---------- test 1.) ----------- \n");
#endif

  /* 1.) 4 source elements overlapping a target cell

    Target Cell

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

  TargetCell.coordinates_x[0] =  0.5*rad;
  TargetCell.coordinates_y[0] =  0.0*rad;
  TargetCell.coordinates_x[1] =  0.0*rad;
  TargetCell.coordinates_y[1] =  0.7*rad;
  TargetCell.coordinates_x[2] = -0.5*rad;
  TargetCell.coordinates_y[2] =  0.0*rad;
  TargetCell.coordinates_x[3] =  0.0*rad;
  TargetCell.coordinates_y[3] = -0.5*rad;

  /* source cell test data

         0.0          1.0 (lon)
         1.8          1.8 (lat)
   ------------------
           |        |
       1   |    0   |
           |        |
           |        |  1.0
   ------------------  0.6 
         0.0        |
         0.6        |
                    |
       2   |    3   |
           |        |
   ------------------  1.0
                      -0.6
  */

  SourceCell[0].coordinates_x[0] =  1.0*rad;
  SourceCell[0].coordinates_y[0] =  1.8*rad;
  SourceCell[0].coordinates_x[1] =  0.0*rad;
  SourceCell[0].coordinates_y[1] =  1.8*rad;
  SourceCell[0].coordinates_x[2] =  0.0*rad;
  SourceCell[0].coordinates_y[2] =  0.6*rad;
  SourceCell[0].coordinates_x[3] =  1.0*rad;
  SourceCell[0].coordinates_y[3] =  0.6*rad;

  SourceCell[1].coordinates_x[0] =  SourceCell[0].coordinates_x[1];
  SourceCell[1].coordinates_y[0] =  SourceCell[0].coordinates_y[1];
  SourceCell[1].coordinates_x[1] = -1.0*rad;
  SourceCell[1].coordinates_y[1] =  1.8*rad;
  SourceCell[1].coordinates_x[2] = -1.0*rad;
  SourceCell[1].coordinates_y[2] =  0.6*rad;
  SourceCell[1].coordinates_x[3] =  SourceCell[0].coordinates_x[2];
  SourceCell[1].coordinates_y[3] =  SourceCell[0].coordinates_y[2];

  SourceCell[2].coordinates_x[0] =  SourceCell[0].coordinates_x[2];
  SourceCell[2].coordinates_y[0] =  SourceCell[0].coordinates_y[2];
  SourceCell[2].coordinates_x[1] = -1.0*rad;
  SourceCell[2].coordinates_y[1] =  0.6*rad;
  SourceCell[2].coordinates_x[2] = -1.0*rad;
  SourceCell[2].coordinates_y[2] = -0.6*rad;
  SourceCell[2].coordinates_x[3] =  0.0*rad;
  SourceCell[2].coordinates_y[3] = -0.6*rad; 

  SourceCell[3].coordinates_x[0] =  SourceCell[0].coordinates_x[3];
  SourceCell[3].coordinates_y[0] =  SourceCell[0].coordinates_y[3];
  SourceCell[3].coordinates_x[1] =  SourceCell[0].coordinates_x[2];
  SourceCell[3].coordinates_y[1] =  SourceCell[0].coordinates_y[2];
  SourceCell[3].coordinates_x[2] =  0.0*rad;
  SourceCell[3].coordinates_y[2] = -0.6*rad;
  SourceCell[3].coordinates_x[3] =  1.0*rad;
  SourceCell[3].coordinates_y[3] = -0.6*rad; 

  compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

  tgt_area = huiliers_area(TargetCell);
  for (n = 0; n < nSourceCells; ++n)
    weight[n] = area[n] / tgt_area;

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 1.) weight %lf\n", weight_sum );
    PUT_ERR("test 1.) weight deviates from expected value of 1.0!\n");
  }

  correct_weights ( nSourceCells, weight );

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 1.) weight %lf\n", weight_sum );
    PUT_ERR("test 1.) weight deviates from expected value of 1.0!\n");
  }

#ifdef VERBOSE
  printf (" ---------- test 2.) ----------- \n");
#endif

  /* 2.) Next test is over the pole

     Target cell located over the pole o with
     vertices x and source cells 0 to 3 arranged as


 135.0         90.0       45.0 (lon)
               89.0       88.5 (lat)
         ------------------
        |        |        |
        |        |        |
        |       1x        |
        |        |    0   |  
-180.0   ---x----o----x----  0.0        pole @ -180.0; 90.0
        |   2    |        |
        |        |        |
        |       3x        |
        |        |        |
        |        |        |
-135.0   ------------------ -45.0
               -90.0         -0.6

  */

  TargetCell.coordinates_x[0] =    0.0*rad;
  TargetCell.coordinates_y[0] =   89.5*rad;
  TargetCell.coordinates_x[1] =   90.0*rad;
  TargetCell.coordinates_y[1] =   89.5*rad;
  TargetCell.coordinates_x[2] = -180.0*rad;
  TargetCell.coordinates_y[2] =   89.5*rad;
  TargetCell.coordinates_x[3] =  -90.0*rad;
  TargetCell.coordinates_y[3] =   89.5*rad;

  SourceCell[0].coordinates_x[0] =   45.0*rad;
  SourceCell[0].coordinates_y[0] =   88.5*rad;
  SourceCell[0].coordinates_x[1] =   90.0*rad;
  SourceCell[0].coordinates_y[1] =   89.0*rad;
  SourceCell[0].coordinates_x[2] = -180.0*rad;
  SourceCell[0].coordinates_y[2] =   90.0*rad;
  SourceCell[0].coordinates_x[3] =    0.0*rad;
  SourceCell[0].coordinates_y[3] =   89.0*rad;

  SourceCell[1].coordinates_x[0] =  SourceCell[0].coordinates_x[1];
  SourceCell[1].coordinates_y[0] =  SourceCell[0].coordinates_y[1];
  SourceCell[1].coordinates_x[1] =  135.0*rad;
  SourceCell[1].coordinates_y[1] =   88.5*rad;
  SourceCell[1].coordinates_x[2] = -180.0*rad;
  SourceCell[1].coordinates_y[2] =   89.0*rad;
  SourceCell[1].coordinates_x[3] =  SourceCell[0].coordinates_x[2];
  SourceCell[1].coordinates_y[3] =  SourceCell[0].coordinates_y[2];

  SourceCell[2].coordinates_x[0] =  SourceCell[0].coordinates_x[2];
  SourceCell[2].coordinates_y[0] =  SourceCell[0].coordinates_y[2];
  SourceCell[2].coordinates_x[1] = -180.0*rad;
  SourceCell[2].coordinates_y[1] =   89.0*rad;
  SourceCell[2].coordinates_x[2] = -135.0*rad;
  SourceCell[2].coordinates_y[2] =   88.5*rad;
  SourceCell[2].coordinates_x[3] =  -90.0*rad;
  SourceCell[2].coordinates_y[3] =   89.0*rad; 

  SourceCell[3].coordinates_x[0] =  SourceCell[0].coordinates_x[3];
  SourceCell[3].coordinates_y[0] =  SourceCell[0].coordinates_y[3];
  SourceCell[3].coordinates_x[1] =  SourceCell[0].coordinates_x[2];
  SourceCell[3].coordinates_y[1] =  SourceCell[0].coordinates_y[2];
  SourceCell[3].coordinates_x[2] =  -90.0*rad;
  SourceCell[3].coordinates_y[2] =   89.0*rad;
  SourceCell[3].coordinates_x[3] =  -45.0*rad;
  SourceCell[3].coordinates_y[3] =   88.5*rad; 

  compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

  tgt_area = huiliers_area(TargetCell);
  for (n = 0; n < nSourceCells; ++n)
    weight[n] = area[n] / tgt_area;

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 2.) weight %lf\n", weight_sum );
    PUT_ERR("test 2.) weight deviates from expected value of 1.0!\n");
  }

  correct_weights ( nSourceCells, weight );

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 2.) weight %lf\n", weight_sum );
    PUT_ERR("test 2.) weight deviates from expected value of 1.0!\n");
  }
  /* Free memory allocated in main */

  for ( n = 0; n < nSourceCells; n++ ) {
    free(SourceCell[n].coordinates_x);
    free(SourceCell[n].coordinates_y);
  }
  free (SourceCell);

#ifdef VERBOSE
  printf (" ---------- test 3.) ----------- \n");
#endif

  nSourceCells = 1;

  SourceCell = malloc ( nSourceCells  * sizeof(*SourceCell) );

  for ( n = 0; n < nSourceCells; n++ ) {
    SourceCell[n].num_corners   = ncs;
    SourceCell[n].edge_type     = quad_type;
    SourceCell[n].coordinates_x = malloc ( ncs * sizeof(SourceCell[n].coordinates_x[0]) );
    SourceCell[n].coordinates_y = malloc ( ncs * sizeof(SourceCell[n].coordinates_y[0]) );
  }

  TargetCell.coordinates_x[0] =  -180.0*rad;
  TargetCell.coordinates_y[0] =   -90.0*rad;
  TargetCell.coordinates_x[1] =  -150.0*rad;
  TargetCell.coordinates_y[1] =   -90.0*rad;
  TargetCell.coordinates_x[2] =  -150.0*rad;
  TargetCell.coordinates_y[2] =   -60.0*rad;
  TargetCell.coordinates_x[3] =  -180.0*rad;
  TargetCell.coordinates_y[3] =   -60.0*rad;

  SourceCell[0].coordinates_x[0] = -180.0*rad;
  SourceCell[0].coordinates_y[0] =  -90.0*rad;
  SourceCell[0].coordinates_x[1] = -150.0*rad;
  SourceCell[0].coordinates_y[1] =  -90.0*rad;
  SourceCell[0].coordinates_x[2] = -150.0*rad;
  SourceCell[0].coordinates_y[2] =  -60.0*rad;
  SourceCell[0].coordinates_x[3] = -180.0*rad;
  SourceCell[0].coordinates_y[3] =  -60.0*rad;

  compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

  tgt_area = huiliers_area(TargetCell);
  for (n = 0; n < nSourceCells; ++n)
    weight[n] = area[n] / tgt_area;

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 3.) weight %lf\n", weight_sum );
    PUT_ERR("test 3.) weight deviates from expected value of 1.0!\n");
  }

  correct_weights ( nSourceCells, weight );

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 3.) weight %lf\n", weight_sum );
    PUT_ERR("test 3.) weight deviates from expected value of 1.0!\n");
  }

#ifdef VERBOSE
  printf (" ---------- test 4.) ----------- \n");
#endif

  TargetCell.coordinates_x[0] =  -180.0*rad;
  TargetCell.coordinates_y[0] =    60.0*rad;
  TargetCell.coordinates_x[1] =  -150.0*rad;
  TargetCell.coordinates_y[1] =    60.0*rad;
  TargetCell.coordinates_x[2] =  -150.0*rad;
  TargetCell.coordinates_y[2] =    90.0*rad;
  TargetCell.coordinates_x[3] =  -180.0*rad;
  TargetCell.coordinates_y[3] =    90.0*rad;

  SourceCell[0].coordinates_x[0] = -180.0*rad;
  SourceCell[0].coordinates_y[0] =   60.0*rad;
  SourceCell[0].coordinates_x[1] = -150.0*rad;
  SourceCell[0].coordinates_y[1] =   60.0*rad;
  SourceCell[0].coordinates_x[2] = -150.0*rad;
  SourceCell[0].coordinates_y[2] =   90.0*rad;
  SourceCell[0].coordinates_x[3] = -180.0*rad;
  SourceCell[0].coordinates_y[3] =   90.0*rad;

  compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

  tgt_area = huiliers_area(TargetCell);
  for (n = 0; n < nSourceCells; ++n)
    weight[n] = area[n] / tgt_area;

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 4.) weight %lf\n", weight_sum );
    PUT_ERR("test 4.) weight deviates from expected value of 1.0!\n");
  }

  correct_weights ( nSourceCells, weight );

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 4.) weight %lf\n", weight_sum );
    PUT_ERR("test 4.) weight deviates from expected value of 1.0!\n");
  }

  for ( n = 0; n < nSourceCells; n++ ) {
    free(SourceCell[n].coordinates_x);
    free(SourceCell[n].coordinates_y);
  }

  free (SourceCell);

#ifdef VERBOSE
  printf (" ---------- test 5.) ----------- \n");
#endif

  nSourceCells = 3;

  SourceCell = malloc ( nSourceCells  * sizeof(*SourceCell) );

  for ( n = 0; n < nSourceCells; n++ ) {
    SourceCell[n].num_corners   = ncs;
    SourceCell[n].edge_type     = quad_type;
    SourceCell[n].coordinates_x = malloc ( ncs * sizeof(SourceCell[n].coordinates_x[0]) );
    SourceCell[n].coordinates_y = malloc ( ncs * sizeof(SourceCell[n].coordinates_y[0]) );
  }

  TargetCell.coordinates_x[0] =    25.0*rad;
  TargetCell.coordinates_y[0] =    75.0*rad;
  TargetCell.coordinates_x[1] =    30.0*rad;
  TargetCell.coordinates_y[1] =    75.0*rad;
  TargetCell.coordinates_x[2] =    30.0*rad;
  TargetCell.coordinates_y[2] =    80.0*rad;
  TargetCell.coordinates_x[3] =    25.0*rad;
  TargetCell.coordinates_y[3] =    80.0*rad;

  SourceCell[0].coordinates_x[0] =   30.0*rad;
  SourceCell[0].coordinates_y[0] =   75.0*rad;
  SourceCell[0].coordinates_x[1] =   35.0*rad;
  SourceCell[0].coordinates_y[1] =   75.0*rad;
  SourceCell[0].coordinates_x[2] =   35.0*rad;
  SourceCell[0].coordinates_y[2] =   80.0*rad;
  SourceCell[0].coordinates_x[3] =   30.0*rad;
  SourceCell[0].coordinates_y[3] =   80.0*rad;

  SourceCell[1].coordinates_x[0] =   25.0*rad;
  SourceCell[1].coordinates_y[0] =   75.0*rad;
  SourceCell[1].coordinates_x[1] =   30.0*rad;
  SourceCell[1].coordinates_y[1] =   75.0*rad;
  SourceCell[1].coordinates_x[2] =   30.0*rad;
  SourceCell[1].coordinates_y[2] =   80.0*rad;
  SourceCell[1].coordinates_x[3] =   25.0*rad;
  SourceCell[1].coordinates_y[3] =   80.0*rad;

  SourceCell[2].coordinates_x[0] =   20.0*rad;
  SourceCell[2].coordinates_y[0] =   75.0*rad;
  SourceCell[2].coordinates_x[1] =   25.0*rad;
  SourceCell[2].coordinates_y[1] =   75.0*rad;
  SourceCell[2].coordinates_x[2] =   25.0*rad;
  SourceCell[2].coordinates_y[2] =   80.0*rad;
  SourceCell[2].coordinates_x[3] =   20.0*rad;
  SourceCell[2].coordinates_y[3] =   80.0*rad;

  compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

  tgt_area = huiliers_area(TargetCell);
  for (n = 0; n < nSourceCells; ++n)
    weight[n] = area[n] / tgt_area;

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 5.) weight %lf\n", weight_sum );
    PUT_ERR("test 5.) weight deviates from expected value of 1.0!\n");
  }

  correct_weights ( nSourceCells, weight );

  weight_sum = 0.0;
  for ( n = 0; n < nSourceCells; ++n ) weight_sum += weight[n];

  if ( fabs(weight_sum-1.0) > epsilon ) {
    printf ("test 5.) weight %lf\n", weight_sum );
    PUT_ERR("test 5.) weight deviates from expected value of 1.0!\n");
  }

  for ( n = 0; n < nSourceCells; n++ ) {
    free(SourceCell[n].coordinates_x);
    free(SourceCell[n].coordinates_y);
  }

  free (SourceCell);

#ifdef VERBOSE
  printf (" ---------- test 6.) ----------- \n");
#endif

  nSourceCells = 1;

  SourceCell = malloc ( nSourceCells  * sizeof(*SourceCell) );

  for ( n = 0; n < nSourceCells; n++ ) {
    SourceCell[n].num_corners   = 3;
    SourceCell[n].edge_type     = quad_type;
    SourceCell[n].coordinates_x = malloc ( ncs * sizeof(SourceCell[n].coordinates_x[0]) );
    SourceCell[n].coordinates_y = malloc ( ncs * sizeof(SourceCell[n].coordinates_y[0]) );
  }

  TargetCell.coordinates_x[0] = 0.098707396293595859;
  TargetCell.coordinates_y[0] = 0.33303337284067219;
  TargetCell.coordinates_x[1] = 0.11782629535552268;
  TargetCell.coordinates_y[1] = 0.34548477527681493;
  TargetCell.coordinates_x[2] = 0.098174496441371703;
  TargetCell.coordinates_y[2] = 0.35333560925858365;
  TargetCell.num_corners      = 3;

  SourceCell[0].coordinates_x[0] = 0.073631077818510776;
  SourceCell[0].coordinates_y[0] = 0.34361169648638362;
  SourceCell[0].coordinates_x[1] = 0.098174770424681035;
  SourceCell[0].coordinates_y[1] = 0.34361169648638362;
  SourceCell[0].coordinates_x[2] = 0.098174770424681035;
  SourceCell[0].coordinates_y[2] = 0.36815538909255391;
  SourceCell[0].coordinates_x[3] = 0.073631077818510776;
  SourceCell[0].coordinates_y[3] = 0.36815538909255391;

  compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

  tgt_area = huiliers_area(TargetCell);
  for (n = 0; n < nSourceCells; ++n)
    weight[n] = area[n] / tgt_area;

  if ( weight[0] < 0 ) {
    printf ("test 6.) weight is smaller than zero (%.2e)\n", weight[0] );
    PUT_ERR("test 6.) weight deviates from expected value > 0.0!\n");
  }

  for ( n = 0; n < nSourceCells; n++ ) {
    free(SourceCell[n].coordinates_x);
    free(SourceCell[n].coordinates_y);
  }

  free (SourceCell);

#ifdef VERBOSE
  printf (" ---------- test 7.) ----------- \n");
#endif
  {
    enum edge_type edge_types[4] = {LAT_CIRCLE, LON_CIRCLE,
                                    LAT_CIRCLE, LON_CIRCLE};
    nSourceCells = 4;

    SourceCell = malloc ( nSourceCells  * sizeof(*SourceCell) );

    // TargetCell.edge_type = quad_type;
    TargetCell.edge_type = edge_types;

    for ( n = 0; n < nSourceCells; n++ ) {
      SourceCell[n].num_corners   = 4;
      // SourceCell[n].edge_type     = quad_type;
      SourceCell[n].edge_type     = edge_types;
      SourceCell[n].coordinates_x = malloc ( ncs * sizeof(SourceCell[n].coordinates_x[0]) );
      SourceCell[n].coordinates_y = malloc ( ncs * sizeof(SourceCell[n].coordinates_y[0]) );
    }

    TargetCell.coordinates_x[0] = -0.5*rad;
    TargetCell.coordinates_y[0] = -0.5*rad;
    TargetCell.coordinates_x[1] =  0.5*rad;
    TargetCell.coordinates_y[1] = -0.5*rad;
    TargetCell.coordinates_x[2] =  0.5*rad;
    TargetCell.coordinates_y[2] =  0.5*rad;
    TargetCell.coordinates_x[3] = -0.5*rad;
    TargetCell.coordinates_y[3] =  0.5*rad;
    TargetCell.num_corners      = 4;

    SourceCell[0].coordinates_x[0] = -1*rad;
    SourceCell[0].coordinates_y[0] = -1*rad;
    SourceCell[0].coordinates_x[1] =  0*rad;
    SourceCell[0].coordinates_y[1] = -1*rad;
    SourceCell[0].coordinates_x[2] =  0*rad;
    SourceCell[0].coordinates_y[2] =  0*rad;
    SourceCell[0].coordinates_x[3] = -1*rad;
    SourceCell[0].coordinates_y[3] =  0*rad;
    SourceCell[1].coordinates_x[0] =  0*rad;
    SourceCell[1].coordinates_y[0] = -1*rad;
    SourceCell[1].coordinates_x[1] =  1*rad;
    SourceCell[1].coordinates_y[1] = -1*rad;
    SourceCell[1].coordinates_x[2] =  1*rad;
    SourceCell[1].coordinates_y[2] =  0*rad;
    SourceCell[1].coordinates_x[3] =  0*rad;
    SourceCell[1].coordinates_y[3] =  0*rad;
    SourceCell[2].coordinates_x[0] = -1*rad;
    SourceCell[2].coordinates_y[0] =  0*rad;
    SourceCell[2].coordinates_x[1] =  0*rad;
    SourceCell[2].coordinates_y[1] =  0*rad;
    SourceCell[2].coordinates_x[2] =  0*rad;
    SourceCell[2].coordinates_y[2] =  1*rad;
    SourceCell[2].coordinates_x[3] = -1*rad;
    SourceCell[2].coordinates_y[3] =  1*rad;
    SourceCell[3].coordinates_x[0] =  0*rad;
    SourceCell[3].coordinates_y[0] =  0*rad;
    SourceCell[3].coordinates_x[1] =  1*rad;
    SourceCell[3].coordinates_y[1] =  0*rad;
    SourceCell[3].coordinates_x[2] =  1*rad;
    SourceCell[3].coordinates_y[2] =  1*rad;
    SourceCell[3].coordinates_x[3] =  0*rad;
    SourceCell[3].coordinates_y[3] =  1*rad;

    compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

    tgt_area = pole_area(TargetCell);
    for (n = 0; n < nSourceCells; ++n)
      tgt_area -= area[n];

    if ( fabs(tgt_area) > area_tol ) {
      PUT_ERR("test 7.) error in partial area computation\n");
    }

    for ( n = 0; n < nSourceCells; n++ ) {
      free(SourceCell[n].coordinates_x);
      free(SourceCell[n].coordinates_y);
    }

    free (SourceCell);

    TargetCell.edge_type = quad_type;
  }

#ifdef VERBOSE
  printf (" ---------- test 8.) ----------- \n");
#endif
  {
    enum edge_type edge_types[4] = {LAT_CIRCLE, LON_CIRCLE,
                                    LAT_CIRCLE, LON_CIRCLE};
    nSourceCells = 1;

    SourceCell = malloc ( nSourceCells  * sizeof(*SourceCell) );

    TargetCell.edge_type = quad_type;

    for ( n = 0; n < nSourceCells; n++ ) {
      SourceCell[n].num_corners   = 4;
      SourceCell[n].edge_type     = edge_types;
      SourceCell[n].coordinates_x = malloc ( ncs * sizeof(SourceCell[n].coordinates_x[0]) );
      SourceCell[n].coordinates_y = malloc ( ncs * sizeof(SourceCell[n].coordinates_y[0]) );
    }

    TargetCell.coordinates_x[0] = -0.5*rad;
    TargetCell.coordinates_y[0] = -0.5*rad;
    TargetCell.coordinates_x[1] =  0.5*rad;
    TargetCell.coordinates_y[1] = -0.5*rad;
    TargetCell.coordinates_x[2] =  0.0*rad;
    TargetCell.coordinates_y[2] =  0.5*rad;
    TargetCell.num_corners      = 3;

    SourceCell[0].coordinates_x[0] = -1*rad;
    SourceCell[0].coordinates_y[0] = -1*rad;
    SourceCell[0].coordinates_x[1] =  1*rad;
    SourceCell[0].coordinates_y[1] = -1*rad;
    SourceCell[0].coordinates_x[2] =  1*rad;
    SourceCell[0].coordinates_y[2] =  1*rad;
    SourceCell[0].coordinates_x[3] = -1*rad;
    SourceCell[0].coordinates_y[3] =  1*rad;

    compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

    tgt_area = pole_area(TargetCell);
    for (n = 0; n < nSourceCells; ++n)
      tgt_area -= area[n];

    if ( fabs(tgt_area) > area_tol ) {
      PUT_ERR("test 7.) error in partial area computation\n");
    }

    for ( n = 0; n < nSourceCells; n++ ) {
      free(SourceCell[n].coordinates_x);
      free(SourceCell[n].coordinates_y);
    }

    free (SourceCell);

    TargetCell.edge_type = quad_type;
  }

#ifdef VERBOSE
  printf (" ---------- test 9.) ----------- \n");
#endif
  {
    enum edge_type edge_types[4] = {LAT_CIRCLE, LON_CIRCLE,
                                    LAT_CIRCLE, LON_CIRCLE};
    nSourceCells = 1;

    SourceCell = malloc ( nSourceCells  * sizeof(*SourceCell) );

    TargetCell.edge_type = edge_types;

    for ( n = 0; n < nSourceCells; n++ ) {
      SourceCell[n].num_corners   = 3;
      SourceCell[n].edge_type     = quad_type;
      SourceCell[n].coordinates_x = malloc ( ncs * sizeof(SourceCell[n].coordinates_x[0]) );
      SourceCell[n].coordinates_y = malloc ( ncs * sizeof(SourceCell[n].coordinates_y[0]) );
    }

    TargetCell.coordinates_x[0] = -1*rad;
    TargetCell.coordinates_y[0] = -1*rad;
    TargetCell.coordinates_x[1] =  1*rad;
    TargetCell.coordinates_y[1] = -1*rad;
    TargetCell.coordinates_x[2] =  1*rad;
    TargetCell.coordinates_y[2] =  1*rad;
    TargetCell.coordinates_x[3] = -1*rad;
    TargetCell.coordinates_y[3] =  1*rad;
    TargetCell.num_corners      = 4;

    SourceCell[0].coordinates_x[0] = -0.5*rad;
    SourceCell[0].coordinates_y[0] = -0.5*rad;
    SourceCell[0].coordinates_x[1] =  0.5*rad;
    SourceCell[0].coordinates_y[1] = -0.5*rad;
    SourceCell[0].coordinates_x[2] =  0.0*rad;
    SourceCell[0].coordinates_y[2] =  0.5*rad;

    compute_overlap_areas ( nSourceCells, SourceCell, TargetCell, area);

    ref_area = pole_area(SourceCell[0]);
    for (n = 0; n < nSourceCells; ++n)
      ref_area -= area[n];

    if ( fabs(ref_area) > area_tol ) {
      PUT_ERR("test 7.) error in partial area computation\n");
    }

    for ( n = 0; n < nSourceCells; n++ ) {
      free(SourceCell[n].coordinates_x);
      free(SourceCell[n].coordinates_y);
    }

    free (SourceCell);

    TargetCell.edge_type = quad_type;
  }

  free (TargetCell.coordinates_x);
  free (TargetCell.coordinates_y);

  return TEST_EXIT_CODE;
}

