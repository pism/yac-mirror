// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef SPHERE_PART_H
#define SPHERE_PART_H

/**
 * \file sphere_part.h
 * \brief algorithm for searching cells and points on a grid
 *
 * \ref yac_point_sphere_part_search_new generates a tree structure, which
 * makes it easy to look for points. A documentation of the respective
 * algorithm can be found at \ref sphere_part_docu.
 */

/**
 * \page sphere_part_docu Sphere Partitioning Algorithm
 *
 * The following describes how the Sphere Partitioning Algorithm generates a
 * tree data structure for a given set of polygons on a sphere.
 * This tree structure allows to easily search all cells in the given data
 * set that overlaps with another given cell or point (set of cells or points).
 *
 * Based on the Sphere Partitioning Algorithm, YAC also builds its internal
 * process decomposition of the sphere (\ref yac_proc_sphere_part).
 *
 * \section sphere_part_tree_gen Generation of tree structure
 * to partition a set of polygons on the sphere the following data structure can be constructed:
 * - c = center of sphere
 * - S = set of all points
 *
 * \subsection recurspart_sec Description for a routine that generates the tree
 * recurspart(P, v, t)
 * -# Set p to balance point of P
 * -# Compute great circle L with base plane collinear to |c p| and orthogonal to v
 * -# Partition data
 *    -# Set I to subset of S intersecting L
 *    -# Set T to subset of S/I with positive scalar product to normal vector of L
 *       - Ti = recurspart(T, norm(L)) if |T| > threshold t else Ti = list(T)
 *    -# Set U to subset of S/I with negative scalar product to normal vector of L
 *       - Ui = recurspart(U, norm(L)) if |U| > threshold t else Ui = list(U)
 * -# return node(list(I), Ti, Ui, L, alpha=angle over L containing I)
 *
 * \subsection recuspart_observ_sec Observations
 * - I, T, U and form a partition of S
 * - first L is orthogonal to equator, i.e. a longitude circle
 * - initial call: recurspart(S, (0,0,1), t)
 *
 * \section sphere_part_search Searching in the tree structure
 *
 * \subsection search_sec Description for a routine that searches for a list of cells
 * search(n, p)
 * -# if n is leaf
 *    -# P = search_list(n, p)
 * -# else
 *    -# P = {}
 *    -# if p in n.alpha
 *       - P = P united search_list(n.I, p)
 *    -# if p * norm(n.L) > 0
 *       - P = P united search(n.Ti, p)
 *    -# else if p * norm(n.L) < 0
 *       - P = P united search(n.Ui, p)
 * -# return P
 *
 * \subsection search_observ_sec Observations
 * - returns list of matching polygons
 */

#include "yac_types.h"
#include "geometry.h"

/**
 * Relative width of the tie band of the n nearest neighbour searches.
 *
 * The distance between two points is measured by the squared chord length
 * `d = |p - q|^2` (\ref sq_len_diff_vec), which has a relative accuracy of
 * a few machine epsilons for all distances.
 *
 * The n nearest neighbours of a search point are the points with
 * `d < d_n * (1 - YAC_NNN_REL_TOL)`, where `d_n` is the n-th smallest
 * squared chord length, plus the points with
 * `|d - d_n| <= d_n * YAC_NNN_REL_TOL` with the lowest global ids. The band
 * covers the rounding differences of `d` between processes (e.g. fused
 * multiply-add, different hardware).
 */
#define YAC_NNN_REL_TOL (1e-12)

struct point_sphere_part_search;

typedef struct bounding_circle const * const const_bounding_circle_pointer;

/**
 * Bounding circle angle for the n nearest neighbour searches.
 * @param[in] sq_crd squared chord length of the n-th nearest point
 * @return angle that includes all points with a squared chord length of at
 *         most `sq_crd * (1 + YAC_NNN_REL_TOL)`, also when evaluated on
 *         other processes
 * @remark widened by `2 * YAC_NNN_REL_TOL` (tie band plus margin for the
 *         rounding of `d` on other processes) and by `SIN_COS_LOW_TOL`
 *         (margin for the comparisons against the sine of the angle)
 */
static inline struct sin_cos_angle yac_point_sphere_part_NNN_bound(
  double sq_crd) {

  // squared chord of an angle a: d = 2 - 2 cos(a)
  // => cos(a) = 1 - d/2, sin(a) = sqrt(d * (1 - d/4))
  double sq_crd_bound = sq_crd * (1.0 + 2.0 * YAC_NNN_REL_TOL);

  // sq_crd_bound < 4 => sin(a) >= ~2e-8 >> SIN_COS_LOW_TOL,
  // the widened bound stays below PI
  struct sin_cos_angle bound = SIN_COS_M_PI;
  if (sq_crd_bound < 4.0) {
    bound =
      sum_angles_no_check(
        sin_cos_angle_new(
          sqrt(sq_crd_bound * (1.0 - 0.25 * sq_crd_bound)),
          1.0 - 0.5 * sq_crd_bound),
        SIN_COS_LOW_TOL);
  }

  return bound;
}

