/**
 * @file clipping.c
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "grid.h"
#include "points.h"
#include "geometry.h"
#include "clipping.h"
#include "area.h"
#include "ensure_array_size.h"
#include "utils.h"

//#define VERBOSE

static int const p_intersection = 1 + 4;
static int const q_intersection = 2 + 8;

static double const tol = 1.0e-12;

static int const SOURCE = 1;
static int const TARGET = 0;
static int const END_OF_POLYGON = 1;

static int const edgeVertex = 1;

/* all about polygons */

static void polygon_zero ( struct polygon * polygon );

static int polygon_add_vertex ( int trail, int intersect, unsigned const n, struct point point, struct polygons * polygons );

/* internal helper routines */

static int equal_points ( struct point point_a,  struct point point_b );

static void get_intersecting_edges ( struct grid_cell cell_a, struct grid_cell cell_b, unsigned * edge_index_b, unsigned * edge_index_a );

double distance ( struct point a, struct point b );

/* ------------------------- */

void polygon_partial_weights ( unsigned N,
                               struct grid_cell * source_cell,
                               struct grid_cell target_cell,
                               double * partial_weights,
                               struct polygons * polygons ) {
  unsigned n;

  double target_area;

  /* Initialise polygons for N source-target relations */

  polygons_init ( N, source_cell, target_cell, polygons );

  /* Determine the target cell area

  apparently girards_area is more robust than polygon_area */
 
  target_area = girards_area ( polygons->target );

#ifdef VERBOSE
  printf ( "Target area : %f\n", target_area );
#endif

  /* Do the clipping and get the polygon for the overlapping area */

  polygon_clipping ( N, source_cell, target_cell, polygons );

  /* Get the partial areas for the overlapping regions */

  for ( n = 0; n < N; n++ )
    partial_weights[n] = girards_area ( polygons->partial_cell[n] ) / target_area;

#ifdef VERBOSE
  for ( n = 0; n < N; n++ )
    printf ( "Polygon area : %f\n", girards_area ( polygons->partial_cell[n] ) );
#endif

}

/* ------------------------- */

