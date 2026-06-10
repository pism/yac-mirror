// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <limits.h>

#include "interpolation/methods/interp_method_internal.h"
#include "interpolation/methods/interp_method_config_internal.h"
#include "interpolation/methods/interp_method_fixed.h"
#include "parameter/param_dble.h"
#include "parameter/param_struct.h"
#include "yac_mpi_common.h"

static size_t do_search_fixed(struct interp_method * method,
                              struct yac_interp_grid * interp_grid,
                              size_t * tgt_points, size_t count,
                              struct yac_interp_weights * weights,
                              int * interpolation_complete);
static void delete_fixed(struct interp_method * method);

static struct interp_method_vtable
  interp_method_fixed_vtable = {
    .do_search = do_search_fixed,
    .delete = delete_fixed};

struct interp_method_fixed {

  struct interp_method_vtable * vtable;
  double value;
};

static size_t do_search_fixed (struct interp_method * method,
                               struct yac_interp_grid * interp_grid,
                               size_t * tgt_points, size_t count,
                               struct yac_interp_weights * weights,
                               int * interpolation_complete) {

  if (*interpolation_complete) return 0;

  struct remote_points tgts = {
    .data =
      yac_interp_grid_get_tgt_remote_points(interp_grid, tgt_points, count),
    .count = count};

  yac_interp_weights_add_fixed(
    weights, &tgts, ((struct interp_method_fixed *)method)->value);

  free(tgts.data);

  return count;
}

struct interp_method * yac_interp_method_fixed_new(double value) {

  struct interp_method_fixed * method = xmalloc(1 * sizeof(*method));

  method->vtable = &interp_method_fixed_vtable;
  method->value = value;

  return (struct interp_method*)method;
}

static void delete_fixed(struct interp_method * method) {
  free(method);
}

// --- Modular config struct and vtable for CHECK method ---

/**
 * @brief Concrete implementation of \ref yac_interp_method_config
 *        for the fixed value method.
 *
 * The first entry must be a pointer to the vtable
 * (\ref yac_interp_method_config_vtable `struct yac_interp_method_config_vtable const *vtable;`).
 * This struct provides the method-specific configuration for the fixed
 * value interpolation method.
 */
struct yac_interp_method_config_fixed {

  //!> vtable pointer, must be first entry
  struct yac_interp_method_config_vtable const *vtable;
  struct yac_param * root_param_cache;
  //!> method-specific configuration
  struct yac_interp_method_fixed_config config;
};

static void config_fixed_delete(
  struct yac_interp_method_config *config) {
  free(config);
}

static struct yac_interp_method_config * config_fixed_copy(
  const struct yac_interp_method_config *config) {
  DEF_INTERP_METHOD_CONFIG_TYPE(fixed)
  struct yac_interp_method_config_fixed *copy =
    xmalloc(sizeof(*copy));
  copy->vtable = config_fixed->vtable;
  copy->root_param_cache = NULL;
  copy->config = config_fixed->config;
  return (struct yac_interp_method_config *)copy;
}

static int config_fixed_compare(
  void const *a_, void const *b_) {
  DEF_INTERP_METHOD_CONFIG_COMPARE_TYPE(fixed)
    // Use memcmp for correct handling of NaNs in fixed values
  CHECK_DOUBLE_NAN(config.value);
  return 0;
}

// Returns the MPI pack size for a fixed config
static size_t config_fixed_get_pack_size(
  struct yac_interp_method_config const *config, MPI_Comm comm) {
  UNUSED(config);
  int dbl_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dbl_pack_size), comm);
  return (size_t)dbl_pack_size;
}

// Packs a fixed config into a buffer
static void config_fixed_pack(
  struct yac_interp_method_config const *config,
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  DEF_INTERP_METHOD_CONFIG_TYPE(fixed)
  yac_mpi_call(
    MPI_Pack(
      &config_fixed->config.value, 1, MPI_DOUBLE, buffer, buffer_size, position,
      comm), comm);
}

// Gets interpolation method typed_config_hcsbb_get_type
static enum yac_interpolation_list config_fixed_get_type() {
  return YAC_FIXED_VALUE;
}

static struct interp_method * config_fixed_generate(
  struct yac_interp_method_config const *config)
{
  const struct yac_interp_method_config_fixed *config_fixed =
    (const struct yac_interp_method_config_fixed *)config;
  return yac_interp_method_fixed_new(config_fixed->config.value);
}

static struct yac_param *config_fixed_get_param(
  struct yac_interp_method_config const *config) {
  struct yac_interp_method_config_fixed *config_fixed =
    (struct yac_interp_method_config_fixed *)config;

  enum {
    VALUE_HAS_DEFAULT = 1,
    VALUE_IS_DEFINED = 1,
    VALUE_ALLOW_NAN = 1,
    VALUE_ALLOW_INF = 1,
  };

  double const value_min = -DBL_MAX;
  double const value_max = DBL_MAX;

  struct yac_param *value_param =
    yac_param_dble_new(
      "user_value",
      &config_fixed->config.value,
      YAC_INTERP_FIXED_VALUE_DEFAULT,
      value_min, value_max, VALUE_ALLOW_NAN, VALUE_ALLOW_INF,
      VALUE_HAS_DEFAULT,
      VALUE_IS_DEFINED);

  struct yac_param *root_param_array[] = {
    value_param
  };
  enum {
    ROOT_PARAM_ARRAY_SIZE =
      sizeof(root_param_array) / sizeof(root_param_array[0])
  };

  return yac_param_struct_new(
    "fixed", root_param_array, ROOT_PARAM_ARRAY_SIZE);
}

static struct yac_interp_method_config_vtable yac_interp_method_config_vtable_fixed = {
  .delete = config_fixed_delete,
  .copy = config_fixed_copy,
  .compare = config_fixed_compare,
  .get_pack_size = config_fixed_get_pack_size,
  .pack = config_fixed_pack,
  .get_type = config_fixed_get_type,
  .generate = config_fixed_generate,
  .get_param = config_fixed_get_param
};

struct yac_interp_method_config *yac_interp_method_config_default_fixed_new(void) {
  struct yac_interp_method_config_fixed *config_fixed =
    xmalloc(sizeof(*config_fixed));
  config_fixed->vtable = &yac_interp_method_config_vtable_fixed;
  config_fixed->root_param_cache = NULL;
  config_fixed->config = (struct yac_interp_method_fixed_config){
    .value = YAC_INTERP_FIXED_VALUE_DEFAULT,
  };
  return (struct yac_interp_method_config *)config_fixed;
}

// Unpacks a fixed config from a buffer
struct yac_interp_method_config *yac_interp_method_config_fixed_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  struct yac_interp_method_config_fixed *config_fixed =
    xmalloc(sizeof(*config_fixed));
  config_fixed->vtable = &yac_interp_method_config_vtable_fixed;
  config_fixed->root_param_cache = NULL;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &config_fixed->config.value, 1, MPI_DOUBLE,
      comm), comm);
  return (struct yac_interp_method_config *)config_fixed;
}
