// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/*
 * Everything the river component exchanges with the atmosphere.
 */

#ifndef RIVER_COUPLING_ATM_H
#define RIVER_COUPLING_ATM_H

/* The atmosphere's runoff time step as an ISO 8601 duration, and its length
 * in seconds. After cpl_sync_def; this component has no clock of its own. */
char const * river_atm_runoff_timestep(double * seconds);

/* Declare what this component can accept from an atmosphere. */
void river_atm_setup_post_sync_def(char const * timestep);

/* Check that the configuration provides it. After cpl_enddef. */
void river_atm_setup_post_enddef(void);

/* Collect this time step's runoff. Returns whether more data will come. */
int river_atm_exchange(double * surface_runoff, int * received);

#endif // RIVER_COUPLING_ATM_H
