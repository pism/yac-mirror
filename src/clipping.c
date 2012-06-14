#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "grid.h"
#include "points.h"
#include "geometry.h"
#include "clipping.h"

//#define VERBOSE

unsigned const p_intersection = 1 + 4;
unsigned const q_intersection = 2 + 8;

static double const tol = 1.0e-12;

int vertex_intersection ( struct edge edge,  struct point point );

int equal_points ( struct point point_a,  struct point point_b );

void get_intersecting_edges ( struct grid_cell cell_a, struct grid_cell cell_b, unsigned * edge_index_b, unsigned * edge_index_a );

void polygon_clipping ( struct grid_cell source_cell, struct grid_cell target_cell ) {

  /* still work in progress !!!

  This is not the end of the story. We still need to test more cases
  and probably implement something to support them.
 
  TO DO: - remove print statement or hide them behind cpp key VERBOSE
         - handle gcxgc return of -1
         - create struct for polygon
         - store data in struct
         - somehow link polygon to source cell
  */

  struct point point;
  struct point p, q, previous;

  struct edge edge_s, edge_t;

  enum cell_type trail;

  unsigned zero_count;
  unsigned source_edge_count;
  unsigned target_edge_count;

  unsigned source_edge_start;
  unsigned target_edge_start;

  unsigned source_vertex;
  unsigned target_vertex;

  unsigned source_edge;
  unsigned target_edge;

  unsigned point_is_in_cell;

  unsigned ncs = source_cell.num_corners;
  unsigned nct = target_cell.num_corners;

  unsigned inside = 0;
  int intersect   = 0;

  int idx;
  int source_sense;
  int target_sense;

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

  /* find a first intersection point to start the polygon */
#ifdef VERBOSE
  printf ( "\n------- new clipping ---------\n\n");
#endif
  get_intersecting_edges ( source_cell, target_cell, &source_edge_start, &target_edge_start );

  /* If no intersection is found at this stage we can assume that the
     target cell is within the source cell and store it as polygon. */

  if ( source_edge == ncs && target_edge == nct ) {
    for ( target_vertex = 0; target_vertex < ncs; target_vertex++ ) {
      point.lon =  target_cell.coordinates_x[target_vertex];
      point.lat =  target_cell.coordinates_y[target_vertex];
      add_to_polygon ( trail, intersect, point );
    }
    return;
  }

  /* start on the source edge */

  source_edge = ncs + source_edge_start;
  target_edge = nct + target_edge_start;

#ifdef VERBOSE
  printf ( "First intersection found for source edge %i with target edge %i \n", source_edge%ncs, target_edge%nct );
#endif

  zero_count = 0;

  source_edge_count = 0;
  target_edge_count = 0;

  trail = SOURCE;

  source_sense = 1;

  if ( source_sense == -1 ) idx = 0;
  if ( source_sense ==  1 ) idx = 1;

  /* Start clipping of the source cell polygon with target cell polygon */

  while ( source_edge_count <= ncs && target_edge_count <= nct ) {

#ifdef VERBOSE
    printf ( "%i %i: processing source edge %i and target edge %i \n", source_edge_count, target_edge_count, source_edge%ncs, target_edge%nct );
#endif

    if ( trail == SOURCE ) {
      edge_s.points[0].lon = source_cell.coordinates_x[source_edge%ncs];
      edge_s.points[0].lat = source_cell.coordinates_y[source_edge%ncs];
      edge_s.points[1].lon = source_cell.coordinates_x[(source_edge+1)%ncs];
      edge_s.points[1].lat = source_cell.coordinates_y[(source_edge+1)%ncs];
      edge_t.points[0].lon = target_cell.coordinates_x[target_edge%nct];
      edge_t.points[0].lat = target_cell.coordinates_y[target_edge%nct];
      edge_t.points[1].lon = target_cell.coordinates_x[(target_edge+1)%nct];
      edge_t.points[1].lat = target_cell.coordinates_y[(target_edge+1)%nct];
    }
    else if ( trail == TARGET ) {
      edge_t.points[0].lon = source_cell.coordinates_x[source_edge%ncs];
      edge_t.points[0].lat = source_cell.coordinates_y[source_edge%ncs];
      edge_t.points[1].lon = source_cell.coordinates_x[(source_edge+1)%ncs];
      edge_t.points[1].lat = source_cell.coordinates_y[(source_edge+1)%ncs];
      edge_s.points[0].lon = target_cell.coordinates_x[target_edge%nct];
      edge_s.points[0].lat = target_cell.coordinates_y[target_edge%nct];
      edge_s.points[1].lon = target_cell.coordinates_x[(target_edge+1)%nct];
      edge_s.points[1].lat = target_cell.coordinates_y[(target_edge+1)%nct];
    }

    /* find a possible intersection of the two edges assuming edges being
       segments of great circles */

    intersect = gcxgc ( edge_s, edge_t, &p, &q);

    /* ignore intersections at vertices as they are covered later */

    if ( intersect == p_intersection )
      if ( vertex_intersection(edge_s,p) || vertex_intersection(edge_t,p) ) intersect = 0;

    if ( intersect == q_intersection )
      if ( vertex_intersection(edge_s,q) || vertex_intersection(edge_t,q) ) intersect = 0;

    if ( intersect == p_intersection || intersect == q_intersection ) {

      /* if an intersection is found store intersection */

      if ( intersect == p_intersection ) {
        if ( !equal_points(p,previous) ) {
          add_to_polygon ( trail, intersect, p );
          previous = p;
        }
      }

      if ( intersect == q_intersection ) {
        if ( !equal_points(q,previous) ) {
          add_to_polygon ( trail, intersect, q );
          previous = q;
        }
      }

      point_is_in_cell = 0;

      if ( trail == SOURCE ) {

        if ( point_in_cell ( edge_s.points[idx], target_cell ) ) {
          if ( !equal_points(edge_s.points[idx],previous) ) {
            add_to_polygon ( trail, intersect, edge_s.points[idx] );
            previous =  edge_s.points[idx];
            point_is_in_cell++;
          }
        }

        source_edge += source_sense;
        source_edge_count++;
        if ( source_edge_count%ncs == 0 ) {
           target_edge += source_sense;
           target_edge_count++;
        }
#ifdef VERBOSE
        printf ("..... intersect, incremented source edge to %i \n", source_edge%ncs );
#endif
      }

      else if ( trail == TARGET ) {

        if ( point_in_cell ( edge_s.points[idx], source_cell ) ) {
          if ( !equal_points(edge_s.points[idx],previous) ) {
            add_to_polygon ( trail, intersect, edge_s.points[idx] );
            previous =  edge_s.points[idx];
            point_is_in_cell++;
          }
        }

        target_edge += source_sense;
        target_edge_count++;
        if ( target_edge_count%nct == 0 ) {
           source_edge += source_sense;
           source_edge_count++;
        }
#ifdef VERBOSE
        printf ("..... intersect, incremented target edge to %i \n", target_edge%nct );
#endif
      }

      /* on pure intersection points switch onto the edge trail of the other element */

      // trail = ++trail%2;
      if ( !point_is_in_cell ) trail = ++trail%2;
    }

    else {

      /* in case no intersection was found check whether
         the second edge point is located inside the cell */

      point_is_in_cell = 0;

      if ( trail == SOURCE ) {
        if ( !equal_points(edge_s.points[idx],previous) ) {
          if ( point_in_cell ( edge_s.points[idx], target_cell ) ) {
            add_to_polygon ( trail, intersect,  edge_s.points[idx] );
            previous = edge_s.points[idx];
            point_is_in_cell++;
          }
        }
      }
      else if ( trail == TARGET ) {
        if ( !equal_points(edge_s.points[idx],previous) ) {
          if ( point_in_cell ( edge_s.points[idx], source_cell ) ) {
            add_to_polygon ( trail, intersect,  edge_s.points[idx] );
            previous = edge_s.points[idx];
            point_is_in_cell++;
          }
        }
      }

      if ( point_is_in_cell == 1 ) {
        if ( trail == SOURCE ) {
          source_edge += source_sense;
          source_edge_count++;
#ifdef VERBOSE
          printf ("..... inside, incremented source edge to %i \n", source_edge%ncs );
#endif
          if ( source_edge_count%ncs == 0 ) {
            target_edge += source_sense;
            target_edge_count++;
#ifdef VERBOSE
            printf ("..... inside, incremented target edge to %i \n", target_edge%nct );
#endif
          }

        } else if ( trail == TARGET ) {
          target_edge += source_sense;
          target_edge_count++;
#ifdef VERBOSE
          printf ("..... inside, incremented target edge to %i \n", target_edge%nct );
#endif
          if ( target_edge_count%nct == 0 ) {
            source_edge += source_sense;
            source_edge_count++;
#ifdef VERBOSE
            printf ("..... inside, incremented source edge to %i \n", source_edge%ncs );
#endif
          }
        }
      }

    } /* end if intersection */


    /* if nothing was found at all take next source edge */

    if ( intersect != p_intersection &&
      intersect != q_intersection ) {

      if ( !point_is_in_cell ) {

        /* after one unsuccessful round take next target edge

        if ( zero_count == ncs ) {
          zero_count = 0;
          target_edge += source_sense;
          target_edge_count++;
        }

        */

        zero_count++;
        source_edge += source_sense;
        source_edge_count++;
#ifdef VERBOSE
        printf (".___. incremented source edge to %i \n", source_edge%ncs );
#endif
        if ( source_edge_count%ncs == 0 ) {
          // target_edge += source_sense;
          // target_edge_count++;
#ifdef VERBOSE
          // printf (".___. incremented target edge to %i \n", target_edge%nct );
#endif
        }
      }
    }

    /* exit loop after full walks around the source and target element.
       We need this additional condition as under certain conditions
       we will otherwise take the start point twice. */

    if ( source_edge%ncs == source_edge_start &&
         target_edge%nct == target_edge_start ) {
#ifdef VERBOSE
      printf (" break condition reached.\n");
#endif
      break;
    }

  }  /* end while */
}

