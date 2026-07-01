// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_INTERNAL_H
#define INTERP_METHOD_CONFIG_INTERNAL_H

#include <mpi.h>
#include "interpolation/interp_stack_config.h"

struct yac_interp_method_config;
struct interp_method;
struct yac_param;

/**
 * Virtual table for interpolation method config operations.
 * Each interpolation method must provide an implementation for all entries.
 */
struct yac_interp_method_config_vtable {
  /**
   * Delete (deallocate) a config instance.
   * @param config Pointer to config to delete.
   */
  void (*delete)(struct yac_interp_method_config *config);

  /**
   * Copy a config instance.
   * @param config Pointer to config to copy.
   * @return Newly allocated copy.
   */
  struct yac_interp_method_config *(*copy)
    (struct yac_interp_method_config const *config);

  /**
   * Compare two config instances.
   * @param a First config.
   * @param b Second config.
   * @return -1, 0, or 1 as in memcmp.
   */
  int (*compare)(void const *a, void const *b);

  /**
   * Get the size (in bytes) required to pack this config with MPI_Pack.
   * @param config Pointer to config.
   * @param comm MPI communicator (for MPI_Pack_size).
   * @return Size in bytes required for packing.
   */
  size_t (*get_pack_size)(
    struct yac_interp_method_config const *config, MPI_Comm comm);

  /**
   * Pack config into MPI buffer.
   * @param config Pointer to config to pack.
   * @param buffer Buffer to pack into.
   * @param buffer_size Size of buffer.
   * @param position Position in buffer (as in MPI_Pack).
   * @param comm MPI communicator.
   */
  void (*pack)(
    struct yac_interp_method_config const *config,
    void *buffer, int buffer_size, int *position, MPI_Comm comm);

  /**
   * Get the type identifier for this config.
   * @param config Pointer to config.
   * @return Interpolation method type identifier.
   */
  enum yac_interpolation_list (*get_type)(void);

  /**
   * Get a handle to the parameter tree for this config.
   * @param config Pointer to config.
   * @return Pointer to root yac_param.
   */
  struct yac_param *(*get_param)
    (struct yac_interp_method_config const *config);

  /**
   * Generate interp_method instance from config.
   * @param config Pointer to config.
   * @return Newly allocated interp_method instance.
   */
  struct interp_method *(*generate)(struct yac_interp_method_config const *config);
};

/**
 * Base type for all interpolation method configuration objects.
 *
 * Every concrete interpolation method config embeds this struct as its first
 * member so that a pointer to the concrete type can be safely cast to/from
 * `struct yac_interp_method_config *`.
 *
 * @note Do not allocate or use this struct directly; use the concrete
 *       per-method constructors instead.
 */
struct yac_interp_method_config {
  /** Virtual dispatch table providing type-specific operations. */
  struct yac_interp_method_config_vtable const * vtable;
  /**
   * Cached pointer to the root parameter node returned by
   * `vtable->get_param`.  NULL until the parameter tree has been
   * requested for the first time.
   */
  struct yac_param * root_param_cache;
};

// Comparison helper macros
#define CHECK_BASIC(FIELD) \
  if ((a->FIELD) != (b->FIELD)) \
    return ((a->FIELD) > (b->FIELD)) - ((a->FIELD) < (b->FIELD))

#define CHECK_INT CHECK_BASIC
#define CHECK_SIZE_T CHECK_BASIC
#define CHECK_DOUBLE CHECK_BASIC
#define CHECK_ENUM CHECK_BASIC

#define CHECK_ANGLE(FIELD) \
  if (fabs((a->FIELD) - (b->FIELD)) > yac_angle_tol) \
    return ((a->FIELD) > (b->FIELD)) - ((a->FIELD) < (b->FIELD))

#define RETURN_ON_DIFFERENT(expr) \
  do { int ret; if ((ret = (expr))) return ret; } while(0)

// Use memcmp for correct handling of NaNs in fixed values
#define CHECK_DOUBLE_NAN(FIELD) \
  RETURN_ON_DIFFERENT(memcmp(&(a->FIELD), &(b->FIELD), sizeof(a->FIELD)))

#define CHECK_STRUCT(PTR_FIELD, CMP_ROUTINE) \
  RETURN_ON_DIFFERENT(CMP_ROUTINE(a->PTR_FIELD, b->PTR_FIELD))

#define CHECK_NULL_POINTER(FIELD) \
  RETURN_ON_DIFFERENT((a->FIELD == NULL) - (b->FIELD == NULL))

#define CHECK_STRING(FIELD) \
  do { \
    CHECK_NULL_POINTER(FIELD); \
    if (a->FIELD != NULL) RETURN_ON_DIFFERENT(strcmp(a->FIELD, b->FIELD)); \
  } while(0)

#define DEF_INTERP_METHOD_CONFIG_TYPE(TYPE) \
  const struct yac_interp_method_config_ ## TYPE *config_ ## TYPE = \
    (const struct yac_interp_method_config_ ## TYPE *)config;

#define DEF_INTERP_METHOD_CONFIG_COMPARE_TYPE(TYPE) \
  const struct yac_interp_method_config_ ## TYPE *a = \
    (const struct yac_interp_method_config_ ## TYPE *)a_; \
  const struct yac_interp_method_config_ ## TYPE *b = \
    (const struct yac_interp_method_config_ ## TYPE *)b_;

#endif // INTERP_METHOD_CONFIG_INTERNAL_H
