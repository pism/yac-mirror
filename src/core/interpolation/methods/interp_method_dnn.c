// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <string.h>
#include <float.h>

#include "interpolation/methods/interp_method_internal.h"
#include "interpolation/methods/interp_method_dnn.h"
#include "area.h"

#define GAUSS_WEIGHT_SUM_TOL (1e-9)

static size_t do_search_dnn(struct interp_method * method,
                            struct yac_interp_grid * interp_grid,
                            size_t * tgt_points, size_t count,
                            struct yac_interp_weights * weights,
                            int * interpolation_complete);
static void delete_dnn(struct interp_method * method);

static struct interp_method_vtable
  interp_method_dnn_vtable = {
    .do_search = do_search_dnn,
    .delete = delete_dnn};

struct interp_method_dnn {

  struct interp_method_vtable * vtable;
  void (*compute_weights)(
    double[3], yac_coordinate_pointer, size_t const, double *, double const);
  enum yac_interp_dnn_radius_type radius_type;
  union {
    double fixed;
    double scale;
  } radius;
  double scale;
};

static void compute_weights_avg(
  double tgt_coord[3], yac_coordinate_pointer src_coords, size_t const n,
  double * weights, double const dummy) {

  UNUSED(tgt_coord);
  UNUSED(src_coords);
  UNUSED(dummy);

  double weight = 1.0 / (double)n;
  for (size_t i = 0; i < n; ++i) weights[i] = weight;
}

static void compute_weights_dist(
  double tgt_coord[3], yac_coordinate_pointer src_coords, size_t const n,
  double * weights, double const dummy) {

  UNUSED(dummy);

  for (size_t i = 0; i < n; ++i) {

    double distance = get_vector_angle(tgt_coord, (double*)(src_coords[i]));

    // if the target and source point are nearly identical
    if (distance < yac_angle_tol) {
      for (size_t j = 0; j < n; ++j) weights[j] = 0.0;
      weights[i] = 1.0;
      return;
    }

    weights[i] = 1.0 / distance;
  }

  // compute scaling factor for the weights
  double inv_distance_sum = 0.0;
  for (size_t i = 0; i < n; ++i) inv_distance_sum += weights[i];
  double scale = 1.0 / inv_distance_sum;

  for (size_t i = 0; i < n; ++i) weights[i] *= scale;
}

static void compute_weights_gauss(
  double tgt_coord[3], yac_coordinate_pointer src_coords, size_t const n,
  double * weights, double const gauss_scale) {

  // return early if there is only a single source point
  if (n == 1) {
    weights[0] = 1.0;
    return;
  }

  for (size_t i = 0; i < n; ++i) {

    double distance = get_vector_angle(tgt_coord, src_coords[i]);

    weights[i] = distance * distance;
  }

  // a) compute sum of source point distances
  double src_distances_sum = 0.0;
  double src_distances_count = 0.5 * (double)(n * n - n);
  for (size_t i = 0; i < n-1; ++i)
     for (size_t j = i + 1; j < n; ++j)
       src_distances_sum += get_vector_angle(src_coords[j], src_coords[i]);

  YAC_ASSERT_F(
    (n == 1) || (src_distances_sum > yac_angle_tol),
    "ERROR(compute_weights_gauss): "
    "all %zu source points for target point (tgt_coord: %.3lf; %.3lf; %.3lf) "
    "are nearly identical (src_coords[0]: %.3lf; %.3lf; %.3lf)",
    n, tgt_coord[0], tgt_coord[1], tgt_coord[2],
    src_coords[0][0], src_coords[0][1], src_coords[0][2]);

  // b) C = -1 / (c * d_mean^2)
  double src_distances_mean = src_distances_sum / src_distances_count;
  double scale = -1.0 / (gauss_scale * src_distances_mean * src_distances_mean);

  // c) calculate weights
  // w_i = e^(-d_i^2/(c*s^2))
  // w_i = e^(C * d_i^2)
  double weights_sum = 0.0;
  for (size_t i = 0; i < n; ++i) {
    weights[i] = exp(scale * weights[i]);
    weights_sum += weights[i];
  }

  // If the sum of the weights is very low, which can happen in case
  // the target point is very far away from the group of source points.
  if (fabs(weights_sum) < GAUSS_WEIGHT_SUM_TOL) {

    // Due to limited accuracy the exact contribution of each source
    // point cannot be computed. Therefore, the normalisation would
    // generate NaN's. Hence we fall back to inverse distance weighted
    // average for this target point.
    compute_weights_dist(
      tgt_coord, src_coords, n, weights, gauss_scale);
    return;
  }

  // d) scale weights such that SUM(w_i) == 1
  for (size_t i = 0; i < n; ++i) weights[i] /= weights_sum;
}

