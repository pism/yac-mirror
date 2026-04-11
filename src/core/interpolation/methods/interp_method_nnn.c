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
#include "interpolation/methods/interp_method_nnn.h"
#include "interpolation/methods/interp_method_utils.h"
#include "parameter/param_enum.h"
#include "parameter/param_int.h"
#include "parameter/param_dble.h"
#include "parameter/param_distance.h"
#include "parameter/param_struct.h"
#include "yac_mpi_internal.h"
#include "yac_mpi_common.h"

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

  CHECK_SRC_FIELD_COUNT_SINGLE(interp_grid, do_search_nnn)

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

  CHECK_SRC_FIELD_COUNT_SINGLE(interp_grid, do_search_1nn)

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

  CHECK_SRC_FIELD_COUNT_SINGLE(interp_grid, do_search_zero)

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

struct interp_method * yac_interp_method_nnn_new(
  struct yac_interp_method_nnn_config config) {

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

// --- Modular config struct and vtable for CHECK method ---

/**
 * @brief Concrete implementation of \ref yac_interp_method_config for the NNN
 *        method.
 *
 * The first entry must be a pointer to the vtable
 * (\ref yac_interp_method_config_vtable `struct yac_interp_method_config_vtable const *vtable;`).
 * This struct provides the method-specific configuration for the NNN
 * interpolation method.
 */
struct yac_interp_method_config_nnn {
  //!> vtable pointer, must be first entry
  struct yac_interp_method_config_vtable const *vtable;
  //!> method-specific configuration
  struct yac_interp_method_nnn_config config;
  //!> radial basis function kernel (dummy as there is currently only one
  //!> RBF kernel, but this allows to easily add more in the future)
  int rbf_kernel;
};

static void config_nnn_delete(
  struct yac_interp_method_config *config) {
  free(config);
}

static struct yac_interp_method_config * config_nnn_copy(
  const struct yac_interp_method_config *config) {
  DEF_INTERP_METHOD_CONFIG_TYPE(nnn)
  struct yac_interp_method_config_nnn *copy =
    xmalloc(sizeof(*copy));
  copy->vtable = config_nnn->vtable;
  copy->config = config_nnn->config;
  copy->rbf_kernel = config_nnn->rbf_kernel;
  return (struct yac_interp_method_config *)copy;
}

static int config_nnn_compare(
  void const *a_, void const *b_) {
  DEF_INTERP_METHOD_CONFIG_COMPARE_TYPE(nnn)
  // Compare number of neighbors
  CHECK_INT(config.n);
  // Compare max_search_distance with tolerance
  CHECK_ANGLE(config.max_search_distance);
  // Compare weighting type
  CHECK_ENUM(config.type);
  // Compare type-specific scale parameter
  switch (a->config.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_method_config_nnn_compare): "
      "invalid n-nearest-neighbour weight type");
    case YAC_INTERP_NNN_GAUSS:
      CHECK_DOUBLE(config.data.gauss_scale);
      break;
    case YAC_INTERP_NNN_RBF:
      CHECK_DOUBLE(config.data.rbf_scale);
      CHECK_INT(rbf_kernel);
      break;
    case YAC_INTERP_NNN_AVG:
    case YAC_INTERP_NNN_DIST:
    case YAC_INTERP_NNN_ZERO:
      // For other types, no further parameter to compare
      break;
  }
  return 0;
}

// Returns the MPI pack size for a nnn config
static size_t config_nnn_get_pack_size(
  struct yac_interp_method_config const *config, MPI_Comm comm) {
  DEF_INTERP_METHOD_CONFIG_TYPE(nnn)
  int int_pack_size, dbl_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);
  yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dbl_pack_size), comm);
  // n (int), max_search_distance (double), type (int), scale (double)
  return
    2 * (size_t)int_pack_size + 2 * (size_t)dbl_pack_size +
    ((config_nnn->config.type == YAC_INTERP_NNN_RBF)?
       (size_t)int_pack_size:0);
}

