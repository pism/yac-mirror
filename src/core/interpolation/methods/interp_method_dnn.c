// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <string.h>
#include <float.h>

#include "interpolation/methods/interp_method_internal.h"
#include "interpolation/methods/interp_method_config_internal.h"
#include "interpolation/methods/interp_method_dnn.h"
#include "interpolation/methods/interp_method_utils.h"
#include "area.h"
#include "yac_mpi_common.h"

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
  yac_interp_compute_weights_func compute_weights;
  enum yac_interp_dnn_search_distance_type search_distance_type;
  union {
    double fixed;
    double scale;
  } search_distance;
  double scale;
};

static void set_dnn_bounding_circles(
  struct interp_method_dnn * method_dnn, struct yac_interp_grid * interp_grid,
  size_t * tgt_points, yac_coordinate_pointer tgt_coords,
  struct bounding_circle * bnd_circles, size_t count) {

  switch(method_dnn->search_distance_type) {

    YAC_UNREACHABLE_DEFAULT(
      "ERROR(set_dnn_bounding_circles): invalid search distance type"
    );

    case (YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED): {

      // use a fixed search distance for all target points
      double search_distance = method_dnn->search_distance.fixed;
      struct sin_cos_angle search_distance_angle =
        sin_cos_angle_new(sin(search_distance), cos(search_distance));
      for (size_t i = 0; i < count; ++i) {
        memcpy(bnd_circles[i].base_vector, tgt_coords[i], 3 * sizeof(double));
        bnd_circles[i].inc_angle = search_distance_angle;
        bnd_circles[i].sq_crd = DBL_MAX;
      }
      break;

    }
    case (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA): {

      // compute search distance from target cell area
      // area of spherical cap: A = 2*PI*(1 - cos(theta))
      // using half-angle identity: 1 - cos(theta) = 2*sin²(theta/2)
      // => sin(theta/2) = sqrt(A/(4*PI))
      // => theta = 2 * arcsin(sqrt(A/(4*PI)))
      double search_distance_scale = method_dnn->search_distance.scale;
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
        double search_distance = theta * search_distance_scale;
        if (search_distance > M_PI) search_distance = M_PI;
        if (search_distance < yac_angle_tol) search_distance = yac_angle_tol;

        memcpy(bnd_circles[i].base_vector, tgt_coords[i], 3 * sizeof(double));
        bnd_circles[i].inc_angle =
          sin_cos_angle_new(sin(search_distance), cos(search_distance));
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

  CHECK_SRC_FIELD_COUNT_SINGLE(interp_grid, do_search_dnn)

  YAC_INTERP_GRID_FIELD_ASSERT(
    interp_grid, do_search_dnn,
    (method_dnn->search_distance_type != YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA) ||
    (yac_interp_grid_get_tgt_field_location(interp_grid) == YAC_LOC_CELL),
    "search_distance_type == cell_area requires target_field_location == CELL")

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
  yac_interp_compute_weights_func compute_weights_func =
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
      tgt_coords[curr_reorder_idx],
      (yac_const_coordinate_pointer)src_coord_buffer, curr_num_src_per_tgt,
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

struct interp_method * yac_interp_method_dnn_new(struct yac_interp_method_dnn_config config) {

  struct interp_method_dnn * method = xmalloc(1 * sizeof(*method));

  method->vtable = &interp_method_dnn_vtable;
  method->search_distance_type = config.search_distance_type;

  switch (config.search_distance_type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_method_dnn_new): unsupported search distance type");
    case (YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED): {

    YAC_ASSERT_F(
      (config.search_distance.fixed > 0.0) &&
      (config.search_distance.fixed <= M_PI),
      "ERROR(yac_interp_method_dnn_new): "
      "unsupported value for search_distance (%lf), has to be in (0.0,PI]",
      config.search_distance.fixed)
    method->search_distance.fixed = config.search_distance.fixed;
    break;
    }
    case (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA): {

      YAC_ASSERT_F(
        config.search_distance.scale > 0.0,
        "ERROR(yac_interp_method_dnn_new): "
        "search_distance_scale must be positive (%lf)", config.search_distance.scale)
      method->search_distance.scale = config.search_distance.scale;
    }
  }

  switch (config.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_method_dnn_new): unsupported weighting type");
    case(YAC_INTERP_DNN_WEIGHT_AVG): {
      method->scale = YAC_INTERP_DNN_DUMMY_SCALE;
      method->compute_weights = yac_interp_compute_weights_avg;
      break;
    }
    case(YAC_INTERP_DNN_WEIGHT_DIST): {
      method->scale = YAC_INTERP_DNN_DUMMY_SCALE;
      method->compute_weights = yac_interp_compute_weights_dist;
      break;
    }
    case(YAC_INTERP_DNN_WEIGHT_GAUSS): {
      YAC_ASSERT_F(
        config.scale.gauss > 0.0,
        "ERROR(yac_interp_method_dnn_new): "
        "gauss_scale must be positive (%lf)", config.scale.gauss)
      method->scale = config.scale.gauss;
      method->compute_weights = yac_interp_compute_weights_gauss;
      break;
    }
    case(YAC_INTERP_DNN_WEIGHT_RBF): {
      YAC_ASSERT_F(
        config.scale.rbf > 0.0,
        "ERROR(yac_interp_method_dnn_new): "
        "rbf_scale must be positive (%lf)", config.scale.rbf)
      method->scale = config.scale.rbf;
      method->compute_weights = yac_interp_compute_weights_rbf;
      break;
    }
  };

  return (struct interp_method*)method;
}

static void delete_dnn(struct interp_method * method) {
  free(method);
}

// --- Modular config struct and vtable for CHECK method ---

/**
 * @brief Concrete implementation of \ref interp_method_config for the
 *        DNN method.
 *
 * The first entry must be a pointer to the vtable
 * (\ref interp_method_config_vtable `struct interp_method_config_vtable const *vtable;`).
 * This struct provides the method-specific configuration for the DNN
 * interpolation method.
 */
struct yac_interp_method_config_dnn {
  //!> vtable pointer, must be first entry
  struct interp_method_config_vtable const *vtable;
  //!> method-specific configuration
  struct yac_interp_method_dnn_config config;
};

static void interp_method_config_dnn_delete(
  struct interp_method_config *config) {
  free(config);
}

static struct interp_method_config *
interp_method_config_dnn_copy(const struct interp_method_config *config) {
  const struct yac_interp_method_config_dnn *src =
    (const struct yac_interp_method_config_dnn *)config;
  struct yac_interp_method_config_dnn *dst =
    xmalloc(sizeof(*dst));
  dst->vtable = src->vtable;
  dst->config = src->config;
  return (struct interp_method_config *)dst;
}

static int interp_method_config_dnn_compare(
  void const *a_, void const *b_) {
  struct yac_interp_method_config_dnn const *a =
    (struct yac_interp_method_config_dnn const *)a_;
  struct yac_interp_method_config_dnn const *b =
    (struct yac_interp_method_config_dnn const *)b_;
  // Compare distance-based nearest neighbor interpolation options:
  // 1. Weighting type (AVG, DIST, GAUSS, RBF, ...)
  CHECK_ENUM(config.type);
  // 2. Search distance type (fixed or cell-area scaled)
  CHECK_ENUM(config.search_distance_type);
  // 3. Compare search distance value (fixed or scale, with tolerance)
  switch (a->config.search_distance_type) {
        YAC_UNREACHABLE_DEFAULT(
          "ERROR(interp_method_config_dnn_compare): "
          "invalid distance-nearest-neighbour search distance type");
    case YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED:
      CHECK_ANGLE(config.search_distance.fixed);
      break;
    case YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA:
      CHECK_ANGLE(config.search_distance.scale);
      break;
  }
  // 4. Compare scale parameter for GAUSS/RBF types
  switch (a->config.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(interp_method_config_dnn_compare): "
      "invalid distance-nearest-neighbour search distance type");
    case YAC_INTERP_DNN_WEIGHT_GAUSS:
      CHECK_DOUBLE(config.scale.gauss);
      break;
    case YAC_INTERP_DNN_WEIGHT_RBF:
      CHECK_DOUBLE(config.scale.rbf);
      break;
    case YAC_INTERP_DNN_WEIGHT_AVG: {__attribute__((fallthrough));}
    case YAC_INTERP_DNN_WEIGHT_DIST:
      // nothing to compare
      break;
  }
  return 0;
}