void polygon_clipping ( unsigned N,
                        struct grid_cell * source_cell,
                        struct grid_cell target_cell,
                        struct polygons * polygons ) {

  /** \todo
   *      - memory handling of polygon data needs revision
   *      - loop exit criteria should be revisited
   *      - test more cases
   *      - handle gcxgc return of -1
   **/

  struct point point;         /* temporary storage for a vertex */
  struct point p, q;          /* intersection points */

  struct edge edge_s, edge_t; /* temporary storage for source and target edges */

  unsigned source_edge_zero;  /* converted to source edge index */
  unsigned target_edge_zero;  /* converted to target edge index */

  unsigned source_edge_count; /* converted to source edge index */
  unsigned target_edge_count; /* converted to target edge index */

  unsigned source_edge_start; /* first processed source edge with intersection */
  unsigned target_edge_start; /* first processed target edge with intersection */

  unsigned source_vertex;     /* source vertex index */
  unsigned target_vertex;     /* target vertex index */

  unsigned source_edge;       /* source edge index */
  unsigned target_edge;       /* target edge index */

  unsigned ncs;               /* number of vertices of source cell */
  unsigned nct;               /* number of vertices of target cell */
  unsigned n;                 /* loop index over source cells */

  unsigned inside = 0;

  int intersect   = 0;
  int action      = 0;
  int trail; 

  nct = target_cell.num_corners;

  /* Loop over all source cells */

  for ( n = 0; n < N; n++ ) {

    ncs = source_cell[n].num_corners;

    /* First, we (try to) find a first intersection point to start the polygon */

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
          action = polygon_add_vertex ( trail, intersect, n, point, polygons );
        }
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
          action = polygon_add_vertex ( trail, intersect, n, point, polygons );
        }
        continue;
      }
      if ( ! inside ) continue;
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

    source_edge_zero = 0;
    target_edge_zero = 0;

    /* Start clipping of the source cell polygon with target cell polygon 

    See e.g. Joseph O'Rourke, Computational Geometry in C, 2nd Ed.
    Sec. 7.6 Intersections of Convex Polygons on page 253.

    */

    while ( (source_edge_count <= ncs)  && (target_edge_count <= nct) ) {    

#ifdef VERBOSE
      printf ( "%i %i: processing source edge %i and target edge %i \n",
               source_edge_count, target_edge_count, source_edge%ncs, target_edge%nct );
#endif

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

      if ( (intersect & p_intersection) == p_intersection )
        action = polygon_add_vertex ( trail, intersect, n, p, polygons );

      if ( (intersect & q_intersection) == q_intersection )
        action = polygon_add_vertex ( trail, intersect, n, q, polygons );

      if ( action == END_OF_POLYGON ) break;

      if ( (intersect & p_intersection) == p_intersection ||
           (intersect & q_intersection) == q_intersection ) {

        source_edge_zero = 0;
        target_edge_zero = 0;

        /* Check, whether we have to change the trail or not.
         
        We have to change the trail if there is a pure intersection. If
        the upstream edge point is inside we stay on the current trail */

        if ( trail == SOURCE ) {

          // if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) )
          //   action = polygon_add_vertex ( trail, intersect, n, edge_t.points[edgeVertex], polygons );

          if ( point_in_cell ( edge_s.points[edgeVertex], target_cell ) ) {

            action = polygon_add_vertex ( trail, intersect, n, edge_s.points[edgeVertex], polygons );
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

            trail ^= 1;
#ifdef VERBOSE
            printf ("..... change to target trail \n" );
#endif
            // if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) )
            //   action = polygon_add_vertex ( trail, intersect, n, edge_t.points[edgeVertex], polygons );

            if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) ) {

              action = polygon_add_vertex ( trail, intersect, n, edge_t.points[edgeVertex], polygons );
              if ( action == END_OF_POLYGON ) break;

              target_edge++;
              target_edge_count++;
              source_edge++;
              source_edge_count++;
#ifdef VERBOSE
              printf ("..... increment target edge to %i \n", target_edge%nct );
              printf ("..... increment source edge to %i \n", source_edge%ncs );
#endif
            }

            else if ( point_in_cell ( edge_s.points[0], target_cell ) ) {

              if ( equal_points(p,edge_s.points[0]) ||
                   equal_points(q,edge_s.points[0]) ) {

                target_edge++;
                target_edge_count++;
#ifdef VERBOSE
                printf ("..... increment target edge to %i \n", target_edge%nct );
#endif
              }
              else {

                source_edge++;
                source_edge_count++;
#ifdef VERBOSE
                printf ("..... increment source edge to %i \n", source_edge%ncs );
#endif
              }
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

        if ( trail == TARGET ) {

          // if ( point_in_cell ( edge_s.points[edgeVertex], target_cell ) )
          //   action = polygon_add_vertex ( trail, intersect, n, edge_s.points[edgeVertex], polygons );

          if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) ) {

            action = polygon_add_vertex ( trail, intersect, n, edge_t.points[edgeVertex], polygons );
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
            trail ^= 1;
#ifdef VERBOSE
            printf ("..... change to source trail \n");
#endif
            // if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) )
            //   action = polygon_add_vertex ( trail, intersect, n, edge_t.points[edgeVertex], polygons );

            if (  point_in_cell ( edge_s.points[edgeVertex], target_cell ) ) {

              action = polygon_add_vertex ( trail, intersect, n, edge_s.points[edgeVertex], polygons );
              if ( action == END_OF_POLYGON ) break;

              source_edge++;
              source_edge_count++;
              target_edge++;
              target_edge_count++;
#ifdef VERBOSE
              printf ("..... increment source edge to %i \n", source_edge%ncs );
              printf ("..... increment target edge to %i \n", target_edge%nct );
#endif
            }
            else if ( point_in_cell ( edge_t.points[0], source_cell[n] ) ) {

              if ( equal_points(p,edge_t.points[0]) ||
                   equal_points(q,edge_t.points[0]) ) {

                source_edge++;
                source_edge_count++;
#ifdef VERBOSE
                printf ("..... increment source edge to %i \n", source_edge%nct );
#endif
              }
              else {

                target_edge++;
                target_edge_count++;
#ifdef VERBOSE
                printf ("..... increment target edge to %i \n", target_edge%nct );
#endif
              }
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
      } /* end if intersect */

      /* If this was not an intersection check the inside points */

      if ( (intersect & p_intersection) != p_intersection &&
           (intersect & q_intersection) != q_intersection ) {

        if ( trail == SOURCE ) {
          if ( point_in_cell ( edge_s.points[edgeVertex], target_cell ) ) {
            action = polygon_add_vertex ( trail, intersect, n, edge_s.points[edgeVertex], polygons );
            if ( action == END_OF_POLYGON ) break;

            /* stay on trail and take next edge */
            source_edge++;
            source_edge_count++;
#ifdef VERBOSE
            printf ("..... incremented source edge to %i \n", source_edge%ncs );
#endif
          }
          else {
            /* go around and find next intersection */
            target_edge_zero++;
            if ( target_edge_zero%nct == 0 ) trail ^= 1;
            else target_edge++;
#ifdef VERBOSE
            printf ("..... nothing, incremented target edge to %i \n", target_edge%nct );
#endif
          }
          continue;
        }

        if ( trail == TARGET ) {
          if ( point_in_cell ( edge_t.points[edgeVertex], source_cell[n] ) ) {
            action = polygon_add_vertex ( trail, intersect, n, edge_t.points[edgeVertex], polygons );
            if ( action == END_OF_POLYGON ) break;

            /* stay on trail and take next edge */
            target_edge++;
            target_edge_count++;
#ifdef VERBOSE
            printf ("..... incremented target edge to %i \n", target_edge%nct );
#endif
          }
          else {
            /* go around and find next intersection */
            source_edge_zero++;
            if ( source_edge_zero%ncs == 0 ) trail ^= 1;
            else source_edge++;
#ifdef VERBOSE
            printf ("..... nothing, incremented source edge to %i \n", source_edge%ncs );
#endif
          }
          continue;
        }

      } /* end if !intersect */

    }  /* end while */

    /* three points minimum */

    if ( polygons->partial_cell[n].M < 3 ) {
      polygon_zero ( polygons->partial_cell + n );
      continue;
    }

  } /* end loop over source cells */

}

