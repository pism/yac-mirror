#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "grid.h"
#include "clipping.h"
#include "tests.h"

//#define VERBOSE

int main (void) {

  unsigned i;
  unsigned inside;

  struct point point;
  struct grid_cell SourceCell, TargetCell, TriSourceCell, TriTargetCell;

#ifdef VERBOSE
  puts ("----- clip area -----");
#endif
   
  int ncs  = 4;
  int nct  = 4;
  int nctt = 3;
  int ncts = 3;

  SourceCell.coordinates_x = malloc ( ncs * sizeof(SourceCell.coordinates_x[0]) );
  SourceCell.coordinates_y = malloc ( ncs * sizeof(SourceCell.coordinates_y[0]) );

  TargetCell.coordinates_x = malloc ( nct * sizeof(TargetCell.coordinates_x[0]) );
  TargetCell.coordinates_y = malloc ( nct * sizeof(TargetCell.coordinates_y[0]) );

  TriSourceCell.coordinates_x = malloc ( ncts * sizeof(TriSourceCell.coordinates_x[0]) );
  TriSourceCell.coordinates_y = malloc ( ncts * sizeof(TriSourceCell.coordinates_y[0]) );

  TriTargetCell.coordinates_x = malloc ( nctt * sizeof(TriTargetCell.coordinates_x[0]) );
  TriTargetCell.coordinates_y = malloc ( nctt * sizeof(TriTargetCell.coordinates_y[0]) );

  enum edge_type quad_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};
  enum edge_type tri_type[]  = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

  SourceCell.num_corners    = ncs;
  SourceCell.edge_type      = quad_type;
  TargetCell.num_corners    = nct;
  TargetCell.edge_type      = quad_type;
  TriSourceCell.num_corners = ncts;
  TriSourceCell.edge_type   = tri_type;
  TriTargetCell.num_corners = nctt;
  TriTargetCell.edge_type   = tri_type;

  /* 1.) Clockwise element test ( same as ex. 2.b )

     source cell test data

              0.0 (lon) [2]
              0.7 (lat)
              / \
             /   \
   -0.5 [1] /     \  0.0  [3]
    0.0     \     /  0.0
             \   /
              \ /
              0.0  [0]
             -0.5         
  */

  SourceCell.coordinates_x[3] =  0.5;
  SourceCell.coordinates_y[3] =  0.0;
  SourceCell.coordinates_x[2] =  0.0;
  SourceCell.coordinates_y[2] =  0.7;
  SourceCell.coordinates_x[1] = -0.5;
  SourceCell.coordinates_y[1] =  0.0;
  SourceCell.coordinates_x[0] =  0.0;
  SourceCell.coordinates_y[0] = -0.5;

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

  TargetCell.coordinates_x[1] =  0.6;
  TargetCell.coordinates_y[1] =  0.0;
  TargetCell.coordinates_x[0] =  0.0;
  TargetCell.coordinates_y[0] =  0.6;
  TargetCell.coordinates_x[3] = -0.6;
  TargetCell.coordinates_y[3] =  0.0;
  TargetCell.coordinates_x[2] =  0.0;
  TargetCell.coordinates_y[2] = -0.6;

  polygon_clipping ( SourceCell, TargetCell );


  /* 2.) Anticlockwise elements

     2.a) source cell test data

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

  SourceCell.coordinates_x[0] =  0.5;
  SourceCell.coordinates_y[0] =  0.0;
  SourceCell.coordinates_x[1] =  0.0;
  SourceCell.coordinates_y[1] =  0.7;
  SourceCell.coordinates_x[2] = -0.5;
  SourceCell.coordinates_y[2] =  0.0;
  SourceCell.coordinates_x[3] =  0.0;
  SourceCell.coordinates_y[3] = -0.5;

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

  TargetCell.coordinates_x[0] =  0.6;
  TargetCell.coordinates_y[0] =  0.0;
  TargetCell.coordinates_x[1] =  0.0;
  TargetCell.coordinates_y[1] =  0.6;
  TargetCell.coordinates_x[2] = -0.6;
  TargetCell.coordinates_y[2] =  0.0;
  TargetCell.coordinates_x[3] =  0.0;
  TargetCell.coordinates_y[3] = -0.6;

  /* 2.b) same target cell but with rotated indexing */

  polygon_clipping ( SourceCell, TargetCell );

  TargetCell.coordinates_x[2] =  0.6;
  TargetCell.coordinates_y[2] =  0.0;
  TargetCell.coordinates_x[3] =  0.0;
  TargetCell.coordinates_y[3] =  0.6;
  TargetCell.coordinates_x[0] = -0.6;
  TargetCell.coordinates_y[0] =  0.0;
  TargetCell.coordinates_x[1] =  0.0;
  TargetCell.coordinates_y[1] = -0.6;

  polygon_clipping ( SourceCell, TargetCell );



  /* 2.c) set the target cell test data

            0.0 (lon)
            0.6 (lat)
             / \
            /   \
  -0.6     /     \   0.6
   0.0    /_______\  0.0

  */

  TriTargetCell.coordinates_x[0] =  0.6;
  TriTargetCell.coordinates_y[0] =  0.0;
  TriTargetCell.coordinates_x[1] =  0.0;
  TriTargetCell.coordinates_y[1] =  0.6;
  TriTargetCell.coordinates_x[2] = -0.6;
  TriTargetCell.coordinates_y[2] =  0.0;

  polygon_clipping ( SourceCell, TriTargetCell );

  /* 2.d) set the target cell test data

            0.5 (lon)
            0.6 (lat)
             / \
            /   \
   0.0     /     \   1.0
   0.1    /_______\  0.1

  */

  TriTargetCell.coordinates_x[0] =  1.0;
  TriTargetCell.coordinates_y[0] =  0.1;
  TriTargetCell.coordinates_x[1] =  0.6;
  TriTargetCell.coordinates_y[1] =  0.6;
  TriTargetCell.coordinates_x[2] =  0.0;
  TriTargetCell.coordinates_y[2] =  0.1;

  polygon_clipping ( SourceCell, TriTargetCell );

  /* 2.e) set the source cell test data

            0.0 (lon)
            0.6 (lat)
             / \
            /   \
  -0.5     /     \   0.5
   0.1    /_______\  0.1

  */

  TriSourceCell.coordinates_x[0] =  0.5;
  TriSourceCell.coordinates_y[0] =  0.1;
  TriSourceCell.coordinates_x[1] =  0.0;
  TriSourceCell.coordinates_y[1] =  0.6;
  TriSourceCell.coordinates_x[2] = -0.5;
  TriSourceCell.coordinates_y[2] =  0.1;

  polygon_clipping ( TriSourceCell, TriTargetCell );
}
