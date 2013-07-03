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

static int const edgeVertex = 1;

struct point_list_element {

  double vec_coords[3];
  struct point_list_element * next;
};

struct point_list {

  struct point_list_element * first;
  struct point_list_element * last;
  struct point_list_element * free_elements;
};

/* internal helper routines for working with linked lists of points */

static void init_point_list(struct point_list * list);

static void reset_point_list(struct point_list * list);

static void generate_point_list(struct point_list * list, struct grid_cell cell);

static struct point_list_element *
get_free_point_list_element(struct point_list * list);

static void remove_point(struct point_list * list,
                         struct point_list_element * element);

static void free_point_list(struct point_list * list);

static unsigned get_cell_points_ordering(struct point_list * cell);

static void generate_overlap_cell(struct point_list * list,
                                  struct grid_cell * cell);

/* ------------------------- */

void compute_overlap_areas(unsigned N,
                           struct grid_cell * source_cell,
                           struct grid_cell target_cell,
                           double * partial_areas) {

  static struct grid_cell * overlap_buffer = NULL;
  static unsigned overlap_buffer_size = 0;

  // ensure that there are enough buffer cells

  if (overlap_buffer_size < N) {

    unsigned old_overlap_buffer_size = overlap_buffer_size;

    ENSURE_ARRAY_SIZE(overlap_buffer, overlap_buffer_size, N);

    for (; old_overlap_buffer_size < overlap_buffer_size;
         ++old_overlap_buffer_size)
      init_grid_cell(overlap_buffer + old_overlap_buffer_size);
  }

  /* Do the clipping and get the cell for the overlapping area */

  cell_clipping ( N, source_cell, target_cell, overlap_buffer);

  /* Get the partial areas for the overlapping regions */

  for (unsigned n = 0; n < N; n++) {
    partial_areas[n] = huiliers_area (overlap_buffer[n]);
    free_grid_cell(overlap_buffer + n);
  }

#ifdef VERBOSE
  for (unsigned n = 0; n < N; n++)
    printf("overlap area : %lf\n", partial_areas[n]);
#endif
}

/* ------------------------- */

static void crossproduct (double a[], double b[], double cross[]) {

/* cross-product in cartesian coordinates */

  cross[0] = a[1] * b[2] - a[2] * b[1];
  cross[1] = a[2] * b[0] - a[0] * b[2];
  cross[2] = a[0] * b[1] - a[1] * b[0];
}