// Packs a nnn config into a buffer
static void config_nnn_pack(
  struct yac_interp_method_config const *config,
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  DEF_INTERP_METHOD_CONFIG_TYPE(nnn)
  int n = (int)config_nnn->config.n;
  YAC_ASSERT(
    config_nnn->config.n <= INT_MAX,
    "ERROR(yac_interp_method_config_nnn_pack): "
    "n_nearest_neighbor.config.n bigger than INT_MAX")
  yac_mpi_call(
    MPI_Pack(&n, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
  yac_mpi_call(
    MPI_Pack(
      &config_nnn->config.max_search_distance, 1, MPI_DOUBLE, buffer, buffer_size,
      position, comm), comm);
  int type = (int)config_nnn->config.type;
  yac_mpi_call(
    MPI_Pack(&type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
  double scale_value;
  switch (config_nnn->config.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_method_config_nnn_pack): "
      "invalid n-nearest-neighbour weight type");
    // use gauss as fallback
    case YAC_INTERP_NNN_AVG: {__attribute__((fallthrough));}
    case YAC_INTERP_NNN_DIST: {__attribute__((fallthrough));}
    case YAC_INTERP_NNN_ZERO: {__attribute__((fallthrough));}
    case YAC_INTERP_NNN_GAUSS:
      scale_value = config_nnn->config.data.gauss_scale;
      break;
    case YAC_INTERP_NNN_RBF:
      scale_value = config_nnn->config.data.rbf_scale;
      break;
  }
  yac_mpi_call(
    MPI_Pack(
      &scale_value, 1, MPI_DOUBLE, buffer, buffer_size, position, comm), comm);

  if (config_nnn->config.type == YAC_INTERP_NNN_RBF) {
    yac_mpi_call(
      MPI_Pack(
        &config_nnn->rbf_kernel, 1, MPI_INT,
        buffer, buffer_size, position, comm), comm);
  }
}

// Gets interpolation method
static enum yac_interpolation_list config_nnn_get_type() {
  return YAC_N_NEAREST_NEIGHBOR;
}

static enum yac_interpolation_list config_rbf_get_type() {
  return YAC_RADIAL_BASIS_FUNCTION;
}

static struct interp_method * config_nnn_generate(
  struct yac_interp_method_config const *config) {
  const struct yac_interp_method_config_nnn *config_nnn =
    (const struct yac_interp_method_config_nnn *)config;
  return yac_interp_method_nnn_new(config_nnn->config);
}

static struct yac_param *config_nnn_get_param(
  struct yac_interp_method_config const *config) {
  struct yac_interp_method_config_nnn *config_nnn =
    (struct yac_interp_method_config_nnn *)config;

  enum {
    WEIGHTED_HAS_DEFAULT = 1,
    WEIGHTED_IS_DEFINED = 1,
    N_HAS_DEFAULT = 1,
    N_IS_DEFINED = 1,
    MAX_SEARCH_DISTANCE_HAS_DEFAULT = 1,
    MAX_SEARCH_DISTANCE_IS_DEFINED = 1,
    GAUSS_SCALE_HAS_DEFAULT = 1,
    GAUSS_SCALE_IS_DEFINED = 1
  };

  static struct yac_name_type_pair weighted_enum_table[] = {
    {"distance_weighted", YAC_INTERP_NNN_DIST},
    {"gauss_weighted", YAC_INTERP_NNN_GAUSS},
    {"arithmetic_average", YAC_INTERP_NNN_AVG},
    {"zero", YAC_INTERP_NNN_ZERO}
  };
  enum {
    WEIGHTED_ENUM_TABLE_SIZE =
      sizeof(weighted_enum_table)/sizeof(weighted_enum_table[0])
  };
  struct yac_param *weighted_param =
    yac_param_enum_new(
      "weighted",
      (int *)&config_nnn->config.type,
      YAC_INTERP_NNN_WEIGHTED_DEFAULT,
      weighted_enum_table,
      WEIGHTED_ENUM_TABLE_SIZE,
      WEIGHTED_HAS_DEFAULT, WEIGHTED_IS_DEFINED);

  int const n_min = 1;
  int const n_max = INT_MAX;

  struct yac_param *n_param =
    yac_param_int_new(
      "n",
      (int *)&config_nnn->config.n,
      YAC_INTERP_NNN_N_DEFAULT, n_min, n_max, N_HAS_DEFAULT, N_IS_DEFINED);

  double max_search_distance_min = 0.0;
  double max_search_distance_max = M_PI-0.000001;

  struct yac_param *max_search_distance_param =
    yac_param_distance_new(
      "max_search_distance",
      &config_nnn->config.max_search_distance,
      YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT,
      max_search_distance_min, max_search_distance_max,
      MAX_SEARCH_DISTANCE_HAS_DEFAULT, MAX_SEARCH_DISTANCE_IS_DEFINED);

  double const gauss_scale_min = -DBL_MAX;
  double const gauss_scale_max = DBL_MAX;
  enum {
    GAUSS_SCALE_ALLOW_NAN = 0,
    GAUSS_SCALE_ALLOW_INF = 0
  };

  struct yac_param *gauss_scale_param =
    yac_param_dble_new(
      "gauss_scale",
      &config_nnn->config.data.gauss_scale,
      YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT,
      gauss_scale_min, gauss_scale_max,
      GAUSS_SCALE_ALLOW_NAN, GAUSS_SCALE_ALLOW_INF, GAUSS_SCALE_HAS_DEFAULT,
      GAUSS_SCALE_IS_DEFINED);

  struct yac_param *root_param_array[] = {
    weighted_param,
    n_param,
    max_search_distance_param,
    gauss_scale_param
  };
  enum {
    ROOT_PARAM_ARRAY_SIZE =
      sizeof(root_param_array) / sizeof(root_param_array[0])
  };

  return yac_param_struct_new(
    "nnn", root_param_array, ROOT_PARAM_ARRAY_SIZE);
}

static struct yac_interp_method_config_vtable yac_interp_method_config_vtable_nnn = {
  .delete = config_nnn_delete,
  .copy = config_nnn_copy,
  .compare = config_nnn_compare,
  .get_pack_size = config_nnn_get_pack_size,
  .pack = config_nnn_pack,
  .get_type = config_nnn_get_type,
  .generate = config_nnn_generate,
  .get_param = config_nnn_get_param
};

static struct yac_param *config_rbf_get_param(
  struct yac_interp_method_config const *config) {
  struct yac_interp_method_config_nnn *config_nnn =
    (struct yac_interp_method_config_nnn *)config;

  enum {
    N_HAS_DEFAULT = 1,
    N_IS_DEFINED = 1,
    MAX_SEARCH_DISTANCE_HAS_DEFAULT = 1,
    MAX_SEARCH_DISTANCE_IS_DEFINED = 1,
    RBF_SCALE_HAS_DEFAULT = 1,
    RBF_SCALE_IS_DEFINED = 1,
    RBF_KERNEL_HAS_DEFAULT = 1,
    RBF_KERNEL_IS_DEFINED = 1
  };

  static struct yac_name_type_pair rbf_kernel_enum_table[] = {
    {"gauss_kernel", 0},
  };
  enum {
    RBF_KERNEL_ENUM_TABLE_SIZE =
      sizeof(rbf_kernel_enum_table) / sizeof(rbf_kernel_enum_table[0])
  };

  int const n_min = 1;
  int const n_max = INT_MAX;

  struct yac_param *n_param =
    yac_param_int_new(
      "n",
      (int *)&config_nnn->config.n,
      YAC_INTERP_RBF_N_DEFAULT,
      n_min, n_max, N_HAS_DEFAULT, N_IS_DEFINED);

  double const max_search_distance_min = 0.0;
  double const max_search_distance_max = M_PI - 0.000001;

  struct yac_param *max_search_distance_param =
    yac_param_distance_new(
      "max_search_distance",
      &config_nnn->config.max_search_distance,
      YAC_INTERP_RBF_MAX_SEARCH_DISTANCE_DEFAULT,
      max_search_distance_min, max_search_distance_max,
      MAX_SEARCH_DISTANCE_HAS_DEFAULT, MAX_SEARCH_DISTANCE_IS_DEFINED);

  double const rbf_scale_min = -DBL_MAX;
  double const rbf_scale_max = DBL_MAX;
  enum {
    RBF_SCALE_ALLOW_NAN = 0,
    RBF_SCALE_ALLOW_INF = 0,
  };

  struct yac_param *rbf_scale_param =
    yac_param_dble_new(
      "rbf_scale",
      &config_nnn->config.data.rbf_scale,
      YAC_INTERP_RBF_SCALE_DEFAULT,
      rbf_scale_min, rbf_scale_max,
      RBF_SCALE_ALLOW_NAN, RBF_SCALE_ALLOW_INF, RBF_SCALE_HAS_DEFAULT,
      RBF_SCALE_IS_DEFINED);

  struct yac_param *rbf_kernel_param =
    yac_param_enum_new(
      "rbf_kernel",
      &config_nnn->rbf_kernel,
      YAC_INTERP_RBF_KERNEL_DEFAULT,
      rbf_kernel_enum_table,
      RBF_KERNEL_ENUM_TABLE_SIZE,
      RBF_KERNEL_HAS_DEFAULT,
      RBF_KERNEL_IS_DEFINED);

  struct yac_param *root_param_array[] = {
    n_param,
    max_search_distance_param,
    rbf_scale_param,
    rbf_kernel_param,
  };
  enum {
    ROOT_PARAM_ARRAY_SIZE =
      sizeof(root_param_array) / sizeof(root_param_array[0])
  };

  return yac_param_struct_new(
    "rbf", root_param_array, ROOT_PARAM_ARRAY_SIZE);
}

static struct yac_interp_method_config_vtable yac_interp_method_config_vtable_rbf = {
  .delete = config_nnn_delete,
  .copy = config_nnn_copy,
  .compare = config_nnn_compare,
  .get_pack_size = config_nnn_get_pack_size,
  .pack = config_nnn_pack,
  .get_type = config_rbf_get_type,
  .generate = config_nnn_generate,
  .get_param = config_rbf_get_param
};

struct yac_interp_method_config *yac_interp_method_config_default_nnn_new(void) {
  struct yac_interp_method_config_nnn *config_nnn = xmalloc(sizeof(*config_nnn));
  config_nnn->vtable = &yac_interp_method_config_vtable_nnn;
  config_nnn->rbf_kernel = YAC_INTERP_RBF_KERNEL_DEFAULT;
  config_nnn->config = (struct yac_interp_method_nnn_config){
    .type = YAC_INTERP_NNN_WEIGHTED_DEFAULT,
    .n = YAC_INTERP_NNN_N_DEFAULT,
    .max_search_distance = YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT,
    .data = {.gauss_scale = YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT},
  };
  return (struct yac_interp_method_config *)config_nnn;
}

struct yac_interp_method_config *yac_interp_method_config_default_rbf_new(void) {
  struct yac_interp_method_config_nnn *config_nnn = xmalloc(sizeof(*config_nnn));
  config_nnn->vtable = &yac_interp_method_config_vtable_rbf;
  config_nnn->rbf_kernel = YAC_INTERP_RBF_KERNEL_DEFAULT;
  config_nnn->config = (struct yac_interp_method_nnn_config){
    .type = YAC_INTERP_NNN_RBF,
    .n = YAC_INTERP_RBF_N_DEFAULT,
    .max_search_distance = YAC_INTERP_RBF_MAX_SEARCH_DISTANCE_DEFAULT,
    .data = {.rbf_scale = YAC_INTERP_RBF_SCALE_DEFAULT},
  };
  return (struct yac_interp_method_config *)config_nnn;
}

// Unpacks a nnn config from a buffer
struct yac_interp_method_config *yac_interp_method_config_nnn_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  struct yac_interp_method_config_nnn *config_nnn =
    xmalloc(sizeof(*config_nnn));
  int n;
  yac_mpi_call(
    MPI_Unpack(buffer, buffer_size, position, &n, 1, MPI_INT, comm), comm);
  YAC_ASSERT(n >= 0, "ERROR(yac_interp_method_config_nnn_unpack): invalid n")
  config_nnn->config.n = (size_t)n;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &config_nnn->config.max_search_distance, 1, MPI_DOUBLE, comm), comm);
  int type;
  yac_mpi_call(
    MPI_Unpack(buffer, buffer_size, position, &type, 1, MPI_INT, comm), comm);
  config_nnn->config.type = (enum yac_interp_nnn_weight_type)type;
  double scale_value;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &scale_value, 1, MPI_DOUBLE, comm), comm);
  switch (config_nnn->config.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_method_config_nnn_unpack): "
      "invalid n-nearest-neighbour weight type");
    // fall back to gauss in order to avoid uninitialised value
    case YAC_INTERP_NNN_AVG: {__attribute__((fallthrough));}
    case YAC_INTERP_NNN_DIST: {__attribute__((fallthrough));}
    case YAC_INTERP_NNN_ZERO: {__attribute__((fallthrough));}
    case YAC_INTERP_NNN_GAUSS:
      config_nnn->config.data.gauss_scale = scale_value;
      break;
    case YAC_INTERP_NNN_RBF:
      config_nnn->config.data.rbf_scale = scale_value;
      break;
  }
  if (config_nnn->config.type == YAC_INTERP_NNN_RBF) {
    yac_mpi_call(
      MPI_Unpack(
        buffer, buffer_size, position, &config_nnn->rbf_kernel,
        1, MPI_INT, comm), comm);
  } else {
    config_nnn->rbf_kernel = YAC_INTERP_RBF_KERNEL_DEFAULT;
  }
  if (config_nnn->config.type == YAC_INTERP_NNN_RBF) {
    config_nnn->vtable = &yac_interp_method_config_vtable_rbf;
  } else {
    config_nnn->vtable = &yac_interp_method_config_vtable_nnn;
  }
  return (struct yac_interp_method_config *)config_nnn;
}