static void set_dnn_bounding_circles(
  struct interp_method_dnn * method_dnn, struct yac_interp_grid * interp_grid,
  size_t * tgt_points, yac_coordinate_pointer tgt_coords,
  struct bounding_circle * bnd_circles, size_t count) {

  switch(method_dnn->radius_type) {

    YAC_UNREACHABLE_DEFAULT(
      "ERROR(set_dnn_bounding_circles): invalid search radius type"
    );

    case (YAC_INTERP_DNN_RADIUS_FIXED): {

      // use a fixed search radius for all target points
      double search_radius = method_dnn->radius.fixed;
      struct sin_cos_angle radius_angle =
        sin_cos_angle_new(sin(search_radius), cos(search_radius));
      for (size_t i = 0; i < count; ++i) {
        memcpy(bnd_circles[i].base_vector, tgt_coords[i], 3 * sizeof(double));
        bnd_circles[i].inc_angle = radius_angle;
        bnd_circles[i].sq_crd = DBL_MAX;
      }
      break;

    }
    case (YAC_INTERP_DNN_RADIUS_CELL_AREA): {

      // compute search radius from target cell area
      // area of spherical cap: A = 2*PI*(1 - cos(theta))
      // using half-angle identity: 1 - cos(theta) = 2*sin²(theta/2)
      // => sin(theta/2) = sqrt(A/(4*PI))
      // => theta = 2 * arcsin(sqrt(A/(4*PI)))
      double radius_scale = method_dnn->radius.scale;
      struct yac_const_basic_grid_data * tgt_basic_grid_data =
        yac_interp_grid_get_basic_grid_data_tgt(interp_grid);

      // allocate buffer for grid cell
      struct yac_grid_cell grid_cell;
      yac_init_grid_cell(&grid_cell);

      for (size_t i = 0; i < count; ++i) {

        // get target cell
        yac_const_basic_grid_data_get_grid_cell(
          tgt_basic_grid_data, tgt_points[i], &grid_cell);

        // compute cell area
        double cell_area = yac_grid_cell_area(grid_cell);

        // convert area to polar angle of equivalent spherical cap
        // theta = 2 * arcsin(sqrt(A/(4*PI)))
        double sin_arg = sqrt(cell_area / (4.0 * M_PI));
        // clamp to valid range [0, 1] for numerical safety
        if (sin_arg > 1.0) sin_arg = 1.0;
        double theta = 2.0 * asin(sin_arg);

        // apply scale factor and clamp to [0, PI]
        double search_radius = theta * radius_scale;
        if (search_radius > M_PI) search_radius = M_PI;
        if (search_radius < yac_angle_tol) search_radius = yac_angle_tol;

        memcpy(bnd_circles[i].base_vector, tgt_coords[i], 3 * sizeof(double));
        bnd_circles[i].inc_angle =
          sin_cos_angle_new(sin(search_radius), cos(search_radius));
        bnd_circles[i].sq_crd = DBL_MAX;
      }

      yac_free_grid_cell(&grid_cell);
      break;
    }
  }
}