void add_to_polygon ( enum cell_type trail, int intersect, struct point point ) {

#ifdef VERBOSE
  if ( trail == SOURCE )
    printf ( "on source trail: add point to polygon %u : %f %f \n", intersect, point.lon, point.lat );
  else if ( trail == TARGET )
    printf ( "on target trail: add point to polygon %u : %f %f \n", intersect, point.lon, point.lat );
#endif
}

/* ---------------------------------------------------- */

int vertex_intersection ( struct edge edge,  struct point point ) {

  int vi = ( (fabs(get_angle_deg(edge.points[0].lon,point.lon)) < tol  &&
              fabs(edge.points[0].lat - point.lat)              < tol) ||
             (fabs(get_angle_deg(edge.points[1].lon,point.lon)) < tol  &&
              fabs(edge.points[1].lat - point.lat)              < tol) );
  /*
  int vi = ( edge.points[0].lon == point.lon   &&
             edge.points[0].lat == point.lat ) ||
           ( edge.points[1].lon == point.lon   &&
             edge.points[1].lat == point.lat );
  */

  return vi;
}

/* ---------------------------------------------------- */

int equal_points ( struct point point_a,  struct point point_b ) {

  int ep = ( fabs(get_angle_deg(point_a.lon,point_b.lon)) < tol &&
             fabs(point_a.lat - point_b.lat)              < tol );
  /*
  int ep = ( point_a.lon == point_b.lon ) &&
           ( point_a.lat == point_b.lat );
  */
  return ep;
}

