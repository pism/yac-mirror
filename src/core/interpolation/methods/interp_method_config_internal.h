// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_INTERNAL_H
#define INTERP_METHOD_CONFIG_INTERNAL_H

#include <mpi.h>

struct interp_method_config;
struct interp_method;

/**
 * Virtual table for interpolation method config operations.
 * Each interpolation method must provide an implementation for all entries.
 */
struct interp_method_config_vtable {
  /**
   * Delete (deallocate) a config instance.
   * @param config Pointer to config to delete.
   */
  void (*delete)(struct interp_method_config *config);

  /**
   * Copy a config instance.
   * @param config Pointer to config to copy.
   * @return Newly allocated copy.
   */
  struct interp_method_config *(*copy)
    (struct interp_method_config const *config);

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
    struct interp_method_config const *config, MPI_Comm comm);

  /**
   * Pack config into MPI buffer.
   * @param config Pointer to config to pack.
   * @param buffer Buffer to pack into.
   * @param buffer_size Size of buffer.
   * @param position Position in buffer (as in MPI_Pack).
   * @param comm MPI communicator.
   */
  void (*pack)(
    struct interp_method_config const *config,
    void *buffer, int buffer_size, int *position, MPI_Comm comm);

  /**
   * Unpack config from MPI buffer.
   * @param buffer Buffer to unpack from.
   * @param buffer_size Size of buffer.
   * @param position Position in buffer (as in MPI_Unpack).
   * @param comm MPI communicator.
   * @return Newly allocated config.
   */
  struct interp_method_config *(*unpack)(
    void *buffer, int buffer_size, int *position, MPI_Comm comm);

  /**
   * Extract method-specific config data.
   * @param config Pointer to config.
   * @param out_struct Output struct for extracted data.
   */
  void (*get)(struct interp_method_config const *config, void *out_struct);

  /**
   * Generate interp_method instance from config.
   * @param config Pointer to config.
   * @return Newly allocated interp_method instance.
   */
  struct interp_method *(*generate)(struct interp_method_config const *config);
};

#endif // INTERP_METHOD_CONFIG_INTERNAL_H