static size_t do_search_dnn(struct interp_method * method,
                            struct yac_interp_grid * interp_grid,
                            size_t * tgt_points, size_t count,
                            struct yac_interp_weights * weights,
                            int * interpolation_complete) {

  if (*interpolation_complete) return 0;

  struct interp_method_dnn * method_dnn = (struct interp_method_dnn *)method;

  YAC_ASSERT(
    yac_interp_grid_get_num_src_fields(interp_grid) == 1,
    "ERROR(do_search_dnn): invalid number of source fields")

  // get coordinates of target points
  yac_coordinate_pointer tgt_coords = xmalloc(count * sizeof(*tgt_coords));
  yac_interp_grid_get_tgt_coordinates(
    interp_grid, tgt_points, count, tgt_coords);

  // create bounding circles for each target point
  struct bounding_circle * bnd_circles =
    xmalloc(count * sizeof(*bnd_circles));

  // determine the bounding cicles for each target
  set_dnn_bounding_circles(
    method_dnn, interp_grid, tgt_points, tgt_coords, bnd_circles, count);

  // search for source points within the bounding circles
  size_t * src_points = NULL;
  size_t * num_src_per_tgt = xmalloc(count * sizeof(*num_src_per_tgt));
  int const src_field_idx = 0;
  yac_interp_grid_do_dnn_search_src(
    interp_grid, bnd_circles, count, src_field_idx, &src_points,
    num_src_per_tgt);

  free(bnd_circles);

  // process results of yac_interp_grid_do_dnn_search_src
  // * determine which target points have source points
  // * compute maximum number of source points per target
  // * compute prefix sums for src_points offsets
  // * compute total number of weights needed
  size_t result_count = 0;
  size_t * reorder_idx = xmalloc(count * sizeof(*reorder_idx));
  int * fail_flag = xmalloc(count * sizeof(*fail_flag));
  size_t max_src_per_tgt = 0;
  size_t * src_offsets = xmalloc(count * sizeof(*src_offsets));
  size_t total_weights = 0;
  for (size_t i = 0; i < count; ++i) {
    src_offsets[i] = total_weights;
    size_t curr_num_src_per_tgt = num_src_per_tgt[i];
    if (curr_num_src_per_tgt == 0) {
      fail_flag[i] = 1;
    } else {
      fail_flag[i] = 0;
      result_count++;
      if (curr_num_src_per_tgt > max_src_per_tgt) {
        max_src_per_tgt = curr_num_src_per_tgt;
      }
      total_weights += curr_num_src_per_tgt;
    }
    reorder_idx[i] = i;
  }

  // sort target points, for which the search was successful to the beginning
  // of tgt_points
  yac_quicksort_index_int_size_t_size_t(
    fail_flag, count, reorder_idx, tgt_points);
  free(fail_flag);

  // compute weights for successful target points
  void (*compute_weights_func)(
    double[3], yac_coordinate_pointer, size_t, double *, double const) =
      method_dnn->compute_weights;
  double scale = method_dnn->scale;

  double * w = xmalloc(total_weights * sizeof(*w));
  size_t * num_weights_per_tgt =
    xmalloc(result_count * sizeof(*num_weights_per_tgt));
  size_t * reordered_src_points =
    xmalloc(total_weights * sizeof(*reordered_src_points));

  // temporary buffer for source coordinates
  yac_coordinate_pointer src_coord_buffer =
    xmalloc(max_src_per_tgt * sizeof(*src_coord_buffer));

  // get source field coordinates for weight computation
  yac_const_coordinate_pointer src_field_coordinates =
    yac_interp_grid_get_src_field_coords(interp_grid, src_field_idx);

  for (size_t i = 0, weight_offset = 0; i < result_count; ++i) {
    size_t curr_reorder_idx = reorder_idx[i];
    size_t curr_num_src_per_tgt = num_src_per_tgt[curr_reorder_idx];
    size_t curr_src_offset = src_offsets[curr_reorder_idx];

    // copy source coordinates
    for (size_t j = 0; j < curr_num_src_per_tgt; ++j) {
      memcpy(
        src_coord_buffer[j],
        src_field_coordinates[src_points[curr_src_offset + j]],
        3 * sizeof(double));
    }
    memcpy(
      reordered_src_points + weight_offset, src_points + curr_src_offset,
      curr_num_src_per_tgt * sizeof(*reordered_src_points));
    num_weights_per_tgt[i] = curr_num_src_per_tgt;

    // compute weights
    compute_weights_func(
      tgt_coords[curr_reorder_idx], src_coord_buffer, curr_num_src_per_tgt,
      w + weight_offset, scale);

    weight_offset += curr_num_src_per_tgt;
  }

  free(src_offsets);
  free(src_coord_buffer);
  free(src_points);
  free(num_src_per_tgt);
  free(tgt_coords);

  // get remote point information
  struct remote_point * srcs =
    yac_interp_grid_get_src_remote_points(
      interp_grid, src_field_idx, reordered_src_points, total_weights);

  struct remote_points tgts = {
    .data =
      yac_interp_grid_get_tgt_remote_points(
        interp_grid, tgt_points, result_count),
    .count = result_count};

  // store weights
  yac_interp_weights_add_wsum(
    weights, &tgts, num_weights_per_tgt, srcs, w);

  free(reorder_idx);
  free(reordered_src_points);
  free(tgts.data);
  free(srcs);
  free(w);
  free(num_weights_per_tgt);

  return result_count;
}

struct interp_method * yac_interp_method_dnn_new(struct yac_dnn_config config) {

  struct interp_method_dnn * method = xmalloc(1 * sizeof(*method));

  method->vtable = &interp_method_dnn_vtable;
  method->radius_type = config.radius_type;

  if (config.radius_type == YAC_INTERP_DNN_RADIUS_FIXED) {

    YAC_ASSERT_F(
      (config.radius.fixed > 0.0) &&
      (config.radius.fixed <= M_PI),
      "ERROR(yac_interp_method_dnn_new): "
      "unsupported value for search_radius (%lf), has to be in (0.0,PI]",
      config.radius.fixed)
    method->radius.fixed = config.radius.fixed;

  } else {

    YAC_ASSERT_F(
      config.radius.scale > 0.0,
      "ERROR(yac_interp_method_dnn_new): "
      "radius_scale must be positive (%lf)", config.radius.scale)
    method->radius.scale = config.radius.scale;
  }

  switch (config.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_method_dnn_new): unsupported weighting type");
    case(YAC_INTERP_DNN_WEIGHT_AVG): {
      method->scale = 0.0;
      method->compute_weights = compute_weights_avg;
      break;
    }
    case(YAC_INTERP_DNN_WEIGHT_GAUSS): {
      YAC_ASSERT_F(
        config.gauss_scale > 0.0,
        "ERROR(yac_interp_method_dnn_new): "
        "gauss_scale must be positive (%lf)", config.gauss_scale)
      method->scale = config.gauss_scale;
      method->compute_weights = compute_weights_gauss;
      break;
    }
    case(YAC_INTERP_DNN_WEIGHT_DIST): {
      method->scale = 0.0;
      method->compute_weights = compute_weights_dist;
      break;
    }
  };

  return (struct interp_method*)method;
}

static void delete_dnn(struct interp_method * method) {
  free(method);
}
