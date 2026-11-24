// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <limits.h>
#include <string.h>

#include "interpolation/methods/interp_method_internal.h"
#include "interpolation/methods/interp_method_config_internal.h"
#include "interpolation/methods/interp_method_utils.h"
#include "interpolation/methods/interp_method_hcsbb.h"
#include "parameter/param_struct.h"
#include "parameter/param_oneof.h"
#include "parameter/param_int.h"
#include "parameter/param_internal.h"
#include "yac_lapack_interface.h"
#include "geometry.h"
#include "ensure_array_size.h"
#include "instrument_internal.h"
#include "yac_mpi_common.h"

// the default values for HCSBB_GAUSS_NNN, HCSBB_D_NNN, and HCSBB_GAUSS_ORDER
// were determined empirically

#ifndef HCSBB_GAUSS_NNN
#define HCSBB_GAUSS_NNN (4)
#endif
#ifndef HCSBB_D_NNN
#define HCSBB_D_NNN (7)
#endif

#ifndef HCSBB_GAUSS_ORDER
#define HCSBB_GAUSS_ORDER (6)
#endif

// maximum condition number (1-norm) of the normal equations of a least-squares
// fit of a bivariate cubic polynomial in scaled tangent-plane coordinates to
// the source points of a stencil of the lsq derivative estimator; stencils
// with a larger condition number are considered to be degenerate (e.g. all
// points on a single circle) and are enlarged (determined empirically:
// regular stencils have condition numbers of about 1e2 to 1e4, one-sided
// stencils at coast lines up to 1e6, degenerate stencils 1e8 and more)
#ifndef HCSBB_LSQ_MAX_COND
#define HCSBB_LSQ_MAX_COND (1.0e6)
#endif
// static size_t const num_gauss_points[] = {1,1,3,4,6,7,12,13,16,19,25,27,33};
// -> HCSBB_NUM_GAUSS_POINTS = num_gauss_points[HCSBB_GAUSS_ORDER]
#if HCSBB_GAUSS_ORDER == 0
#define HCSBB_NUM_GAUSS_POINTS (1)
#elif HCSBB_GAUSS_ORDER == 1
#define HCSBB_NUM_GAUSS_POINTS (1)
#elif HCSBB_GAUSS_ORDER == 2
#define HCSBB_NUM_GAUSS_POINTS (3)
#elif HCSBB_GAUSS_ORDER == 3
#define HCSBB_NUM_GAUSS_POINTS (4)
#elif HCSBB_GAUSS_ORDER == 4
#define HCSBB_NUM_GAUSS_POINTS (6)
#elif HCSBB_GAUSS_ORDER == 5
#define HCSBB_NUM_GAUSS_POINTS (7)
#elif HCSBB_GAUSS_ORDER == 6
#define HCSBB_NUM_GAUSS_POINTS (12)
#elif HCSBB_GAUSS_ORDER == 7
#define HCSBB_NUM_GAUSS_POINTS (13)
#elif HCSBB_GAUSS_ORDER == 8
#define HCSBB_NUM_GAUSS_POINTS (16)
#elif HCSBB_GAUSS_ORDER == 9
#define HCSBB_NUM_GAUSS_POINTS (19)
#else
#define HCSBB_NUM_GAUSS_POINTS (-1)
#error "interpolation_method_hcsbb: the specified gauss order is currently not supported."
#endif

// number spherical Bernstein-Bezier coefficients
// n_c = = ((degree + 2) * (degree + 1)) / 2
// sbb_degree = 3
#define HCSBB_NUM_SBB_COEFFS (10)

// This tolerence needs to be lower than the
// one being used to find matching cells.
#define SB_COORD_TOL (1.0e-6)

static size_t do_search_hcsbb(struct interp_method * method,
                              struct yac_interp_grid * interp_grid,
                              size_t * tgt_points, size_t count,
                              struct yac_interp_weights * weights,
                              int * interpolation_complete);
static void delete_hcsbb(struct interp_method * method);

static struct interp_method_vtable
  interp_method_hcsbb_vtable = {
    .do_search = do_search_hcsbb,
    .delete = delete_hcsbb};

struct interp_method_hcsbb {

  struct interp_method_vtable * vtable;
  struct yac_interp_method_hcsbb_config_deriv deriv;
};

//! gauss integration point patch data (used to estimate derivatives)
//! (if num_src_points == 0, no valid gauss integration point patch could be
//!  generated)
struct gauss_nnn_patch {

  double bnd_triangle[3][3]; //!< bounding triangle

  size_t * src_points;
  size_t num_src_points;

  //! after init_gauss_nnn_patch:
  //!  w_g ([HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_SBB_COEFFS])
  //! after compute_gauss_nnn_patch:
  //! w_g * w_nnn ([num_src_points][HCSBB_NUM_SBB_COEFFS])
  double * weights;
};

struct weight_vector_data {
  double weight;
  size_t point_id;
};

struct weight_vector_data_pos {
  struct weight_vector_data * weight;
  size_t pos;
};

struct weight_vector {

  struct weight_vector_data * data;
  size_t n;
};

enum interp_type_flag {
  ON_VERTEX = 0,   //!< there is a source point that exactly matches the target
                   //!< point
  ON_EDGE = 1,     //!< the target point is on an edge of the source point grid
  ON_TRIANGLE = 2, //!< the target point is within a triangle of the source
                   //!< point grid
};

struct vertex_interp_data {

  //! index of the associacted source point
  size_t src_point;
  //! coordinate of the source point
  double coordinate_xyz[3];
  //! gauss integration point patch used to estimate the derivative at the
  //! source point
  struct gauss_nnn_patch * gauss_nnn_patch;
};

struct edge_interp_data {

  //! c_300 = f(v1)
  //! c_030 = f(v2)
  //! c_210 = f(v1) + D_12 p(v1)/3
  //! c_120 = f(v2) + D_21 p(v2)/3
  //! we do not explicitly store c_300 and c_030
  //! the remaining coefficients are zero on the edge
  struct weight_vector c[2]; // c_210, c_120;

  //! derivative data of both vertices
  struct vertex_interp_data * vertex_d_data[2];

  //! derivative data of edge middle point
  struct {
    //! point at which a derivative is to be estimated
    double coordinate_xyz[3];
    //! gauss integration point patch used to estimate the derivative
    struct gauss_nnn_patch * gauss_nnn_patch;
  } middle_d_data;

  //! spherical barycentric coordinate of the middle point
  //! (b0 and b1 are identical)
  double sb_coord_middle_point;

  //! vector that is a tangent of the sphere in the middle points of the edge
  //! and is perpendicular to the edge
  double g[3];
};

struct triangle_interp_data {

  //! edges of the triangle (edge[0] is the on opposing corner src_points[0])
  struct edge_interp_data * edges[3];

  //! weights for alpha values used to compute c_111
  struct weight_vector c_111_a[3];
};

struct tgt_point_search_data {

  size_t tgt_point;
  double coordinate_xyz[3];

  int is_masked;
  size_t src_points[3]; // sorted by global ids
  double sb_coords[3];

  //! depending on type flag interp_data contains a point to the required data
  enum interp_type_flag type_flag;
  union {
    struct edge_interp_data * edge;
    struct triangle_interp_data * triangle;
    size_t idx;
  } interp_data;
};

struct bnd_triangle_reorder {
  double coords[3][3]; // this need to be the first element in this struct
  size_t reorder_idx;
};

// compute the spherical barycentric coordinates of the given vertices with
// respect to the given triangle
static void compute_sb_coords(
  double * sb_coords, size_t num_vertices, double triangle[3][3],
  char const * caller) {

  double A[3][3];
  lapack_int n = 3, nrhs = (lapack_int) num_vertices, lda = n, ldx = n, ipiv[3];
  memcpy(A, triangle, sizeof(A));

  // for a vertex v the spherical barycentric coordinates b are defined as
  // follows
  // A * b = v
  // where: A is the matrix consisting of the vertex coordinates of the three
  // corners of the triangle
  // we compute b by solving this linear system using LAPACK
  YAC_ASSERT_F(
    !LAPACKE_dgesv(
      LAPACK_COL_MAJOR, n, nrhs, &A[0][0], lda, ipiv, sb_coords, ldx),
    "(called from %s) internal error (could not solve linear 3x3 system)\n"
    "(vector:    (% .6e;% .6e;% .6e)\n"
    " triangle: ((% .6e;% .6e;% .6e),\n"
    "            (% .6e;% .6e;% .6e),\n"
    "            (% .6e;% .6e;% .6e))",
    caller, sb_coords[0], sb_coords[1], sb_coords[2],
    triangle[0][0], triangle[0][1], triangle[0][2],
    triangle[1][0], triangle[1][1], triangle[1][2],
    triangle[2][0], triangle[2][1], triangle[2][2])
}

static inline int compare_size_t(const void * a, const void * b) {

  size_t const * a_ = a, * b_ = b;

  return (*a_ > *b_) - (*b_ > *a_);
}

static inline int compare_2_size_t(const void * a, const void * b) {

  size_t const * a_ = a, * b_ = b;
  int ret;
  if ((ret = (a_[0] > b_[0]) - (b_[0] > a_[0]))) return ret;
  else return (a_[1] > b_[1]) - (b_[1] > a_[1]);
}

static inline int compare_3_size_t(const void * a, const void * b) {

  size_t const * a_ = a, * b_ = b;
  int ret;
  if ((ret = (a_[0] > b_[0]) - (b_[0] > a_[0]))) return ret;
  if ((ret = (a_[1] > b_[1]) - (b_[1] > a_[1]))) return ret;
  else return (a_[2] > b_[2]) - (b_[2] > a_[2]);
}

static inline int compare_HCSBB_D_NNN_size_t(const void * a, const void * b) {

  size_t const * a_ = a, * b_ = b;
  int ret;
  for (size_t i = 0; i < HCSBB_D_NNN; ++i)
    if ((ret = (a_[i] > b_[i]) - (b_[i] > a_[i])))
      return ret;
  return 0;
}

// Go through the source field triangles for all target points and check for
// duplicated vertices, edges, and triangles. Some computation for each
// require source field vertex, edge, and triangle can be done independent of
// the actual target point, and hence needs to be done only once.
static void get_unique_interp_data(
  struct tgt_point_search_data * tgt_point_data, size_t num_edges,
  size_t num_triangles,
  size_t **unique_vertices, size_t * num_unique_vertices,
  size_t (**unique_edge_to_unique_vertex)[2], size_t * num_unique_edges,
  size_t (**unique_triangle_to_unique_edge)[3], size_t * num_unique_triangles) {

  size_t (*edge_vertices)[2] =
    xmalloc((num_edges + 3 * num_triangles) * sizeof(*edge_vertices));
  size_t (*triangle_vertices)[3] =
    xmalloc(num_triangles * sizeof(*triangle_vertices));

  // get all edges and triangles
  for (size_t i = 0; i < num_edges; ++i, ++tgt_point_data)
    memcpy(edge_vertices[i], tgt_point_data->src_points, 2 * sizeof(size_t));
  for (size_t i = 0; i < num_triangles; ++i, ++tgt_point_data) {
    edge_vertices[3*i+num_edges+0][0] = tgt_point_data->src_points[0];
    edge_vertices[3*i+num_edges+0][1] = tgt_point_data->src_points[1];
    edge_vertices[3*i+num_edges+1][0] = tgt_point_data->src_points[0];
    edge_vertices[3*i+num_edges+1][1] = tgt_point_data->src_points[2];
    edge_vertices[3*i+num_edges+2][0] = tgt_point_data->src_points[1];
    edge_vertices[3*i+num_edges+2][1] = tgt_point_data->src_points[2];
    memcpy(
      triangle_vertices[i], tgt_point_data->src_points, 3 * sizeof(size_t));
  }

  // sort edge end triangle data
  qsort(edge_vertices, num_edges + 3 * num_triangles,
        sizeof(*edge_vertices), compare_2_size_t);
  qsort(triangle_vertices, num_triangles,
        sizeof(*triangle_vertices), compare_3_size_t);

  *num_unique_edges = num_edges + 3 * num_triangles;
  *num_unique_triangles = num_triangles;

  // remove duplicated edges and vertices
  yac_remove_duplicates_size_t_2(edge_vertices, num_unique_edges);
  yac_remove_duplicates_size_t_3(triangle_vertices, num_unique_triangles);

  // get all unique vertices
  *num_unique_vertices = 2 * (*num_unique_edges);
  size_t * vertices = xmalloc((*num_unique_vertices) * sizeof(*vertices));
  memcpy(
    vertices, &(edge_vertices[0][0]), *num_unique_vertices * sizeof(*vertices));
  qsort(vertices, *num_unique_vertices, sizeof(*vertices), compare_size_t);
  yac_remove_duplicates_size_t(vertices, num_unique_vertices);
  *unique_vertices =
    xrealloc(vertices, *num_unique_vertices * sizeof(*vertices));

  size_t (*triangle_edges)[3] =
    xmalloc(3 * (*num_unique_triangles) * sizeof(*triangle_edges));
  for (size_t i = 0; i < *num_unique_triangles; ++i) {
    // edge across first vertex
    triangle_edges[3*i+0][0] = triangle_vertices[i][1];
    triangle_edges[3*i+0][1] = triangle_vertices[i][2];
    triangle_edges[3*i+0][2] = 3*i+0;
    // edge across second vertex
    triangle_edges[3*i+1][0] = triangle_vertices[i][0];
    triangle_edges[3*i+1][1] = triangle_vertices[i][2];
    triangle_edges[3*i+1][2] = 3*i+1;
    // edge across third vertex
    triangle_edges[3*i+2][0] = triangle_vertices[i][0];
    triangle_edges[3*i+2][1] = triangle_vertices[i][1];
    triangle_edges[3*i+2][2] = 3*i+2;
  }

  // sort triangle edges
  qsort(triangle_edges, 3 * (*num_unique_triangles),
        sizeof(*triangle_edges), compare_2_size_t);

  // look up triangle edges in the unique edges
  *unique_triangle_to_unique_edge =
    xmalloc(*num_unique_triangles * sizeof(**unique_triangle_to_unique_edge));
  for (size_t i = 0, j = 0; i < 3 * (*num_unique_triangles); ++i) {
    size_t * curr_edge = triangle_edges[i];
    while (compare_2_size_t(curr_edge, edge_vertices[j])) ++j;
    (&(*unique_triangle_to_unique_edge)[0][0])[curr_edge[2]] = j;
  }
  free(triangle_edges);

  tgt_point_data -= num_edges + num_triangles;
  for (size_t i = 0, j = 0; i < num_edges; ++i, ++tgt_point_data) {
    while (compare_2_size_t(edge_vertices[j], tgt_point_data->src_points)) ++j;
    YAC_ASSERT(j < *num_unique_edges, "edge ids missmatch")
    tgt_point_data->interp_data.idx = j;
  }
  for (size_t i = 0, j = 0; i < num_triangles; ++i, ++tgt_point_data) {
    while (compare_3_size_t(triangle_vertices[j], tgt_point_data->src_points))
      ++j;
    YAC_ASSERT(j < *num_unique_triangles, "triangle ids missmatch")
    tgt_point_data->interp_data.idx = j;
  }
  free(triangle_vertices);

  // generate unique_edge_to_unique_vertex
  *unique_edge_to_unique_vertex =
    xmalloc(*num_unique_edges * sizeof(**unique_edge_to_unique_vertex));
  size_t * reorder_idx =
    xmalloc(2 * (*num_unique_edges) * sizeof(*reorder_idx));
  for (size_t i = 0; i < 2 * (*num_unique_edges); ++i) reorder_idx[i] = i;
  yac_quicksort_index_size_t_size_t(
    &(edge_vertices[0][0]), 2 * (*num_unique_edges), reorder_idx);
  for (size_t i = 0, j = 0; i < 2 * (*num_unique_edges); ++i) {
    size_t curr_vertex = (&(edge_vertices[0][0]))[i];
    while (curr_vertex != (*unique_vertices)[j]) ++j;
    (&(*unique_edge_to_unique_vertex[0][0]))[reorder_idx[i]] = j;
  }
  free(edge_vertices);
  free(reorder_idx);
}

