// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_INTERNAL_H
#define YAC_COUPLE_CONFIG_INTERNAL_H

#include <stddef.h>

#include "yac_mpi_common.h"

enum yac_couple_config_flag_value {
  YAC_COUPLE_CONFIG_FLAG_FALSE = 0,
  YAC_COUPLE_CONFIG_FLAG_TRUE = 1,
  YAC_COUPLE_CONFIG_FLAG_UNSET,
};

/**
 * Describes the coupling configuration.
 *
 * Contains general information such as start and end datetime and acts as a
 * container for more complex configuration entities such as components, grids,
 * and couples.
 */
struct yac_couple_config {
  struct _datetime * start_datetime;
  struct _datetime * end_datetime;

  struct yac_couple_config_config_output * config_outputs;
  size_t num_config_outputs;

  struct yac_couple_config_grid * grids;
  size_t num_grids;

  struct yac_couple_config_component * components;
  size_t num_components;

  struct yac_couple_config_couple * couples;
  size_t num_couples;

  /** output file name that applies to all grids (NULL if unset) */
  char * all_grids_output_filename;

  enum yac_couple_config_flag_value missing_definition_is_fatal;
  enum yac_couple_config_flag_value apply_coordinate_check;
  enum yac_couple_config_flag_value coordinates_mismatch_is_fatal;
};

/**
 * Synchronize a string value across ranks.
 *
 * @param[in]     string_name Name of the string (for error messages).
 * @param[in,out] string      Pointer to the string to synchronize.
 * @param[in]     comm        MPI communicator.
 */
void yac_couple_config_sync_string(
  char const * string_name, char ** string, MPI_Comm comm);

/**
 * Synchronize a flag value across ranks.
 *
 * @param[in]     flag_value_name Name of the flag (for error messages).
 * @param[in,out] flag            Pointer to the flag to synchronize.
 * @param[in]     comm            MPI communicator.
 */
void yac_couple_config_sync_flag_value(
  char const * flag_value_name, enum yac_couple_config_flag_value * flag,
  MPI_Comm comm);

#endif // YAC_COUPLE_CONFIG_INTERNAL_H