// Returns the MPI pack size for a dnn config
static size_t interp_method_config_dnn_get_pack_size(
  struct interp_method_config const *config, MPI_Comm comm) {
  UNUSED(config);
  int int_pack_size, dbl_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);
  yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dbl_pack_size), comm);
  // type (int), search_distance_type (int),
  // search_distance (double), scale (double)
  return 2 * (size_t)int_pack_size + 2 * (size_t)dbl_pack_size;
}

// Packs a dnn config into a buffer
static void interp_method_config_dnn_pack(
  struct interp_method_config const *config,
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  const struct yac_interp_method_config_dnn *config_dnn =
    (const struct yac_interp_method_config_dnn *)config;
  int type = (int)config_dnn->config.type;
  yac_mpi_call(
    MPI_Pack(&type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
  int search_distance_type = (int)config_dnn->config.search_distance_type;
  yac_mpi_call(
    MPI_Pack(
      &search_distance_type, 1, MPI_INT, buffer, buffer_size, position,
      comm), comm);
  double search_distance_value;
  switch (config_dnn->config.search_distance_type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(interp_method_config_dnn_pack): "
      "invalid search distance type");
    case YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED:
      search_distance_value = config_dnn->config.search_distance.fixed;
      break;
    case YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA:
      search_distance_value = config_dnn->config.search_distance.scale;
      break;
  }
  yac_mpi_call(
    MPI_Pack(
      &search_distance_value, 1, MPI_DOUBLE, buffer, buffer_size, position,
      comm), comm);
  double scale_value;
  switch (config_dnn->config.type) {
      YAC_UNREACHABLE_DEFAULT(
        "ERROR(interp_method_config_dnn_pack): invalid weight type");
    case YAC_INTERP_DNN_WEIGHT_AVG: {__attribute__((fallthrough));}
    case YAC_INTERP_DNN_WEIGHT_DIST:
      scale_value = 0.0;
      break;
    case YAC_INTERP_DNN_WEIGHT_GAUSS:
      scale_value = config_dnn->config.scale.gauss;
      break;
    case YAC_INTERP_DNN_WEIGHT_RBF:
      scale_value = config_dnn->config.scale.rbf;
      break;
  }
  yac_mpi_call(
    MPI_Pack(
      &scale_value, 1, MPI_DOUBLE, buffer, buffer_size, position,
      comm), comm);
}

// Returns a pointer to the internal config struct (const)
static void const *interp_method_config_dnn_get(
  struct interp_method_config const *config) {
  const struct yac_interp_method_config_dnn *config_dnn =
    (const struct yac_interp_method_config_dnn *)config;
  return &config_dnn->config;
}

// Gets interpolation method typed_config_hcsbb_get_type
static enum yac_interpolation_list interp_method_config_dnn_get_type() {
  return YAC_DISTANCE_NEAREST_NEIGHBOR;
}

static struct interp_method * interp_method_config_dnn_generate(
  struct interp_method_config const *config) {
  const struct yac_interp_method_config_dnn *config_dnn =
    (const struct yac_interp_method_config_dnn *)config;
  return yac_interp_method_dnn_new(config_dnn->config);
}

static struct interp_method_config_vtable interp_method_config_vtable_dnn = {
  .delete = interp_method_config_dnn_delete,
  .copy = interp_method_config_dnn_copy,
  .compare = interp_method_config_dnn_compare,
  .get_pack_size = interp_method_config_dnn_get_pack_size,
  .pack = interp_method_config_dnn_pack,
  .get = interp_method_config_dnn_get,
  .get_type = interp_method_config_dnn_get_type,
  .generate = interp_method_config_dnn_generate
};

struct interp_method_config * yac_interp_method_config_dnn_new(
  struct yac_interp_method_dnn_config const *config) {
    struct yac_interp_method_config_dnn * config_dnn =
      xmalloc(1 * sizeof(*config_dnn));
    config_dnn->vtable = &interp_method_config_vtable_dnn;
    config_dnn->config = *config;
    return (struct interp_method_config *)config_dnn;
}

// Unpacks a dnn config from a buffer
struct interp_method_config *interp_method_config_dnn_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  struct yac_interp_method_config_dnn *config_dnn =
    xmalloc(sizeof(*config_dnn));
  config_dnn->vtable = &interp_method_config_vtable_dnn;
  int type;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &type, 1, MPI_INT, comm), comm);
  config_dnn->config.type = (enum yac_interp_dnn_weight_type)type;
  int search_distance_type;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &search_distance_type, 1, MPI_INT,
      comm), comm);
  config_dnn->config.search_distance_type =
    (enum yac_interp_dnn_search_distance_type)search_distance_type;
  double search_distance_value;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &search_distance_value, 1, MPI_DOUBLE,
      comm), comm);
  switch (config_dnn->config.search_distance_type) {
      YAC_UNREACHABLE_DEFAULT(
        "ERROR(interp_method_config_dnn_pack): invalid search distance type");
    case YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED:
      config_dnn->config.search_distance.fixed = search_distance_value;
      break;
    case YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA:
      config_dnn->config.search_distance.scale = search_distance_value;
      break;
  }
  double scale_value;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &scale_value, 1, MPI_DOUBLE,
      comm), comm);
  switch (config_dnn->config.type) {
      YAC_UNREACHABLE_DEFAULT(
        "ERROR(interp_method_config_dnn_pack): invalid weight type");
    case YAC_INTERP_DNN_WEIGHT_AVG: {__attribute__((fallthrough));}
    case YAC_INTERP_DNN_WEIGHT_DIST:
      config_dnn->config.scale.rbf = YAC_INTERP_DNN_DUMMY_SCALE;
      break;
    case YAC_INTERP_DNN_WEIGHT_GAUSS:
      config_dnn->config.scale.gauss = scale_value;
      break;
    case YAC_INTERP_DNN_WEIGHT_RBF:
      config_dnn->config.scale.rbf = scale_value;
      break;
  }
  return (struct interp_method_config *)config_dnn;
}
