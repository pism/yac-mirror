// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_H
#define INTERP_METHOD_CONFIG_H

#include "interp_method.h"

// YAC PUBLIC HEADER START

/**
 * \file interp_method_config.h
 * @brief Defines the interface for interpolation method configuration
 *        "base class" in YAC.
 *
 * This header provides the public API for managing interpolation method
 * configurations, including copying, comparison, packing/unpacking for
 * MPI communication, and generating interpolation method instances from
 * configurations.
 *
 * The actual structure of yac_interp_method_config is opaque to users and is
 * managed internally by the YAC library. Users interact with it through
 * the provided interface functions.
 *
 * The purpose of an interpolation method configuration class is to enable
 * the exchange and comparison of method configurations between processes
 * during initialization (for example, when a configuration file is read by
 * only a subset of processes). Interpolation stack configurations
 * (see \ref interp_stack_config.h) hold abstract representations of
 * interpolation method configurations, without requiring knowledge of the
 * specifics of each individual method. When an actual interpolation method
 * instance is needed, it can be generated from the abstract configuration
 * using the generic interface.
 *
 * Concrete constructors for interpolation method configurations can be found
 * in the method-specific header files (e.g.,
 * \ref yac_interp_method_config_default_avg_new in \ref interp_method_avg.h).
 */

/**
 * Opaque type for interpolation method configuration.
 * This struct is implemented privately and only accessible via the
 * provided interface functions.
 */
struct yac_interp_method_config;
struct yac_param;

/**
 * Delete (deallocate) an yac_interp_method_config instance.
 * @param config Pointer to config to delete.
 */
void yac_interp_method_config_delete(struct yac_interp_method_config *config);

/**
 * Copy an yac_interp_method_config instance.
 * @param config Pointer to config to copy.
 * @return Newly allocated copy.
 */
struct yac_interp_method_config *yac_interp_method_config_copy(
	const struct yac_interp_method_config *config);

/**
 * Compare two yac_interp_method_config instances.
 * @param a First config.
 * @param b Second config.
 * @return -1, 0, or 1 as in memcmp.
 */
int yac_interp_method_config_compare(
	struct yac_interp_method_config const *a,
	struct yac_interp_method_config const *b);

/**
 * Get the size (in bytes) required to pack this config with MPI_Pack.
 * @param config Pointer to config.
 * @param comm MPI communicator (for MPI_Pack_size).
 * @return Size in bytes required for packing.
 */
size_t yac_interp_method_config_get_pack_size(
	struct yac_interp_method_config const *config, MPI_Comm comm);

/**
 * Pack config into MPI buffer.
 * @param config Pointer to config.
 * @param buffer Buffer to pack into.
 * @param buffer_size Size of buffer.
 * @param position Position in buffer (as in MPI_Pack).
 * @param comm MPI communicator.
 */
void yac_interp_method_config_pack(
	struct yac_interp_method_config const *config,
	void *buffer, int buffer_size, int *position, MPI_Comm comm);

/**
 * Unpack config from MPI buffer.
 * @param buffer Buffer to unpack from.
 * @param buffer_size Size of buffer.
 * @param position Position in buffer (as in MPI_Unpack).
 * @param comm MPI communicator.
 * @return Newly allocated config.
 */
struct yac_interp_method_config *yac_interp_method_config_unpack(
	void *buffer, int buffer_size, int *position, MPI_Comm comm);

/**
 * Get the type identifier for this config.
 * @param config Pointer to config.
 * @return Interpolation method type identifier.
 */
enum yac_interpolation_list yac_interp_method_config_get_type(
  struct yac_interp_method_config const *config);

/**
 * Get a handle to the parameter tree for this config.
 * @param config Pointer to config.
 * @return Pointer to root yac_param.
 */
struct yac_param *yac_interp_method_config_get_param(
	struct yac_interp_method_config const *config);

/**
 * Create an interpolation method configuration with default values by name.
 * @param method_name Interpolation method identifier string.
 * @return Newly allocated config.
 */
struct yac_interp_method_config *yac_interp_method_config_default_from_name_new(
  char const *method_name);

/**
 * Generate interp_method instance from config.
 * @param config Pointer to config.
 * @return Newly allocated interp_method instance.
 */
struct interp_method *yac_interp_method_config_generate(
	struct yac_interp_method_config const *config);

// YAC PUBLIC HEADER STOP

#endif // INTERP_METHOD_CONFIG_H
