// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "coupler.h"
#include "coupling_atm.h"

/* The only handle this component has on its counterpart. */
#define ATM_COMP_NAME "atmosphere"
#define ATM_GRID_NAME "atmosphere_grid"

#define FIELD_RUNOFF "surface_runoff"

/* The id of what this module defines never leaves it. */
static int runoff_field_id = -1;

char const * river_atm_runoff_timestep(double * seconds) {

  /* This component has no clock; it runs at the atmosphere's runoff rate. */
  return
    cpl_get_field_timestep_from_name(
      ATM_COMP_NAME, ATM_GRID_NAME, FIELD_RUNOFF, seconds);
}

void river_atm_setup_post_sync_def(char const * timestep) {

  /* Unmasked: the core mask already restricts the grid to land cells. */
  runoff_field_id =
    cpl_def_field(
      FIELD_RUNOFF, timestep,
      "units: kg m-2 s-1\n"
      "standard_name: surface_runoff_flux",
      CPL_NO_MASK);
}

void river_atm_setup_post_enddef(void) {

  /* Required: a routing scheme with no water entering it is meaningless. */
  cpl_error_if_not_target(
    runoff_field_id, ATM_COMP_NAME "/" ATM_GRID_NAME "/" FIELD_RUNOFF);

  cpl_log(FIELD_RUNOFF " is coupled");
}

int river_atm_exchange(double * surface_runoff, int * received) {

  return cpl_get(runoff_field_id, surface_runoff, received);
}
