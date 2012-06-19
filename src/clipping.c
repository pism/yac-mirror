#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "grid.h"
#include "points.h"
#include "geometry.h"
#include "clipping.h"
#include "area.h"

//#define VERBOSE

unsigned const p_intersection = 1 + 4;
unsigned const q_intersection = 2 + 8;

static double const tol = 1.0e-12;

static int const SOURCE = 1;
static int const TARGET = 0;
static int const END_OF_POLYGON = 1;

static int const edgeVertex = 1;

/* internal helper routines */

int equal_points ( struct point point_a,  struct point point_b );

void get_intersecting_edges ( struct grid_cell cell_a, struct grid_cell cell_b, unsigned * edge_index_b, unsigned * edge_index_a );

void init_polygon ( unsigned const N );

void zero_polygon ( unsigned const n );

void destroy_polygon ( unsigned const N );

int add_to_polygon ( int trail, int intersect, unsigned const n, struct point point );

/* ------------------------- */

void polygon_clipping ( unsigned N, struct grid_cell * source_cell, struct grid_cell target_cell ) {

  /** \todo
   *      - memory handling of polygon data needs revision
   *      - loop exit criteria need to be revised
   *      - test more cases
   *      - handle gcxgc return of -1
   *      - somehow link polygon to source cell (perhaps to be done elsewhere)
   **/

  struct point point;
  struct point p, q;

  struct edge edge_s, edge_t;

  double area;

  unsigned source_edge_count;
  unsigned target_edge_count;

  unsigned source_edge_start;
  unsigned target_edge_start;

  unsigned source_vertex;
  unsigned target_vertex;

  unsigned source_edge;
  unsigned target_edge;

  unsigned ncs;
  unsigned nct;
  unsigned n;

  unsigned inside = 0;

  int intersect   = 0;

  int trail;

  int action;

  /* Initialise polygons for N source-target relations */

  init_polygon ( N );

  nct = target_cell.num_corners;

  /* Loop over all source cells */

  for ( n = 0; n < N; n++ ) {

    ncs = source_cell[n].num_corners;

    /* First, we try to find a first intersection point to start the polygon */

    get_intersecting_edges ( source_cell[n], target_cell, &source_edge_start, &target_edge_start );

    if ( source_edge_start == ncs && target_edge_start == nct ) {

      /* If no intersection is found we check whether the source is in
         the target or vice versa and take the inside cell as a polygon. */

      point.lon = source_cell[n].coordinates_x[0];
      point.lat = source_cell[n].coordinates_y[0];

      inside = point_in_cell ( point, target_cell );
 
      if ( inside ) {
        trail = SOURCE;
#ifdef VERBOSE
        printf ( "source inside target cell\n");
#endif
        for ( source_vertex = 0; source_vertex < ncs; source_vertex++ ) {
          point.lon = source_cell[n].coordinates_x[source_vertex];
          point.lat = source_cell[n].coordinates_y[source_vertex];
          action = add_to_polygon ( trail, intersect, n, point );
        }
        area = polygon_area ( polygon[n] );
#ifdef VERBOSE
        printf ( "ICON:                polygon area is %f sqr Km \n", area );
#endif
        continue;
      }

      point.lon =  target_cell.coordinates_x[0];
      point.lat =  target_cell.coordinates_y[0];

      inside = point_in_cell ( point, source_cell[n] );

      if ( inside ) {
        trail = TARGET;
#ifdef VERBOSE
        printf ( "target inside source cell\n");
#endif
        for ( target_vertex = 0; target_vertex < ncs; target_vertex++ ) {
          point.lon = target_cell.coordinates_x[target_vertex];
          point.lat = target_cell.coordinates_y[target_vertex];
          action = add_to_polygon ( trail, intersect, n, point );
        }
        area = polygon_area ( polygon[n] );
#ifdef VERBOSE
        printf ( "ICON:                polygon area is %f sqr Km \n", area );
#endif
        continue;
      }
    }

    /* Second, for the less simple case calculate intersection and store the resulting polygon */


    /* start on the source edge */

    trail = SOURCE;

    /* take the first pair of intersecting edges that was found above */
 
    source_edge = source_edge_start;
    target_edge = target_edge_start;

#ifdef VERBOSE
    printf ( "First intersection found for source edge %i with target edge %i \n", source_edge_start, target_edge_start );
#endif

    source_edge_count = 0;
    target_edge_count = 0;

    /* Start clipping of the source cell polygon with target cell polygon */

    while ( source_edge_count <= ncs*nct && target_edge_count <= nct*nct ) {

#ifdef VERBOSE
      printf ( "%i %i: processing source edge %i and target edge %i \n", source_edge_count, target_edge_count, source_edge%ncs, target_edge%nct );
#endif

      if ( source_edge_count > 0 && source_edge%ncs == source_edge_start ) { 
        if ( target_edge_count > 0 && target_edge%nct == target_edge_start ) {
#ifdef VERBOSE
          printf ("break condition reached\n");
#endif
          break;
        }
      }

      edge_s.points[0].lon = source_cell[n].coordinates_x[source_edge%ncs];
      edge_s.points[0].lat = source_cell[n].coordinates_y[source_edge%ncs];
      edge_s.points[1].lon = source_cell[n].coordinates_x[(source_edge+1)%ncs];
      edge_s.points[1].lat = source_cell[n].coordinates_y[(source_edge+1)%ncs];
      edge_t.points[0].lon = target_cell.coordinates_x[target_edge%nct];
      edge_t.points[0].lat = target_cell.coordinates_y[target_edge%nct];
      edge_t.points[1].lon = target_cell.coordinates_x[(target_edge+1)%nct];
      edge_t.points[1].lat = target_cell.coordinates_y[(target_edge+1)%nct];

      /* find a possible intersection of the two edges assuming edges being
         segments of great circles. Take care that we do not get points twice.
         This can happen if the intersection is on the upstream edge vertex. */

      intersect = gcxgc ( edge_s, edge_t, &p, &q);

      if ( intersect == p_intersection )  action = add_to_polygon ( trail, intersect, n, p );

      if ( intersect == q_intersection )  action = add_to_polygon ( trail, intersect, n, q );

      if ( action == END_OF_POLYGON ) break;

      if ( intersect == p_intersection || intersect == q_intersection ) {

        /* Check, whether we have to change the trail or not.
         
        We have to change the trail if there is a pure intersection. If
        the upstream edge point is inside we stay on the current trail */

        if ( trail == SOURCE ) {
          if ( point_in_cell ( edge_s.points[edgeVertex], target_cell ) ) {
             action = add_to_polygon ( trail, intersect, n, edge_s.points[edgeVertex] );
             if ( action == END_OF_POLYGON ) break;

            /* stay on trail and take next edge */
            source_edge++;
            source_edge_count++;
#ifdef VERBOSE
            printf ("..... intersect, inside, incremented source edge to %i \n", source_edge%ncs );
#endif
            continue;
          }
          else {

            /* change trail intersection */
            trail = ++trail%2;

            if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) ) {
              action = add_to_polygon ( trail, intersect, n, edge_t.points[edgeVertex] );
              if ( action == END_OF_POLYGON ) break;

              target_edge++;
              target_edge_count++;
              source_edge++;
              source_edge_count++;
#ifdef VERBOSE
              printf ("..... change to target trail and increment target edge to %i \n", target_edge%nct );
              printf (".....                            increment source edge to %i \n", source_edge%ncs );
#endif
            }
            else {
              source_edge++;
              source_edge_count++;
#ifdef VERBOSE
              printf ("..... increment source edge to %i \n", source_edge%ncs );
#endif
            }
            continue;
          }
        }

        if ( trail == TARGET ) {
          if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) ) {
            action = add_to_polygon ( trail, intersect, n, edge_t.points[edgeVertex] );
            if ( action == END_OF_POLYGON ) break;

            /* stay on trail and take next edge */
            target_edge++;
            target_edge_count++;
#ifdef VERBOSE
            printf ("..... intersect, inside, incremented target edge to %i \n", target_edge%nct );
#endif
            continue;
          }
          else {

            /* change trail intersection */
            trail = ++trail%2;

            if (  point_in_cell ( edge_s.points[edgeVertex], target_cell ) ) {
              action = add_to_polygon ( trail, intersect, n, edge_s.points[edgeVertex] );
              if ( action == END_OF_POLYGON ) break;

              source_edge++;
              source_edge_count++;
              target_edge++;
              target_edge_count++;
#ifdef VERBOSE
              printf ("..... change to source trail and increment source edge to %i \n", source_edge%ncs );
              printf (".....                            increment target edge to %i \n", target_edge%nct );
#endif
            }
            else {
              target_edge++;
              target_edge_count++;
#ifdef VERBOSE
              printf ("..... increment target edge to %i \n", target_edge%nct );
#endif
            }
            continue;
          }
        }
      } /* end if intersect */

      /* If this was not an intersection check the inside points */

      if ( intersect != p_intersection && intersect != q_intersection ) {

        if ( trail == SOURCE ) {
          if ( point_in_cell ( edge_s.points[edgeVertex], target_cell ) ) {
            action = add_to_polygon ( trail, intersect, n, edge_s.points[edgeVertex] );
            if ( action == END_OF_POLYGON ) break;

            /* stay on trail and take next edge */
            source_edge++;
            source_edge_count++;
#ifdef VERBOSE
            printf ("..... incremented source edge to %i \n", source_edge%ncs );
#endif
          }
          else {
            target_edge++;
            target_edge_count++;
#ifdef VERBOSE
            printf ("..... nothing, incremented target edge to %i \n", target_edge%nct );
#endif
          }
          continue;
        }

        if ( trail == TARGET ) {
          if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) ) {
            action = add_to_polygon ( trail, intersect, n, edge_t.points[edgeVertex] );
            if ( action == END_OF_POLYGON ) break;

            /* stay on trail and take next edge */
            target_edge++;
            target_edge_count++;
#ifdef VERBOSE
            printf ("..... incremented target edge to %i \n", target_edge%nct );
#endif
          }
          else {
            source_edge++;
            source_edge_count++;
#ifdef VERBOSE
            printf ("..... nothing, incremented source edge to %i \n", source_edge%ncs );
#endif
          }
          continue;
        }

      } /* end if !intersect */

    }  /* end while */

    /* three points minimum to define an area */

    if ( polygon[n].M < 3 ) {
      zero_polygon ( n );
      continue;
    }

    area = polygon_approx_area ( polygon[n] );
