// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdio.h>

#include "icon_reader.h"
#include "coupler.h"
#include "coupling.h"
#include "coupling_atm.h"
#include "coupling_ocn.h"

MPI_Comm river_coupling_init(
  char const * comp_name, char const * config_filename) {

  MPI_Comm comp_comm = cpl_init(comp_name, config_filename);
  cpl_log("coupling initialised");

  return comp_comm;
}

double river_coupling_setup(struct icon_grid const * grid) {

  /* Define the domain (grid, decomposition, and core mask) for the river
   * component. */
  cpl_def_domain(RIVER_GRID_NAME, grid);

  /* Synchronise so the atmosphere's field definitions are visible: this
   * component takes its time step from there. */
  cpl_sync_def();

  /* Get the atmosphere's runoff time step. */
  double dt;
  char const * timestep = river_atm_runoff_timestep(&dt);

  char message[128];
  snprintf(
    message, sizeof(message), "running at the atmosphere's runoff time step %s",
    timestep);
  cpl_log(message);

  /* Set up the partner-specific coupling modules for this time step. */
  river_atm_setup_post_sync_def(timestep);
  river_ocn_setup_post_sync_def(grid, timestep);

  /* End definition phase collectively for all components. */
  cpl_enddef();
  cpl_log("interpolation weights computed");

  /* Checks that need a field's role, which it only has now. */
  river_atm_setup_post_enddef();
  river_ocn_setup_post_enddef();

  return dt;
}

void river_coupling_finalise(void) {

  cpl_log("finalising coupling");
  cpl_finalise();
}