/* ---------------------------------------------------- */

static int polygon_add_vertex ( int trail, int intersect, unsigned const n, struct point point, struct polygons *polygons  ) {

  unsigned m;

  m = polygons->partial_cell[n].M;

  if ( m > 0 )
    if ( equal_points(point,polygons->partial_cell[n].vertex[m-1]) ) return 0;

  if ( m > 1 )
    if ( equal_points(point,polygons->partial_cell[n].vertex[0]  ) ) return END_OF_POLYGON;

#ifdef VERBOSE
  if ( trail == SOURCE )
    printf ( "on source trail: add point to polygon %u : %i %f %f \n", intersect, m, point.lon, point.lat );
  else if ( trail == TARGET )
    printf ( "on target trail: add point to polygon %u : %i %f %f \n", intersect, m, point.lon, point.lat );
#endif

  polygons->partial_cell[n].M++;
  ENSURE_ARRAY_SIZE(polygons->partial_cell[n].vertex, polygons->partial_cell[n].maxM,
                    polygons->partial_cell[n].M);
  polygons->partial_cell[n].vertex[m] = point;
  return 0;
}

/* ---------------------------------------------------- */

static void init_polygon(struct polygon * polygon) {

  polygon->M = 0;
  polygon->maxM = 0;
  polygon->vertex = NULL;
}

/* ---------------------------------------------------- */

void polygons_init ( unsigned const N,
                     struct grid_cell * source_cell,
                     struct grid_cell target_cell,
                     struct polygons *polygons ) {

  ENSURE_ARRAY_SIZE ( polygons->target.vertex, polygons->target.maxM,
                      target_cell.num_corners );
  polygons->target.M = target_cell.num_corners;

  for (unsigned n = 0; n < target_cell.num_corners; n++) {

    polygons->target.vertex[n].lon = target_cell.coordinates_x[n];
    polygons->target.vertex[n].lat = target_cell.coordinates_y[n];
  }

  unsigned oldMaxPC = polygons->maxPC;

  ENSURE_ARRAY_SIZE(polygons->partial_cell, polygons->maxPC, N);

  unsigned i;

  for (i = 0; i < oldMaxPC; ++i)
    polygons->partial_cell[i].M = 0;

  for (; i < polygons->maxPC; ++i)
    init_polygon(polygons->partial_cell + i);
}

/* ---------------------------------------------------- */

static void polygon_zero ( struct polygon * polygon ) {
#ifdef VERBOSE
  printf ( "zero out polygon\n");
#endif
  polygon->M = 0;
}

/* ---------------------------------------------------- */

void polygon_create ( struct polygons *polygons ) {
  polygons->maxPC = 0;
  polygons->partial_cell = NULL;
  init_polygon(&polygons->target);
}

/* ---------------------------------------------------- */

void polygon_destroy ( struct polygons *polygons ) {

  unsigned n;

  for ( n = 0; n < polygons->maxPC; n++ )
    free(polygons->partial_cell[n].vertex);

  free(polygons->partial_cell);
  polygons->partial_cell = NULL;
  free(polygons->target.vertex);
  polygons->maxPC  = 0;
  init_polygon(&polygons->target);
}

/* ---------------------------------------------------- */

static int equal_points ( struct point point_a,  struct point point_b ) {

  /* required, otherwise we get intersections on vertices twice. */

  int ep = ( fabs(get_angle_deg(point_a.lon,point_b.lon)) < tol &&
             fabs(point_a.lat - point_b.lat)              < tol );

  /* special case for pole */

  int pp = ( fabs(fabs(point_a.lat)-90.0) < tol ) &&
           ( fabs(fabs(point_b.lat)-90.0) < tol );

  return (ep+pp) ;
}