#ifdef VERBOSE
    printf ( "Approximated:        polygon area is %f sqr Km \n", area );
#endif
    area = girards_area ( polygon[n] );
#ifdef VERBOSE
    printf ( "Bevis and Cambareri: polygon area is %f sqr Km \n", area );
#endif
    area = polygon_area ( polygon[n] );
#ifdef VERBOSE
    printf ( "ICON:                polygon area is %f sqr Km \n", area );
#endif

  } /* end loop over source cells */

  destroy_polygon ( N );

}

/* ---------------------------------------------------- */

int add_to_polygon ( int trail, int intersect, unsigned const n, struct point point ) {

  unsigned m;

  m = polygon[n].M;

  if ( m > 0 )
    if ( equal_points(point,polygon[n].vertex[m-1]) ) return 0;

  if ( m > 1 )
    if ( equal_points(point,polygon[n].vertex[0]  ) ) return END_OF_POLYGON;

  polygon[n].M++;
  m++;

  if ( m > 1 )
    polygon[n].vertex = realloc ( polygon[n].vertex, m * sizeof(polygon[n].vertex[0]) );

#ifdef VERBOSE
  if ( trail == SOURCE )
    printf ( "on source trail: add point to polygon %u : %f %f \n", intersect, point.lon, point.lat );
  else if ( trail == TARGET )
    printf ( "on target trail: add point to polygon %u : %f %f \n", intersect, point.lon, point.lat );
#endif

  polygon[n].vertex[m-1] = point;
  return 0;
}

