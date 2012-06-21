#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "grid.h"
#include "clipping.h"
#include "utils.h"
#include "tests.h"

int main (void) {

  static double const tol = 1.0e-64;

  unsigned n;
  double area[100];

  long double area_sum;

  struct point point;
  struct grid_cell *SourceCell;
  struct grid_cell  TargetCell;

  unsigned nSourceCells = 4;

  unsigned ncs  = 4;
  unsigned nct  = 4;

  enum edge_type quad_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

  SourceCell = malloc ( nSourceCells  * sizeof(*SourceCell) );

  for ( n = 0; n <  nSourceCells; n++ ) {
    SourceCell[n].num_corners   = ncs;
    SourceCell[n].edge_type     = quad_type;
    SourceCell[n].coordinates_x = malloc ( ncs * sizeof(SourceCell->coordinates_x) );
    SourceCell[n].coordinates_y = malloc ( ncs * sizeof(SourceCell->coordinates_y) );
  }

  TargetCell.num_corners   = nct;
  TargetCell.edge_type     = quad_type;

  TargetCell.coordinates_x = malloc ( nct * sizeof(*TargetCell.coordinates_x) );
  TargetCell.coordinates_y = malloc ( nct * sizeof(*TargetCell.coordinates_y) );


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

  TargetCell.coordinates_x[0] =  0.5;
  TargetCell.coordinates_y[0] =  0.0;
  TargetCell.coordinates_x[1] =  0.0;
  TargetCell.coordinates_y[1] =  0.7;
  TargetCell.coordinates_x[2] = -0.5;
  TargetCell.coordinates_y[2] =  0.0;
  TargetCell.coordinates_x[3] =  0.0;
  TargetCell.coordinates_y[3] = -0.5;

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

  SourceCell[0].coordinates_x[0] =  1.0;
  SourceCell[0].coordinates_y[0] =  1.8;
  SourceCell[0].coordinates_x[1] =  0.0;
  SourceCell[0].coordinates_y[1] =  1.8;
  SourceCell[0].coordinates_x[2] =  0.0;
  SourceCell[0].coordinates_y[2] =  0.6;
  SourceCell[0].coordinates_x[3] =  1.0;
  SourceCell[0].coordinates_y[3] =  0.6;

  SourceCell[1].coordinates_x[0] =  SourceCell[0].coordinates_x[1];
  SourceCell[1].coordinates_y[0] =  SourceCell[0].coordinates_y[1];
  SourceCell[1].coordinates_x[1] = -1.0;
  SourceCell[1].coordinates_y[1] =  1.8;
  SourceCell[1].coordinates_x[2] = -1.0;
  SourceCell[1].coordinates_y[2] =  0.6;
  SourceCell[1].coordinates_x[3] =  SourceCell[0].coordinates_x[2];
  SourceCell[1].coordinates_y[3] =  SourceCell[0].coordinates_y[2];

  SourceCell[2].coordinates_x[0] =  SourceCell[0].coordinates_x[2];
  SourceCell[2].coordinates_y[0] =  SourceCell[0].coordinates_y[2];
  SourceCell[2].coordinates_x[1] = -1.0;
  SourceCell[2].coordinates_y[1] =  0.6;
  SourceCell[2].coordinates_x[2] = -1.0;
  SourceCell[2].coordinates_y[2] = -0.6;
  SourceCell[2].coordinates_x[3] =  0.0;
  SourceCell[2].coordinates_y[3] = -0.6; 

  SourceCell[3].coordinates_x[0] =  SourceCell[0].coordinates_x[3];
  SourceCell[3].coordinates_y[0] =  SourceCell[0].coordinates_y[3];
  SourceCell[3].coordinates_x[1] =  SourceCell[0].coordinates_x[2];
  SourceCell[3].coordinates_y[1] =  SourceCell[0].coordinates_y[2];
  SourceCell[3].coordinates_x[2] =  0.0;
  SourceCell[3].coordinates_y[2] = -0.6;
  SourceCell[3].coordinates_x[3] =  1.0;
  SourceCell[3].coordinates_y[3] = -0.6; 

  polygon_partial_area ( 4, SourceCell, TargetCell, area );

  area_sum = 0.0;
  for ( n = 0; n < nSourceCells; n++ ) {
    area_sum += (long double) area[n];
  }

  if ( area_sum - 1.0 > tol || area_sum + 1.0 < tol ) {
    printf ("area sum is %llf \n", area_sum); 
   abort_message("Partial areas do not sum up to 1.0!", __FILE__, __LINE__);
  }
  /* Free memory allocated in main */

  for ( n = 0; n < nSourceCells; n++ ) {
    free(SourceCell[n].coordinates_x);
    free(SourceCell[n].coordinates_y);
  }
  free (SourceCell);

  free (TargetCell.coordinates_x);
  free (TargetCell.coordinates_y);

  return TEST_EXIT_CODE;
}
