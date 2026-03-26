// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include "interpolation/methods/interp_method_internal.h"
#include "interpolation/methods/interp_method_config_internal.h"
#include "interpolation/methods/interp_method_fixed.h"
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
 * @brief Concrete implementation of \ref interp_method_config
 *        for the fixed value method.
 *
 * The first entry must be a pointer to the vtable
 * (\ref interp_method_config_vtable `struct interp_method_config_vtable const *vtable;`).
 * This struct provides the method-specific configuration for the fixed
 * value interpolation method.
 */
struct yac_interp_method_config_fixed {

  //!> vtable pointer, must be first entry
  struct interp_method_config_vtable const *vtable;
  //!> method-specific configuration
  struct yac_interp_method_fixed_config config;
};

static void interp_method_config_fixed_delete(
  struct interp_method_config *config) {
  free(config);
}

static struct interp_method_config *
interp_method_config_fixed_copy(const struct interp_method_config *config) {
  const struct yac_interp_method_config_fixed *src =
    (const struct yac_interp_method_config_fixed *)config;
  struct yac_interp_method_config_fixed *dst =
    xmalloc(sizeof(*dst));
  dst->vtable = src->vtable;
  dst->config = src->config;
  return (struct interp_method_config *)dst;
}

static int interp_method_config_fixed_compare(
  void const *a_, void const *b_) {
  struct yac_interp_method_config_fixed const *a =
    (struct yac_interp_method_config_fixed const *)a_;
  struct yac_interp_method_config_fixed const *b =
    (struct yac_interp_method_config_fixed const *)b_;
    // Use memcmp for correct handling of NaNs in fixed values
  CHECK_DOUBLE_NAN(config.value);
  return 0;
}

// Returns the MPI pack size for a fixed config
static size_t interp_method_config_fixed_get_pack_size(
  struct interp_method_config const *config, MPI_Comm comm) {
  UNUSED(config);
  int dbl_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dbl_pack_size), comm);
  return (size_t)dbl_pack_size;
}

// Packs a fixed config into a buffer
static void interp_method_config_fixed_pack(
  struct interp_method_config const *config,
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  const struct yac_interp_method_config_fixed *config_fixed =
    (const struct yac_interp_method_config_fixed *)config;
  yac_mpi_call(
    MPI_Pack(
      &config_fixed->config.value, 1, MPI_DOUBLE, buffer, buffer_size, position,
      comm), comm);
}

// Returns a pointer to the internal config struct (const)
static void const *interp_method_config_fixed_get(
  struct interp_method_config const *config) {
  const struct yac_interp_method_config_fixed *config_fixed =
    (const struct yac_interp_method_config_fixed *)config;
  return &config_fixed->config;
}

// Gets interpolation method typed_config_hcsbb_get_type
static enum yac_interpolation_list interp_method_config_fixed_get_type() {
  return YAC_FIXED_VALUE;
}

static struct interp_method * interp_method_config_fixed_generate(
  struct interp_method_config const *config)
{
  const struct yac_interp_method_config_fixed *config_fixed =
    (const struct yac_interp_method_config_fixed *)config;
  return yac_interp_method_fixed_new(config_fixed->config.value);
}

static struct interp_method_config_vtable interp_method_config_vtable_fixed = {
  .delete = interp_method_config_fixed_delete,
  .copy = interp_method_config_fixed_copy,
  .compare = interp_method_config_fixed_compare,
  .get_pack_size = interp_method_config_fixed_get_pack_size,
  .pack = interp_method_config_fixed_pack,
  .get = interp_method_config_fixed_get,
  .get_type = interp_method_config_fixed_get_type,
  .generate = interp_method_config_fixed_generate
};

struct interp_method_config * yac_interp_method_config_fixed_new(
  struct yac_interp_method_fixed_config const *config) {
  struct yac_interp_method_config_fixed * config_fixed =
    xmalloc(1 * sizeof(*config_fixed));
  config_fixed->vtable = &interp_method_config_vtable_fixed;
  config_fixed->config = *config;
  return (struct interp_method_config *)config_fixed;
}

// Unpacks a fixed config from a buffer
struct interp_method_config *interp_method_config_fixed_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  struct yac_interp_method_config_fixed *config_fixed =
    xmalloc(sizeof(*config_fixed));
  config_fixed->vtable = &interp_method_config_vtable_fixed;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &config_fixed->config.value, 1, MPI_DOUBLE,
      comm), comm);
  return (struct interp_method_config *)config_fixed;
}