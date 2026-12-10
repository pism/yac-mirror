// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * \file check_overlap.c
 * \brief point in cell test (\ref point_in_cell_docu)
 */

/**
 * \page point_in_cell_docu Point in Cell Algorithm
 *
 * \ref yac_point_in_cell and \ref yac_point_in_cell2 check whether a point
 * is within a cell. Cell edges can be great circles, circles of longitude,
 * or circles of latitude (\ref yac_edge_type). Points on an edge or a
 * corner are within the cell (up to a tolerance), so a point on an edge
 * shared by two cells is within both of them. The bounding circle of the
 * cell has to be below 90 degree (aborts otherwise).
 *
 * \section point_in_cell_dispatch Selection of the algorithm
 *
 * \dot "Selection of the algorithm (boxes with a link: algorithms)"
 * digraph point_in_cell_dispatch {
 *   rankdir=TB;
 *   node [fontname="arial", fontsize=10];
 *   edge [fontname="arial", fontsize=9];
 *
 *   node [shape=diamond, style="", margin="0.05,0.02"];
 *   bnd    [label="in bounding\ncircle?"];
 *   corner [label="on a corner?"];
 *   lat    [label="circle of\nlatitude edge?"];
 *   num    [label="number of\ncorners"];
 *   convex [label="convex?"];
 *   small  [label="bounding circle\nbelow 45 degree?"];
 *
 *   node [shape=box, style="rounded,filled", fillcolor=lightgreen];
 *   planes [label="edge plane test", URL="\ref point_in_cell_planes"];
 *   anti   [label="half great circle\n(crossing signs)",
 *           URL="\ref point_in_cell_antipode"];
 *   merid  [label="meridian arc\n(intersections)",
 *           URL="\ref point_in_cell_meridian"];
 *
 *   node [shape=box, style="filled", fillcolor=lightgrey];
 *   outside [label="outside"];
 *   inside  [label="inside"];
 *
 *   bnd -> outside [label="no"];
 *   bnd -> corner [label="yes"];
 *   corner -> inside [label="yes"];
 *   corner -> lat [label="no"];
 *   lat -> merid [label="yes"];
 *   lat -> num [label="no"];
 *   num -> planes [label="3"];
 *   num -> convex [label="4"];
 *   num -> small [label="more"];
 *   convex -> planes [label="yes"];
 *   convex -> small [label="no or\ndegenerated"];
 *   small -> anti [label="yes"];
 *   small -> merid [label="no"];
 * }
 * \enddot
 *
 * - bounding circle: \ref yac_point_in_cell computes it,
 *   \ref yac_point_in_cell2 takes it as an argument; below 90 degree, so
 *   it contains at most one of two antipodal points
 * - circle of latitude edge: circles of longitude are great circles
 * - small great circle cell: no circle of latitude edges and a bounding
 *   circle below 45 degree; all its corners are pairwise less than
 *   90 degree apart
 * - on a corner: within `1e-12`, `yac_angle_tol` for the meridian arc
 * - cost per cell: edge plane test < half great circle < meridian arc;
 *   the selection takes the cheapest algorithm applicable to the cell
 *
 * \section point_in_cell_planes Edge plane test
 *
 * Triangles and convex quads with great circle edges:
 * - inside: point on the inner side of the great circles of all edges,
 *   or within `1e-12` (sine of the angle) of them
 * - inner side: side of the remaining corners
 * - convex quad: each corner on the same side of the great circles of the
 *   two edges not containing it (corners within `1e-12` of such a
 *   great circle count for either side)
 * - quad with edges shorter than `1e-12`, or not convex: half great
 *   circle (small cells) or meridian arc
 * - triangle with edges shorter than `yac_angle_tol`: point within
 *   `yac_angle_tol` of the remaining edge or corner
 *
 * \section point_in_cell_rays Ray casting
 *
 * Both remaining algorithms follow a ray from the point to a point outside
 * of the cell (end of the ray) and count how often it crosses the boundary
 * of the cell. Points on an edge or a corner are inside.
 * - half great circle: ray from the point to its antipode
 *   - ray given by two great circle normal vectors
 *   - crossings from the sides of the corners relative to them, without
 *     intersections of the edges with the ray
 *   - great circle edges and small cells only
 * - meridian arc: ray from the point to a pole
 *   - robust general solution, supports all edge types
 *   - intersections of the edges with the ray
 *
 * \subsection point_in_cell_antipode Half great circle (crossing signs)
 *
 * Small great circle cells:
 * - end of the ray: antipode of the point (outside of the bounding circle
 *   below 45 degree)
 * - ray: half of a great circle from the point to its antipode; of all
 *   such great circles the one through the coordinate axis least aligned
 *   with the point (depends on the point only; its normal vector is exact
 *   up to the normalisation)
 * - plane X: great circle of the ray; plane Y: great circle through the
 *   point orthogonal to plane X, separates the ray from the other half of
 *   plane X
 * - each corner is classified once: left of, right of, or on plane X
 *   (within `1e-12`), and in front of or behind the point (side of
 *   plane Y)
 * - an edge with its corners on different sides crosses plane X; the side
 *   of the edge's great circle on which the point lies tells whether the
 *   crossing is in front of the point (on the ray), without computing the
 *   crossing
 * - crossings count with their direction (+1 or -1); inside: nonzero sum
 * - a corner on the ray counts half for each of its two edges: once if the
 *   boundary passes through the ray at this corner, zero if it only touches
 *   the ray; both edges use the same classification of the corner, so they
 *   cannot disagree about it
 * - point within `1e-12` of an edge: inside
 *
 * Rounding errors stay far below `1e-12` radian. Two cells sharing an edge
 * use the same ray for a point and classify their shared corners
 * identically, and the sign of the side of the edge's great circle is
 * exact, so the shared edge contributes opposite counts to the two cells.
 * A point is therefore within at least one of them, and within both only
 * if it is within about `1e-12` of the edge.
 *
 * \subsection point_in_cell_meridian Meridian arc (intersections)
 *
 * All other cells, including those with circle of latitude edges:
 * - end of the ray: the pole of the other hemisphere, or of the same
 *   hemisphere if the other one is within the bounding circle; point on a
 *   pole: (1, 0, 0), or (-1, 0, 0) if (1, 0, 0) is within the bounding
 *   circle (of two antipodal points at most one is within the bounding
 *   circle below 90 degree)
 * - ray: arc of the meridian (circle of longitude edge) from the point to
 *   the end of the ray
 * - crossings: intersections of the edges with the ray
 *   (\ref yac_intersect_vec), counted without direction; inside: odd number
 * - intersection identical to the point: inside
 * - ray through a corner: both edges at the corner intersect the ray there;
 *   each decides from its own direction along the equator, together they
 *   count once if the boundary passes through the ray and zero if it only
 *   touches it
 * - point on a circle of longitude edge: inside
 *
 * \section point_in_cell_tolerances Tolerances
 *
 * - `yac_angle_tol` (`1e-9`): triangles with short edges, corners and
 *   intersections of the meridian arc
 * - `1e-12`: corners (all other cells), edge plane test, edges of the
 *   half great circle, ends of the edges and of the ray in the meridian
 *   arc
 */