/* ---------------------------------------------------- */

int equal_points ( struct point point_a,  struct point point_b ) {

  /* required, otherwise we get intersections on vertices twice. */

  int ep = ( fabs(get_angle_deg(point_a.lon,point_b.lon)) < tol &&
             fabs(point_a.lat - point_b.lat)              < tol );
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

      if ( intersect == p_intersection ||
           intersect == q_intersection ) {
        * edge_index_a = index_a;
        * edge_index_b = index_b;
        return;
      }
    }
  }
  * edge_index_a = index_a;
  * edge_index_b = index_b;
  return;
}

/* ---------------------------------------------------- */

void init_polygon ( unsigned const N ) {
  unsigned n;
  polygon = malloc ( N * sizeof(polygon[0]) );
  for ( n = 0; n < N; n++ ) {
    polygon[n].M = 0;
    polygon[n].vertex = malloc ( 1 * sizeof(polygon[n].vertex[0]) );
  }
}

/* ---------------------------------------------------- */

void zero_polygon ( unsigned const n ) {
#ifdef VERBOSE
  printf ( "zero out polygon\n");
#endif
  polygon[n].M = 0;
  free(polygon[n].vertex);
  polygon[n].vertex = NULL;
}

/* ---------------------------------------------------- */

void destroy_polygon ( unsigned const N ) {
  unsigned n;
  for ( n = 0; n < N; n++ ) {
    free(polygon[n].vertex);
  }
  free(polygon);
  polygon = NULL;
}