static void compute_gauss_nnn_patch(
  struct gauss_nnn_patch * gauss_nnn_patch,
  double (*gauss_points)[3], size_t * nnn_search_results,
  double w_nnn[][HCSBB_NUM_GAUSS_POINTS], size_t * src_point_buffer,
  yac_int * global_id_buffer, yac_const_coordinate_pointer src_point_coords,
  const_yac_int_pointer src_point_global_ids) {

  // get all unique nnn_search result points
  memcpy(src_point_buffer, nnn_search_results,
         HCSBB_GAUSS_NNN * HCSBB_NUM_GAUSS_POINTS * sizeof(*src_point_buffer));
  qsort(src_point_buffer, HCSBB_GAUSS_NNN * HCSBB_NUM_GAUSS_POINTS,
        sizeof(*src_point_buffer), compare_size_t);
  size_t num_unique_result_points = HCSBB_GAUSS_NNN * HCSBB_NUM_GAUSS_POINTS;
  yac_remove_duplicates_size_t(src_point_buffer, &num_unique_result_points);

  // sort result points by their global ids
  for (size_t i = 0; i < num_unique_result_points; ++i)
    global_id_buffer[i] = src_point_global_ids[src_point_buffer[i]];
  yac_quicksort_index_yac_int_size_t(
    global_id_buffer, num_unique_result_points, src_point_buffer);

  gauss_nnn_patch->src_points =
    xmalloc(num_unique_result_points * sizeof(*src_point_buffer));
  memcpy(gauss_nnn_patch->src_points, src_point_buffer,
         num_unique_result_points * sizeof(*src_point_buffer));
  gauss_nnn_patch->num_src_points = num_unique_result_points;

  // compute w_nnn
  {
    for (size_t i = 0; i < num_unique_result_points; ++i)
      for (size_t j = 0; j < HCSBB_NUM_GAUSS_POINTS; ++j)
        w_nnn[i][j] = 0.0;

    double inv_distances[HCSBB_GAUSS_NNN];
    size_t reorder_idx[HCSBB_GAUSS_NNN];
    for (size_t i = 0; i < HCSBB_NUM_GAUSS_POINTS; ++i) {

      size_t * curr_result_points = nnn_search_results + i * HCSBB_GAUSS_NNN;
      double * curr_gauss_points = gauss_points[i];
      double distance_sum = 0.0;
      size_t j;

      // for all results of the current request point
      for (j = 0; j < HCSBB_GAUSS_NNN; ++j) {

        double distance =
          get_vector_angle(
            curr_gauss_points,
            (double*)(src_point_coords[curr_result_points[j]]));

        // if src and tgt point are at the same location
        if (distance < yac_angle_tol) break;

        double inv_distance = 1.0 / (distance * distance);
        inv_distances[j] = inv_distance;
        distance_sum += inv_distance;
      }

      // if there is no source point that exactly matches the target point
      if (j == HCSBB_GAUSS_NNN) {

        yac_int curr_global_ids[HCSBB_GAUSS_NNN];
        for (size_t k = 0; k < HCSBB_GAUSS_NNN; ++k)
          curr_global_ids[k] = src_point_global_ids[curr_result_points[k]];
        for (size_t l = 0; l < HCSBB_GAUSS_NNN; ++l) reorder_idx[l] = l;

        // sort current results by their global ids
        yac_quicksort_index_yac_int_size_t(
          curr_global_ids, HCSBB_GAUSS_NNN, reorder_idx);

        distance_sum = 1.0 / distance_sum;
        for (size_t k = 0, l = 0; k < HCSBB_GAUSS_NNN; ++k) {
          yac_int curr_global_id = curr_global_ids[k];
          while (curr_global_id != global_id_buffer[l]) ++l;
          w_nnn[l][i] = inv_distances[reorder_idx[k]] * distance_sum;
        }

      } else {

        yac_int curr_global_id = src_point_global_ids[curr_result_points[j]];
        size_t l = 0;
        while (curr_global_id != global_id_buffer[l]) ++l;
        w_nnn[l][i] = 1.0;
      }
    }
  }

  double (*w_g)[HCSBB_NUM_GAUSS_POINTS] =
    (double (*)[HCSBB_NUM_GAUSS_POINTS])(gauss_nnn_patch->weights);

  // compute and store w_g * w_nnn
  double (*weights)[HCSBB_NUM_SBB_COEFFS] =
    xmalloc(num_unique_result_points * sizeof(*weights));
  gauss_nnn_patch->weights = (double*)weights;
  for (size_t i = 0; i < num_unique_result_points; ++i) {
    for (size_t j = 0; j < HCSBB_NUM_SBB_COEFFS; ++j) {
      double accu = 0.0;
      for (size_t l = 0; l < HCSBB_NUM_GAUSS_POINTS; ++l)
        accu += w_g[j][l] * w_nnn[i][l];
      weights[i][j] = accu;
    }
  }

  free(w_g);
}