static double dotproduct(double a[], double b[]) {

  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void compute_norm_vector(double a[], double b[], double norm[]) {

  crossproduct(a, b, norm);

  if ((fabs(norm[0]) < tol) &&
      (fabs(norm[1]) < tol) &&
      (fabs(norm[2]) < tol))
    abort_message("ERROR: a and b are identical -> no norm vector\n",
                  __FILE__, __LINE__);

  double scale = 1.0 / sqrt(norm[0] * norm[0] + norm[1] * norm[1] + norm[2] * norm[2]);

  norm[0] *= scale;
  norm[1] *= scale;
  norm[2] *= scale;
}

/**
 * Determines whether a given point is on a hemisphere that is defined by a plane
 * through the middle of the sphere.\n
 * The plane is defined by its norm vector.
 * @param[in] point point to be checked
 * @param[in] norm_vec norm vector of the plane dividing the sphere
 * @param[in] cell_points_ordering defines which hemisphere is "inside"
 * @returns  0 if the point is not inside the hemisphere
 *           1 if the point is inside the hemisphere
 *           2 if the point is in the plane
 */
static unsigned is_inside(double point[], double norm_vec[],
                          unsigned cell_points_ordering) {

  double dot;

  // the product is defined as follows
  // a * b = |a| * |b| * cos(alpha)
  // where alpha is the angle between a and b

  dot = dotproduct(point, norm_vec);

  // if the point is on the line
  if (fabs(dot) < tol)
    return 2;

  return (dot < 0) ^ cell_points_ordering;
}

/**
 * cell clipping using Sutherland–Hodgman algorithm;
 */
void cell_clipping(unsigned N,
                   struct grid_cell * source_cell,
                   struct grid_cell target_cell,
                   struct grid_cell * overlap_buffer) {

  unsigned ncs;               /* number of vertices of source cell */
  unsigned nct;               /* number of vertices of target cell */

  struct point_list target_list, source_list;

  unsigned target_ordering; /* ordering of target cell corners */

  double * norm_vec; /* norm vector for temporary target edge plane */

  nct = target_cell.num_corners;

  norm_vec = malloc(3 * nct * sizeof(*norm_vec));

  // generate point list for target cell (clip cell)
  init_point_list(&target_list);
  generate_point_list(&target_list, target_cell);

  struct point_list_element * curr_tgt_point = target_list.first;
  struct point_list_element * prev_tgt_point = target_list.last;

  // compute norm vectors for all edges
  for (unsigned i = 0; i < nct; ++i) {
    compute_norm_vector(prev_tgt_point->vec_coords, curr_tgt_point->vec_coords,
                        norm_vec + 3 * i);
    prev_tgt_point = curr_tgt_point;
    curr_tgt_point = curr_tgt_point->next;
  }

  // compute target direction
  target_ordering = get_cell_points_ordering(&target_list);

  init_point_list(&source_list);

  // for all source cells
  for (unsigned n = 0; n < N; n++ ) {

    ncs = source_cell[n].num_corners;

    if (ncs < 3)
      continue;

    // generate point list for current source list
    generate_point_list(&source_list, source_cell[n]);

    curr_tgt_point = target_list.first;
    prev_tgt_point = target_list.last;

    for (int i = 0; i < nct; ++i) {

      struct point_list_element * curr_src_point = source_list.first;
      struct point_list_element * prev_src_point = source_list.last;

      unsigned prev_is_inside, curr_is_inside;

      prev_is_inside = is_inside(prev_src_point->vec_coords, norm_vec + 3 * i,
                                 target_ordering);

      // for all edges of the target cell
      //! \todo keep edge type information
      do {

        curr_is_inside = is_inside(curr_src_point->vec_coords, norm_vec + 3 * i,
                                   target_ordering);

        if ((((curr_is_inside == 0) && (prev_is_inside != 0)) ||
             ((curr_is_inside != 0) && (prev_is_inside == 0))) &&
             ((curr_is_inside != 2) && (prev_is_inside != 2))){

          double p[3], q[3];
          int intersect;

          struct point_list_element * intersect_point;

          if (prev_is_inside ||
              (curr_is_inside && (prev_src_point == source_list.last))) {

            intersect_point = get_free_point_list_element(&source_list);
            prev_src_point->next = intersect_point;
            intersect_point->next = curr_src_point;

            if (prev_src_point == source_list.last)
              source_list.last = intersect_point;

          } else
            intersect_point = prev_src_point;

          // get intersection point
          intersect = gcxgc_vec(prev_src_point->vec_coords,
                                curr_src_point->vec_coords,
                                prev_tgt_point->vec_coords,
                                curr_tgt_point->vec_coords,
                                p, q);

          // if both edges are on an identical great circle
          if (intersect & (1 << 4))
            abort_message("ERROR: edges on identical great circle, this case should"
                          " have been handled somewhere else\n", __FILE__, __LINE__);

          // if p is on the source edge
          if (intersect | (1 << 0)) {

            intersect_point->vec_coords[0] = p[0];
            intersect_point->vec_coords[1] = p[1];
            intersect_point->vec_coords[2] = p[2];

          // if q is on the source edge
          } else if (intersect | (1 << 1)) {

            intersect_point->vec_coords[0] = q[0];
            intersect_point->vec_coords[1] = q[1];
            intersect_point->vec_coords[2] = q[2];

          } else
            abort_message("ERROR: no intersection with source edge was found\n",
                          __FILE__, __LINE__);

        } else {

          // we cannot delete the last point, because we need him for the last iteration
          if (!prev_is_inside && (prev_src_point != source_list.last))
            // remove prev_point
            remove_point(&source_list, prev_src_point);

          // if we now have a cell with only two corners
          if ((source_list.first != NULL) &&
              (source_list.first->next == source_list.last))
            reset_point_list(&source_list);
        }

        prev_src_point = curr_src_point;
        curr_src_point = curr_src_point->next;
        prev_is_inside = curr_is_inside;

      } while ((prev_src_point != source_list.last) &&
               (source_list.first != NULL));

      // if the last point is not inside, we can delete him here
      if (!prev_is_inside)
        remove_point(&source_list, prev_src_point);

      // if we now have a cell with only two corners
      if ((source_list.first != NULL) &&
          (source_list.first->next == source_list.last))
        reset_point_list(&source_list);

      // if there are no more corners in the source cell
      if (source_list.first == NULL) break;

      prev_tgt_point = curr_tgt_point;
      curr_tgt_point = curr_tgt_point->next;
    }

    if (source_list.first != NULL)
      generate_overlap_cell(&source_list, overlap_buffer + n);
  }

  free(norm_vec);
  free_point_list(&source_list);
  free_point_list(&target_list);
}

/* ---------------------------------------------------- */

void correct_weights ( unsigned nSourceCells, double * weight ) {

  static unsigned maxIter = 10; // number of iterations to get better accuracy of the weights
  static double const tol = 1.0e-15;

  unsigned n;
  unsigned iter;

  double weight_diff;

  for ( iter = 1; iter < maxIter; iter++ ) {

    weight_diff = 1.0;

    for ( n = 0; n < nSourceCells; n++ )
      weight_diff -= weight[n];

#ifdef VERBOSE
    printf ("weight sum is %.15f \n", weight_sum); 
    printf ("weights are  "); 
    for (unsigned i = 0; i < nSourceCells; ++i)
      printf (" %.15f", weight[i]); 
    printf("\n");
#endif

    if ( fabs(weight_diff) < tol ) break;

    for ( n = 0; n < nSourceCells; n++ )
      weight[n] += weight[n] * weight_diff;
  }
#ifdef VERBOSE
  if ( fabs(weight_diff) > tol )
    printf ("weight sum is %.15f \n", weight_sum);
#endif
}

/* ---------------------------------------------------- */

static unsigned get_cell_points_ordering(struct point_list * cell) {

  if ((cell->first == NULL) || (cell->first == cell->last))
    abort_message("ERROR: invalid cell\n", __FILE__, __LINE__);

  double norm_vec[3];
  struct point_list_element * curr = cell->first;

  compute_norm_vector(curr->vec_coords, curr->next->vec_coords, norm_vec);

  curr = curr->next;

  if (curr->next == cell->first)
    abort_message("ERROR: invalid cell\n", __FILE__, __LINE__);

  do {
    curr = curr->next;

    double dot = dotproduct(curr->vec_coords, norm_vec);

    if (fabs(dot) > tol)
      return dot > 0;

  } while (curr != cell->first);

  abort_message("ERROR: could not determine order of points in cell\n",
                __FILE__, __LINE__);

  return -1;
}

static void init_point_list(struct point_list * list) {

  list->first = NULL;
  list->last = NULL;
  list->free_elements = NULL;
}

static void reset_point_list(struct point_list * list) {

  if (list->first != NULL) {

    list->last->next = list->free_elements;
    list->free_elements = list->first;

    list->first = NULL;
    list->last = NULL;
  } else
    list->last = NULL;
}

static void generate_point_list(struct point_list * list,
                                struct grid_cell cell) {

  /** \todo allow all types of edges -> convert if necessary*/

  reset_point_list(list);

  if (cell.num_corners == 0) return;

  // check all edges for lat circles

  // if there is a lat circle edge

    // copy grid cell

    // convert grid cell
    // convert_grid_cell_edges_to_gc(cell);

  struct point_list_element * curr = get_free_point_list_element(list);

  list->first = curr;
  LLtoXYZ(cell.coordinates_x[0], cell.coordinates_y[0], curr->vec_coords);

  for (unsigned i = 1; i < cell.num_corners; ++i) {

    double vec_coords[3];

    LLtoXYZ(cell.coordinates_x[i], cell.coordinates_y[i], vec_coords);

    // if the new point is identical to the first or the previous one
    // -> ignore it (might happen at pole corners)
    if ((fabs(list->first->vec_coords[0] - vec_coords[0]) < tol &&
         fabs(list->first->vec_coords[1] - vec_coords[1]) < tol &&
         fabs(list->first->vec_coords[2] - vec_coords[2]) < tol) ||
        (fabs(curr->vec_coords[0] - vec_coords[0]) < tol &&
         fabs(curr->vec_coords[1] - vec_coords[1]) < tol &&
         fabs(curr->vec_coords[2] - vec_coords[2]) < tol))
      continue;

    curr->next = get_free_point_list_element(list);
    curr = curr->next;

    curr->vec_coords[0] = vec_coords[0];
    curr->vec_coords[1] = vec_coords[1];
    curr->vec_coords[2] = vec_coords[2];
  }

  curr->next = list->first;
  list->last = curr;
}

static struct point_list_element *
get_free_point_list_element(struct point_list * list) {

  struct point_list_element * element;

  if (list->free_elements == NULL) {

    for (int i = 0; i < 7; ++i) {

      element = malloc(1 * sizeof(*element));

      element->next = list->free_elements;
      list->free_elements = element;
    }

    element = malloc(1 * sizeof(*element));

  } else {

    element = list->free_elements;
    list->free_elements = list->free_elements->next;
  }

  element->next = NULL;

  return element;
}

static void remove_point(struct point_list * list,
                         struct point_list_element * element) {

  if (list->first == NULL) return;

  struct point_list_element * curr = list->first;

  while (curr->next != element) curr = curr->next;

  if (element == list->first) list->first = list->first->next;
  if (element == list->last) list->last = curr;

  // list is now empty
  if (list->first == element) {

    list->first = NULL;
    list->last = NULL;
  }

  curr->next = element->next;

  element->next = list->free_elements;
  list->free_elements = element;
}

static void free_point_list(struct point_list * list) {

  struct point_list_element * element;

  if (list->first != NULL) {

    list->last->next = NULL;

    while (list->first != NULL) {

      element = list->first;
      list->first = element->next;
      free(element);
    }
  }

  while (list->free_elements != NULL) {

    element = list->free_elements;
    list->free_elements = element->next;
    free(element);
  }

  list->first = NULL;
  list->last = NULL;
  list->free_elements = NULL;
}

//! returns number of edges/corners
static unsigned remove_zero_length_edges(struct point_list * list) {

#define DOT_PRODUCT(a,b) (a->vec_coords[0] * b->vec_coords[0] + \
                          a->vec_coords[1] * b->vec_coords[1] + \
                          a->vec_coords[2] * b->vec_coords[2])

  struct point_list_element * curr = list->first;

  if (curr == NULL) return 0;

  unsigned num_edges = 1;

  while (curr != list->last) {

    curr = curr->next;
    num_edges++;
  } 

  for (unsigned i = 0; i < num_edges; ++i) {

    // if both points are nearly identical (angle between them is very small)
    if (acos(DOT_PRODUCT(curr, curr->next)) < tol) {

      remove_point(list, curr->next);
      num_edges--;

    } else
      curr = curr->next;

  }

  // if there is only one point
  if (list->first != NULL && list->first == list->last) {

    remove_point(list, list->first);
    num_edges = 0;
  }

  return num_edges;
}

static void generate_overlap_cell(struct point_list * list,
                                  struct grid_cell * cell) {

  //! \todo test whether all points of the cell are on a single
  //!       great circle --> empty cell

  unsigned num_edges = remove_zero_length_edges(list);
  
  if (num_edges < 3) {

    reset_point_list(list);
    return;
  }

  cell->coordinates_x = malloc(num_edges * sizeof(*cell->coordinates_x));
  cell->coordinates_y = malloc(num_edges * sizeof(*cell->coordinates_y));
  cell->edge_type = malloc(num_edges * sizeof(*cell->edge_type));
  cell->num_corners = num_edges;

  struct point_list_element * curr = list->first;

  for (unsigned i = 0; i < num_edges; ++i) {

    struct point p;

    XYZtoLL(curr->vec_coords, &p);

    cell->coordinates_x[i] = p.lon;
    cell->coordinates_y[i] = p.lat;
    cell->edge_type[i] = GREAT_CIRCLE;

    curr = curr->next;
  }
}
