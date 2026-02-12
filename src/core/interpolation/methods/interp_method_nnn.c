// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <string.h>

#include "interpolation/methods/interp_method_internal.h"
#include "interpolation/methods/interp_method_nnn.h"
#include "interpolation/methods/interp_method_utils.h"
#include "yac_mpi_internal.h"

static size_t do_search_nnn(struct interp_method * method,
                            struct yac_interp_grid * interp_grid,
                            size_t * tgt_points, size_t count,
                            struct yac_interp_weights * weights,
                            int * interpolation_complete);
static size_t do_search_1nn(struct interp_method * method,
                            struct yac_interp_grid * interp_grid,
                            size_t * tgt_points, size_t count,
                            struct yac_interp_weights * weights,
                            int * interpolation_complete);
static size_t do_search_zero(struct interp_method * method,
                            struct yac_interp_grid * interp_grid,
                            size_t * tgt_points, size_t count,
                            struct yac_interp_weights * weights,
                            int * interpolation_complete);
static void delete_nnn(struct interp_method * method);

static struct interp_method_vtable
  interp_method_nnn_vtable = {
    .do_search = do_search_nnn,
    .delete = delete_nnn},
  interp_method_1nn_vtable = {
    .do_search = do_search_1nn,
    .delete = delete_nnn},
  interp_method_zero_vtable = {
    .do_search = do_search_zero,
    .delete = delete_nnn};

struct interp_method_nnn {

  struct interp_method_vtable * vtable;
  yac_interp_compute_weights_func compute_weights;
  size_t n;
  double max_search_distance;
  double scale;
};

struct interp_method_1nn {

  struct interp_method_vtable * vtable;
  void (*interp_weights_add)(
    struct yac_interp_weights * weights, struct remote_points * tgts,
    struct remote_point * srcs);
  double max_search_distance;
};

struct interp_method_zero {

  struct interp_method_vtable * vtable;
};