// computes the directional derivatives of the spherical Bernstein basis
// polynomials for degree = 3 in the given direction
// the polynomials B_ijk are ordered in the following order:
// B_003, B_012, B_021, B_030, B_102, B_111, B_120, B_201, B_210, B_300
static void compute_d_sbb_polynomials_3d(
  double bnd_triangle[3][3], double direction[3], double coordinate_xyz[3],
  double d_sbb_polynomials[HCSBB_NUM_SBB_COEFFS]) {

  double sb_coords[2][3] =
    {{coordinate_xyz[0], coordinate_xyz[1], coordinate_xyz[2]},
     {direction[0], direction[1], direction[2]}};

  // compute the spherical barycentric coordinates of the point and the
  // direction
  compute_sb_coords(
    &(sb_coords[0][0]), 2, bnd_triangle, "compute_d_sbb_polynomials_3d");

#define POW_0(x) (1.0)
#define POW_1(x) ((x))
#define POW_2(x) ((x)*(x))
#define POW_3(x) ((x)*(x)*(x))
#define FAC_0 (1.0)
#define FAC_1 (1.0)
#define FAC_2 (2.0)
#define FAC_3 (6.0)
#define SB_COORD_P (sb_coords[0])
#define SB_COORD_D (sb_coords[1])

  d_sbb_polynomials[0] =
    // SB_COORD_D[0] * (0.0 * FAC_3 / (FAC_0 * FAC_0 * FAC_3)) *
    // (POW_0(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_3(SB_COORD_P[2])) +
    // SB_COORD_D[1] * (0.0 * FAC_3 / (FAC_0 * FAC_0 * FAC_3)) *
    // (POW_0(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_3(SB_COORD_P[2])) +
    SB_COORD_D[2] * (3.0 * FAC_3 / (FAC_0 * FAC_0 * FAC_3)) *
    (POW_0(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_2(SB_COORD_P[2]));
  d_sbb_polynomials[1] =
    // SB_COORD_D[0] * (0.0 * FAC_3 / (FAC_0 * FAC_1 * FAC_2)) *
    // (POW_0(SB_COORD_P[0]) * POW_1(SB_COORD_P[1]) * POW_2(SB_COORD_P[2])) +
    SB_COORD_D[1] * (1.0 * FAC_3 / (FAC_0 * FAC_1 * FAC_2)) *
    (POW_0(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_2(SB_COORD_P[2])) +
    SB_COORD_D[2] * (2.0 * FAC_3 / (FAC_0 * FAC_1 * FAC_2)) *
    (POW_0(SB_COORD_P[0]) * POW_1(SB_COORD_P[1]) * POW_1(SB_COORD_P[2]));
  d_sbb_polynomials[2] =
    // SB_COORD_D[0] * (0.0 * FAC_3 / (FAC_0 * FAC_2 * FAC_1)) *
    // (POW_0(SB_COORD_P[0]) * POW_2(SB_COORD_P[1]) * POW_1(SB_COORD_P[2])) +
    SB_COORD_D[1] * (2.0 * FAC_3 / (FAC_0 * FAC_2 * FAC_1)) *
    (POW_0(SB_COORD_P[0]) * POW_1(SB_COORD_P[1]) * POW_1(SB_COORD_P[2])) +
    SB_COORD_D[2] * (1.0 * FAC_3 / (FAC_0 * FAC_2 * FAC_1)) *
    (POW_0(SB_COORD_P[0]) * POW_2(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
  d_sbb_polynomials[3] =
    // SB_COORD_D[0] * (0.0 * FAC_3 / (FAC_0 * FAC_3 * FAC_0)) *
    // (POW_0(SB_COORD_P[0]) * POW_3(SB_COORD_P[1]) * POW_0(SB_COORD_P[2])) +
    SB_COORD_D[1] * (3.0 * FAC_3 / (FAC_0 * FAC_3 * FAC_0)) *
    (POW_0(SB_COORD_P[0]) * POW_2(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
    // SB_COORD_D[2] * (0.0 * FAC_3 / (FAC_0 * FAC_3 * FAC_0)) *
    // (POW_0(SB_COORD_P[0]) * POW_3(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
  d_sbb_polynomials[4] =
    SB_COORD_D[0] * (1.0 * FAC_3 / (FAC_1 * FAC_0 * FAC_2)) *
    (POW_0(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_2(SB_COORD_P[2])) +
    // SB_COORD_D[1] * (0.0 * FAC_3 / (FAC_1 * FAC_0 * FAC_2)) *
    // (POW_1(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_2(SB_COORD_P[2])) +
    SB_COORD_D[2] * (2.0 * FAC_3 / (FAC_1 * FAC_0 * FAC_2)) *
    (POW_1(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_1(SB_COORD_P[2]));
  d_sbb_polynomials[5] =
    SB_COORD_D[0] * (1.0 * FAC_3 / (FAC_1 * FAC_1 * FAC_1)) *
    (POW_0(SB_COORD_P[0]) * POW_1(SB_COORD_P[1]) * POW_1(SB_COORD_P[2])) +
    SB_COORD_D[1] * (1.0 * FAC_3 / (FAC_1 * FAC_1 * FAC_1)) *
    (POW_1(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_1(SB_COORD_P[2])) +
    SB_COORD_D[2] * (1.0 * FAC_3 / (FAC_1 * FAC_1 * FAC_1)) *
    (POW_1(SB_COORD_P[0]) * POW_1(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
  d_sbb_polynomials[6] =
    SB_COORD_D[0] * (1.0 * FAC_3 / (FAC_1 * FAC_2 * FAC_0)) *
    (POW_0(SB_COORD_P[0]) * POW_2(SB_COORD_P[1]) * POW_0(SB_COORD_P[2])) +
    SB_COORD_D[1] * (2.0 * FAC_3 / (FAC_1 * FAC_2 * FAC_0)) *
    (POW_1(SB_COORD_P[0]) * POW_1(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
    // SB_COORD_D[2] * (0.0 * FAC_3 / (FAC_1 * FAC_2 * FAC_0)) *
    // (POW_1(SB_COORD_P[0]) * POW_2(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
  d_sbb_polynomials[7] =
    SB_COORD_D[0] * (2.0 * FAC_3 / (FAC_2 * FAC_0 * FAC_1)) *
    (POW_1(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_1(SB_COORD_P[2])) +
    // SB_COORD_D[1] * (0.0 * FAC_3 / (FAC_2 * FAC_0 * FAC_1)) *
    // (POW_2(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_1(SB_COORD_P[2])) +
    SB_COORD_D[2] * (1.0 * FAC_3 / (FAC_2 * FAC_0 * FAC_1)) *
    (POW_2(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
  d_sbb_polynomials[8] =
    SB_COORD_D[0] * (2.0 * FAC_3 / (FAC_2 * FAC_1 * FAC_0)) *
    (POW_1(SB_COORD_P[0]) * POW_1(SB_COORD_P[1]) * POW_0(SB_COORD_P[2])) +
    SB_COORD_D[1] * (1.0 * FAC_3 / (FAC_2 * FAC_1 * FAC_0)) *
    (POW_2(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
    // SB_COORD_D[2] * (0.0 * FAC_3 / (FAC_2 * FAC_1 * FAC_0)) *
    // (POW_2(SB_COORD_P[0]) * POW_1(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
  d_sbb_polynomials[9] =
    SB_COORD_D[0] * (3.0 * FAC_3 / (FAC_3 * FAC_0 * FAC_0)) *
    (POW_2(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));
    // SB_COORD_D[1] * (0.0 * FAC_3 / (FAC_3 * FAC_0 * FAC_0)) *
    // (POW_3(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_0(SB_COORD_P[2])) +
    // SB_COORD_D[2] * (0.0 * FAC_3 / (FAC_3 * FAC_0 * FAC_0)) *
    // (POW_3(SB_COORD_P[0]) * POW_0(SB_COORD_P[1]) * POW_0(SB_COORD_P[2]));

#undef SB_COORD_P
#undef SB_COORD_D
#undef POW_0
#undef POW_1
#undef POW_2
#undef POW_3
#undef FAC_0
#undef FAC_1
#undef FAC_2
#undef FAC_3
}

static void get_derivative_weights(
  struct gauss_nnn_patch * gauss_nnn_patch, double coordinate_xyz[3],
  double direction[3], struct weight_vector_data * weights,
  double mult_factor) {

  // compute w_p
  double d_sbb_vertex_polynomials[HCSBB_NUM_SBB_COEFFS];
  compute_d_sbb_polynomials_3d(
    gauss_nnn_patch->bnd_triangle, direction, coordinate_xyz,
    d_sbb_vertex_polynomials);

  // compute w_p * (w_g * w_nnn)
  size_t * src_points = gauss_nnn_patch->src_points;
  size_t num_src_points = gauss_nnn_patch->num_src_points;
  double * d_data_weights = gauss_nnn_patch->weights;
  for (size_t i = 0, k = 0; i < num_src_points; ++i) {

    double weight = 0.0;
    for (size_t j = 0; j < HCSBB_NUM_SBB_COEFFS; ++j, ++k)
      weight += d_sbb_vertex_polynomials[j] * d_data_weights[k];

    weights[i].weight = weight * mult_factor;
    weights[i].point_id = src_points[i];
  }
}

// The derivatives at the vertices in the direction
// of the edge (d = v_j - v_i, which is not tangential to the sphere) are split
// into a tangential part (estimated from the patch) and a radial part. The
// radial derivative of the homogeneous cubic extension is 3*f(v) (Euler); here
// the source data value f(v) is used instead of the value of the patch fit.
// This makes the cross-boundary derivative at the vertices independent of the
// triangle, which is required for the interpolant to be C^1.
// c_210 = f(v_i) + D_d p(v_i)/3
//       = f(v_i) * (1 + d.v_i) + D_{d_T} p(v_i)/3, d_T = d - (d.v_i) v_i
static void compute_edge_coefficients(
  struct edge_interp_data * edge_data, size_t num_edges) {

  size_t edge_weight_vector_data_buffer_size = 0;
  // count total number of weight_vector_data elements required
  // (edges without derivative data at their vertices are not required, all
  //  target points depending on them were dropped)
  for (size_t i = 0; i < num_edges; ++i)
    if ((edge_data[i].vertex_d_data[0]->gauss_nnn_patch != NULL) &&
        (edge_data[i].vertex_d_data[1]->gauss_nnn_patch != NULL))
      edge_weight_vector_data_buffer_size +=
        2 + edge_data[i].vertex_d_data[0]->gauss_nnn_patch->num_src_points +
        edge_data[i].vertex_d_data[1]->gauss_nnn_patch->num_src_points;

  // 2 -> two corner weights
  // 2*(HCSBB_NUM_GAUSS_POINTS*HCSBB_GAUSS_NNN+1)
  //   -> maximum number of weights per edge coefficient
  struct weight_vector_data * curr_edge_weight_vector_data =
    (edge_weight_vector_data_buffer_size > 0)?
      xmalloc(edge_weight_vector_data_buffer_size *
              sizeof(*curr_edge_weight_vector_data)):NULL;

  for (size_t i = 0; i < num_edges; ++i) {

    struct edge_interp_data * curr_edge = edge_data + i;
    struct vertex_interp_data * curr_vertex_d_data[2] = {
      curr_edge->vertex_d_data[0], curr_edge->vertex_d_data[1]};

    if ((curr_vertex_d_data[0]->gauss_nnn_patch == NULL) ||
        (curr_vertex_d_data[1]->gauss_nnn_patch == NULL)) {
      curr_edge->c[0] =
        (struct weight_vector){.data = curr_edge_weight_vector_data, .n = 0};
      curr_edge->c[1] = curr_edge->c[0];
      continue;
    }

    double direction[3] = {
      curr_vertex_d_data[1]->coordinate_xyz[0] -
      curr_vertex_d_data[0]->coordinate_xyz[0],
      curr_vertex_d_data[1]->coordinate_xyz[1] -
      curr_vertex_d_data[0]->coordinate_xyz[1],
      curr_vertex_d_data[1]->coordinate_xyz[2] -
      curr_vertex_d_data[0]->coordinate_xyz[2]};

    // c_210 and c_120
    for (size_t j = 0; j < 2; ++j) {

      size_t n = curr_vertex_d_data[j]->gauss_nnn_patch->num_src_points + 1;

      double * v = curr_vertex_d_data[j]->coordinate_xyz;
      double d_dot_v =
        direction[0] * v[0] + direction[1] * v[1] + direction[2] * v[2];
      double tangential_direction[3] = {
        direction[0] - d_dot_v * v[0],
        direction[1] - d_dot_v * v[1],
        direction[2] - d_dot_v * v[2]};
      get_derivative_weights(
        curr_vertex_d_data[j]->gauss_nnn_patch,
        curr_vertex_d_data[j]->coordinate_xyz, tangential_direction,
        curr_edge_weight_vector_data, 1.0/3.0);

      curr_edge_weight_vector_data[n-1].weight = 1.0 + d_dot_v;
      curr_edge_weight_vector_data[n-1].point_id =
        curr_edge->vertex_d_data[j]->src_point;
      curr_edge->c[j].data = curr_edge_weight_vector_data;
      curr_edge->c[j].n = n;

      direction[0] *= -1, direction[1] *= -1, direction[2] *= -1;

      curr_edge_weight_vector_data += n;
    }
  }
}

static int compare_weight_vector_data_pos_weight(
  void const * a, void const * b) {

  struct weight_vector_data const * weight_a =
    ((struct weight_vector_data_pos const *)a)->weight;
  struct weight_vector_data const * weight_b =
    ((struct weight_vector_data_pos const *)b)->weight;

  int ret = (weight_a->point_id > weight_b->point_id) -
            (weight_a->point_id < weight_b->point_id);
  if (ret) return ret;
  double abs_weight_a = fabs(weight_a->weight);
  double abs_weight_b = fabs(weight_b->weight);
  ret = (abs_weight_a > abs_weight_b) - (abs_weight_a < abs_weight_b);
  if (ret) return ret;
  return (weight_a->weight > weight_b->weight) -
         (weight_a->weight < weight_b->weight);
}

static int compare_weight_vector_data_point(
  void  const * a, void const * b) {

  struct weight_vector_data const * weight_a =
    (struct weight_vector_data const *)a;
  struct weight_vector_data const * weight_b =
    (struct weight_vector_data const *)b;

  return (weight_a->point_id > weight_b->point_id) -
         (weight_a->point_id < weight_b->point_id);
}

static int compare_weight_vector_data_pos_pos(
  void const * a, void const * b) {

  return ((struct weight_vector_data_pos const *)a)->pos -
         ((struct weight_vector_data_pos const *)b)->pos;
}

static void compact_weight_vector_data(
  struct weight_vector_data * weights, size_t * n,
  struct weight_vector_data_pos * buffer) {

  size_t n_ = *n;

  if (n_ <= 1) return;

  for (size_t i = 0; i < n_; ++i) {
    buffer[i].weight = weights + i;
    buffer[i].pos = i;
  }

  qsort(buffer, n_, sizeof(*buffer), compare_weight_vector_data_pos_weight);

  size_t new_n = 1;
  struct weight_vector_data_pos * prev_weight_data_pos = buffer;
  struct weight_vector_data * prev_weight_data = prev_weight_data_pos->weight;
  struct weight_vector_data_pos * curr_weight_data_pos = buffer + 1;
  for (size_t i = 1; i < n_; ++i, ++curr_weight_data_pos) {

    struct weight_vector_data * curr_weight_data = curr_weight_data_pos->weight;
    if (!compare_weight_vector_data_point(prev_weight_data, curr_weight_data)) {
      prev_weight_data->weight += curr_weight_data->weight;
      if (prev_weight_data_pos->pos > curr_weight_data_pos->pos)
        prev_weight_data_pos->pos = curr_weight_data_pos->pos;
    } else {
      ++new_n;
      ++prev_weight_data_pos;
      *prev_weight_data_pos = *curr_weight_data_pos;
      prev_weight_data = prev_weight_data_pos->weight;
    }
  }

  if (n_ == new_n) return;

  qsort(buffer, new_n, sizeof(*buffer), compare_weight_vector_data_pos_pos);

  for (size_t i = 0; i < new_n; ++i) weights[i] = *(buffer[i].weight);

  *n = new_n;
}

static void compute_triangle_coefficients(
  struct triangle_interp_data * triangle_data, size_t num_triangles,
  size_t max_patch_size) {

  // maximum number of coefficients per c_111 alpha value
  // 6 edge coefficients (max_patch_size + 1)
  // 2 corner coefficients (1)
  // 1 middle point coefficient (max_patch_size)
  struct weight_vector_data * weight_vector_data_buffer =
    xmalloc((6 * (max_patch_size + 1) + 2 * 1 + max_patch_size) *
             sizeof(*weight_vector_data_buffer));
  struct weight_vector_data_pos * weight_vector_data_pos_buffer =
    xmalloc((6 * (max_patch_size + 1) + 2 * 1 + max_patch_size) *
             sizeof(*weight_vector_data_pos_buffer));

  struct triangle_interp_data * curr_triangle = triangle_data;
  for (size_t i = 0; i < num_triangles; ++i, ++curr_triangle) {

    // triangles without complete derivative data are not required (all
    // target points depending on them were dropped)
    int has_derivative_data = 1;
    for (size_t k = 0; k < 3; ++k) {
      struct edge_interp_data * edge = curr_triangle->edges[k];
      has_derivative_data &=
        (edge->vertex_d_data[0]->gauss_nnn_patch != NULL) &&
        (edge->vertex_d_data[1]->gauss_nnn_patch != NULL) &&
        (edge->middle_d_data.gauss_nnn_patch != NULL);
    }
    if (!has_derivative_data) {
      for (size_t k = 0; k < 3; ++k)
        curr_triangle->c_111_a[k] = (struct weight_vector){.data = NULL, .n = 0};
      continue;
    }

    // z_w0/3 = B_020(w0) * (b_0(g0)*c_120 + b_1(g0)*c_030 + b_2(g0)*c_021) +
    //          B_011(w0) * (b_0(g0)*a_1     b_1(g0)*c_021 + b_2(g0)*c_012) +
    //          B_002(w0) * (b_0(g0)*c_102 + b_1(g0)*c_012 + b_2(g0)*c_003)
    // w0 = ||v_1+v_2||  -> middle point of edge 0
    // g0 = v_2 x v_1    -> vector, which is a tangent of the sphere in w0 and
    //                      perpendicular to w0
    // z_w0 = D_g0 f(w0) -> directional derivative of f in w0 in the direction
    //                      of g0
    // =>
    // a_0 = (D_g f(w0)/3 -
    //        B_020(w0) * (b_0(g0)*c_120 + b_1(g0)*c_030 + b_2(g0)*c_021) -
    //        B_011(w0) * (                b_1(g0)*c_021 + b_2(g0)*c_012) -
    //        B_002(w0) * (b_0(g0)*c_102 + b_1(g0)*c_012 + b_2(g0)*c_003)) /
    //       (B_011(w0) * b_0(g0))
    // a_1 = (D_g f(w1)/3 -
    //        B_200(w1) * (b_0(g1)*c_300 + b_1(g1)*c_210 + b_2(g1)*c_201) -
    //        B_101(w1) * (b_0(g1)*c_201 +                 b_2(g1)*c_102) -
    //        B_002(w1) * (b_0(g1)*c_102 + b_1(g1)*c_012 + b_2(g1)*c_003)) /
    //       (B_101(w1) * b_1(g1))
    // a_2 = (D_g f(w2)/3 -
    //        B_200(w2) * (b_0(g2)*c_300 + b_1(g2)*c_210 + b_2(g2)*c_201) -
    //        B_110(w2) * (b_0(g2)*c_210 + b_1(g2)*c_120                ) -
    //        B_020(w2) * (b_0(g2)*c_120 + b_1(g2)*c_030 + b_2(g2)*c_021)) /
    //       (B_110(w2) * b_2(g2))

    struct edge_interp_data ** curr_edges = curr_triangle->edges;
    struct vertex_interp_data * vertex_d_data[3] = {
      curr_edges[2]->vertex_d_data[0],
      curr_edges[2]->vertex_d_data[1],
      curr_edges[1]->vertex_d_data[1]};
    size_t src_points[3] = {
      vertex_d_data[0]->src_point,
      vertex_d_data[1]->src_point,
      vertex_d_data[2]->src_point};

    // remark the corners of the triangle are sorted by global ids, the same is
    // true for the edge data
    struct weight_vector_data c_3_data[3] = {
      {.weight = 1.0, .point_id = src_points[0]},
      {.weight = 1.0, .point_id = src_points[1]},
      {.weight = 1.0, .point_id = src_points[2]}};
    struct weight_vector c_3[3] = {{.data = &(c_3_data[0]), .n = 1},
                                   {.data = &(c_3_data[1]), .n = 1},
                                   {.data = &(c_3_data[2]), .n = 1}};
    struct weight_vector * c_300 = &(c_3[0]);
    struct weight_vector * c_030 = &(c_3[1]);
    struct weight_vector * c_003 = &(c_3[2]);
    struct weight_vector * c_021 = &(curr_edges[0]->c[0]);
    struct weight_vector * c_012 = &(curr_edges[0]->c[1]);
    struct weight_vector * c_201 = &(curr_edges[1]->c[0]);
    struct weight_vector * c_102 = &(curr_edges[1]->c[1]);
    struct weight_vector * c_210 = &(curr_edges[2]->c[0]);
    struct weight_vector * c_120 = &(curr_edges[2]->c[1]);

    double corner_coordinate_xyz[3][3] = {
      {vertex_d_data[0]->coordinate_xyz[0],
       vertex_d_data[0]->coordinate_xyz[1],
       vertex_d_data[0]->coordinate_xyz[2]},
      {vertex_d_data[1]->coordinate_xyz[0],
       vertex_d_data[1]->coordinate_xyz[1],
       vertex_d_data[1]->coordinate_xyz[2]},
      {vertex_d_data[2]->coordinate_xyz[0],
       vertex_d_data[2]->coordinate_xyz[1],
       vertex_d_data[2]->coordinate_xyz[2]}};

    // vector which are tangents of the sphere in the middle points of the edges
    // and are perpendicular to the edges
    double * g[3] = {
      &(curr_edges[0]->g[0]), &(curr_edges[1]->g[0]), &(curr_edges[2]->g[0])};

    // spherical barycentric coordinates of g
    double b_g[3][3] = {{g[0][0], g[0][1], g[0][2]},
                        {g[1][0], g[1][1], g[1][2]},
                        {g[2][0], g[2][1], g[2][2]}};
    compute_sb_coords(
      &(b_g[0][0]), 3, corner_coordinate_xyz, "compute_triangle_coefficients");

    // computing quadratic spherical Bernstein-Bezier polynomials for the edge
    // middle points (e.g. B_020(w0)) using w0 as an example
    //   I. w0 is in the middle of the edge opposing corner 0
    //  II. for the barycentric coordinates if w0 we can say the following
    //    a) b_0(w0) = 0 -> because it is on the edge opposing v0
    //    b) b_1(w0) = b_2(w0) -> because it is in the middle between v1 and v2
    // III. B_ijk(p) = d!/(i!*j!*k!) * b_0(p)^i * b_1(p)^j * b_2(p)^k
    //      -> for all (i + j + k) = d
    //      -> p = w0 and d = 2 in our case
    //
    // from II.a) it follows: B_200 = B_110 = B_101 = 0
    // from II.b) it follows: B_020 = B_002 = 2 * B_011 = b_1(w0) = b_2(w0) = bw

    double bw[3] = {
      curr_edges[0]->sb_coord_middle_point *
      curr_edges[0]->sb_coord_middle_point,
      curr_edges[1]->sb_coord_middle_point *
      curr_edges[1]->sb_coord_middle_point,
      curr_edges[2]->sb_coord_middle_point *
      curr_edges[2]->sb_coord_middle_point};

#define COPY_D_DATA(edge_idx) \
  { \
    get_derivative_weights( \
      curr_edges[edge_idx]->middle_d_data.gauss_nnn_patch, \
      curr_edges[edge_idx]->middle_d_data.coordinate_xyz, g[edge_idx], \
      weight_vector_data_buffer + n, 1.0 / 3.0); \
    n += curr_edges[edge_idx]->middle_d_data.gauss_nnn_patch->num_src_points; \
  }
#define COPY_COEFF(c_ijk, edge_idx, b_idx, bw_factor) \
  { \
    struct weight_vector_data * curr_buffer = weight_vector_data_buffer + n; \
    size_t curr_n = c_ijk->n; \
    memcpy(curr_buffer, c_ijk->data, curr_n * sizeof(*curr_buffer)); \
    n += curr_n; \
    double factor = - bw[edge_idx] * b_g[edge_idx][b_idx] * bw_factor; \
    for (size_t i_ = 0; i_ < curr_n; ++i_) curr_buffer[i_].weight *= factor; \
  }
#define MULT_COEFF(edge_idx) \
  { \
    double factor = 1.0 / (2.0 * bw[edge_idx] * b_g[edge_idx][edge_idx]); \
    for (size_t i_ = 0; i_ < n; ++i_) \
      weight_vector_data_buffer[i_].weight *= factor; \
  }
#define COMPACT_WEIGHTS(edge_idx) \
  { \
    compact_weight_vector_data( \
      weight_vector_data_buffer, &n, weight_vector_data_pos_buffer); \
    curr_triangle->c_111_a[edge_idx].data = \
      xmalloc(n * sizeof(*(curr_triangle->c_111_a[edge_idx].data))); \
    memcpy(curr_triangle->c_111_a[edge_idx].data, weight_vector_data_buffer, \
           n * sizeof(*weight_vector_data_buffer)); \
    curr_triangle->c_111_a[edge_idx].n = n; \
  }

    // a_0 = (D_g f(w0)/3 -
    //        B_020(w0) * (b_0(g0)*c_120 + b_1(g0)*c_030 + b_2(g0)*c_021) -
    //        B_011(w0) * (                b_1(g0)*c_021 + b_2(g0)*c_012) -
    //        B_002(w0) * (b_0(g0)*c_102 + b_1(g0)*c_012 + b_2(g0)*c_003)) /
    //       (B_011(w0) * b_0(g0))
    size_t n = 0;
    COPY_D_DATA(0); // D_g f(w0)/3
    COPY_COEFF(c_120, 0, 0, 1.0); // - B_020(w0) * b_0(g0) * c_120
    COPY_COEFF(c_030, 0, 1, 1.0); // - B_020(w0) * b_1(g0) * c_030
    COPY_COEFF(c_021, 0, 2, 1.0); // - B_020(w0) * b_2(g0) * c_021
    COPY_COEFF(c_021, 0, 1, 2.0); // - B_011(w0) * b_1(g0) * c_021
    COPY_COEFF(c_012, 0, 2, 2.0); // - B_011(w0) * b_2(g0) * c_012
    COPY_COEFF(c_102, 0, 0, 1.0); // - B_002(w0) * b_0(g0) * c_102
    COPY_COEFF(c_012, 0, 1, 1.0); // - B_002(w0) * b_1(g0) * c_012
    COPY_COEFF(c_003, 0, 2, 1.0); // - B_002(w0) * b_2(g0) * c_003
    MULT_COEFF(0); // (...) / (B_011(w0) * b_0(g0))
    COMPACT_WEIGHTS(0); // a_0 = ...

    // a_1 = (D_g f(w1)/3 -
    //        B_200(w1) * (b_0(g1)*c_300 + b_1(g1)*c_210 + b_2(g1)*c_201) -
    //        B_101(w1) * (b_0(g1)*c_201 +                 b_2(g1)*c_102) -
    //        B_002(w1) * (b_0(g1)*c_102 + b_1(g1)*c_012 + b_2(g1)*c_003)) /
    //       (B_101(w1) * b_1(g1))
    n = 0;
    COPY_D_DATA(1); // D_g f(w1)/3
    COPY_COEFF(c_300, 1, 0, 1.0); // - B_200(w1) * b_0(g1) * c_300
    COPY_COEFF(c_210, 1, 1, 1.0); // - B_200(w1) * b_1(g1) * c_210
    COPY_COEFF(c_201, 1, 2, 1.0); // - B_200(w1) * b_2(g1) * c_201
    COPY_COEFF(c_201, 1, 0, 2.0); // - B_101(w1) * b_0(g1) * c_201
    COPY_COEFF(c_102, 1, 2, 2.0); // - B_101(w1) * b_2(g1) * c_102
    COPY_COEFF(c_102, 1, 0, 1.0); // - B_002(w1) * b_0(g1) * c_102
    COPY_COEFF(c_012, 1, 1, 1.0); // - B_002(w1) * b_1(g1) * c_012
    COPY_COEFF(c_003, 1, 2, 1.0); // - B_002(w1) * b_2(g1) * c_003
    MULT_COEFF(1); // (...) / (B_101(w1) * b_1(g1))
    COMPACT_WEIGHTS(1); // a_1 = ...

    // a_2 = (D_g f(w2)/3 -
    //        B_200(w2) * (b_0(g2)*c_300 + b_1(g2)*c_210 + b_2(g2)*c_201) -
    //        B_110(w2) * (b_0(g2)*c_210 + b_1(g2)*c_120                ) -
    //        B_020(w2) * (b_0(g2)*c_120 + b_1(g2)*c_030 + b_2(g2)*c_021)) /
    //       (B_110(w2) * b_2(g2))
    n = 0;
    COPY_D_DATA(2); // D_g f(w2)/3
    COPY_COEFF(c_300, 2, 0, 1.0); // - B_200(w2) * b_0(g2) * c_300
    COPY_COEFF(c_210, 2, 1, 1.0); // - B_200(w2) * b_1(g2) * c_210
    COPY_COEFF(c_201, 2, 2, 1.0); // - B_200(w2) * b_2(g2) * c_201
    COPY_COEFF(c_210, 2, 0, 2.0); // - B_110(w2) * b_0(g2) * c_210
    COPY_COEFF(c_120, 2, 1, 2.0); // - B_110(w2) * b_1(g2) * c_120
    COPY_COEFF(c_120, 2, 0, 1.0); // - B_020(w2) * b_0(g2) * c_120
    COPY_COEFF(c_030, 2, 1, 1.0); // - B_020(w2) * b_1(g2) * c_030
    COPY_COEFF(c_021, 2, 2, 1.0); // - B_020(w2) * b_2(g2) * c_021
    MULT_COEFF(2); // (...) / (B_110(w2) * b_2(g2))
    COMPACT_WEIGHTS(2); // a_2 = ...

#undef COMPACT_WEIGHTS
#undef MULT_COEFF
#undef COPY_COEFF
#undef COPY_D_DATA
  }
  free(weight_vector_data_buffer);
  free(weight_vector_data_pos_buffer);
}

static size_t get_max_num_weights(
  struct tgt_point_search_data * tgt_point_data) {

  YAC_ASSERT(
    (tgt_point_data->type_flag == ON_VERTEX) ||
    (tgt_point_data->type_flag == ON_EDGE) ||
    (tgt_point_data->type_flag == ON_TRIANGLE), "invalid type_flag")
  switch(tgt_point_data->type_flag) {

    case (ON_VERTEX):
      return 1;
    case (ON_EDGE):
      return 2 + tgt_point_data->interp_data.edge->c[0].n +
             tgt_point_data->interp_data.edge->c[1].n;
    default:
    case (ON_TRIANGLE): {
      struct triangle_interp_data * triangle_data =
        tgt_point_data->interp_data.triangle;
      return 3 +
             triangle_data->edges[0]->c[0].n + triangle_data->edges[0]->c[1].n +
             triangle_data->edges[1]->c[0].n + triangle_data->edges[1]->c[1].n +
             triangle_data->edges[2]->c[0].n + triangle_data->edges[2]->c[1].n +
             triangle_data->c_111_a[0].n +
             triangle_data->c_111_a[1].n +
             triangle_data->c_111_a[2].n;
    }
  };
}

static void compute_hcsbb_weights_vertex(
  struct tgt_point_search_data * tgt_point_data,
  struct weight_vector_data * weights, size_t * n) {

  weights[0].weight = 1.0;
  weights[0].point_id = tgt_point_data->src_points[0];
  *n = 1;
}

static void compute_hcsbb_weights_edge(
  struct tgt_point_search_data * tgt_point_data,
  struct weight_vector_data * weights, size_t * n) {

  // spherical barycentric coordinates of the target point
  double * sb_coords = tgt_point_data->sb_coords;

  // compute the spherical Bernstein base polynomials for the given vertices
  // (since the target point is on the edge, we only need a subset of the
  //  polynomials, because the rest are zero anyway)
  // B_ijk(p) = d!/(i!*j!*k!) * b_0(p)^i * b_1(p)^j * b_2(p)^k
  double B_300 = sb_coords[0] * sb_coords[0] * sb_coords[0];
  double B_030 = sb_coords[1] * sb_coords[1] * sb_coords[1];
  double B_210 = 3.0 * sb_coords[0] * sb_coords[0] * sb_coords[1];
  double B_120 = 3.0 * sb_coords[0] * sb_coords[1] * sb_coords[1];

  // c_300 = f(v1)
  // c_030 = f(v2)
  // c_210 and c_120
  struct weight_vector * c = &(tgt_point_data->interp_data.edge->c[0]);

  // f(p) = SUM(c_ijk * B_ijk) // for 300, 030, 210, and 120

  size_t * src_points = tgt_point_data->src_points;

  // c_300 * B_300
  // weights[0].weight = B_300 + B_210;
  weights[0].weight = B_300;
  weights[0].point_id = src_points[0];
  // c_030 * B_030
  // weights[1].weight = B_030 + B_120;
  weights[1].weight = B_030;
  weights[1].point_id = src_points[1];
  // c_210 * B_210
  struct weight_vector_data * curr_weights = weights + 2;
  memcpy(curr_weights, c[0].data, c[0].n * sizeof(*curr_weights));
  for (size_t i = 0; i < c[0].n; ++i) curr_weights[i].weight *= B_210;
  // c_120 * B_120
  curr_weights += c[0].n;
  memcpy(curr_weights, c[1].data, c[1].n * sizeof(*curr_weights));
  for (size_t i = 0; i < c[1].n; ++i) curr_weights[i].weight *= B_120;

  *n = 2 + c[0].n + c[1].n;
}

static void evaluate_blending_function(
  double * sb_coords, double * A) {

  double b[3] = {sb_coords[1]*sb_coords[1] * sb_coords[2]*sb_coords[2],
                 sb_coords[0]*sb_coords[0] * sb_coords[2]*sb_coords[2],
                 sb_coords[0]*sb_coords[0] * sb_coords[1]*sb_coords[1]};
  double temp = 1.0 / (b[0] + b[1] + b[2]);

  for (size_t i = 0; i < 3; ++i) {

    if (fabs(b[i]) < 1e-9) A[i] = 0.0;
    else                   A[i] = b[i] * temp;
  }
}

static void compute_hcsbb_weights_triangle(
  struct tgt_point_search_data * tgt_point_data,
  struct weight_vector_data * weights, size_t * n) {

  // spherical barycentric coordinates of the target point
  double * sb_coords = tgt_point_data->sb_coords;

  struct edge_interp_data * curr_edges[3] = {
    tgt_point_data->interp_data.triangle->edges[0],
    tgt_point_data->interp_data.triangle->edges[1],
    tgt_point_data->interp_data.triangle->edges[2]};
    struct vertex_interp_data * vertex_d_data[3] = {
      curr_edges[2]->vertex_d_data[0],
      curr_edges[2]->vertex_d_data[1],
      curr_edges[1]->vertex_d_data[1]};

  // compute the spherical Bernstein base polynomials for the given vertices
  // B_ijk(p) = d!/(i!*j!*k!) * b_0(p)^i * b_1(p)^j * b_2(p)^k
  double B_vertex[3] =
    {sb_coords[0] * sb_coords[0] * sb_coords[0],  // B_300
     sb_coords[1] * sb_coords[1] * sb_coords[1],  // B_030
     sb_coords[2] * sb_coords[2] * sb_coords[2]}; // B_003
  double B_edge[3][2] =
    {{3.0 * sb_coords[1] * sb_coords[1] * sb_coords[2],   // B_021
      3.0 * sb_coords[1] * sb_coords[2] * sb_coords[2]},  // B_012
     {3.0 * sb_coords[0] * sb_coords[0] * sb_coords[2],   // B_201
      3.0 * sb_coords[0] * sb_coords[2] * sb_coords[2]},  // B_102
     {3.0 * sb_coords[0] * sb_coords[0] * sb_coords[1],   // B_210
      3.0 * sb_coords[0] * sb_coords[1] * sb_coords[1]}}; // B_120
  double B_111 = 6.0 * sb_coords[0] * sb_coords[1] * sb_coords[2];

  // f(p) = SUM(c_ijk * B_ijk) // for all (i+j+k) = 3

  // the three vertices coefficients (300, 030, and 003)
  for (size_t i = 0; i < 3; ++i) {
    weights[i].weight = B_vertex[i];
    weights[i].point_id = vertex_d_data[i]->src_point;
  }

  size_t n_ = 3;

  // the six edges coefficients
  struct weight_vector * c_ijk[3][2] = {
    {&(curr_edges[0]->c[0]),  // c_021
     &(curr_edges[0]->c[1])}, // c_012
    {&(curr_edges[1]->c[0]),  // c_201
     &(curr_edges[1]->c[1])}, // c_102
    {&(curr_edges[2]->c[0]),  // c_210
     &(curr_edges[2]->c[1])}  // c_120
  };
  for (size_t edge_idx = 0; edge_idx < 3; ++edge_idx) {
    for (size_t i = 0; i < 2; ++i) {
      struct weight_vector_data * curr_weights = weights + n_;
      size_t curr_n = c_ijk[edge_idx][i]->n;
      n_ += curr_n;
      memcpy(curr_weights, c_ijk[edge_idx][i]->data,
             c_ijk[edge_idx][i]->n * sizeof(*curr_weights));
      double B = B_edge[edge_idx][i];
      for (size_t j = 0; j < curr_n; ++j)
        curr_weights[j].weight *= B;
    }
  }

  // the middle vertex
  // c_111 = SUM(c_111_a[i] * A[i]) // for i = 0..2
  // where a is the blending function
  double A[3];
  evaluate_blending_function(sb_coords, &(A[0]));

  struct weight_vector * c_111_a =
    tgt_point_data->interp_data.triangle->c_111_a;
  for (size_t i = 0; i < 3; ++i) {
    struct weight_vector_data * curr_weights = weights + n_;
    size_t curr_n = c_111_a[i].n;
    n_ += curr_n;
    memcpy(curr_weights, c_111_a[i].data, curr_n * sizeof(*curr_weights));
    double B_111_x_A_i = B_111 * A[i];
    for (size_t j = 0; j < curr_n; ++j)
      curr_weights[j].weight *= B_111_x_A_i;
  }

  *n = n_;
}

static void compute_hcsbb_weights(
  struct tgt_point_search_data * tgt_point_data,
  struct weight_vector_data * weights, size_t * n,
  struct weight_vector_data_pos * compact_buffer) {

  YAC_ASSERT(
    (tgt_point_data->type_flag == ON_VERTEX) ||
    (tgt_point_data->type_flag == ON_EDGE) ||
    (tgt_point_data->type_flag == ON_TRIANGLE), "invalid type_flag")

  switch(tgt_point_data->type_flag) {

    case (ON_VERTEX):
      compute_hcsbb_weights_vertex(tgt_point_data, weights, n);
      break;
    case (ON_EDGE):
      compute_hcsbb_weights_edge(tgt_point_data, weights, n);
      break;
    default:
    case (ON_TRIANGLE):
      compute_hcsbb_weights_triangle(tgt_point_data, weights, n);
      break;
  }

  compact_weight_vector_data(weights, n, compact_buffer);
}

static void compute_weights(
  struct tgt_point_search_data * tgt_point_data, size_t num_tgt_points,
  struct edge_interp_data * edge_data, size_t num_edges,
  struct triangle_interp_data * triangle_data, size_t num_triangles,
  struct weight_vector_data ** weights, size_t ** num_weights_per_tgt,
  size_t * total_num_weights, size_t max_patch_size) {

  //--------------------------------------------------------------------------
  // prepare patch data for the computation of the weights for each individual
  // target point
  //--------------------------------------------------------------------------

  // compute edge coefficients
  compute_edge_coefficients(edge_data, num_edges);

  // compute triangle coefficients
  compute_triangle_coefficients(triangle_data, num_triangles, max_patch_size);

  struct weight_vector_data * weight_vector_data = NULL;
  size_t weight_vector_data_array_size = 0;
  size_t total_num_weights_ = 0;
  size_t * num_weights_per_tgt_ =
    xmalloc(num_tgt_points * sizeof(*num_weights_per_tgt_));
  struct weight_vector_data_pos * compact_buffer =
    xmalloc((3 * 1 + // c_300, c_030, c_003
             3 * (1 + max_patch_size) + // c_012, c_021, c_102, ...
             3 * (max_patch_size + 2 +
                  6 * (1 + max_patch_size))) * // c_111_a[3]
             sizeof(*compact_buffer));

  //--------------------------------------
  // compute weights for the target points
  //--------------------------------------

  for (size_t i = 0; i < (num_tgt_points + 127) / 128; ++i) {

    size_t curr_num_tgt_points = MIN(128, num_tgt_points - i * 128);
    struct tgt_point_search_data * curr_tgt_point_data =
      tgt_point_data + i * 128;
    size_t * curr_num_weights_per_tgt = num_weights_per_tgt_ + i * 128;

    size_t curr_max_num_weights = 0;
    for (size_t j = 0; j < curr_num_tgt_points; ++j)
      curr_max_num_weights += get_max_num_weights(curr_tgt_point_data + j);

    ENSURE_ARRAY_SIZE(weight_vector_data, weight_vector_data_array_size,
                      total_num_weights_ + curr_max_num_weights);

    for (size_t j = 0; j < curr_num_tgt_points; ++j) {
      compute_hcsbb_weights(
        curr_tgt_point_data + j, weight_vector_data + total_num_weights_,
        curr_num_weights_per_tgt + j, compact_buffer);
      total_num_weights_ += curr_num_weights_per_tgt[j];
    }
  }

  free(compact_buffer);

  *weights =
    xrealloc(
      weight_vector_data, total_num_weights_ * sizeof(*weight_vector_data));
  *num_weights_per_tgt = num_weights_per_tgt_;
  *total_num_weights = total_num_weights_;
}

static inline int compare_tgt_point_search_data(
  const void * a, const void * b) {

  struct tgt_point_search_data const * a_ = a;
  struct tgt_point_search_data const * b_ = b;

  int ret;
  if ((ret = a_->is_masked - b_->is_masked)) return ret;
  if (a_->is_masked) return 0;
  if ((ret = (int)(a_->type_flag) - (int)(b_->type_flag))) return ret;
  for (int i = 0; i <= (int)a_->type_flag; ++i)
    if ((ret = (a_->src_points[i] > b_->src_points[i]) -
               (a_->src_points[i] < b_->src_points[i]))) return ret;
  return (a_->tgt_point > b_->tgt_point) - (a_->tgt_point < b_->tgt_point);
}

static void generate_bnd_triangle(
  size_t * points, yac_const_coordinate_pointer coords,
  double bnd_triangle[][3]) {

  double point_coords[HCSBB_D_NNN][3];

  for (size_t i = 0; i < HCSBB_D_NNN; ++i)
    memcpy(point_coords[i], coords[points[i]], 3 * sizeof(double));

  yac_compute_bnd_triangle(
    &(point_coords[0][0]), HCSBB_D_NNN, bnd_triangle, 16);
}

// exact comparison (a tolerance would make the order non-transitive and the
// merged representative dependent on the other triangles on this process)
static int compare_bnd_triangles(void const * a, void const * b) {

  double const * tri_a = a,  * tri_b = b;
  int ret = 0;

  for (size_t i = 0; (!ret) && (i < 9); ++i) {
    double a_ = tri_a[i], b_ = tri_b[i];
    ret = (a_ > b_) - (a_ < b_);
  }
  return ret;
}

static void generate_gauss_legendre_points(
  double gauss_vertices[HCSBB_NUM_GAUSS_POINTS][3],
  double gauss_sb_coords[HCSBB_NUM_GAUSS_POINTS][3],
  double bnd_triangle[3][3]) {

#if HCSBB_GAUSS_ORDER == 3
  static double const abscissa[HCSBB_NUM_GAUSS_POINTS][3] = {
    {1.0-0.333333333333333-0.333333333333333,0.333333333333333,0.333333333333333},
    {1.0-0.200000000000000-0.200000000000000,0.200000000000000,0.200000000000000},
    {1.0-0.600000000000000-0.200000000000000,0.600000000000000,0.200000000000000},
    {1.0-0.200000000000000-0.600000000000000,0.200000000000000,0.600000000000000}
  };
#elif HCSBB_GAUSS_ORDER == 4
  static double const abscissa[HCSBB_NUM_GAUSS_POINTS][3] = {
    {1.0-0.091576213509771-0.091576213509771,0.091576213509771,0.091576213509771},
    {1.0-0.816847572980459-0.091576213509771,0.816847572980459,0.091576213509771},
    {1.0-0.091576213509771-0.816847572980459,0.091576213509771,0.816847572980459},
    {1.0-0.445948490915965-0.445948490915965,0.445948490915965,0.445948490915965},
    {1.0-0.108103018168070-0.445948490915965,0.108103018168070,0.445948490915965},
    {1.0-0.445948490915965-0.108103018168070,0.445948490915965,0.108103018168070}
  };
#elif HCSBB_GAUSS_ORDER == 5
  static double const abscissa[HCSBB_NUM_GAUSS_POINTS][3] = {
    {1.0-0.333333333333333-0.333333333333333,0.333333333333333,0.333333333333333},
    {1.0-0.101286507323456-0.101286507323456,0.101286507323456,0.101286507323456},
    {1.0-0.797426985353087-0.101286507323456,0.797426985353087,0.101286507323456},
    {1.0-0.101286507323456-0.797426985353087,0.101286507323456,0.797426985353087},
    {1.0-0.470142064105115-0.470142064105115,0.470142064105115,0.470142064105115},
    {1.0-0.059715871789770-0.470142064105115,0.059715871789770,0.470142064105115},
    {1.0-0.470142064105115-0.059715871789770,0.470142064105115,0.059715871789770}
  };
#elif HCSBB_GAUSS_ORDER == 6
  static double const abscissa[HCSBB_NUM_GAUSS_POINTS][3] = {
    {1.0-0.063089014491502-0.063089014491502,0.063089014491502,0.063089014491502},
    {1.0-0.873821971016996-0.063089014491502,0.873821971016996,0.063089014491502},
    {1.0-0.063089014491502-0.873821971016996,0.063089014491502,0.873821971016996},
    {1.0-0.249286745170910-0.249286745170910,0.249286745170910,0.249286745170910},
    {1.0-0.501426509658179-0.249286745170910,0.501426509658179,0.249286745170910},
    {1.0-0.249286745170910-0.501426509658179,0.249286745170910,0.501426509658179},
    {1.0-0.310352451033785-0.053145049844816,0.310352451033785,0.053145049844816},
    {1.0-0.053145049844816-0.310352451033785,0.053145049844816,0.310352451033785},
    {1.0-0.636502499121399-0.053145049844816,0.636502499121399,0.053145049844816},
    {1.0-0.053145049844816-0.636502499121399,0.053145049844816,0.636502499121399},
    {1.0-0.636502499121399-0.310352451033785,0.636502499121399,0.310352451033785},
    {1.0-0.310352451033785-0.636502499121399,0.310352451033785,0.636502499121399}
  };
#elif HCSBB_GAUSS_ORDER == 7
  static double const abscissa[HCSBB_NUM_GAUSS_POINTS][3] = {
    {1.0-0.333333333333333-0.333333333333333,0.333333333333333,0.333333333333333},
    {1.0-0.260345966079038-0.260345966079038,0.260345966079038,0.260345966079038},
    {1.0-0.479308067841923-0.260345966079038,0.479308067841923,0.260345966079038},
    {1.0-0.260345966079038-0.479308067841923,0.260345966079038,0.479308067841923},
    {1.0-0.065130102902216-0.065130102902216,0.065130102902216,0.065130102902216},
    {1.0-0.869739794195568-0.065130102902216,0.869739794195568,0.065130102902216},
    {1.0-0.065130102902216-0.869739794195568,0.065130102902216,0.869739794195568},
    {1.0-0.312865496004874-0.048690315425316,0.312865496004874,0.048690315425316},
    {1.0-0.048690315425316-0.312865496004874,0.048690315425316,0.312865496004874},
    {1.0-0.638444188569809-0.048690315425316,0.638444188569809,0.048690315425316},
    {1.0-0.048690315425316-0.638444188569809,0.048690315425316,0.638444188569809},
    {1.0-0.638444188569809-0.312865496004874,0.638444188569809,0.312865496004874},
    {1.0-0.312865496004874-0.638444188569809,0.312865496004874,0.638444188569809}
  };
#elif HCSBB_GAUSS_ORDER == 8
  static double const abscissa[HCSBB_NUM_GAUSS_POINTS][3] = {
    {1.0-0.333333333333333-0.333333333333333,0.333333333333333,0.333333333333333},
    {1.0-0.081414823414554-0.459292588292723,0.081414823414554,0.459292588292723},
    {1.0-0.459292588292723-0.081414823414554,0.459292588292723,0.081414823414554},
    {1.0-0.459292588292723-0.459292588292723,0.459292588292723,0.459292588292723},
    {1.0-0.658861384496480-0.170569307751760,0.658861384496480,0.170569307751760},
    {1.0-0.170569307751760-0.658861384496480,0.170569307751760,0.658861384496480},
    {1.0-0.170569307751760-0.170569307751760,0.170569307751760,0.170569307751760},
    {1.0-0.898905543365938-0.050547228317031,0.898905543365938,0.050547228317031},
    {1.0-0.050547228317031-0.898905543365938,0.050547228317031,0.898905543365938},
    {1.0-0.050547228317031-0.050547228317031,0.050547228317031,0.050547228317031},
    {1.0-0.008394777409958-0.263112829634638,0.008394777409958,0.263112829634638},
    {1.0-0.263112829634638-0.008394777409958,0.263112829634638,0.008394777409958},
    {1.0-0.008394777409958-0.728492392955404,0.008394777409958,0.728492392955404},
    {1.0-0.728492392955404-0.008394777409958,0.728492392955404,0.008394777409958},
    {1.0-0.263112829634638-0.728492392955404,0.263112829634638,0.728492392955404},
    {1.0-0.728492392955404-0.263112829634638,0.728492392955404,0.263112829634638}
  };
#else
  static double const abscissa[1][3];
#error "interpolation_method_hcsbb: the specified gauss order is currently not supported."
#endif

  for (size_t i = 0; i < HCSBB_NUM_GAUSS_POINTS; ++i) {

    gauss_vertices[i][0] = bnd_triangle[0][0] * abscissa[i][0] +
                           bnd_triangle[1][0] * abscissa[i][1] +
                           bnd_triangle[2][0] * abscissa[i][2];
    gauss_vertices[i][1] = bnd_triangle[0][1] * abscissa[i][0] +
                           bnd_triangle[1][1] * abscissa[i][1] +
                           bnd_triangle[2][1] * abscissa[i][2];
    gauss_vertices[i][2] = bnd_triangle[0][2] * abscissa[i][0] +
                           bnd_triangle[1][2] * abscissa[i][1] +
                           bnd_triangle[2][2] * abscissa[i][2];
    double scale = 1.0 / sqrt(gauss_vertices[i][0] * gauss_vertices[i][0] +
                              gauss_vertices[i][1] * gauss_vertices[i][1] +
                              gauss_vertices[i][2] * gauss_vertices[i][2]);
    gauss_vertices[i][0] *= scale;
    gauss_vertices[i][1] *= scale;
    gauss_vertices[i][2] *= scale;
    gauss_sb_coords[i][0] = abscissa[i][0] * scale;
    gauss_sb_coords[i][1] = abscissa[i][1] * scale;
    gauss_sb_coords[i][2] = abscissa[i][2] * scale;
  }
}

// computes the spherical Bernstein basis polynomials
// for degree = 3 the polynomials B_ijk are ordered in the following order:
// B_003, B_012, B_021, B_030, B_102, B_111, B_120, B_201, B_210, B_300
static void compute_sbb_polynomials_gauss_3d(
  double sb_coords[HCSBB_NUM_GAUSS_POINTS][3],
  double sbb_polynomials[HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_GAUSS_POINTS]) {

#define POW_0(x) (1.0)
#define POW_1(x) ((x))
#define POW_2(x) ((x)*(x))
#define POW_3(x) ((x)*(x)*(x))
#define FAC_0 (1.0)
#define FAC_1 (1.0)
#define FAC_2 (2.0)
#define FAC_3 (6.0)

  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[0][vertex_idx] =
      (FAC_3 / (FAC_0 * FAC_0 * FAC_3)) * (POW_0(sb_coords[vertex_idx][0]) *
                                           POW_0(sb_coords[vertex_idx][1]) *
                                           POW_3(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[1][vertex_idx] =
      (FAC_3 / (FAC_0 * FAC_1 * FAC_2)) * (POW_0(sb_coords[vertex_idx][0]) *
                                           POW_1(sb_coords[vertex_idx][1]) *
                                           POW_2(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[2][vertex_idx] =
      (FAC_3 / (FAC_0 * FAC_2 * FAC_1)) * (POW_0(sb_coords[vertex_idx][0]) *
                                           POW_2(sb_coords[vertex_idx][1]) *
                                           POW_1(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[3][vertex_idx] =
      (FAC_3 / (FAC_0 * FAC_3 * FAC_0)) * (POW_0(sb_coords[vertex_idx][0]) *
                                           POW_3(sb_coords[vertex_idx][1]) *
                                           POW_0(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[4][vertex_idx] =
      (FAC_3 / (FAC_1 * FAC_0 * FAC_2)) * (POW_1(sb_coords[vertex_idx][0]) *
                                           POW_0(sb_coords[vertex_idx][1]) *
                                           POW_2(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[5][vertex_idx] =
      (FAC_3 / (FAC_1 * FAC_1 * FAC_1)) * (POW_1(sb_coords[vertex_idx][0]) *
                                           POW_1(sb_coords[vertex_idx][1]) *
                                           POW_1(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[6][vertex_idx] =
      (FAC_3 / (FAC_1 * FAC_2 * FAC_0)) * (POW_1(sb_coords[vertex_idx][0]) *
                                           POW_2(sb_coords[vertex_idx][1]) *
                                           POW_0(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[7][vertex_idx] =
      (FAC_3 / (FAC_2 * FAC_0 * FAC_1)) * (POW_2(sb_coords[vertex_idx][0]) *
                                           POW_0(sb_coords[vertex_idx][1]) *
                                           POW_1(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[8][vertex_idx] =
      (FAC_3 / (FAC_2 * FAC_1 * FAC_0)) * (POW_2(sb_coords[vertex_idx][0]) *
                                           POW_1(sb_coords[vertex_idx][1]) *
                                           POW_0(sb_coords[vertex_idx][2]));
  for (size_t vertex_idx = 0; vertex_idx < HCSBB_NUM_GAUSS_POINTS; ++vertex_idx)
    sbb_polynomials[9][vertex_idx] =
      (FAC_3 / (FAC_3 * FAC_0 * FAC_0)) * (POW_3(sb_coords[vertex_idx][0]) *
                                           POW_0(sb_coords[vertex_idx][1]) *
                                           POW_0(sb_coords[vertex_idx][2]));

#undef POW_0
#undef POW_1
#undef POW_2
#undef POW_3
#undef FAC_0
#undef FAC_1
#undef FAC_2
#undef FAC_3
}

static void inverse(double A[HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_SBB_COEFFS]) {

// LAPACKE_dsytrf_work and LAPACKE_dsytri might not be available (see yac_lapack_interface.h).
#ifdef YAC_LAPACK_NO_DSYTR
  lapack_int ipiv[HCSBB_NUM_SBB_COEFFS + 1] = {0};
  double work[HCSBB_NUM_SBB_COEFFS*HCSBB_NUM_SBB_COEFFS] = {0};

  YAC_ASSERT(
    !LAPACKE_dgetrf(
      LAPACK_COL_MAJOR, (lapack_int) HCSBB_NUM_SBB_COEFFS,
      (lapack_int) HCSBB_NUM_SBB_COEFFS, &A[0][0],
      (lapack_int) HCSBB_NUM_SBB_COEFFS, ipiv), "internal ERROR: dgetrf")

  YAC_ASSERT(
    !LAPACKE_dgetri_work(
      LAPACK_COL_MAJOR, (lapack_int) HCSBB_NUM_SBB_COEFFS, &A[0][0],
      (lapack_int) HCSBB_NUM_SBB_COEFFS, ipiv, work,
      (lapack_int) (HCSBB_NUM_SBB_COEFFS * HCSBB_NUM_SBB_COEFFS)),
      "internal ERROR: dgetri")
#else
  lapack_int ipiv[HCSBB_NUM_SBB_COEFFS] = {0};
  double work[HCSBB_NUM_SBB_COEFFS] = {0};

  YAC_ASSERT(
    !LAPACKE_dsytrf_work(
      LAPACK_COL_MAJOR, 'L', (lapack_int) HCSBB_NUM_SBB_COEFFS , &A[0][0],
      (lapack_int) HCSBB_NUM_SBB_COEFFS, ipiv, work,
      (lapack_int) HCSBB_NUM_SBB_COEFFS), "internal ERROR: dsytrf")

  YAC_ASSERT(
    !LAPACKE_dsytri_work(
      LAPACK_COL_MAJOR, 'L', (lapack_int) HCSBB_NUM_SBB_COEFFS , &A[0][0],
      (lapack_int) HCSBB_NUM_SBB_COEFFS, ipiv, work),
      "internal ERROR: dsytri")

  for (size_t i = 0; i < HCSBB_NUM_SBB_COEFFS; ++i)
    for (size_t j = i + 1; j < HCSBB_NUM_SBB_COEFFS; ++j)
      A[j][i] = A[i][j];
#endif
}

static void init_gauss_nnn_patch(
  struct gauss_nnn_patch * gauss_nnn_patch, double (*bnd_triangle)[3],
  double (*gauss_vertices)[3],
  double gauss_sbb_polynomials[HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_GAUSS_POINTS],
  double C[HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_SBB_COEFFS]) {

  // compute bounding triangle
  memcpy(&(gauss_nnn_patch->bnd_triangle[0][0]), bnd_triangle,
         3 * sizeof(*bnd_triangle));

  double gauss_sb_coords[HCSBB_NUM_GAUSS_POINTS][3];

  // compute gauss points
  generate_gauss_legendre_points(gauss_vertices, gauss_sb_coords, bnd_triangle);

  double (*w_g)[HCSBB_NUM_GAUSS_POINTS] =
    xmalloc(HCSBB_NUM_SBB_COEFFS * sizeof(w_g[0]));
  gauss_nnn_patch->weights = (double*)w_g;

  // compute w_g
  {
    // compute the spherical Bernstein basis polynomials for the
    // gauss points (P_g)
    compute_sbb_polynomials_gauss_3d(gauss_sb_coords, gauss_sbb_polynomials);

    // P_g^T * P_g
    // (actually this is a triangular matrix -> computing halve would be enough)
    for (size_t i = 0; i < HCSBB_NUM_SBB_COEFFS; ++i) {
      for (size_t j = 0; j < HCSBB_NUM_SBB_COEFFS; ++j) {
        double accu = 0;
        for (size_t k = 0; k < HCSBB_NUM_GAUSS_POINTS; ++k) {
          accu += gauss_sbb_polynomials[i][k] * gauss_sbb_polynomials[j][k];
        }
        C[i][j] = accu;
      }
    }

    // (P_p^T * P_p)^-1
    inverse(C);

    // (P_p^T * P_p)^-1 * P_p^T
    for (size_t i = 0; i < HCSBB_NUM_SBB_COEFFS; ++i) {
      for (size_t j = 0; j < HCSBB_NUM_GAUSS_POINTS; ++j) {
        double accu = 0;
        for (size_t k = 0; k < HCSBB_NUM_SBB_COEFFS; ++k) {
          accu += C[i][k] * gauss_sbb_polynomials[k][j];
        }
        w_g[i][j] = accu;
      }
    }
  }
}

static void free_gauss_nnn_patches(
  struct gauss_nnn_patch * gauss_nnn_patches, size_t num_gauss_nnn_patches) {

  for (size_t i = 0; i < num_gauss_nnn_patches; ++i) {

    free(gauss_nnn_patches[i].src_points);
    free(gauss_nnn_patches[i].weights);
  }

  free(gauss_nnn_patches);
}

// This routine generates a triangle around each coordinate. The generated
// triangle contains at around HCSBB_D_NNN source points, this ensures that the
// size of the triangle scales with the resolution of the source grid in the
// area around the coordinate.
static void generate_d_data_triangle(
  size_t count, yac_coordinate_pointer coords,
  struct yac_interp_grid * interp_grid, size_t * num_unique_triangles_,
  double (**unique_bnd_triangles_)[3][3], size_t ** coord_to_triangle) {

  // for all points at which we need to estimate the derivative, do a nearest
  // neighbour search
  size_t * nnn_search_results =
    xmalloc((HCSBB_D_NNN + 1) * count * sizeof(*nnn_search_results));
  yac_interp_grid_do_nnn_search_src(
    interp_grid, coords, count, HCSBB_D_NNN, nnn_search_results, M_PI);

  // sort the results for each search coordinate by the global ids of the
  // result ids (we do not actually care about the distance to the search
  // point (we also add a reorder index)
  const_yac_int_pointer src_global_ids =
    yac_interp_grid_get_src_field_global_ids(interp_grid, 0);
  for (size_t i = 0, j = count - 1; i < count; ++i, --j) {
    // get global_ids for the current search results
    size_t * curr_nnn_search_results =
      nnn_search_results + j * HCSBB_D_NNN;
    yac_int nnn_search_result_global_ids[HCSBB_D_NNN];
    for (int k = 0; k < HCSBB_D_NNN; ++k)
      nnn_search_result_global_ids[k] =
        src_global_ids[curr_nnn_search_results[k]];
    // sort results of current point
    yac_quicksort_index_yac_int_size_t(
      nnn_search_result_global_ids, HCSBB_D_NNN, curr_nnn_search_results);
    // make space for reorder index
    memmove(nnn_search_results + j * (HCSBB_D_NNN + 1),
            curr_nnn_search_results,
            HCSBB_D_NNN * sizeof(*nnn_search_results));
    // set reorder index
    nnn_search_results[j * (HCSBB_D_NNN + 1) + HCSBB_D_NNN] = j;
  }

  // sort all results in order to be able to finde duplicated results
  qsort(nnn_search_results, count,
        (HCSBB_D_NNN + 1) * sizeof(*nnn_search_results),
        compare_HCSBB_D_NNN_size_t);

  size_t * coord_to_search_results =
    xmalloc(count * sizeof(*coord_to_search_results));
  size_t num_unique_search_results = 0;
  size_t dummy_search_results[HCSBB_D_NNN + 1];
  for (size_t i = 0; i < HCSBB_D_NNN + 1; ++i)
    dummy_search_results[i] = SIZE_MAX;
  for (size_t i = 0, * prev_search_result = dummy_search_results;
       i < count; ++i) {

    size_t * curr_search_result = nnn_search_results + i * (HCSBB_D_NNN + 1);
    size_t coord_idx = curr_search_result[HCSBB_D_NNN];
    if (compare_HCSBB_D_NNN_size_t(prev_search_result, curr_search_result)) {
      prev_search_result = curr_search_result;
      ++num_unique_search_results;
    }
    coord_to_search_results[coord_idx] = num_unique_search_results - 1;
  }

  // Remark: we have to call yac_interp_grid_get_src_field_coords after the call
  // to yac_interp_grid_do_nnn_search_src, because the source grid might have been
  // changed by the search
  yac_const_coordinate_pointer src_point_coords =
    yac_interp_grid_get_src_field_coords(interp_grid, 0);

  // generate bnd_triangles for all unique search results
  struct bnd_triangle_reorder * bnd_triangles_reorder =
    xmalloc(num_unique_search_results * sizeof(*bnd_triangles_reorder));
  for (size_t i = 0, j = 0, * prev_search_result = dummy_search_results;
       i < count; ++i) {

    size_t * curr_search_result = nnn_search_results + i * (HCSBB_D_NNN + 1);
    if (compare_HCSBB_D_NNN_size_t(prev_search_result, curr_search_result)) {
      generate_bnd_triangle(
        curr_search_result, src_point_coords, bnd_triangles_reorder[j].coords);
      bnd_triangles_reorder[j].reorder_idx = j;
      prev_search_result = curr_search_result;
      ++j;
    }
  }
  free(nnn_search_results);

  // sort generated bounding triangles
  qsort(bnd_triangles_reorder, num_unique_search_results,
        sizeof(*bnd_triangles_reorder), compare_bnd_triangles);

  // determine number of unique bnd_triangles
  size_t * search_result_to_bnd_triangle =
    xmalloc(num_unique_search_results * sizeof(*search_result_to_bnd_triangle));
  double (*unique_bnd_triangles)[3][3] = (double(*)[3][3])bnd_triangles_reorder;
  size_t num_unique_triangles = 0;
  double dummy_bnd_triangle[3][3] = {{-1,-1,-1},{-1,-1,-1},{-1,-1,-1}};
  double (*prev_bnd_triangle)[3] = dummy_bnd_triangle;
  for (size_t i = 0; i < num_unique_search_results; ++i) {
    double (*curr_bnd_triangle)[3] = bnd_triangles_reorder[i].coords;
    size_t reorder_idx = bnd_triangles_reorder[i].reorder_idx;
    if (compare_bnd_triangles(prev_bnd_triangle, curr_bnd_triangle)) {
      memmove(unique_bnd_triangles[num_unique_triangles], curr_bnd_triangle,
              sizeof(*unique_bnd_triangles));
      ++num_unique_triangles;
      prev_bnd_triangle = curr_bnd_triangle;
    }
    search_result_to_bnd_triangle[reorder_idx] = num_unique_triangles - 1;
  }

  // convert coord_to_search_results to coord_to_triangle
  for (size_t i = 0; i < count; ++i)
    coord_to_search_results[i] =
      search_result_to_bnd_triangle[coord_to_search_results[i]];
  free(search_result_to_bnd_triangle);

  *num_unique_triangles_ = num_unique_triangles;
  *unique_bnd_triangles_ =
    xrealloc(unique_bnd_triangles,
             num_unique_triangles * sizeof(*unique_bnd_triangles));
  *coord_to_triangle =
    xrealloc(coord_to_search_results, count * sizeof(*coord_to_search_results));
}

// To estimate the derivate at a given point we first build triangle around the
// point. The size of this triangle scales with the source grid resolution.
// For each triangle we generate a number of supporting points, which are
// interpolated using a simple nearest neighbour approach. Using these
// supporting points we can interpolate the source field based on
// Bernstein basis polynomials. Based on these polynomials, we can generate the
// weights to compute derivatives of points. (derivative_estimator: gauss_idw)
static void generate_derivative_data_gauss_idw(
  size_t num_vertices, struct vertex_interp_data * vertex_data,
  size_t num_edges, struct edge_interp_data * edge_data,
  struct yac_interp_grid * interp_grid, size_t * num_gauss_nnn_patches_,
  struct gauss_nnn_patch ** gauss_nnn_patches_) {

  // coordinates at which we will need to estimate a derivative
  yac_coordinate_pointer coords =
    xmalloc((num_vertices + num_edges) * sizeof(*coords));

  // get coordinates of all vertices and all edge middle points
  for (size_t i = 0; i < num_vertices; ++i)
    memcpy(coords[i], vertex_data[i].coordinate_xyz, sizeof(*coords));
  for (size_t i = 0; i < num_edges; ++i)
    memcpy(
      coords[i + num_vertices], edge_data[i].middle_d_data.coordinate_xyz,
      sizeof(*coords));

  size_t num_gauss_nnn_patches;
  double (*bnd_triangles)[3][3];
  size_t * coord_to_gauss_nnn_patch;
  generate_d_data_triangle(
    num_vertices + num_edges, coords, interp_grid,
    &num_gauss_nnn_patches, &bnd_triangles, &coord_to_gauss_nnn_patch);
  free(coords);

  struct gauss_nnn_patch * gauss_nnn_patches =
    xmalloc(num_gauss_nnn_patches * sizeof(*gauss_nnn_patches));
  double (*gauss_points)[HCSBB_NUM_GAUSS_POINTS][3] =
    xmalloc(num_gauss_nnn_patches * sizeof(*gauss_points));
  double (*gauss_sbb_polynomials_buffer)[HCSBB_NUM_GAUSS_POINTS] =
    xmalloc(HCSBB_NUM_SBB_COEFFS * sizeof(*gauss_sbb_polynomials_buffer));
  double (*work_buffer)[HCSBB_NUM_SBB_COEFFS] =
    xmalloc(HCSBB_NUM_SBB_COEFFS * sizeof(*work_buffer));

  *num_gauss_nnn_patches_ = num_gauss_nnn_patches;
  *gauss_nnn_patches_ = gauss_nnn_patches;

  // initialise all gauss patches
  for (size_t i = 0; i < num_gauss_nnn_patches; ++i)
    init_gauss_nnn_patch(
      gauss_nnn_patches + i, bnd_triangles[i],
      gauss_points[i], gauss_sbb_polynomials_buffer, work_buffer);
  free(work_buffer);
  free(gauss_sbb_polynomials_buffer);
  free(bnd_triangles);

  for (size_t i = 0; i < num_vertices; ++i)
    vertex_data[i].gauss_nnn_patch =
      gauss_nnn_patches + coord_to_gauss_nnn_patch[i];
  for (size_t i = 0; i < num_edges; ++i)
    edge_data[i].middle_d_data.gauss_nnn_patch =
      gauss_nnn_patches + coord_to_gauss_nnn_patch[i + num_vertices];
  free(coord_to_gauss_nnn_patch);

  // do an NNN search for all gauss integration point
  size_t * nnn_search_results =
    xmalloc(HCSBB_GAUSS_NNN * HCSBB_NUM_GAUSS_POINTS * num_gauss_nnn_patches *
            sizeof(*nnn_search_results));
  yac_interp_grid_do_nnn_search_src(
    interp_grid, (yac_coordinate_pointer)&(gauss_points[0][0][0]),
    HCSBB_NUM_GAUSS_POINTS * num_gauss_nnn_patches,
    HCSBB_GAUSS_NNN, nnn_search_results, M_PI);

  // generate the nnn weights for the interpolation of the gauss integration
  // points which are required for the derivative estimates
  double (*w_nnn_buffer)[HCSBB_NUM_GAUSS_POINTS] =
    xmalloc(HCSBB_GAUSS_NNN * HCSBB_NUM_GAUSS_POINTS * sizeof(*w_nnn_buffer));
  size_t * src_point_buffer =
    xmalloc(
      HCSBB_GAUSS_NNN * HCSBB_NUM_GAUSS_POINTS * sizeof(*src_point_buffer));
  yac_int * global_id_buffer =
    xmalloc(
      HCSBB_GAUSS_NNN * HCSBB_NUM_GAUSS_POINTS * sizeof(*global_id_buffer));
  {
    yac_const_coordinate_pointer src_point_coords =
      yac_interp_grid_get_src_field_coords(interp_grid, 0);
    const_yac_int_pointer src_point_global_ids =
      yac_interp_grid_get_src_field_global_ids(interp_grid, 0);
    for (size_t i = 0; i < num_gauss_nnn_patches; ++i)
      compute_gauss_nnn_patch(
        gauss_nnn_patches + i, gauss_points[i],
        nnn_search_results + i * HCSBB_NUM_GAUSS_POINTS * HCSBB_GAUSS_NNN,
        w_nnn_buffer, src_point_buffer, global_id_buffer, src_point_coords,
        src_point_global_ids);
  }
  free(nnn_search_results);
  free(global_id_buffer);
  free(src_point_buffer);
  free(w_nnn_buffer);
  free(gauss_points);
}

// computes the spherical Bernstein basis polynomials of degree 3 for an
// arbitrary number of points (same order as compute_sbb_polynomials_gauss_3d:
// B_003, B_012, B_021, B_030, B_102, B_111, B_120, B_201, B_210, B_300)
// sbb_polynomials has the layout [HCSBB_NUM_SBB_COEFFS][num_points]
static void compute_sbb_polynomials_3d(
  size_t num_points, double (*sb_coords)[3], double * sbb_polynomials) {

  for (size_t i = 0; i < num_points; ++i) {
    double b0 = sb_coords[i][0], b1 = sb_coords[i][1], b2 = sb_coords[i][2];
    double * p = sbb_polynomials + i;
    p[0 * num_points] =       b2 * b2 * b2; // B_003
    p[1 * num_points] = 3.0 * b1 * b2 * b2; // B_012
    p[2 * num_points] = 3.0 * b1 * b1 * b2; // B_021
    p[3 * num_points] =       b1 * b1 * b1; // B_030
    p[4 * num_points] = 3.0 * b0 * b2 * b2; // B_102
    p[5 * num_points] = 6.0 * b0 * b1 * b2; // B_111
    p[6 * num_points] = 3.0 * b0 * b1 * b1; // B_120
    p[7 * num_points] = 3.0 * b0 * b0 * b2; // B_201
    p[8 * num_points] = 3.0 * b0 * b0 * b1; // B_210
    p[9 * num_points] =       b0 * b0 * b0; // B_300
  }
}

// inverts a symmetric positive definite matrix (normal equations of a
// least-squares fit); returns 0 on success and 1 if the matrix is singular
// (in that case A is undefined)
static int inverse_checked(
  double A[HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_SBB_COEFFS]) {

// (the inversion is only attempted if the factorisation succeeded)
#ifdef YAC_LAPACK_NO_DSYTR
  lapack_int ipiv[HCSBB_NUM_SBB_COEFFS + 1] = {0};
  double work[HCSBB_NUM_SBB_COEFFS*HCSBB_NUM_SBB_COEFFS] = {0};
  int is_singular =
    LAPACKE_dgetrf(
      LAPACK_COL_MAJOR, (lapack_int) HCSBB_NUM_SBB_COEFFS,
      (lapack_int) HCSBB_NUM_SBB_COEFFS, &A[0][0],
      (lapack_int) HCSBB_NUM_SBB_COEFFS, ipiv) ||
    LAPACKE_dgetri_work(
      LAPACK_COL_MAJOR, (lapack_int) HCSBB_NUM_SBB_COEFFS, &A[0][0],
      (lapack_int) HCSBB_NUM_SBB_COEFFS, ipiv, work,
      (lapack_int) (HCSBB_NUM_SBB_COEFFS * HCSBB_NUM_SBB_COEFFS));
#else
  lapack_int ipiv[HCSBB_NUM_SBB_COEFFS] = {0};
  double work[HCSBB_NUM_SBB_COEFFS] = {0};
  int is_singular =
    LAPACKE_dsytrf_work(
      LAPACK_COL_MAJOR, 'L', (lapack_int) HCSBB_NUM_SBB_COEFFS , &A[0][0],
      (lapack_int) HCSBB_NUM_SBB_COEFFS, ipiv, work,
      (lapack_int) HCSBB_NUM_SBB_COEFFS) ||
    LAPACKE_dsytri_work(
      LAPACK_COL_MAJOR, 'L', (lapack_int) HCSBB_NUM_SBB_COEFFS , &A[0][0],
      (lapack_int) HCSBB_NUM_SBB_COEFFS, ipiv, work);
  // dsytri only computes the lower triangle (A is undefined anyway if the
  // matrix is singular, so the copy is done unconditionally)
  for (size_t i = 0; i < HCSBB_NUM_SBB_COEFFS; ++i)
    for (size_t j = i + 1; j < HCSBB_NUM_SBB_COEFFS; ++j)
      A[j][i] = A[i][j];
#endif

  return is_singular;
}

// 1-norm of a symmetric matrix
static double norm1(double A[HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_SBB_COEFFS]) {
  double max_col_sum = 0.0;
  for (size_t j = 0; j < HCSBB_NUM_SBB_COEFFS; ++j) {
    double col_sum = 0.0;
    for (size_t i = 0; i < HCSBB_NUM_SBB_COEFFS; ++i) col_sum += fabs(A[i][j]);
    if (col_sum > max_col_sum) max_col_sum = col_sum;
  }
  return max_col_sum;
}

// Condition number (1-norm) of the normal equations of a least-squares fit of
// a bivariate cubic polynomial to the stencil points, using gnomonic
// coordinates in the tangent plane at the centre of the stencil, scaled by the
// radius of the stencil. In contrast to the Bernstein-Bezier basis of the
// bounding triangle, this basis is well-scaled, so the condition number only
// depends on the geometry of the stencil (it is large if all points lie close
// to a single circle or coincide). Returns HUGE_VAL for degenerate stencils.
static double lsq_stencil_condition(
  size_t n, yac_const_coordinate_pointer points) {

  double centre[3] = {0.0, 0.0, 0.0};
  for (size_t k = 0; k < n; ++k)
    for (size_t l = 0; l < 3; ++l) centre[l] += points[k][l];
  double centre_norm =
    sqrt(centre[0]*centre[0] + centre[1]*centre[1] + centre[2]*centre[2]);
  int is_degenerate = !(centre_norm > 0.0);

  // gnomonic coordinates of the stencil points and stencil radius
  // (all stencil points have to be in the hemisphere around the centre)
  double (*xy)[2] = xmalloc(n * sizeof(*xy));
  double radius = 0.0;
  if (!is_degenerate) {

    for (size_t l = 0; l < 3; ++l) centre[l] /= centre_norm;

    // tangent basis at the centre
    // (crossproduct_d is sufficient: ref is a coordinate axis at least ~26 deg
    //  away from centre and centre is orthogonal to e[0], so no cancellation
    //  occurs; moreover, any orthonormal basis yields the same condition
    //  number)
    double ref[3] = {0.0, 0.0, 0.0};
    ref[(fabs(centre[2]) < 0.9)?2:0] = 1.0;
    double e[2][3];
    crossproduct_d(ref, centre, e[0]);
    normalise_vector(e[0]);
    crossproduct_d(centre, e[0], e[1]);

    for (size_t k = 0; (k < n) && !is_degenerate; ++k) {
      double w =
        points[k][0]*centre[0] + points[k][1]*centre[1] +
        points[k][2]*centre[2];
      is_degenerate = !(w > 0.0);
      if (!is_degenerate) {
        for (size_t l = 0; l < 2; ++l)
          xy[k][l] =
            (points[k][0]*e[l][0] + points[k][1]*e[l][1] +
             points[k][2]*e[l][2]) / w;
        double r = sqrt(xy[k][0]*xy[k][0] + xy[k][1]*xy[k][1]);
        if (r > radius) radius = r;
      }
    }
  }
  // all points coincide
  is_degenerate |= !(radius > 0.0);

  // normal equations of the scaled cubic monomials and their condition number
  double cond = HUGE_VAL;
  if (!is_degenerate) {
    double G[HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_SBB_COEFFS] = {{0.0}};
    for (size_t k = 0; k < n; ++k) {
      double x = xy[k][0] / radius, y = xy[k][1] / radius;
      double m[HCSBB_NUM_SBB_COEFFS] =
        {1.0, x, y, x*x, x*y, y*y, x*x*x, x*x*y, x*y*y, y*y*y};
      for (size_t a = 0; a < HCSBB_NUM_SBB_COEFFS; ++a)
        for (size_t b = 0; b < HCSBB_NUM_SBB_COEFFS; ++b)
          G[a][b] += m[a] * m[b];
    }
    double G_norm = norm1(G);
    if (!inverse_checked(G)) cond = G_norm * norm1(G);
  }
  free(xy);

  return cond;
}

struct lsq_search_result {
  size_t const * points; // lsq_n local source point indices sorted by global id
  size_t lsq_n;
  size_t coord_idx;
};

static int compare_lsq_search_result(void const * a, void const * b) {
  struct lsq_search_result const * a_ = a, * b_ = b;
  for (size_t i = 0; i < a_->lsq_n; ++i)
    if (a_->points[i] != b_->points[i])
      return (a_->points[i] > b_->points[i]) - (a_->points[i] < b_->points[i]);
  return 0;
}

// Generates least-squares patches for the given coordinates (lsq_n nearest
// source points each, see generate_derivative_data_lsq). New patches are
// appended to *patches. coord_to_patch[i] is set to SIZE_MAX for coordinates
// whose stencil is degenerate.
//
// Underlying math:
//
// The stencil of a coordinate consists of its n = lsq_n nearest source points
// x_1, ..., x_n (unit vectors) with the (yet unknown) source values
// f_1, ..., f_n. A cubic spherical Bernstein-Bezier (SBB) polynomial p is
// fitted to them. p is defined with respect to a triangle with the vertices
// v_0, v_1, and v_2:
//   - the spherical barycentric coordinates b(x) = (b_0, b_1, b_2) of a point
//     x are the solution of x = b_0 v_0 + b_1 v_1 + b_2 v_2, i.e. b = T^-1 x
//     with T = (v_0 v_1 v_2) (in contrast to planar barycentric coordinates,
//     they do not sum up to one)
//   - the ten SBB basis polynomials of degree 3 are
//       B_ijk(b) = 3!/(i! j! k!) * b_0^i * b_1^j * b_2^k   (i + j + k = 3)
//     (homogeneous polynomials of degree 3 in x)
//   - p(x) = sum_ijk c_ijk * B_ijk(b(x))
// Any triangle with linearly independent vertices yields a basis of the same
// space (homogeneous cubic polynomials restricted to the sphere). Therefore,
// the fitted polynomial does not depend on the triangle, only the conditioning
// of the system below does. A bounding triangle of the stencil is used, which
// keeps the barycentric coordinates of the stencil points non-negative.
//
// The coefficients c minimise sum_k (p(x_k) - f_k)^2. With the matrix
//   P[ijk][k] = B_ijk(b(x_k))   (10 x n)
// this leads to the normal equations
//   (P * P^T) * c = P * f   =>   c = (P * P^T)^-1 * P * f = W^T * f
// The coefficients are linear in the source values. The patch stores
//   W[k][ijk] = ((P * P^T)^-1 * P)^T[k][ijk],
// such that c_ijk = sum_k W[k][ijk] * f_k (same layout as for the gauss_idw
// patches).
//
// HCSBB requires directional derivatives of p, which are computed from the
// patch by get_derivative_weights:
//   D_d p(x) = sum_ijk c_ijk * D_d B_ijk(b(x))
//            = sum_k f_k * (sum_ijk W[k][ijk] * D_d B_ijk(b(x)))
// i.e. the derivatives are again linear in the source values and the term in
// brackets is the weight of source point x_k.
//
// The fit is only well-posed if no non-zero cubic vanishes at all stencil
// points (e.g. it is not if all points lie on a single circle or coincide).
// This is checked with lsq_stencil_condition in a well-scaled basis before
// the fit, because the conditioning of the normal equations in the SBB basis
// also depends on the choice of the triangle.
static void generate_lsq_patches(
  size_t count, yac_coordinate_pointer coords,
  struct yac_interp_grid * interp_grid, size_t lsq_n,
  struct gauss_nnn_patch ** patches, size_t * num_patches,
  size_t * patches_array_size, size_t * coord_to_patch) {

  size_t * nnn_search_results =
    xmalloc(lsq_n * count * sizeof(*nnn_search_results));
  yac_interp_grid_do_nnn_search_src(
    interp_grid, coords, count, lsq_n, nnn_search_results, M_PI);

  // Remark: get the pointers after the search, because the search might
  // change the underlying memory
  yac_const_coordinate_pointer src_point_coords =
    yac_interp_grid_get_src_field_coords(interp_grid, 0);
  const_yac_int_pointer src_global_ids =
    yac_interp_grid_get_src_field_global_ids(interp_grid, 0);

  struct lsq_search_result * results = xmalloc(count * sizeof(*results));
  yac_int * global_id_buffer = xmalloc(lsq_n * sizeof(*global_id_buffer));

  // the search results are the stencils of the coordinates
  for (size_t i = 0; i < count; ++i) {

    size_t * curr_results = nnn_search_results + i * lsq_n;
    coord_to_patch[i] = SIZE_MAX;

    // sort results by their global ids (decomposition independence: the order
    // of the stencil points determines the order of the floating point
    // operations below)
    for (size_t k = 0; k < lsq_n; ++k) {
      YAC_ASSERT(
        curr_results[k] != SIZE_MAX,
        "internal error (incomplete n-nearest-neighbour search result)")
      global_id_buffer[k] = src_global_ids[curr_results[k]];
    }
    yac_quicksort_index_yac_int_size_t(global_id_buffer, lsq_n, curr_results);

    results[i].points = curr_results;
    results[i].lsq_n = lsq_n;
    results[i].coord_idx = i;
  }
  free(global_id_buffer);

  // find unique search results (coordinates that are close to each other often
  // have the same stencil, they share a patch)
  qsort(results, count, sizeof(*results), compare_lsq_search_result);

  yac_coordinate_pointer point_coords =
    xmalloc(lsq_n * sizeof(*point_coords));
  double (*sb_coords)[3] = xmalloc(lsq_n * sizeof(*sb_coords));
  double * P = xmalloc(HCSBB_NUM_SBB_COEFFS * lsq_n * sizeof(*P));

  for (size_t i = 0; i < count;) {

    // range of coordinates sharing the same search result
    size_t j = i + 1;
    while ((j < count) &&
           !compare_lsq_search_result(results + i, results + j)) ++j;

    size_t const * points = results[i].points;
    for (size_t k = 0; k < lsq_n; ++k)
      memcpy(point_coords[k], src_point_coords[points[k]],
             3 * sizeof(double));

    // if the stencil is valid (not degenerate, see lsq_stencil_condition)
    if (lsq_stencil_condition(
          lsq_n, (yac_const_coordinate_pointer)point_coords) <=
        HCSBB_LSQ_MAX_COND) {

      ENSURE_ARRAY_SIZE(*patches, *patches_array_size, *num_patches + 1);
      struct gauss_nnn_patch * patch = *patches + *num_patches;

      // triangle (v_0, v_1, v_2) that defines the SBB basis (a bounding
      // triangle of the stencil points)
      yac_compute_bnd_triangle(
        &(point_coords[0][0]), lsq_n, patch->bnd_triangle, 16);

      // spherical barycentric coordinates b(x_k) of the stencil points
      // (solution of T * b = x_k)
      memcpy(sb_coords, point_coords, lsq_n * sizeof(*sb_coords));
      compute_sb_coords(
        &(sb_coords[0][0]), lsq_n, patch->bnd_triangle, "generate_lsq_patches");

      // P[ijk][k] = B_ijk(b(x_k)) (layout: [coeff][point])
      compute_sbb_polynomials_3d(lsq_n, sb_coords, P);

      // matrix of the normal equations: C = P * P^T (symmetric, positive
      // definite for a well-posed stencil)
      double C[HCSBB_NUM_SBB_COEFFS][HCSBB_NUM_SBB_COEFFS];
      for (size_t a = 0; a < HCSBB_NUM_SBB_COEFFS; ++a) {
        for (size_t b = 0; b < HCSBB_NUM_SBB_COEFFS; ++b) {
          double accu = 0.0;
          for (size_t k = 0; k < lsq_n; ++k) {
            accu += P[a * lsq_n + k] * P[b * lsq_n + k];
          }
          C[a][b] = accu;
        }
      }

      // C^-1 (fails only if C is singular, which lsq_stencil_condition should
      // already have detected)
      if (!inverse_checked(C)) {

        // weights[point][coeff] = (C^-1 * P)^T, the coefficients of the
        // fitted polynomial are c_ijk = sum_k weights[k][ijk] * f_k
        double (*weights)[HCSBB_NUM_SBB_COEFFS] =
          xmalloc(lsq_n * sizeof(*weights));
        for (size_t k = 0; k < lsq_n; ++k) {
          for (size_t a = 0; a < HCSBB_NUM_SBB_COEFFS; ++a) {
            double accu = 0.0;
            for (size_t b = 0; b < HCSBB_NUM_SBB_COEFFS; ++b) {
              accu += C[a][b] * P[b * lsq_n + k];
            }
            weights[k][a] = accu;
          }
        }

        patch->src_points = xmalloc(lsq_n * sizeof(*(patch->src_points)));
        memcpy(patch->src_points, points, lsq_n * sizeof(*points));
        patch->num_src_points = lsq_n;
        patch->weights = &(weights[0][0]);

        for (size_t k = i; k < j; ++k) {
          coord_to_patch[results[k].coord_idx] = *num_patches;
        }
        ++*num_patches;
      }
    }

    i = j;
  }

  free(P);
  free(sb_coords);
  free(point_coords);
  free(results);
  free(nnn_search_results);
}

// To estimate the derivative at a given point, a cubic spherical
// Bernstein-Bezier polynomial is fitted (least squares) to the lsq_n nearest
// source points. The polynomial is defined on a bounding triangle of these
// points. If the stencil of a point is degenerate (e.g. all points lie on a
// single circle, as close to the poles of a lon-lat grid), the number of
// points is doubled, up to lsq_max_n. Points for which no valid stencil is
// found get no patch (gauss_nnn_patch == NULL); target points depending on
// them are dropped. (derivative_estimator: lsq)
static void generate_derivative_data_lsq(
  size_t num_vertices, struct vertex_interp_data * vertex_data,
  size_t num_edges, struct edge_interp_data * edge_data,
  struct yac_interp_grid * interp_grid, size_t lsq_n, size_t lsq_max_n,
  size_t * num_patches_, struct gauss_nnn_patch ** patches_) {

  size_t count = num_vertices + num_edges;

  // coordinates of all points at which we will need to estimate a derivative
  // (vertices and middle points of edges) that do not have a patch yet;
  // remaining[i] is the original index of the point with the coordinate
  // coords[i]; both arrays are compacted in place after each iteration
  yac_coordinate_pointer coords = xmalloc(count * sizeof(*coords));
  size_t * remaining = xmalloc(count * sizeof(*remaining));
  for (size_t i = 0; i < num_vertices; ++i)
    memcpy(coords[i], vertex_data[i].coordinate_xyz, sizeof(*coords));
  for (size_t i = 0; i < num_edges; ++i)
    memcpy(
      coords[i + num_vertices], edge_data[i].middle_d_data.coordinate_xyz,
      sizeof(*coords));
  for (size_t i = 0; i < count; ++i) remaining[i] = i;
  size_t num_remaining = count;

  size_t * coord_to_patch = xmalloc(count * sizeof(*coord_to_patch));
  size_t * curr_coord_to_patch = xmalloc(count * sizeof(*curr_coord_to_patch));
  for (size_t i = 0; i < count; ++i) coord_to_patch[i] = SIZE_MAX;

  struct gauss_nnn_patch * patches = NULL;
  size_t num_patches = 0, patches_array_size = 0;

  // all processes have to do the same number of iterations, because the
  // search is collective
  size_t curr_n = lsq_n;
  while ((curr_n != SIZE_MAX) &&
         yac_interp_grid_any_flag(interp_grid, num_remaining > 0)) {

    generate_lsq_patches(
      num_remaining, coords, interp_grid, curr_n,
      &patches, &num_patches, &patches_array_size, curr_coord_to_patch);

    // keep only the points without a patch
    size_t new_num_remaining = 0;
    for (size_t i = 0; i < num_remaining; ++i) {
      if (curr_coord_to_patch[i] == SIZE_MAX) {
        if (new_num_remaining != i) {
          memcpy(coords[new_num_remaining], coords[i], sizeof(*coords));
          remaining[new_num_remaining] = remaining[i];
        }
        new_num_remaining++;
      } else {
        coord_to_patch[remaining[i]] = curr_coord_to_patch[i];
      }
    }
    num_remaining = new_num_remaining;

    // enlarge the stencils of the remaining points
    curr_n = (curr_n < lsq_max_n)?MIN(2 * curr_n, lsq_max_n):SIZE_MAX;
  }

  free(curr_coord_to_patch);
  free(remaining);
  free(coords);

  for (size_t i = 0; i < num_vertices; ++i)
    vertex_data[i].gauss_nnn_patch =
      (coord_to_patch[i] != SIZE_MAX)?(patches + coord_to_patch[i]):NULL;
  for (size_t i = 0; i < num_edges; ++i)
    edge_data[i].middle_d_data.gauss_nnn_patch =
      (coord_to_patch[i + num_vertices] != SIZE_MAX)?
        (patches + coord_to_patch[i + num_vertices]):NULL;
  free(coord_to_patch);

  *num_patches_ = num_patches;
  *patches_ = patches;
}

// checks whether all derivative data required to interpolate the target point
// is available (with the lsq estimator, derivative data may be missing for
// points with degenerate stencils)
static int has_derivative_data(
  struct tgt_point_search_data const * tgt_point_data) {

  int has_data = 1;

  switch (tgt_point_data->type_flag) {
    YAC_UNREACHABLE_DEFAULT("invalid type_flag");
    case (ON_VERTEX):
      // no derivatives required
      break;
    case (ON_EDGE): {
      struct edge_interp_data const * edge = tgt_point_data->interp_data.edge;
      has_data &=
        (edge->vertex_d_data[0]->gauss_nnn_patch != NULL) &&
        (edge->vertex_d_data[1]->gauss_nnn_patch != NULL);
      break;
    }
    case (ON_TRIANGLE): {
      for (size_t k = 0; k < 3; ++k) {
        struct edge_interp_data const * edge =
          tgt_point_data->interp_data.triangle->edges[k];
        has_data &=
          (edge->vertex_d_data[0]->gauss_nnn_patch != NULL) &&
          (edge->vertex_d_data[1]->gauss_nnn_patch != NULL) &&
          (edge->middle_d_data.gauss_nnn_patch != NULL);
      }
      break;
    }
  }
  return has_data;
}

static int check_polygon(
  double * check_coord, int num_vertices, size_t const * vertices,
  size_t vertex_start_idx, const_yac_int_pointer global_ids,
  yac_const_coordinate_pointer point_coords,
  size_t * triangle, double * sb_coords) {

  // number of triangle the current source cell can be split into
  size_t num_triangles = (size_t)(num_vertices - 2);
  size_t triangle_indices[num_triangles][3];
  yac_triangulate_cell_indices(
    vertices, num_vertices, vertex_start_idx, &(triangle_indices[0]));

  int ret = 0;
  for (size_t i = 0; (!ret) && (i < num_triangles); ++i) {

    triangle[0] = triangle_indices[i][0];
    triangle[1] = triangle_indices[i][1];
    triangle[2] = triangle_indices[i][2];
    yac_int triangle_ids[3] =
      {global_ids[triangle[0]],
       global_ids[triangle[1]],
       global_ids[triangle[2]]};

    // this is done to ensure bit-reproducibility
    yac_quicksort_index_yac_int_size_t(triangle_ids, 3, triangle);

    double triangle_coords[3][3];
    for (int j = 0; j < 3; ++j)
      memcpy(
        triangle_coords[j], point_coords[triangle[j]], 3 * sizeof(double));

    // check whether this is actually a triangle
    if ((
        ret =
          !points_are_identically(triangle_coords[0], triangle_coords[1]) &&
          !points_are_identically(triangle_coords[0], triangle_coords[2]) &&
          !points_are_identically(triangle_coords[1], triangle_coords[2]))) {

      sb_coords[0] = check_coord[0];
      sb_coords[1] = check_coord[1];
      sb_coords[2] = check_coord[2];
      compute_sb_coords(sb_coords, 1, triangle_coords, "check_polygon");

      // if the point is in the current triangle
      ret = (sb_coords[0] > -SB_COORD_TOL) &&
            (sb_coords[1] > -SB_COORD_TOL) &&
            (sb_coords[2] > -SB_COORD_TOL);
    }
  }

  return ret;
}

static int get_matching_vertex_triangle(
  double * tgt_coord, size_t src_cell,
  struct yac_const_basic_grid_data * src_grid_data,
  yac_const_coordinate_pointer src_point_coords,
  size_t * src_triangle_vertices, double * sb_coords) {

  size_t const * src_vertices =
    src_grid_data->cell_to_vertex +
    src_grid_data->cell_to_vertex_offsets[src_cell];
  int num_src_vertices = src_grid_data->num_vertices_per_cell[src_cell];
  yac_int const * vertex_ids = src_grid_data->ids[YAC_LOC_CORNER];

  // Find start point for triangulation of current source cell. This ensures
  // that the result is decomposition independent.
  size_t lowest_vertex_id_idx = 0;
  {
    yac_int lowest_vertex_id = vertex_ids[src_vertices[0]];
    for (int i = 1; i < num_src_vertices; ++i) {
      if (vertex_ids[src_vertices[i]] < lowest_vertex_id) {
        lowest_vertex_id = vertex_ids[src_vertices[i]];
        lowest_vertex_id_idx = i;
      }
    }
  }

  return
    check_polygon(
      tgt_coord, num_src_vertices, src_vertices, lowest_vertex_id_idx,
      vertex_ids, src_point_coords, src_triangle_vertices, sb_coords);
}

static int get_matching_aux_cell_triangle(
  double * tgt_coord, size_t src_cell,
  struct yac_const_basic_grid_data * src_grid_data,
  yac_const_coordinate_pointer src_point_coords,
  size_t * vertex_to_cell, size_t * vertex_to_cell_offsets,
  int * num_cells_per_vertex, size_t * src_triangle, double * sb_coords) {

  size_t num_vertices = src_grid_data->num_vertices_per_cell[src_cell];
  size_t const * curr_vertices =
    src_grid_data->cell_to_vertex +
    src_grid_data->cell_to_vertex_offsets[src_cell];
  yac_int const * cell_ids = src_grid_data->ids[YAC_LOC_CELL];

  int ret = 0;

  // for all auxiliary grid cells
  for (size_t i = 0; (!ret) && (i < num_vertices); ++i) {

    size_t curr_vertex = curr_vertices[i];

    int curr_num_src_cells = num_cells_per_vertex[curr_vertex];
    if (curr_num_src_cells == 0) continue;

    size_t * curr_src_cells =
      vertex_to_cell + vertex_to_cell_offsets[curr_vertex];

    // the auxiliary grid cells are already constructed in a way that ensures
    // that they are decomposition independent => start index == 0
    ret =
      check_polygon(
        tgt_coord, curr_num_src_cells, curr_src_cells, 0, cell_ids,
        src_point_coords, src_triangle, sb_coords);
  }

  return ret;
}

static struct tgt_point_search_data * init_tgt_point_data (
  size_t num_tgt_points, size_t * selected_tgt, size_t * tgt_points,
  yac_coordinate_pointer tgt_coords, size_t * src_cells,
  struct yac_interp_grid * interp_grid) {

  enum yac_location src_location =
    yac_interp_grid_get_src_field_location(interp_grid, 0);

  struct tgt_point_search_data * tgt_point_data =
    xmalloc(num_tgt_points * sizeof(*tgt_point_data));

  // if the source data is located at cells, we need to have information on the
  // auxiliary grid (cell points are the vertices of this grid)
  size_t * vertex_to_cell = NULL;
  size_t * vertex_to_cell_offsets = NULL;
  int * num_cells_per_vertex = NULL;
  if (src_location == YAC_LOC_CELL)
    yac_interp_grid_get_aux_grid_src(
      interp_grid, src_cells, num_tgt_points,
      &vertex_to_cell, &vertex_to_cell_offsets, &num_cells_per_vertex);

  // Remark: you have to get the pointers after the call to
  // yac_dist_grid_get_aux_grid_cells, because the routine might change
  // the underlying memory
  struct yac_const_basic_grid_data * src_grid_data =
    yac_interp_grid_get_basic_grid_data_src(interp_grid);
  yac_const_coordinate_pointer src_point_coords =
    yac_interp_grid_get_src_field_coords(interp_grid, 0);
  const_int_pointer src_mask =
    yac_interp_grid_get_src_field_mask(interp_grid, 0);

  for (size_t i = 0; i < num_tgt_points; ++i, ++tgt_point_data) {

    size_t tgt_idx = selected_tgt[i];

    double * tgt_coord = tgt_coords[tgt_idx];
    tgt_point_data->tgt_point = tgt_points[tgt_idx];
    memcpy(
      tgt_point_data->coordinate_xyz, tgt_coord, 3 * sizeof(*tgt_coord));

  // For the target point we need to find a triangle of source points connected
  // by great circles. The triangulation of the source cells needs to be
  // identical for all source cells on all processes
    size_t src_triangle_vertices[3];
    double sb_coords[3];
    int successfull;
    YAC_ASSERT(
      (src_location == YAC_LOC_CORNER) || (src_location == YAC_LOC_CELL),
      "invalid source location")
    if (src_location == YAC_LOC_CORNER) {
      successfull =
        get_matching_vertex_triangle(
          tgt_coord, src_cells[i], src_grid_data, src_point_coords,
          src_triangle_vertices, sb_coords);
    } else {
      successfull =
        get_matching_aux_cell_triangle(
          tgt_coord, src_cells[i], src_grid_data, src_point_coords,
          vertex_to_cell, vertex_to_cell_offsets, num_cells_per_vertex,
          src_triangle_vertices, sb_coords);
    }

    if (successfull) {

      int tmp_type_flag = -1;
      int is_masked = 0;
      for (size_t k = 0; k < 3; ++k) {
        if (fabs(sb_coords[k]) > SB_COORD_TOL) {
          tmp_type_flag++;
          tgt_point_data->src_points[tmp_type_flag] = src_triangle_vertices[k];
          tgt_point_data->sb_coords[tmp_type_flag] = sb_coords[k];
          // check the mask for the source vertices
          if (src_mask != NULL) is_masked |= !src_mask[src_triangle_vertices[k]];
        }
      }
      tgt_point_data->type_flag = (enum interp_type_flag)tmp_type_flag;
      tgt_point_data->is_masked = is_masked;
    } else {
      tgt_point_data->is_masked = 1;
    }
  }
  free(num_cells_per_vertex);
  free(vertex_to_cell_offsets);
  free(vertex_to_cell);

  return tgt_point_data - num_tgt_points;
}

static struct vertex_interp_data * init_vertex_interp_data(
  size_t num_vertices, size_t * vertices,
  struct yac_interp_grid * interp_grid) {

  yac_const_coordinate_pointer src_point_coords =
    yac_interp_grid_get_src_field_coords(interp_grid, 0);

  struct vertex_interp_data * vertex_data =
    xmalloc(num_vertices * sizeof(*vertex_data));

  for (size_t i = 0; i < num_vertices; ++i) {
    size_t vertex_idx = vertices[i];
    memcpy(vertex_data[i].coordinate_xyz,
           src_point_coords[vertex_idx], sizeof(*src_point_coords));
    vertex_data[i].src_point = vertex_idx;
  }

  return vertex_data;
}

static struct edge_interp_data * init_edge_interp_data(
  size_t num_edges, size_t (*edge_to_vertex_d_data)[2],
  struct vertex_interp_data * vertex_data) {

  struct edge_interp_data * edge_data =
    xmalloc(num_edges * sizeof(*edge_data));

  for (size_t i = 0; i < num_edges; ++i) {

    // link edge to derivative data of its two vertices
    edge_data[i].vertex_d_data[0] = vertex_data + edge_to_vertex_d_data[i][0];
    edge_data[i].vertex_d_data[1] = vertex_data + edge_to_vertex_d_data[i][1];

    double * vertex_coordinates_xyz[2] = {
      edge_data[i].vertex_d_data[0]->coordinate_xyz,
      edge_data[i].vertex_d_data[1]->coordinate_xyz};

    // compute middle point of edge
    double * middle_point = edge_data[i].middle_d_data.coordinate_xyz;
    middle_point[0] = vertex_coordinates_xyz[0][0] +
                      vertex_coordinates_xyz[1][0];
    middle_point[1] = vertex_coordinates_xyz[0][1] +
                      vertex_coordinates_xyz[1][1];
    middle_point[2] = vertex_coordinates_xyz[0][2] +
                      vertex_coordinates_xyz[1][2];
    double sb_coord =
      1.0 / sqrt(middle_point[0] * middle_point[0] +
                 middle_point[1] * middle_point[1] +
                 middle_point[2] * middle_point[2]);
    middle_point[0] *= sb_coord;
    middle_point[1] *= sb_coord;
    middle_point[2] *= sb_coord;
    edge_data[i].sb_coord_middle_point = sb_coord;

    // compute vector that is orthogonal to the edge and a tangent on the
    // sphere in the middle point
    crossproduct_d(vertex_coordinates_xyz[0], vertex_coordinates_xyz[1],
                   &(edge_data[i].g[0]));
  }

  return edge_data;
}

static struct triangle_interp_data * init_triangle_interp_data(
  size_t num_triangles, size_t (*triangle_to_edge_data)[3],
  struct edge_interp_data * edge_data) {

  struct triangle_interp_data * triangle_data =
    xmalloc(num_triangles * sizeof(*triangle_data));

  for (size_t i = 0; i < num_triangles; ++i) {

    // link triangle to the data of its edges
    triangle_data[i].edges[0] = edge_data + triangle_to_edge_data[i][0];
    triangle_data[i].edges[1] = edge_data + triangle_to_edge_data[i][1];
    triangle_data[i].edges[2] = edge_data + triangle_to_edge_data[i][2];
  }

  return triangle_data;
}

static size_t do_search_hcsbb (struct interp_method * method,
                               struct yac_interp_grid * interp_grid,
                               size_t * tgt_points, size_t count,
                               struct yac_interp_weights * weights,
                               int * interpolation_complete) {

  if (*interpolation_complete) return 0;

  YAC_INSTRUMENT_START(YAC_INSTR_INTERP_SEARCH_HCSBB);

  struct yac_interp_method_hcsbb_config_deriv deriv =
    ((struct interp_method_hcsbb *)method)->deriv;

  CHECK_SRC_FIELD_COUNT_SINGLE(interp_grid)

  CHECK_SRC_FIELD_LOCATION_CORNER_OR_CELL(interp_grid)

  // get coordinates of target points
  yac_coordinate_pointer tgt_coords = xmalloc(count * sizeof(*tgt_coords));
  yac_interp_grid_get_tgt_coordinates(
    interp_grid, tgt_points, count, tgt_coords);

  size_t * size_t_buffer = xmalloc(2 * count * sizeof(*size_t_buffer));
  size_t * src_cells = size_t_buffer;
  size_t * reorder_idx = size_t_buffer + count;

  // get matching source cells for all target points
  // (this search assumes that all edges of the grid are great circles)
  yac_interp_grid_do_points_search_gc(
    interp_grid, tgt_coords, count, src_cells);

  // sort target points, for which we found a source cell, to the beginning of
  // the array
  for (size_t i = 0; i < count; ++i) reorder_idx[i] = i;
  yac_quicksort_index_size_t_size_t(src_cells, count, reorder_idx);

  // count the number of target for which a valid source cell was found
  size_t temp_result_count = 0;
  for (temp_result_count = 0; temp_result_count < count; ++temp_result_count)
    if (src_cells[temp_result_count] == SIZE_MAX) break;

  // initialise search data for all target point, for which a matching source
  // cell was found
  struct tgt_point_search_data * tgt_point_data =
    init_tgt_point_data(
      temp_result_count, reorder_idx, tgt_points, tgt_coords, src_cells,
      interp_grid);
  free(tgt_coords);

  // sort target point data (first by whether they are marked or not, second
  // by interp_type, and third by vertex indices)
  qsort(tgt_point_data, temp_result_count, sizeof(*tgt_point_data),
        compare_tgt_point_search_data);

  // move target points which cannot be interpolated to the end of the list
  for (size_t i = temp_result_count; i < count; ++i)
    reorder_idx[i] = tgt_points[reorder_idx[i]];
  memcpy(tgt_points + temp_result_count, reorder_idx + temp_result_count,
         (count - temp_result_count) * sizeof(*tgt_points));
  // put remaining target point to the front of the list (can also contain
  // failed target points)
  for (size_t i = 0; i < temp_result_count; ++i)
    tgt_points[i] = tgt_point_data[i].tgt_point;
  free(size_t_buffer);

  // count the number of target points that can be interpolated
  size_t result_count = 0;
  size_t result_counts[3] = {0,0,0};
  for (result_count = 0; result_count < temp_result_count; ++result_count) {
    if (tgt_point_data[result_count].is_masked) break;
    else result_counts[(int)(tgt_point_data[result_count].type_flag)]++;
  }

  // get all edges and triangles required for the interpolation
  // (each triangle requires three edges, usually each triangle edges is shared
  //  between two triangles)
  size_t * unique_vertices;
  size_t (*unique_edge_to_unique_vertex)[2];
  size_t (*unique_triangle_to_unique_edge)[3];
  size_t num_unique_vertices, num_unique_edges, num_unique_triangles;
  get_unique_interp_data(
    tgt_point_data + result_counts[0], result_counts[1], result_counts[2],
    &unique_vertices, &num_unique_vertices,
    &unique_edge_to_unique_vertex, &num_unique_edges,
    &unique_triangle_to_unique_edge, &num_unique_triangles);

  // initialise data for all unique vertices, edges and triangles
  struct vertex_interp_data * vertex_data =
    init_vertex_interp_data(
      num_unique_vertices, unique_vertices, interp_grid);
  struct edge_interp_data * edge_data =
    init_edge_interp_data(
      num_unique_edges, unique_edge_to_unique_vertex, vertex_data);
  struct triangle_interp_data * triangle_data =
    init_triangle_interp_data(
      num_unique_triangles, unique_triangle_to_unique_edge, edge_data);
  free(unique_vertices);
  free(unique_edge_to_unique_vertex);
  free(unique_triangle_to_unique_edge);

  // link tgt_point_data to the edge_data and triangle_data
  for (size_t i = result_counts[0];
       i < result_counts[0] + result_counts[1]; ++i)
    tgt_point_data[i].interp_data.edge =
      edge_data + tgt_point_data[i].interp_data.idx;
  for (size_t i = result_counts[0] + result_counts[1];
       i < result_counts[0] + result_counts[1] + result_counts[2]; ++i)
    tgt_point_data[i].interp_data.triangle =
      triangle_data + tgt_point_data[i].interp_data.idx;

  // for the interpolation we will need to estimate derivatives at all required
  // vertices and the middle points of all edges
  size_t num_gauss_nnn_patches = 0;
  struct gauss_nnn_patch * gauss_nnn_patches = NULL; // have to free this later
  switch (deriv.type) {
    YAC_UNREACHABLE_DEFAULT("invalid HCSBB derivative estimator type");
    case (YAC_INTERP_HCSBB_DERIV_GAUSS_IDW):
      generate_derivative_data_gauss_idw(
        num_unique_vertices, vertex_data, num_unique_edges, edge_data,
        interp_grid, &num_gauss_nnn_patches, &gauss_nnn_patches);
      break;
    case (YAC_INTERP_HCSBB_DERIV_LSQ):
      generate_derivative_data_lsq(
        num_unique_vertices, vertex_data, num_unique_edges, edge_data,
        interp_grid, (size_t)deriv.data.lsq.n, (size_t)deriv.data.lsq.max_n,
        &num_gauss_nnn_patches, &gauss_nnn_patches);
      break;
  }

  // target points for which not all required derivative data is available
  // are dropped; they are left to the next interpolation method in the stack
  {
    struct tgt_point_search_data * dropped_tgt_point_data =
      xmalloc(result_count * sizeof(*dropped_tgt_point_data));
    size_t num_valid = 0, num_dropped = 0;
    for (size_t i = 0; i < result_count; ++i) {
      if (has_derivative_data(tgt_point_data + i)) {
        tgt_point_data[num_valid] = tgt_point_data[i];
        num_valid++;
      } else {
        dropped_tgt_point_data[num_dropped] = tgt_point_data[i];
        num_dropped++;
      }
    }
    memcpy(tgt_point_data + num_valid, dropped_tgt_point_data,
           num_dropped * sizeof(*dropped_tgt_point_data));
    free(dropped_tgt_point_data);
    for (size_t i = 0; i < result_count; ++i) {
      tgt_points[i] = tgt_point_data[i].tgt_point;
    }
    result_count = num_valid;
  }

  // maximum number of source points per derivative patch
  size_t max_patch_size =
    (num_gauss_nnn_patches > 0)?gauss_nnn_patches[0].num_src_points:0;
  for (size_t i = 1; i < num_gauss_nnn_patches; ++i)
    if (gauss_nnn_patches[i].num_src_points > max_patch_size)
      max_patch_size = gauss_nnn_patches[i].num_src_points;

  // compute the actual weights
  struct weight_vector_data * weight_vector;
  size_t * num_weights_per_tgt, total_num_weights;
  compute_weights(tgt_point_data, result_count,
                  edge_data, num_unique_edges,
                  triangle_data, num_unique_triangles,
                  &weight_vector, &num_weights_per_tgt, &total_num_weights,
                  max_patch_size);
  free(vertex_data);
  if (num_unique_edges > 0) free(edge_data->c[0].data);
  free(edge_data);
  for (size_t i = 0; i < num_unique_triangles; ++i)
    for (size_t j = 0; j < 3; ++j) free(triangle_data[i].c_111_a[j].data);
  free(triangle_data);
  free(tgt_point_data);

  // free memory associated with the gauss_nnn_patches
  free_gauss_nnn_patches(gauss_nnn_patches, num_gauss_nnn_patches);

  size_t * src_points = xmalloc(total_num_weights * sizeof(*src_points));
  double * weight_data = xmalloc(total_num_weights * sizeof(*weight_data));
  for (size_t i = 0; i < total_num_weights; ++i) {
    weight_data[i] = weight_vector[i].weight;
    src_points[i] = weight_vector[i].point_id;
  }
  free(weight_vector);

  struct remote_point * srcs =
    yac_interp_grid_get_src_remote_points(
      interp_grid, 0, src_points, total_num_weights);

  struct remote_points tgts = {
    .data =
      yac_interp_grid_get_tgt_remote_points(
        interp_grid, tgt_points, result_count),
    .count = result_count};

  // store weights
  yac_interp_weights_add_wsum(
    weights, &tgts, num_weights_per_tgt, srcs, weight_data);

  free(tgts.data);
  free(srcs);
  free(weight_data);
  free(src_points);
  free(num_weights_per_tgt);

  YAC_INSTRUMENT_STOP(YAC_INSTR_INTERP_SEARCH_HCSBB);

  return result_count;
}

static struct yac_interp_method_hcsbb_config_deriv get_default_deriv(void) {

  YAC_ASSERT(
    YAC_INTERP_HCSBB_DERIV_TYPE_DEFAULT == YAC_INTERP_HCSBB_DERIV_GAUSS_IDW,
    "internal error (default derivative estimator is assumed to be "
    "gauss_idw)");

  return
    (struct yac_interp_method_hcsbb_config_deriv){
      .type = YAC_INTERP_HCSBB_DERIV_GAUSS_IDW};
}

static struct interp_method * interp_method_hcsbb_new_deriv(
  struct yac_interp_method_hcsbb_config_deriv deriv) {

  switch (deriv.type) {
    YAC_UNREACHABLE_DEFAULT("invalid HCSBB derivative estimator type");
    case (YAC_INTERP_HCSBB_DERIV_GAUSS_IDW):
      // no parameters to check
      break;
    case (YAC_INTERP_HCSBB_DERIV_LSQ):
      YAC_ASSERT_F(
        deriv.data.lsq.n >= YAC_INTERP_HCSBB_DERIV_LSQ_N_MIN,
        "unsupported value for derivative_estimator.lsq.n (%d), "
        "has to be >= %d", deriv.data.lsq.n,
        YAC_INTERP_HCSBB_DERIV_LSQ_N_MIN)
      YAC_ASSERT_F(
        deriv.data.lsq.max_n >= deriv.data.lsq.n,
        "unsupported value for derivative_estimator.lsq.max_n (%d), "
        "has to be >= n (%d)", deriv.data.lsq.max_n, deriv.data.lsq.n)
      break;
  }

  struct interp_method_hcsbb * method = xmalloc(1 * sizeof(*method));

  method->vtable = &interp_method_hcsbb_vtable;
  method->deriv = deriv;

  return (struct interp_method*)method;
}

struct interp_method * yac_interp_method_hcsbb_new() {

  return interp_method_hcsbb_new_deriv(get_default_deriv());
}

static void delete_hcsbb(struct interp_method * method) {
  free(method);
}

// --- Modular config struct and vtable for HCSBB method ---

/**
 * @brief Concrete implementation of \ref yac_interp_method_config for the
 *        HCSBB method.
 *
 * The first member must be the embedded \ref yac_interp_method_config
 * base object. This struct provides the method-specific configuration for
 * the HCSBB interpolation method.
 */
struct yac_interp_method_config_hcsbb {
  //!> base config object, must be first entry
  struct yac_interp_method_config base;
  //!> method-specific configuration
  struct yac_interp_method_hcsbb_config config;
};

static struct yac_interp_method_hcsbb_config_deriv * copy_deriv_config(
  struct yac_interp_method_hcsbb_config_deriv const * deriv) {

  struct yac_interp_method_hcsbb_config_deriv * copy = NULL;
  if (deriv != NULL) {
    copy = xmalloc(1 * sizeof(*copy));
    *copy = *deriv;
  }
  return copy;
}

static void config_hcsbb_delete(
  struct yac_interp_method_config *config) {
  struct yac_interp_method_config_hcsbb *config_hcsbb =
    (struct yac_interp_method_config_hcsbb *)config;
  free(config_hcsbb->config.deriv);
  free(config_hcsbb);
}

static struct yac_interp_method_config * config_hcsbb_copy(
  struct yac_interp_method_config const *config) {
  DEF_INTERP_METHOD_CONFIG_TYPE(hcsbb)
  struct yac_interp_method_config_hcsbb *copy = xmalloc(1 * sizeof(*copy));
  copy->base.vtable = config_hcsbb->base.vtable;
  copy->base.root_param_cache = NULL;
  copy->config.deriv = copy_deriv_config(config_hcsbb->config.deriv);
  return (struct yac_interp_method_config *)copy;
}

static int config_hcsbb_compare(
  void const *a_, void const *b_) {
  DEF_INTERP_METHOD_CONFIG_COMPARE_TYPE(hcsbb)

  struct yac_interp_method_config_hcsbb a_cmp = *a;
  struct yac_interp_method_config_hcsbb b_cmp = *b;
  struct yac_interp_method_hcsbb_config_deriv default_deriv =
    get_default_deriv();

  if (a_cmp.config.deriv == NULL) a_cmp.config.deriv = &default_deriv;
  if (b_cmp.config.deriv == NULL) b_cmp.config.deriv = &default_deriv;

  a = &a_cmp;
  b = &b_cmp;

  // 1. derivative estimator type
  CHECK_ENUM(config.deriv->type);
  // 2. estimator specific parameters
  switch (a->config.deriv->type) {
    YAC_UNREACHABLE_DEFAULT("invalid HCSBB derivative estimator type");
    case YAC_INTERP_HCSBB_DERIV_GAUSS_IDW:
      // nothing to compare
      break;
    case YAC_INTERP_HCSBB_DERIV_LSQ:
      CHECK_INT(config.deriv->data.lsq.n);
      CHECK_INT(config.deriv->data.lsq.max_n);
      break;
  }
  return 0;
}

// Gets interpolation method typed_config_hcsbb_get_type
static enum yac_interpolation_list config_hcsbb_get_type() {
  return YAC_BERNSTEIN_BEZIER;
}

static struct interp_method * config_hcsbb_generate(
  struct yac_interp_method_config const *config) {
  struct yac_interp_method_config_hcsbb const *config_hcsbb =
    (struct yac_interp_method_config_hcsbb const *)config;
  return
    interp_method_hcsbb_new_deriv(
      (config_hcsbb->config.deriv != NULL)?
        *(config_hcsbb->config.deriv):get_default_deriv());
}

static struct yac_param * hcsbb_deriv_build_param(
  struct yac_interp_method_hcsbb_config_deriv * deriv) {

  if (deriv == NULL) return NULL;

  enum {
    N_HAS_DEFAULT = 1,
    N_IS_DEFINED = 1,
    MAX_N_HAS_DEFAULT = 1,
    MAX_N_IS_DEFINED = 1,
  };

  struct yac_param * param = NULL;

  switch (deriv->type) {
    YAC_UNREACHABLE_DEFAULT("invalid HCSBB derivative estimator type");
    case YAC_INTERP_HCSBB_DERIV_GAUSS_IDW:
      // the gauss_idw estimator has no parameters
      param = yac_param_struct_new("gauss_idw", NULL, 0);
      break;
    case YAC_INTERP_HCSBB_DERIV_LSQ: {
      struct yac_param * lsq_sub_params[] = {
        yac_param_int_new(
          "n", &(deriv->data.lsq.n), YAC_INTERP_HCSBB_DERIV_LSQ_N_DEFAULT,
          YAC_INTERP_HCSBB_DERIV_LSQ_N_MIN, INT_MAX,
          N_HAS_DEFAULT, N_IS_DEFINED),
        yac_param_int_new(
          "max_n", &(deriv->data.lsq.max_n),
          YAC_INTERP_HCSBB_DERIV_LSQ_MAX_N_DEFAULT,
          YAC_INTERP_HCSBB_DERIV_LSQ_N_MIN, INT_MAX,
          MAX_N_HAS_DEFAULT, MAX_N_IS_DEFINED)};
      param =
        yac_param_struct_new(
          "lsq", lsq_sub_params,
          sizeof(lsq_sub_params) / sizeof(lsq_sub_params[0]));
      break;
    }
  }

  return param;
}

static int config_hcsbb_deriv_factory(
  char const * name, void ** obj,
  struct yac_param ** param, int * is_default) {

  YAC_ASSERT(obj, "missing object");
  YAC_ASSERT(param, "param is NULL");
  YAC_ASSERT(is_default, "is_default is NULL");

  *param = NULL;
  *is_default = 0;

  struct yac_interp_method_hcsbb_config_deriv ** deriv_ptr =
    (struct yac_interp_method_hcsbb_config_deriv **)obj;

  YAC_ASSERT(
    *deriv_ptr == NULL, "derivative estimator pointer is not NULL");

  DEF_NAME_TYPE_PAIRS(
    deriv_type_table,
    DEF_NAME_TYPE_PAIR(gauss_idw, YAC_INTERP_HCSBB_DERIV_GAUSS_IDW),
    DEF_NAME_TYPE_PAIR(lsq, YAC_INTERP_HCSBB_DERIV_LSQ))

  int type =
    (name == NULL)?
      YAC_INTERP_HCSBB_DERIV_TYPE_DEFAULT:
      yac_name_type_pair_get_type(
        deriv_type_table, deriv_type_table_size, name);

  YAC_PARAM_ASSERT(
    type != INT_MAX, "invalid derivative estimator \"%s\"", name);

  struct yac_interp_method_hcsbb_config_deriv * deriv =
    xmalloc(1 * sizeof(*deriv));
  deriv->type = (enum yac_interp_hcsbb_deriv_type)type;
  switch (deriv->type) {
    YAC_UNREACHABLE_DEFAULT("invalid HCSBB derivative estimator type");
    case (YAC_INTERP_HCSBB_DERIV_GAUSS_IDW):
      // no parameters to set
      break;
    case (YAC_INTERP_HCSBB_DERIV_LSQ):
      deriv->data.lsq.n = YAC_INTERP_HCSBB_DERIV_LSQ_N_DEFAULT;
      deriv->data.lsq.max_n = YAC_INTERP_HCSBB_DERIV_LSQ_MAX_N_DEFAULT;
      break;
  }

  *is_default = type == YAC_INTERP_HCSBB_DERIV_TYPE_DEFAULT;
  *deriv_ptr = deriv;
  *param = hcsbb_deriv_build_param(deriv);

  return 0;
}

static struct yac_param *config_hcsbb_get_param(
  struct yac_interp_method_config const *config) {
  struct yac_interp_method_config_hcsbb *config_hcsbb =
    (struct yac_interp_method_config_hcsbb *)config;

  struct yac_param * deriv_param =
    yac_param_oneof_new(
      "derivative_estimator",
      config_hcsbb_deriv_factory,
      (void **)&config_hcsbb->config.deriv,
      hcsbb_deriv_build_param(config_hcsbb->config.deriv),
      (config_hcsbb->config.deriv == NULL) ||
      (config_hcsbb->config.deriv->type ==
        YAC_INTERP_HCSBB_DERIV_TYPE_DEFAULT));

  struct yac_param *root_param_array[] = {deriv_param};
  enum {
    ROOT_PARAM_ARRAY_SIZE =
      sizeof(root_param_array) / sizeof(root_param_array[0])
  };

  return yac_param_struct_new(
    "bernstein_bezier", root_param_array, ROOT_PARAM_ARRAY_SIZE);
}

static struct yac_interp_method_config_vtable yac_interp_method_config_vtable_hcsbb = {
  .delete = config_hcsbb_delete,
  .copy = config_hcsbb_copy,
  .compare = config_hcsbb_compare,
  .get_type = config_hcsbb_get_type,
  .generate = config_hcsbb_generate,
  .get_param = config_hcsbb_get_param
};

struct yac_interp_method_config *yac_interp_method_config_default_hcsbb_new(void) {
  struct yac_interp_method_config_hcsbb *config_hcsbb =
    xmalloc(sizeof(*config_hcsbb));
  config_hcsbb->base.vtable = &yac_interp_method_config_vtable_hcsbb;
  config_hcsbb->base.root_param_cache = NULL;
  config_hcsbb->config =
    (struct yac_interp_method_hcsbb_config){.deriv = NULL};
  return (struct yac_interp_method_config *)config_hcsbb;
}
