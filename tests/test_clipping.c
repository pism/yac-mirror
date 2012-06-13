#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "grid.h"
// #include "clipping.h"
#include "geometry.h"
#include "tests.h"

//#define VERBOSE

int main (void) {

  unsigned i;
  unsigned inside;
  unsigned ncs, nct;

  struct point point;
  struct grid_cell SourceCell, TargetCell;

#ifdef VERBOSE
   puts ("----- clip area -----");
#endif
   
   ncs = 4;
   nct = 4;

   SourceCell.coordinates_x = malloc ( ncs * sizeof(SourceCell.coordinates_x[0]) );
   TargetCell.coordinates_x = malloc ( nct * sizeof(TargetCell.coordinates_x[0]) );
   SourceCell.coordinates_y = malloc ( ncs * sizeof(SourceCell.coordinates_y[0]) );
   TargetCell.coordinates_y = malloc ( nct * sizeof(TargetCell.coordinates_y[0]) );

   enum edge_type edge_type[] = {GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE, GREAT_CIRCLE};

   SourceCell.num_corners = ncs;
   SourceCell.edge_type   = edge_type;
   TargetCell.num_corners = nct;
   TargetCell.edge_type   = edge_type;

   /* set the source cell test data

             0.0 (lon)
             0.5 (lat)
             / \
            /   \
  -0.5     /     \  0.5
   0.0     \     /  0.0
            \   /
             \ /
             0.0
            -0.5         
   */

   SourceCell.coordinates_x[0] =  0.5;
   SourceCell.coordinates_y[0] =  0.0;
   SourceCell.coordinates_x[1] =  0.0;
   SourceCell.coordinates_y[1] =  0.5;
   SourceCell.coordinates_x[2] = -0.5;
   SourceCell.coordinates_y[2] =  0.0;
   SourceCell.coordinates_x[3] =  0.0;
   SourceCell.coordinates_y[3] = -0.5;

   /* set the target cell test data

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

  for ( i = 0; i < ncs; i++ ) {

    point.lon = SourceCell.coordinates_x[i];
    point.lat = SourceCell.coordinates_y[i];

    inside = point_in_cell ( point, TargetCell );
#ifdef VERBOSE
    printf ( "Testing point in cell %i %f %f %i \n", i,  point.lon,  point.lat, inside );
#endif

    if (!inside)
       PUT_ERR("error in point_in_cell\n");
  }

  // polygon_clipping ( SourceCell, TargetCell );

  return TEST_EXIT_CODE;
}