static size_t do_search_nnn (struct interp_method * method,
                             struct yac_interp_grid * interp_grid,
                             size_t * tgt_points, size_t count,
                             struct yac_interp_weights * weights,
                             int * interpolation_complete) {

  if (*interpolation_complete) return 0;

  struct interp_method_nnn * method_nnn = (struct interp_method_nnn *)method;

  YAC_ASSERT_F(
    yac_interp_grid_get_num_src_fields(interp_grid) != 0,
    "ERROR(do_search_nnn): Number of source fields is 0. "
    "(source grid: %s; target grid: %s)",
    yac_interp_grid_get_src_grid_name(interp_grid),
    yac_interp_grid_get_tgt_grid_name(interp_grid))

  YAC_ASSERT_F(
    yac_interp_grid_get_num_src_fields(interp_grid) == 1,
    "ERROR(do_search_nnn): Invalid number of source fields. "
    "Got %zu, expected 1. "
    "(source grid: %s; source field location: %s; target grid: %s; "
    "target field location: %s)",
    yac_interp_grid_get_num_src_fields(interp_grid),
    yac_interp_grid_get_src_grid_name(interp_grid),
    yac_loc2str(yac_interp_grid_get_src_field_location(interp_grid, 0)),
    yac_interp_grid_get_tgt_grid_name(interp_grid),
    yac_loc2str(yac_interp_grid_get_tgt_field_location(interp_grid)))

  // get coordinates of target points
  yac_coordinate_pointer tgt_coords = xmalloc(count * sizeof(*tgt_coords));
  yac_interp_grid_get_tgt_coordinates(
    interp_grid, tgt_points, count, tgt_coords);

  size_t n = method_nnn->n;

  size_t * size_t_buffer = xmalloc((2 * n + 1) * count * sizeof(*size_t_buffer));
  size_t * src_points = size_t_buffer;
  size_t * src_points_reorder = size_t_buffer + n * count;
  size_t * reorder_idx = size_t_buffer + 2 * n * count;
  int * fail_flag = xmalloc(count * sizeof(*fail_flag));

  // search for the n nearest source points
  yac_interp_grid_do_nnn_search_src(
    interp_grid, tgt_coords, count, n, src_points,
    method_nnn->max_search_distance);

  size_t result_count = 0;

  // check for which cells the search was successful
  for (size_t i = 0, k = 0; i < count; ++i) {
    int flag = 0;
    for (size_t j = 0; j < n; ++j, ++k) flag |= src_points[k] == SIZE_MAX;
    result_count += !(size_t)(fail_flag[i] = flag);
    reorder_idx[i] = i;
  }

  // sort target points, for which the search was successful to the beginning of
  // the array
  for (size_t i = 0; i < count; ++i) reorder_idx[i] = i;
  yac_quicksort_index_int_size_t(fail_flag, count, reorder_idx);
  free(fail_flag);

  yac_interp_compute_weights_func compute_weights =
    method_nnn->compute_weights;
  double scale = method_nnn->scale;
  double * w = xmalloc(n * result_count * sizeof(*w));
  size_t * num_weights_per_tgt =
    xmalloc(result_count * sizeof(*num_weights_per_tgt));
  yac_coordinate_pointer src_coord_buffer = xmalloc(n * sizeof(*src_coord_buffer));
  yac_const_coordinate_pointer src_field_coordinates =
    yac_interp_grid_get_src_field_coords(interp_grid, 0);

  // compute the weights
  for (size_t i = 0; i < result_count; ++i) {
    size_t curr_reorder_idx = reorder_idx[i];
    for (size_t j = 0; j < n; ++j) {
      size_t curr_src_point = src_points[curr_reorder_idx * n + j];
      memcpy(src_coord_buffer[j], src_field_coordinates[curr_src_point],
             3 * sizeof(double));
      src_points_reorder[i * n + j] = curr_src_point;
    }

    compute_weights(
      tgt_coords[curr_reorder_idx],
      (yac_const_coordinate_pointer)src_coord_buffer, n, w + i * n, scale);
    num_weights_per_tgt[i] = n;
  }

  // move the non-interpolated target points to the end
  for (size_t i = 0; i < count; ++i) src_points[reorder_idx[i]] = i;
  yac_quicksort_index_size_t_size_t(src_points, count, tgt_points);

  free(src_coord_buffer);
  free(tgt_coords);

  struct remote_point * srcs =
    yac_interp_grid_get_src_remote_points(
      interp_grid, 0, src_points_reorder, result_count * n);

  struct remote_points tgts = {
    .data =
      yac_interp_grid_get_tgt_remote_points(
        interp_grid, tgt_points, result_count),
    .count = result_count};

  // store weights
  yac_interp_weights_add_wsum(
    weights, &tgts, num_weights_per_tgt, srcs, w);

  free(size_t_buffer);
  free(tgts.data);
  free(srcs);
  free(w);
  free(num_weights_per_tgt);

  return result_count;
}

static size_t do_search_1nn(struct interp_method * method,
                            struct yac_interp_grid * interp_grid,
                            size_t * tgt_points, size_t count,
                            struct yac_interp_weights * weights,
                            int * interpolation_complete) {

  if (*interpolation_complete) return 0;

  YAC_ASSERT_F(
    yac_interp_grid_get_num_src_fields(interp_grid) != 0,
    "ERROR(do_search_1nn): Number of source fields is 0. "
    "(source grid: %s; target grid: %s)",
    yac_interp_grid_get_src_grid_name(interp_grid),
    yac_interp_grid_get_tgt_grid_name(interp_grid))

  YAC_ASSERT_F(
    yac_interp_grid_get_num_src_fields(interp_grid) == 1,
    "ERROR(do_search_1nn): Invalid number of source fields. "
    "Got %zu, expected 1. "
    "(source grid: %s; source field location: %s; target grid: %s; "
    "target field location: %s)",
    yac_interp_grid_get_num_src_fields(interp_grid),
    yac_interp_grid_get_src_grid_name(interp_grid),
    yac_loc2str(yac_interp_grid_get_src_field_location(interp_grid, 0)),
    yac_interp_grid_get_tgt_grid_name(interp_grid),
    yac_loc2str(yac_interp_grid_get_tgt_field_location(interp_grid)))

  // get coordinates of target points
  yac_coordinate_pointer tgt_coords = xmalloc(count * sizeof(*tgt_coords));
  yac_interp_grid_get_tgt_coordinates(
    interp_grid, tgt_points, count, tgt_coords);

  size_t * src_points = xmalloc(count * sizeof(*src_points));

  // search for the nearest source points
  yac_interp_grid_do_nnn_search_src(
    interp_grid, tgt_coords, count, 1, src_points,
    ((struct interp_method_1nn *)method)->max_search_distance);

  // move the non-interpolated target points to the end
  // (source points == SIZE_MAX if no source point was found)
  yac_quicksort_index_size_t_size_t(src_points, count, tgt_points);
  free(tgt_coords);

  // count the number of target points for which we found a source point
  size_t result_count = 0;
  for (; (result_count < count) && (src_points[result_count] != SIZE_MAX);
       ++result_count);

  struct remote_point * srcs =
    yac_interp_grid_get_src_remote_points(
      interp_grid, 0, src_points, result_count);

  struct remote_points tgts = {
    .data =
      yac_interp_grid_get_tgt_remote_points(
        interp_grid, tgt_points, result_count),
    .count = result_count};

  // store weights
  ((struct interp_method_1nn *)method)->interp_weights_add(
    weights, &tgts, srcs);

  free(src_points);
  free(tgts.data);
  free(srcs);

  return result_count;
}