#include <stdlib.h>
#include <math.h>
#include "utils_core.h"
#include "geometry.h"
#include "grids/grid_cell.h"

static double const tol = 1.0e-12;

// returns the direction of the given edge along the equator
// switching the points a and b of the edge give the following result:
// a->b == -(b-a)
// (exeption: if the edge is a meridian the result in always 0)
static inline int edge_direction(double * a, double * b) {

   double cross_ab_2 = a[0] * b[1] - a[1] * b[0];

   return (cross_ab_2 > - tol) - (cross_ab_2 < tol);
}

static int point_in_cell_generic(
  double point_coords[3], struct yac_grid_cell cell,
  struct bounding_circle * bnd_circle) {

   // point on a corner of the cell (within yac_angle_tol); the
   // intersection tests below fail for points this close to a corner
   for (size_t i = 0; i < cell.num_corners; ++i) {
      if (points_are_identically(point_coords, cell.coordinates_xyz[i])) {
         return 1;
      }
   }

   // end of the ray: outside of the bounding circle and thus of the cell;
   // of two antipodal candidates at most one is within the bounding
   // circle (below 90 degree, see yac_point_in_cell2)
   double second_point[3] = {0.0, 0.0, 0.0};

   // point on a pole: (1, 0, 0) or (-1, 0, 0)
   if (fabs(fabs(point_coords[2]) - 1.0) < tol) {
      second_point[0] = 1.0;
      if (yac_point_in_bounding_circle_vec(second_point, bnd_circle)) {
         second_point[0] = -1.0;
      }
   // pole of the other hemisphere, or of the same one
   } else {
      second_point[2] = (point_coords[2] > 0.0) ? -1.0 : 1.0;
      if (yac_point_in_bounding_circle_vec(second_point, bnd_circle)) {
         second_point[2] = -second_point[2];
      }
   }

   int through_cell_corner;
   int edge_crossings;
   through_cell_corner = 0;
   edge_crossings = 0;

   // for all edges of cell
   for (size_t i = 0; i < cell.num_corners; ++i) {

      double * a = cell.coordinates_xyz[i];
      double * b = cell.coordinates_xyz[(i+1)%cell.num_corners];

      int ret_value;
      double p[3], q[3];

      ret_value = yac_intersect_vec(cell.edge_type[i], a, b, YAC_LON_CIRCLE_EDGE,
                                    point_coords, second_point, p, q);

      // if both edges do not intersect
      if ((ret_value == -1) || (ret_value == 0)) continue;

      // if an intersection on the cell edge is the point itself
      // (independent of whether it is on the point edge)
      if (((ret_value & (1 << 0)) &&
           points_are_identically(point_coords, p)) ||
          ((ret_value & (1 << 1)) &&
           points_are_identically(point_coords, q))) {
         return 1;
      }

      // if p is not the intersection point of both edges
      if ((ret_value & ((1 << 0) + (1 << 2))) != (1 << 0) + (1 << 2)) {

         // if q is the intersection point of both edges
         if ((ret_value & ((1 << 1) + (1 << 3))) == (1 << 1) + (1 << 3))
            p[0] = q[0], p[1] = q[1], p[2] = q[2];
         else
            continue;
      }

      //----------
      // in case the point edge goes through a endpoint of a cell edge
      // there are three special cases that need to be taken care of:
      // 1: the cell is concave an the point edge only touched an inner corner of the cell -> does not switch in/outside
      // 2: the point edge only touched an outer corner of the cell -> does not switch in/outside
      // 3: the point edge entered/left the cell through a corner -> switch in/outside
      //---------
      if ((points_are_identically(p, a)) ||
          (points_are_identically(p, b))) {

         // check the direction of the cell edge (edge can have a positive or
         // negative direction in terms of longitudes)
         // each cell endpoint is checked twice (for each adjacent edge)
         // If the direction for two adjacent edges sharing an endpoint that
         // is crossed by the point edge, then the related endpoint
         // intersection can be classified as case 3.
         // case 1 and 2 result in no change to through_cell_corner
         // case 3 result in an in/decrease of through_cell_corner by 2

         through_cell_corner += edge_direction(a, b);
      } else {

         //standard case -> we crossed an edge
         edge_crossings++;
      }
   } // (j = 0; j < cell.num_corners; ++j)

   edge_crossings += through_cell_corner / 2;

   // if we have an odd number of edge crossings -> point was inside cell
   // or the point was directly on an longitude edge
   return ( (edge_crossings & 1) || (through_cell_corner & 1) );
}

