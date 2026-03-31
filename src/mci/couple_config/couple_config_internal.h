// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_INTERNAL_H
#define YAC_COUPLE_CONFIG_INTERNAL_H

#include <stddef.h>

#include "couple_config.h"
#include "yac.h"

enum flag_value {
  FLAG_FALSE = 0,
  FLAG_TRUE = 1,
  FLAG_UNSET,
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

  enum flag_value missing_definition_is_fatal;
};

void couple_config_sync_string(
  char const * string_name, char ** string, MPI_Comm comm);

void couple_config_sync_flag_value(
  char const * flag_value_name, enum flag_value * flag, MPI_Comm comm);

char * string_dup(char const * string);

#endif