static void interp_weights_add_zero(
    struct yac_interp_weights * weights, struct remote_points * tgts,
    struct remote_point src) {

  size_t * num_src_per_tgt = xmalloc(tgts->count * sizeof(*num_src_per_tgt));
  double * w = xmalloc(tgts->count * sizeof(*w));
  struct remote_point * srcs = xmalloc(tgts->count * sizeof(*srcs));

  for (size_t i = 0; i < tgts->count; ++i) {
    num_src_per_tgt[i] = 1;
    w[i] = 0.0;
    srcs[i] = src;
  }

  yac_interp_weights_add_wsum(weights, tgts, num_src_per_tgt, srcs, w);

  free(srcs);
  free(w);
  free(num_src_per_tgt);
}

static size_t do_search_zero(struct interp_method * method,
                             struct yac_interp_grid * interp_grid,
                             size_t * tgt_points, size_t count,
                             struct yac_interp_weights * weights,
                             int * interpolation_complete) {

  if (*interpolation_complete) return 0;

  YAC_ASSERT_F(
    yac_interp_grid_get_num_src_fields(interp_grid) != 0,
    "ERROR(do_search_zero): Number of source fields is 0. "
    "(source grid: %s; target grid: %s)",
    yac_interp_grid_get_src_grid_name(interp_grid),
    yac_interp_grid_get_tgt_grid_name(interp_grid))

  YAC_ASSERT_F(
    yac_interp_grid_get_num_src_fields(interp_grid) == 1,
    "ERROR(do_search_zero): Invalid number of source fields. "
    "Got %zu, expected 1. "
    "(source grid: %s; source field location: %s; target grid: %s; "
    "target field location: %s)",
    yac_interp_grid_get_num_src_fields(interp_grid),
    yac_interp_grid_get_src_grid_name(interp_grid),
    yac_loc2str(yac_interp_grid_get_src_field_location(interp_grid, 0)),
    yac_interp_grid_get_tgt_grid_name(interp_grid),
    yac_loc2str(yac_interp_grid_get_tgt_field_location(interp_grid)))

  UNUSED(method);

  // get global ids of all valid local source points
  size_t * src_points, src_count;
  yac_interp_grid_get_src_points(interp_grid, 0, &src_points, &src_count);
  yac_int * src_global_ids = xmalloc(src_count * sizeof(*src_global_ids));
  if (src_count > 0)
    yac_interp_grid_get_src_global_ids(
      interp_grid, src_points, src_count, 0, src_global_ids);
  free(src_points);

  // determine smallest global id of all unmasked source points in the
  // local data
  yac_int min_src_global_id = YAC_INT_MAX;
  for (size_t i = 0; i < src_count; ++i)
    if (src_global_ids[i] < min_src_global_id)
      min_src_global_id = src_global_ids[i];
  free(src_global_ids);

  // determine smallest global id of all unmasked source points in the
  // global data
  MPI_Comm comm = yac_interp_grid_get_MPI_Comm(interp_grid);
  yac_mpi_call(
    MPI_Allreduce(
      MPI_IN_PLACE, &min_src_global_id, 1, yac_int_dt, MPI_MIN, comm), comm);
  YAC_ASSERT(
    min_src_global_id != YAC_INT_MAX,
    "ERROR(do_search_zero): unable to find unmasked source points");

  // get the local id of the source point with the smallest global ids
  // (add it to the local data if it does not yet exist there)
  size_t min_src_local_id;
  yac_interp_grid_src_global_to_local(
    interp_grid, 0, &min_src_global_id, 1, &min_src_local_id);

  struct remote_point * src =
    yac_interp_grid_get_src_remote_points(
      interp_grid, 0, &min_src_local_id, 1);

  struct remote_points tgts = {
    .data =
      yac_interp_grid_get_tgt_remote_points(
        interp_grid, tgt_points, count),
    .count = count};

  // store weights
  interp_weights_add_zero(weights, &tgts, *src);

  free(tgts.data);
  free(src);

  return count;
}