/* ---------------------------------------------------- */

static void get_intersecting_edges ( struct grid_cell cell_a, struct grid_cell cell_b, unsigned * edge_index_a, unsigned * edge_index_b ) {

  struct point p[4], q[4];
  unsigned edge_marker[4];
  int intersect[4];

  struct edge edge_a, edge_b;

  unsigned n;

  unsigned index_a, index_b;
  unsigned intersection;

  unsigned nca = cell_a.num_corners;
  unsigned ncb = cell_b.num_corners;

  double old_dist = -1.0;
  double dist     = -1.0;

  for ( index_a = 0; index_a < nca; index_a++ ) {
    intersection = 0;
    for ( index_b = 0; index_b < ncb; index_b++ ) {

      edge_a.points[0].lon = cell_a.coordinates_x[index_a];
      edge_a.points[0].lat = cell_a.coordinates_y[index_a];
      edge_a.points[1].lon = cell_a.coordinates_x[(index_a+1)%nca];
      edge_a.points[1].lat = cell_a.coordinates_y[(index_a+1)%nca];
      edge_b.points[0].lon = cell_b.coordinates_x[index_b];
      edge_b.points[0].lat = cell_b.coordinates_y[index_b];
      edge_b.points[1].lon = cell_b.coordinates_x[(index_b+1)%ncb];
      edge_b.points[1].lat = cell_b.coordinates_y[(index_b+1)%ncb];

      // store all intersections of edge_a

      intersect[intersection] = gcxgc ( edge_a, edge_b, &p[intersection], &q[intersection]);

      if ( (intersect[intersection] & p_intersection) == p_intersection ||
           (intersect[intersection] & q_intersection) == q_intersection ) {

        // do not use pole points as starting point

	if ( ( ( (intersect[intersection] & p_intersection) == p_intersection ) &&
	       ( fabs(fabs(p[intersection].lat)-90.0) > tol ) ) ||
             ( ( (intersect[intersection] & q_intersection) == q_intersection ) &&
               ( fabs(fabs(q[intersection].lat)-90.0) > tol ) ) )

        edge_marker[intersection] = index_b;
        intersection++;
      }
    }

    // if edge a is intersecting find intersection which is closest
    // to the start vertex of edge a and give back the respective edge b.

    if ( intersection == 1 ) {
      // one intersection only, we are done
      * edge_index_a = index_a;
      * edge_index_b = edge_marker[0];
      return;
    }
    else if ( intersection > 1 ) {

      * edge_index_a = index_a;
      * edge_index_b = edge_marker[0];

      for ( n = 0; n < intersection; ++n ) {

        old_dist = dist;

        if ( (intersect[n] & p_intersection) == p_intersection ) dist = distance ( edge_a.points[0], p[n] );
        if ( (intersect[n] & q_intersection) == q_intersection ) dist = distance ( edge_a.points[0], q[n] );

        if ( n > 0 && dist < old_dist ) * edge_index_b = edge_marker[n];
      }
      return;
    }
  }
  * edge_index_a = index_a;
  * edge_index_b = index_b;
}

/* ---------------------------------------------------- */

void correct_weights ( unsigned nSourceCells, double * weight ) {

  static unsigned maxIter = 10; // number of iterations to get better accuracy of the weights
  static double const tol = 1.0e-15;

  unsigned n;
  unsigned iter;

  double weight_diff;
  double weight_sum;

  for ( iter = 0; iter < maxIter; iter++ ) {

    weight_sum = 0.0;

    if ( iter == 0 ) {
      for ( n = 0; n < nSourceCells; n++ ) {
        weight_sum += weight[n];
      }
    }
    else {
      for ( n = 0; n < nSourceCells; n++ ) {
        weight[n] += weight[n] * weight_diff;
        weight_sum += weight[n];
      }
    }
    weight_diff = 1.0 - weight_sum;
#ifdef VERBOSE
    printf ("weight sum is %.15f \n", weight_sum); 
    printf ("weights are   %.15f %.15f %.15f  %.15f \n", weight[0],weight[1],weight[2],weight[3] ); 
#endif
    if ( fabs(weight_diff) < tol ) break;
  }
  if ( fabs(weight_diff) > tol ) {
#ifdef VERBOSE
    printf ("weight sum is %.15f \n", weight_sum);
#endif
  }
}

/* ---------------------------------------------------- */

double distance ( struct point a, struct point b ) {
  double dist = acos( sin(a.lat*rad)*sin(b.lat*rad) + cos(a.lat*rad)*cos(b.lat*rad)*cos(b.lon*rad-a.lon*rad) );
  return dist;
}