//! angular tolerance of point_in_cell_great_circle (radian)
static double const gc_tol = 1.0e-12;

//! position of a cell corner relative to the planes X and Y of the ray
struct corner_pos {
   double dist_x; //!< signed distance to plane X
   double dist_y; //!< signed distance to plane Y
   int rel_x;     //!< side of X within gc_tol: +1 above, 0 on, -1 below
   int rel_y;     //!< exact side of Y: +1 above, 0 on, -1 below
};

static inline double dotproduct_3d(double const a[3], double const b[3]) {

   return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

//! classifies a cell corner relative to the planes of the ray
//! @param[in]  n_x    unit normal vector of plane X (great circle of the
//!                    ray)
//! @param[in]  n_y    unit normal vector of plane Y (great circle through
//!                    the point orthogonal to plane X; positive side: ray)
//! @param[in]  corner cell corner (unit vector)
//! @param[out] pos    position of the corner:
//!                    - dist_x, dist_y: dot products with n_x and n_y
//!                      (sine of the angle between corner and plane)
//!                    - rel_x: side of plane X, 0 within gc_tol
//!                    - rel_y: exact side of plane Y
//! @remark rel_x == 0 implies rel_y != 0 (corner on the ray or on the
//!         other half of plane X): planes X and Y meet only at the point
//!         (corner check in yac_point_in_cell2) and at its antipode
//!         (bounding circle below 45 degree)
static inline void locate_corner(
  double const n_x[3], double const n_y[3], double const corner[3],
  struct corner_pos * pos) {

   pos->dist_x = dotproduct_3d(n_x, corner);
   pos->dist_y = dotproduct_3d(n_y, corner);
   pos->rel_x = (pos->dist_x > gc_tol) - (pos->dist_x < -gc_tol);
   pos->rel_y = (pos->dist_y > 0.0) - (pos->dist_y < 0.0);
}

// contribution of the great circle edge (p, q) to the directional
// crossing count; sets on_edge if the point is on the edge
static int gc_edge_contribution(
  struct corner_pos const * p, struct corner_pos const * q, int * on_edge) {

   // both corners on the same side of plane X (outside of gc_tol): no
   // crossing, and the point is not on the edge (p' . q' < 0 below puts
   // the foot of the point on the edge between p and q, more than gc_tol
   // away from plane X)
   if ((p->rel_x == q->rel_x) && (p->rel_x != 0)) return 0;

   // p', q': projections of the corners onto the plane orthogonal to the
   // point (coordinates dist_y, dist_x; the point projects onto the origin)
   // det = p' x q' = dot(point, p x q): zero iff the point is on the great
   // circle of the edge (this circle projects onto the line through p', q')
   double det = det2_kahan(q->dist_x, p->dist_x, q->dist_y, p->dist_y);
   double pq_y = q->dist_y - p->dist_y;
   double pq_x = q->dist_x - p->dist_x;

   // point on the edge:
   //   - |det| / |q' - p'| <= gc_tol: line through p' and q' within gc_tol
   //     of the origin; accepted angle between point and great circle of
   //     the edge (|det| / |p x q|): gc_tol * |q' - p'| / |p x q|, from
   //     gc_tol to about sqrt(2) gc_tol for edges shorter than 90 degree
   //   - p' . q' < 0: p' and q' on opposite sides of the origin, i.e. point
   //     between p and q (not its antipode: all corners less than 90 degree
   //     away from the point)
   if ((det * det <= gc_tol * gc_tol * (pq_y * pq_y + pq_x * pq_x)) &&
       (p->dist_y * q->dist_y + p->dist_x * q->dist_x < 0.0)) {
      *on_edge = 1;
      return 0;
   }

   // edge in plane X with its corners on opposite half-rays:
   // covered by the check above (corners more than gc_tol away from the
   // point, see yac_point_in_cell2)
   // if ((p->rel_x == 0) && (q->rel_x == 0) && (p->rel_y != q->rel_y)) {
   //    *on_edge = 1;
   //    return 0;
   // }

   // edge in plane X (point not on it, see above): no crossing
   if ((p->rel_x == 0) && (q->rel_x == 0)) return 0;

   int d = q->rel_x - p->rel_x;

   // both corners on the same side of plane Y -> crossing on that side
   // (crossing: positive combination of p and q)
   if ((p->rel_y < 0) && (q->rel_y < 0)) return 0;
   if ((p->rel_y > 0) && (q->rel_y > 0)) return d;

   // crossing at a corner in plane X -> its side of plane Y
   if ((p->rel_x == 0) || (q->rel_x == 0)) {
      struct corner_pos const * k = (p->rel_x == 0) ? p : q;
      // corner in plane X and plane Y (corner within gc_tol of the
      // point): excluded by the corner check in yac_point_in_cell2
      // if (k->rel_y == 0) {
      //    *on_edge = 1;
      //    return 0;
      // }
      return (k->rel_y > 0) ? d : 0;
   }

   // crossing in front of the point (x = dist_x, y = dist_y; corners on
   // opposite sides of plane X, not on the same side of plane Y;
   // rel_x(q) = sign(x_q)):
   //   - I = x_q * p - x_p * q: in the plane of the edge and in plane X
   //   - crossing on the edge: C = sign(x_q) * I = |x_q| * p + |x_p| * q
   //   - C on the ray <=> dot(nY, C) > 0, with
   //     dot(nY, I) = x_q * y_p - x_p * y_q = det
   //   => rel_x(q) * det > 0
   return ((double)q->rel_x * det > 0.0) ? d : 0;
}

// point in cell test for cells with great circle edges only
// (signed crossing count along a half great circle):
//   - requires a bounding circle below 45 degree containing the point
//     (corners at least 90 degree away from the antipode) and the point
//     more than gc_tol away from all corners
//   - ray: half great circle from the point to its antipode through the
//     coordinate axis least aligned with the point (plane X), counted half
//     selected by plane Y (orthogonal to plane X, containing the point)
//   - corners classified once relative to both planes
//   - points within gc_tol of an edge are inside
static int point_in_cell_great_circle(
  double const point_coords[3], struct yac_grid_cell cell) {

   size_t num_corners = cell.num_corners;
   double const * a = point_coords;

   // n_x = normalise(point x e_k), e_k: coordinate axis least aligned with
   // the point (|point x e_k|^2 >= 2/3, exact before the normalisation);
   // n_y = n_x x point
   double n_x[3], n_y[3];
   if ((fabs(a[0]) <= fabs(a[1])) && (fabs(a[0]) <= fabs(a[2]))) {
      n_x[0] = 0.0;
      n_x[1] = a[2];
      n_x[2] = -a[1];
   } else if (fabs(a[1]) <= fabs(a[2])) {
      n_x[0] = -a[2];
      n_x[1] = 0.0;
      n_x[2] = a[0];
   } else {
      n_x[0] = a[1];
      n_x[1] = -a[0];
      n_x[2] = 0.0;
   }
   normalise_vector(n_x);
   crossproduct_kahan(n_x, point_coords, n_y);

   // directional crossing count: +-2 per crossing, +-1 per half-step at
   // a corner in plane X; nonzero <=> point inside
   int sum = 0;
   struct corner_pos prev;
   locate_corner(n_x, n_y, cell.coordinates_xyz[num_corners - 1], &prev);

   for (size_t i = 0; i < num_corners; ++i) {

      struct corner_pos next;
      locate_corner(n_x, n_y, cell.coordinates_xyz[i], &next);

      int on_edge = 0;
      sum += gc_edge_contribution(&prev, &next, &on_edge);
      if (on_edge) return 1;

      prev = next;
   }

   return sum != 0;
}

static int point_in_cell_unstruct_triangle(
  double point_coords[3], struct yac_grid_cell cell) {

  double * a = cell.coordinates_xyz[0];
  double * b = cell.coordinates_xyz[1];
  double * c = cell.coordinates_xyz[2];

  double cross_edges[3][3];

  crossproduct_kahan(a, b, &(cross_edges[0][0]));
  crossproduct_kahan(b, c, &(cross_edges[1][0]));
  crossproduct_kahan(c, a, &(cross_edges[2][0]));

  double sq_sin_edge[3] = {
    cross_edges[0][0] * cross_edges[0][0] +
    cross_edges[0][1] * cross_edges[0][1] +
    cross_edges[0][2] * cross_edges[0][2],
    cross_edges[1][0] * cross_edges[1][0] +
    cross_edges[1][1] * cross_edges[1][1] +
    cross_edges[1][2] * cross_edges[1][2],
    cross_edges[2][0] * cross_edges[2][0] +
    cross_edges[2][1] * cross_edges[2][1] +
    cross_edges[2][2] * cross_edges[2][2]};

  // if all edges of the triangle have a length of at least yac_angle_tol
  if ((sq_sin_edge[0] > (yac_angle_tol * yac_angle_tol)) &&
      (sq_sin_edge[1] > (yac_angle_tol * yac_angle_tol)) &&
      (sq_sin_edge[2] > (yac_angle_tol * yac_angle_tol))) {

    normalise_vector(&(cross_edges[0][0]));
    normalise_vector(&(cross_edges[1][0]));
    normalise_vector(&(cross_edges[2][0]));

    double sin_point_edge[3] = {
      cross_edges[0][0] * point_coords[0] +
      cross_edges[0][1] * point_coords[1] +
      cross_edges[0][2] * point_coords[2],
      cross_edges[1][0] * point_coords[0] +
      cross_edges[1][1] * point_coords[1] +
      cross_edges[1][2] * point_coords[2],
      cross_edges[2][0] * point_coords[0] +
      cross_edges[2][1] * point_coords[1] +
      cross_edges[2][2] * point_coords[2]};

    int cell_corner_order =
      cross_edges[0][0] * c[0] + cross_edges[0][1] * c[1] + cross_edges[0][2] * c[2] >= 0;

    if (cell_corner_order)
      return (sin_point_edge[0] > - gc_tol) &&
             (sin_point_edge[1] > - gc_tol) &&
             (sin_point_edge[2] > - gc_tol);
    else
      return (sin_point_edge[0] < gc_tol) &&
             (sin_point_edge[1] < gc_tol) &&
             (sin_point_edge[2] < gc_tol);

  // if the length of the first edge is shorter than yac_angle_tol
  } else if (sq_sin_edge[0] <= (yac_angle_tol * yac_angle_tol)) {

    // if the length of the second edge is also shorter than yac_angle_tol
    // -> triangle is a point
    if (sq_sin_edge[1] <= (yac_angle_tol * yac_angle_tol))
      return
        compare_angles(get_vector_angle_2(a, point_coords), SIN_COS_TOL) <= 0;
    // -> triangle is an edge
    else {

      normalise_vector(&(cross_edges[1][0]));
      double sin_point_edge_1 =
        cross_edges[1][0] * point_coords[0] +
        cross_edges[1][1] * point_coords[1] +
        cross_edges[1][2] * point_coords[2];

      struct sin_cos_angle edge_angle =
        sum_angles_no_check(get_vector_angle_2(a, c), SIN_COS_TOL);
      struct sin_cos_angle ap_angle = get_vector_angle_2(a, point_coords);
      struct sin_cos_angle cp_angle = get_vector_angle_2(c, point_coords);
      // point is on the plane of the edge and between b and c
      return (fabs(sin_point_edge_1) <= yac_angle_tol) &&
             (compare_angles(ap_angle, edge_angle) <= 0) &&
             (compare_angles(cp_angle, edge_angle) <= 0);
    }

  // -> triangle is an edge
  } else {

    normalise_vector(&(cross_edges[0][0]));

    double sin_point_edge_0 =
      cross_edges[0][0] * point_coords[0] +
      cross_edges[0][1] * point_coords[1] +
      cross_edges[0][2] * point_coords[2];

    struct sin_cos_angle edge_angle =
      sum_angles_no_check(get_vector_angle_2(a, b), SIN_COS_TOL);
    struct sin_cos_angle ap_angle = get_vector_angle_2(a, point_coords);
    struct sin_cos_angle bp_angle = get_vector_angle_2(b, point_coords);
    // point is on the plane of the edge and between b and c
    return (fabs(sin_point_edge_0) <= yac_angle_tol) &&
           (compare_angles(ap_angle, edge_angle) <= 0) &&
           (compare_angles(bp_angle, edge_angle) <= 0);
  }
}

// static int any_point_in_cell_unstruct_triangle(
  // double * point_coords, size_t num_points, struct yac_grid_cell cell) {

  // double * a = cell.coordinates_xyz[0];
  // double * b = cell.coordinates_xyz[1];
  // double * c = cell.coordinates_xyz[2];

  // double cross_edges[3][3];

  // crossproduct_kahan(a, b, &(cross_edges[0][0]));
  // crossproduct_kahan(b, c, &(cross_edges[1][0]));
  // crossproduct_kahan(c, a, &(cross_edges[2][0]));

  // double sq_sin_edge[3] = {
    // cross_edges[0][0] * cross_edges[0][0] +
    // cross_edges[0][1] * cross_edges[0][1] +
    // cross_edges[0][2] * cross_edges[0][2],
    // cross_edges[1][0] * cross_edges[1][0] +
    // cross_edges[1][1] * cross_edges[1][1] +
    // cross_edges[1][2] * cross_edges[1][2],
    // cross_edges[2][0] * cross_edges[2][0] +
    // cross_edges[2][1] * cross_edges[2][1] +
    // cross_edges[2][2] * cross_edges[2][2]};

  // normalise_vector(&(cross_edges[0][0]));
  // normalise_vector(&(cross_edges[1][0]));
  // normalise_vector(&(cross_edges[2][0]));

  // // if all edges of the triangle have a length of at least yac_angle_tol
  // if ((sq_sin_edge[0] > (yac_angle_tol * yac_angle_tol)) &&
      // (sq_sin_edge[1] > (yac_angle_tol * yac_angle_tol)) &&
      // (sq_sin_edge[2] > (yac_angle_tol * yac_angle_tol))) {

    // int cell_corner_order =
      // cross_edges[0][0] * c[0] + cross_edges[0][1] * c[1] + cross_edges[0][2] * c[2] >= 0;

    // if (cell_corner_order) {
      // for (size_t i = 0; i < num_points; ++i) {
        // double sin_point_edge[3] = {
          // cross_edges[0][0] * point_coords[0+3*i] +
          // cross_edges[0][1] * point_coords[1+3*i] +
          // cross_edges[0][2] * point_coords[2+3*i],
          // cross_edges[1][0] * point_coords[0+3*i] +
          // cross_edges[1][1] * point_coords[1+3*i] +
          // cross_edges[1][2] * point_coords[2+3*i],
          // cross_edges[2][0] * point_coords[0+3*i] +
          // cross_edges[2][1] * point_coords[1+3*i] +
          // cross_edges[2][2] * point_coords[2+3*i]};
        // if ((sin_point_edge[0] > - yac_angle_tol) &&
            // (sin_point_edge[1] > - yac_angle_tol) &&
            // (sin_point_edge[2] > - yac_angle_tol)) return 1;
      // }
    // } else {
      // for (size_t i = 0; i < num_points; ++i) {
        // double sin_point_edge[3] = {
          // cross_edges[0][0] * point_coords[0+3*i] +
          // cross_edges[0][1] * point_coords[1+3*i] +
          // cross_edges[0][2] * point_coords[2+3*i],
          // cross_edges[1][0] * point_coords[0+3*i] +
          // cross_edges[1][1] * point_coords[1+3*i] +
          // cross_edges[1][2] * point_coords[2+3*i],
          // cross_edges[2][0] * point_coords[0+3*i] +
          // cross_edges[2][1] * point_coords[1+3*i] +
          // cross_edges[2][2] * point_coords[2+3*i]};
        // if ((sin_point_edge[0] < yac_angle_tol) &&
            // (sin_point_edge[1] < yac_angle_tol) &&
            // (sin_point_edge[2] < yac_angle_tol)) return 1;
      // }
    // }

  // // if the length of the first edge is shorter than yac_angle_tol
  // } else if (sq_sin_edge[0] <= (yac_angle_tol * yac_angle_tol)) {

    // // if the length of the second edge is also shorter than yac_angle_tol
    // // -> triangle is a point
    // if (sq_sin_edge[1] <= (yac_angle_tol * yac_angle_tol))
      // return
        // compare_angles(get_vector_angle_2(a, point_coords), SIN_COS_TOL) <= 0;
    // // -> triangle is an edge
    // else {
      // struct sin_cos_angle edge_angle =
        // sum_angles_no_check(get_vector_angle_2(a, c), SIN_COS_TOL);

      // for (size_t i = 0; i < num_points; ++i) {
        // struct sin_cos_angle ap_angle = get_vector_angle_2(a, point_coords+3*i);
        // struct sin_cos_angle cp_angle = get_vector_angle_2(c, point_coords+3*i);
        // double sin_point_edge = cross_edges[1][0] * point_coords[0+3*i] +
                                // cross_edges[1][1] * point_coords[1+3*i] +
                                // cross_edges[1][2] * point_coords[2+3*i];
        // // point is on the plane of the edge and between b and c
        // if ((fabs(sin_point_edge) <= yac_angle_tol) &&
            // (compare_angles(ap_angle, edge_angle) <= 0) &&
            // (compare_angles(cp_angle, edge_angle) <= 0)) return 1;
      // }
    // }

  // // -> triangle is an edge
  // } else {
    // struct sin_cos_angle edge_angle =
      // sum_angles_no_check(get_vector_angle_2(a, b), SIN_COS_TOL);

    // for (size_t i = 0; i < num_points; ++i) {
      // struct sin_cos_angle ap_angle = get_vector_angle_2(a, point_coords+3*i);
      // struct sin_cos_angle bp_angle = get_vector_angle_2(b, point_coords+3*i);
      // double sin_point_edge = cross_edges[0][0] * point_coords[0+3*i] +
                              // cross_edges[0][1] * point_coords[1+3*i] +
                              // cross_edges[0][2] * point_coords[2+3*i];
      // // point is on the plane of the edge and between b and c
      // if  ((fabs(sin_point_edge) <= yac_angle_tol) &&
           // (compare_angles(ap_angle, edge_angle) <= 0) &&
           // (compare_angles(bp_angle, edge_angle) <= 0)) return 1;
    // }
  // }

  // return 0;
// }

static inline double dotproduct(double a[], double b[]) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static int point_in_cell_unstruct_quad(
  double point_coords[3], struct yac_grid_cell cell,
  struct bounding_circle * bnd_circle, int is_small_cell) {

  double * a = cell.coordinates_xyz[0];
  double * b = cell.coordinates_xyz[1];
  double * c = cell.coordinates_xyz[2];
  double * d = cell.coordinates_xyz[3];

  double cross[4][3];

  crossproduct_kahan(a, b, &(cross[0][0]));
  crossproduct_kahan(b, c, &(cross[1][0]));
  crossproduct_kahan(c, d, &(cross[2][0]));
  crossproduct_kahan(d, a, &(cross[3][0]));

  double sq_sin_edge[4] = {
    cross[0][0]*cross[0][0]+cross[0][1]*cross[0][1]+cross[0][2]*cross[0][2],
    cross[1][0]*cross[1][0]+cross[1][1]*cross[1][1]+cross[1][2]*cross[1][2],
    cross[2][0]*cross[2][0]+cross[2][1]*cross[2][1]+cross[2][2]*cross[2][2],
    cross[3][0]*cross[3][0]+cross[3][1]*cross[3][1]+cross[3][2]*cross[3][2]};

  // if all edges of the quad have a length of at least gc_tol
  if ((sq_sin_edge[0] > (gc_tol * gc_tol)) &&
      (sq_sin_edge[1] > (gc_tol * gc_tol)) &&
      (sq_sin_edge[2] > (gc_tol * gc_tol)) &&
      (sq_sin_edge[3] > (gc_tol * gc_tol))) {

    normalise_vector(&(cross[0][0]));
    normalise_vector(&(cross[1][0]));
    normalise_vector(&(cross[2][0]));
    normalise_vector(&(cross[3][0]));

    // sine of the distance between each corner and the great circle of
    // each edge not containing it
    double sin_corner_edge[8] = {
      dotproduct(c, cross[0]), dotproduct(d, cross[0]),
      dotproduct(a, cross[1]), dotproduct(d, cross[1]),
      dotproduct(a, cross[2]), dotproduct(b, cross[2]),
      dotproduct(b, cross[3]), dotproduct(c, cross[3])};

    // corners within gc_tol of an edge great circle are collinear
    // with that edge and count for either orientation
    int num_pos = 0, num_neg = 0;
    for (int i = 0; i < 8; ++i) {
      if (sin_corner_edge[i] > gc_tol) {
        ++num_pos;
      } else if (sin_corner_edge[i] < -gc_tol) {
        ++num_neg;
      }
    }

    // check whether the quad is convex
    if ((num_pos > 0) != (num_neg > 0)) {
      if (num_pos > 0)
        return
          (dotproduct(point_coords, cross[0]) + gc_tol >=  0.0) &&
          (dotproduct(point_coords, cross[1]) + gc_tol >=  0.0) &&
          (dotproduct(point_coords, cross[2]) + gc_tol >=  0.0) &&
          (dotproduct(point_coords, cross[3]) + gc_tol >=  0.0);
      else
        return
          (dotproduct(point_coords, cross[0]) - gc_tol <= -0.0) &&
          (dotproduct(point_coords, cross[1]) - gc_tol <= -0.0) &&
          (dotproduct(point_coords, cross[2]) - gc_tol <= -0.0) &&
          (dotproduct(point_coords, cross[3]) - gc_tol <= -0.0);
    }
  }

  // concave or degenerated quad
  return
    is_small_cell?
      point_in_cell_great_circle(point_coords, cell):
      point_in_cell_generic(point_coords, cell, bnd_circle);
}

// static int any_point_in_cell_unstruct_quad(
  // double * point_coords, size_t num_points, struct yac_grid_cell cell) {

  // double * a = cell.coordinates_xyz[0];
  // double * b = cell.coordinates_xyz[1];
  // double * c = cell.coordinates_xyz[2];
  // double * d = cell.coordinates_xyz[3];

  // double cross[4][3];

  // crossproduct_kahan(a, b, &(cross[0][0]));
  // crossproduct_kahan(b, c, &(cross[1][0]));
  // crossproduct_kahan(c, d, &(cross[2][0]));
  // crossproduct_kahan(d, a, &(cross[3][0]));

  // double sq_sin_edge[4] = {
    // cross[0][0]*cross[0][0]+cross[0][1]*cross[0][1]+cross[0][2]*cross[0][2],
    // cross[1][0]*cross[1][0]+cross[1][1]*cross[1][1]+cross[1][2]*cross[1][2],
    // cross[2][0]*cross[2][0]+cross[2][1]*cross[2][1]+cross[2][2]*cross[2][2],
    // cross[3][0]*cross[3][0]+cross[3][1]*cross[3][1]+cross[3][2]*cross[3][2]};

  // normalise_vector(&(cross[0][0]));
  // normalise_vector(&(cross[1][0]));
  // normalise_vector(&(cross[2][0]));
  // normalise_vector(&(cross[3][0]));

  // // if all edges of the quad have a length of at least yac_angle_tol
  // if ((sq_sin_edge[0] > (yac_angle_tol * yac_angle_tol)) &&
      // (sq_sin_edge[1] > (yac_angle_tol * yac_angle_tol)) &&
      // (sq_sin_edge[2] > (yac_angle_tol * yac_angle_tol)) &&
      // (sq_sin_edge[3] > (yac_angle_tol * yac_angle_tol))) {

    // int tmp = dotproduct(c, cross[0]) >= 0.0;
    // tmp += dotproduct(d, cross[0]) >= 0.0;
    // tmp += dotproduct(a, cross[1]) >= 0.0;
    // tmp += dotproduct(d, cross[1]) >= 0.0;
    // tmp += dotproduct(a, cross[2]) >= 0.0;
    // tmp += dotproduct(b, cross[2]) >= 0.0;
    // tmp += dotproduct(b, cross[3]) >= 0.0;
    // tmp += dotproduct(c, cross[3]) >= 0.0;
    // // check whether the quad is convex
    // if (!(tmp & 7)) {
      // if (tmp) {
        // for (size_t i = 0; i < num_points; ++i) {
          // if ((dotproduct(point_coords+3*i, cross[0]) + yac_angle_tol >=  0.0) &&
              // (dotproduct(point_coords+3*i, cross[1]) + yac_angle_tol >=  0.0) &&
              // (dotproduct(point_coords+3*i, cross[2]) + yac_angle_tol >=  0.0) &&
              // (dotproduct(point_coords+3*i, cross[3]) + yac_angle_tol >=  0.0))
            // return 1;
        // }
      // } else {
        // for (size_t i = 0; i < num_points; ++i) {
          // if ((dotproduct(point_coords+3*i, cross[0]) - yac_angle_tol <= -0.0) &&
              // (dotproduct(point_coords+3*i, cross[1]) - yac_angle_tol <= -0.0) &&
              // (dotproduct(point_coords+3*i, cross[2]) - yac_angle_tol <= -0.0) &&
              // (dotproduct(point_coords+3*i, cross[3]) - yac_angle_tol <= -0.0))
            // return 1;
        // }
      // }
    // }
  // } else {
    // for (size_t i = 0; i < num_points; ++i)
      // return point_in_cell_generic(point_coords+3*i, cell);
  // }
  // return 0;
// }

// checks whether a point is within a cell
int yac_point_in_cell (double point_coords[3], struct yac_grid_cell cell) {

   struct bounding_circle bnd_circle;
   yac_get_cell_bounding_circle(cell, &bnd_circle);

   return yac_point_in_cell2(point_coords, cell, bnd_circle);
}

// checks whether a point is within a cell
int yac_point_in_cell2 (double point_coords[3], struct yac_grid_cell cell,
                        struct bounding_circle bnd_circle) {

   YAC_ASSERT(
      bnd_circle.inc_angle.cos > 0.0,
      "cells with a bounding circle of 90 degree or more are not supported")

   // check whether the point is within the bounding circle of the cell;

   if (!yac_point_in_bounding_circle_vec(point_coords, &bnd_circle))
      return 1 == 0;

   // point on a corner of the cell (within gc_tol)
   for (size_t i = 0; i < cell.num_corners; ++i) {
      if (sq_len_diff_vec(point_coords, cell.coordinates_xyz[i]) <=
          gc_tol * gc_tol) {
         return 1;
      }
   }

   // cell with great circle edges only
   // (circles of longitude are great circles)
   int is_gc_cell = 1;
   for (size_t i = 0; i < cell.num_corners; ++i) {
      if (cell.edge_type[i] == YAC_LAT_CIRCLE_EDGE) {
         is_gc_cell = 0;
      }
   }

   if (is_gc_cell) {

      // bounding circle below 45 degree
      // (corners pairwise less than 90 degree apart)
      int is_small_cell =
        bnd_circle.inc_angle.sin < bnd_circle.inc_angle.cos;

      if (cell.num_corners == 3) {
         return point_in_cell_unstruct_triangle(point_coords, cell);
      } else if (cell.num_corners == 4) {
         return point_in_cell_unstruct_quad(
           point_coords, cell, &bnd_circle, is_small_cell);
      } else if ((cell.num_corners > 4) && is_small_cell) {
         return point_in_cell_great_circle(point_coords, cell);
      }
   }

   return point_in_cell_generic(point_coords, cell, &bnd_circle);
}
