#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "grid.h"
#include "points.h"
#include "geometry.h"
#include "clipping.h"

void polygon_clipping ( struct grid_cell source_cell, struct grid_cell target_cell ) {

  /* still work in progress !!!

  This is not the end of the story. We still need to test more cases
  and probably implement something to support them.
 
  TO DO: - handle gcxgc return of -1
  - create struct for polygon
  - store data in struct
  - somehow link polygon to source cell
  */

  struct point point;
  struct point p, q;

  struct edge edge_s, edge_t;

  enum cell_type trail;

  unsigned source_vertex;
  unsigned target_vertex;

  unsigned source_edge;
  unsigned target_edge;

  unsigned point_is_in_cell;

  unsigned const p_intersection = 1 + 4;
  unsigned const q_intersection = 2 + 8;

  unsigned ncs = source_cell.num_corners;
  unsigned nct = target_cell.num_corners;

  unsigned inside = 0;
  int intersect   = 0;

  /* Frist, test whether source is completely inside
     Can we use another already existing function for this?
     Maybe this can also be handled by the general algorithm
     rather than having additional code just to cover one
     special case. */

  for ( source_vertex = 0; source_vertex < ncs; source_vertex++ ) {

    point.lon =  source_cell.coordinates_x[source_vertex];
    point.lat =  source_cell.coordinates_y[source_vertex];

    inside += point_in_cell ( point, target_cell );
  }

  /* If the source cell is completely inside the target cell we are done. */

  if ( inside == ncs ) {
    for ( source_vertex = 0; source_vertex < ncs; source_vertex++ ) {
      point.lon =  source_cell.coordinates_x[source_vertex];
      point.lat =  source_cell.coordinates_y[source_vertex];
      add_to_polygon ( trail, intersect, point );
    }
    return;
  }

  /* Second, for the less simple case calculate intersection and store the resulting polygon */

  source_edge = 0;
  target_edge = 0;

  /* Start with the first edge of the source cell and check for an intersection
     with the first edge of the traget cell */

  trail = SOURCE;

  /* Start clipping of the source cell polygon with target cell polygon */

  while ( source_edge < ncs ) {

    if ( trail == SOURCE ) {
      edge_s.points[0].lon = source_cell.coordinates_x[source_edge];
      edge_s.points[0].lat = source_cell.coordinates_y[source_edge];
      edge_s.points[1].lon = source_cell.coordinates_x[(source_edge+1)%ncs];
      edge_s.points[1].lat = source_cell.coordinates_y[(source_edge+1)%ncs];
      edge_t.points[0].lon = target_cell.coordinates_x[target_edge];
      edge_t.points[0].lat = target_cell.coordinates_y[target_edge];
      edge_t.points[1].lon = target_cell.coordinates_x[(target_edge+1)%nct];
      edge_t.points[1].lat = target_cell.coordinates_y[(target_edge+1)%nct];
    }
    else {
      edge_t.points[0].lon = source_cell.coordinates_x[source_edge];
      edge_t.points[0].lat = source_cell.coordinates_y[source_edge];
      edge_t.points[1].lon = source_cell.coordinates_x[(source_edge+1)%ncs];
      edge_t.points[1].lat = source_cell.coordinates_y[(source_edge+1)%ncs];
      edge_s.points[0].lon = target_cell.coordinates_x[target_edge];
      edge_s.points[0].lat = target_cell.coordinates_y[target_edge];
      edge_s.points[1].lon = target_cell.coordinates_x[(target_edge+1)%nct];
      edge_s.points[1].lat = target_cell.coordinates_y[(target_edge+1)%nct];
    }

    /* find a possible intersection of the two edges assuming edges being
       segments of great circles */

    intersect = gcxgc ( edge_s, edge_t, &p, &q);

    point_is_in_cell = 0;

    if ( !intersect ) {

      /* in case no intersection was found check whether second edge point
         is within the cell */

      if ( trail == SOURCE ) {
        if ( point_in_cell ( edge_s.points[1], target_cell ) ) {
          add_to_polygon ( trail, intersect,  edge_s.points[1] );
          point_is_in_cell++;
        }
      }
      else {
        if ( point_in_cell (  edge_s.points[1], source_cell ) ) {
          add_to_polygon ( trail, intersect,  edge_s.points[1] );
          point_is_in_cell++;
        }
      }

      if ( point_is_in_cell == 1 ) {
        if ( trail == SOURCE ) source_edge++;
        else target_edge++;
      }

    }

    else {

      /* if an intersection is found store intersection */

      if ( intersect == p_intersection ) add_to_polygon ( trail, intersect, p );
      if ( intersect == q_intersection ) add_to_polygon ( trail, intersect, q );

      if ( trail == SOURCE ) {
        if ( point_in_cell ( edge_s.points[1], target_cell ) ) {
          add_to_polygon ( trail, intersect, edge_s.points[1] );
        }
        source_edge++;
      }
      else {
        if ( point_in_cell ( edge_s.points[1], source_cell ) ) {
          add_to_polygon ( trail, intersect, edge_s.points[1] );
        }
        target_edge++;
      }

      /* on intersection points move onto the edge trail of the other element */

      trail = ++trail%2;

    } /* end if */

  }  /* end while */
}

void add_to_polygon ( enum cell_type trail, int intersect, struct point point ) {

  if ( trail == SOURCE ) {
    printf ( "on source trail: add point to polygon %u : %f %f \n", intersect, point.lon, point.lat );
  }
  else {
    printf ( "on target trail: add point to polygon %u : %f %f \n", intersect, point.lon, point.lat );
  }

}
