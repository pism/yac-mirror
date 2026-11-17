// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/*
 * Everything the river component exchanges with the ocean.
 */

#ifndef RIVER_COUPLING_OCN_H
#define RIVER_COUPLING_OCN_H

#include "icon_reader.h"

/* Declare what this component can offer an ocean, and define the mask that
 * restricts it to the cells a river can actually reach the sea from. */
void river_ocn_setup_post_sync_def(
  struct icon_grid const * grid, char const * timestep);

/* Say whether anybody takes the discharge. After cpl_enddef. */
void river_ocn_setup_post_enddef(void);

/* Hand this time step's discharge to the ocean. */
void river_ocn_exchange(double * discharge);

#endif // RIVER_COUPLING_OCN_H