struct interp_method * yac_interp_method_nnn_new(struct yac_nnn_config config) {

  YAC_ASSERT_F(
    (config.max_search_distance >= 0.0) &&
    (config.max_search_distance <= M_PI),
    "ERROR(yac_interp_method_nnn_new): "
    "unsupported value for max_search_distance (%lf), has to be in [0.0,PI]",
    config.max_search_distance)

  if (config.type == YAC_INTERP_NNN_ZERO) {

    YAC_ASSERT(
      config.n == 1,
      "ERROR(yac_interp_method_nnn_new): n != 1 does not make sense for zero")
    YAC_ASSERT(
      config.max_search_distance == 0.0, "ERROR(yac_interp_method_nnn_new): "
      "max_search_distance != 0.0 does not make sense for zero")

    struct interp_method_zero * method = xmalloc(1 * sizeof(*method));
    method->vtable = &interp_method_zero_vtable;
    return (struct interp_method*)method;
  }

  double max_search_distance =
    (config.max_search_distance == 0.0)?M_PI:config.max_search_distance;

  if (config.n == 1) {

    struct interp_method_1nn * method = xmalloc(1 * sizeof(*method));
    method->vtable = &interp_method_1nn_vtable;
    method->interp_weights_add = yac_interp_weights_add_direct;
    method->max_search_distance = max_search_distance;
    return (struct interp_method*)method;
  }

  struct interp_method_nnn * method = xmalloc(1 * sizeof(*method));

  method->vtable = &interp_method_nnn_vtable;

  method->max_search_distance = max_search_distance;
  method->n = config.n;

  YAC_ASSERT(
    (config.type == YAC_INTERP_NNN_AVG) ||
    (config.type == YAC_INTERP_NNN_DIST) ||
    (config.type == YAC_INTERP_NNN_GAUSS) ||
    (config.type == YAC_INTERP_NNN_RBF),
    "ERROR(yac_interp_method_nnn_new): invalid NNN type")

  switch (config.type) {
    case(YAC_INTERP_NNN_AVG):
      YAC_ASSERT(
        config.n >= 1,
        "ERROR(yac_interp_method_nnn_new): n needs to be at least 1 for "
        "distance weighted average")
      method->scale = 0.0;
      method->compute_weights = yac_interp_compute_weights_avg;
      break;
    case(YAC_INTERP_NNN_DIST):
      YAC_ASSERT(
        config.n >= 2,
        "ERROR(yac_interp_method_nnn_new): n needs to be at least 2 for "
        "distance weighted average")
      method->scale = 0.0;
      method->compute_weights = yac_interp_compute_weights_dist;
      break;
    case(YAC_INTERP_NNN_GAUSS):
      YAC_ASSERT(
        config.n >= 2,
        "ERROR(yac_interp_method_nnn_new): n needs to be at least 2 for gauss")
      method->scale = config.data.gauss_scale;
      method->compute_weights = yac_interp_compute_weights_gauss;
      break;
    default:
    case(YAC_INTERP_NNN_RBF):
      YAC_ASSERT(
        config.n >= 2,
        "ERROR(yac_interp_method_nnn_new): n needs to be at least 2 for RBF")
      method->scale = config.data.rbf_scale;
      method->compute_weights = yac_interp_compute_weights_rbf;
      break;
  };

  return (struct interp_method*)method;
}

static void delete_nnn(struct interp_method * method) {
  free(method);
}