struct point_sphere_part_search * yac_point_sphere_part_search_new (
  size_t num_points, yac_const_coordinate_pointer coordinates_xyz,
  yac_int const * ids);

struct point_sphere_part_search * yac_point_sphere_part_search_mask_new (
  size_t num_points, yac_const_coordinate_pointer coordinates_xyz,
  yac_int const * ids, int const * mask);

void yac_delete_point_sphere_part_search(
  struct point_sphere_part_search * search);

/**
 * This routine does a nearest neighbour search between the points provided to
 * this routine and the matching yac_point_sphere_part_search_new call.
 */
void yac_point_sphere_part_search_NN(struct point_sphere_part_search * search,
                                     size_t num_points,
                                     double (*coordinates_xyz)[3],
                                     double * cos_angles,
                                     double (**result_coordinates_xyz)[3],
                                     size_t * result_coordinates_xyz_array_size,
                                     size_t ** local_point_ids,
                                     size_t * local_point_ids_array_size,
                                     size_t * num_local_point_ids);

/**
 * This routine does a n nearest neighbour search between the points provided to
 * this routine and the matching yac_point_sphere_part_search_new call.
 * The results of each point include its tie band (\ref YAC_NNN_REL_TOL).
 * `sq_crds` (if not `NULL`) returns the squared chord length between each
 * result and its search point.
 */
void yac_point_sphere_part_search_NNN(struct point_sphere_part_search * search,
                                      size_t num_points,
                                      double (*coordinates_xyz)[3], size_t n,
                                      double ** sq_crds,
                                      size_t * sq_crds_array_size,
                                      double (**result_coordinates_xyz)[3],
                                      size_t * result_coordinates_xyz_array_size,
                                      size_t ** local_point_ids,
                                      size_t * local_point_ids_array_size,
                                      size_t * num_local_point_ids);

/**
 * This routine does a n nearest neighbour search between the points provided to
 * this routine and the matching yac_point_sphere_part_search_new call. The search
 * for each provided point is limited for each point, by the bounding circle.
 */
void yac_point_sphere_part_search_NNN_bnd_circle(
  struct point_sphere_part_search * search,
  size_t num_bnd_circles, struct bounding_circle * bnd_circles,
  size_t n, size_t ** local_point_ids, size_t * local_point_ids_array_size,
  size_t * num_local_point_ids);

/**
 * This routine does a n nearest neighbour search and returns the
 * angle for the furthest point, widened by its tie band
 * (\ref yac_point_sphere_part_NNN_bound).
 */
void yac_point_sphere_part_search_NNN_ubound(
  struct point_sphere_part_search * search,
  size_t num_points, yac_coordinate_pointer coordinates_xyz,
  size_t n, struct sin_cos_angle * angles);

/**
 * This routine searches for all points within the provided bounding circles.
 * @param[in]  search                     point sphere part search
 *                                        data structure
 * @param[in]  num_bnd_circles            number of bounding circles
 * @param[in]  bnd_circles                array of bounding circles
 * @param[out] local_point_ids            local ids of points found within
 *                                        bounding circles
 * @param[out] local_point_ids_array_size allocated size of local_point_ids
 * @param[out] num_local_point_ids        number of local points found per
 *                                        bounding circle
 * @remark The use is resposible to ensure that @p num_local_point_ids
 *         has at least a size of @p num_bnd_circles.
 */
void yac_point_sphere_part_search_bnd_circle(
  struct point_sphere_part_search * search,
  size_t num_bnd_circles, const_bounding_circle_pointer bnd_circles,
  size_t ** local_point_ids, size_t * local_point_ids_array_size,
  size_t * num_local_point_ids);

struct bnd_sphere_part_search;
struct bnd_sphere_part_search * yac_bnd_sphere_part_search_new(
  struct bounding_circle * circles, size_t num_circles);
void yac_bnd_sphere_part_search_delete(struct bnd_sphere_part_search * search);
void yac_bnd_sphere_part_search_do_point_search(
  struct bnd_sphere_part_search * search, yac_coordinate_pointer coordinates_xyz,
  size_t count, size_t ** cells, size_t * num_cells_per_coordinate);
void yac_bnd_sphere_part_search_do_bnd_circle_search(
  struct bnd_sphere_part_search * search, struct bounding_circle * bnd_circles,
  size_t count, size_t ** cells, size_t * num_cells_per_bnd_circle);

#endif // SPHERE_PART_H

