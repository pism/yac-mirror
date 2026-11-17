// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/*
 * The river component's coupler module: its wrapper around YAC.
 *
 * The only file of this component that includes yac.h. Unlike the Fortran
 * components, no backend selection: YAC only. State is file-private in
 * coupler.c.
 */

#ifndef RIVER_COUPLER_H
#define RIVER_COUPLER_H

#include <mpi.h>

#include "icon_reader.h"

/* Passed to cpl_def_field for a field that covers every point of the grid. */
#define CPL_NO_MASK (-1)

/* Bring the coupling library up and register the component.
 *
 * No communicator: the library splits MPI_COMM_WORLD itself. Returns a
 * communicator over this component's processes; the caller owns it. */
MPI_Comm cpl_init(char const * comp_name, char const * config_filename);

/* Describe the whole domain: grid, global indices, core mask, cell centres. */
void cpl_def_domain(
  char const * grid_name, struct icon_grid const * grid);

/* Synchronise definitions so far. Needed here because this component reads
 * the atmosphere's field time step before defining its own fields. */
void cpl_sync_def(void);

/* The field time step as an ISO 8601 duration, and its length in seconds.
 * Available after synchronisation for remote fields. Aborts if the field is
 * not defined, or if its time step is outside the fixed-length subset
 * P[nD][T[nH][nM][nS]] (years and months included). */
char const * cpl_get_field_timestep_from_name(
  char const * comp_name, char const * grid_name, char const * field_name,
  double * seconds);

/* Define an unnamed cell mask for a field valid on fewer cells than the grid
 * has. */
int cpl_def_cell_mask(int num_points, int const * is_valid);

/* Declare one field of this component, optionally restricted to a mask, with
 * the conventions it follows as metadata. */
int cpl_def_field(
  char const * field_name, char const * timestep, char const * metadata,
  int mask);

/* End the definition phase and compute the interpolation weights. Called once
 * for the layer, after every partner-specific setup has defined its fields. */
void cpl_enddef(void);

/* Log a warning if no couple takes this field. Valid after cpl_enddef. */
void cpl_warn_if_not_source(int field_id);

/* Abort unless some couple provides this field. expected_source names the
 * expected provider, for the error message. Valid after cpl_enddef. */
void cpl_error_if_not_target(
  int field_id, char const * expected_source);

/* Offer one field to whoever the configuration couples it to. sent says
 * whether data actually left and may be NULL; the action code stays inside
 * the layer either way. */
void cpl_put(int field_id, double * values, int * sent);

/* Accept one field. Untouched where nothing arrived or where the mask
 * excludes a point. received may be NULL. Returns whether more data will
 * come; 0 once the field's clock has reached the end of the run. */
int cpl_get(int field_id, double * values, int * received);

/* Shut the coupling library down. */
void cpl_finalise(void);

/* Report something from the component's first process. */
void cpl_log(char const * message);

#endif // RIVER_COUPLER_H