/* ---------------------------------------------------- */

void get_intersecting_edges ( struct grid_cell cell_a, struct grid_cell cell_b, unsigned * edge_index_a, unsigned * edge_index_b ) {

  struct point p, q;
  struct edge edge_a, edge_b;

  unsigned index_a, index_b;

  int nca =  cell_a.num_corners;
  int ncb =  cell_b.num_corners;

  for ( index_a = 0; index_a < nca; index_a++ ) {
    for ( index_b = 0; index_b < ncb; index_b++ ) {

      edge_a.points[0].lon = cell_a.coordinates_x[index_a];
      edge_a.points[0].lat = cell_a.coordinates_y[index_a];
      edge_a.points[1].lon = cell_a.coordinates_x[(index_a+1)%nca];
      edge_a.points[1].lat = cell_a.coordinates_y[(index_a+1)%nca];
      edge_b.points[0].lon = cell_b.coordinates_x[index_b];
      edge_b.points[0].lat = cell_b.coordinates_y[index_b];
      edge_b.points[1].lon = cell_b.coordinates_x[(index_b+1)%ncb];
      edge_b.points[1].lat = cell_b.coordinates_y[(index_b+1)%ncb];

      int intersect = gcxgc ( edge_a, edge_b, &p, &q);
#ifdef VERBOSE
      printf (" get_intersecting_edges: %i %i \n", index_a, index_b);
#endif
      if ( intersect == p_intersection ||
           intersect == q_intersection ) {
        * edge_index_a = index_a;
        * edge_index_b = index_b;
        return;
      }
    }
  }
}
