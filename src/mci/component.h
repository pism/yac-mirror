// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COMPONENT_H
#define COMPONENT_H

#include <mpi.h>

#include "yac_core.h"
#include "couple_config.h"

/** \example test_component_config.c
* This contains a test of the component_config interface routines.
*/

struct yac_component_config;
struct component;
struct yac_couple_config;

struct yac_component_config * yac_component_config_new(
  struct yac_couple_config * couple_config, char const ** names,
  size_t num_names, MPI_Comm comm);
void yac_component_config_delete(struct yac_component_config * comp_config);

struct component ** yac_component_config_get_components(
  struct yac_component_config * comp_config);
size_t yac_component_config_get_num_components(
  struct yac_component_config * comp_config);
MPI_Comm yac_component_config_get_comps_comm(
  struct yac_component_config * comp_config,
  const char ** names, size_t num_names);

const char * yac_component_get_name(struct component * component);
MPI_Comm yac_component_get_communicator(struct component * comp);

#endif

