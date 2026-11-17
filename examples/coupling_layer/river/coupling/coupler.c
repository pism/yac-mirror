// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* The only file of the river component that includes yac.h. See
 * coupler.h for what this module is and why it exists. */

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "yac.h"

#include "icon_reader.h"
#include "coupler.h"

/* YAC-specific handles and names. */
static struct {
  char const * comp_name;
  char const * grid_name;
  int comp_id;
  int grid_id;
  int point_id;
} state = {.comp_id = -1, .grid_id = -1, .point_id = -1};

/* Whether this process is the one the layer reports from. */
static int is_root = 0;

/* Stop the whole coupled system. Via yac_abort_message, which honours a
 * custom abort handler. */
static void cpl_error(char const * format, ...) {

  char message[1024];

  int const written =
    snprintf(message, sizeof(message), "[%s] configuration: ", state.comp_name);

  va_list args;
  va_start(args, format);
  if ((written > 0) && ((size_t)written < sizeof(message)))
    vsnprintf(
      message + written, sizeof(message) - (size_t)written, format, args);
  va_end(args);

  yac_abort_message(message, __FILE__, __LINE__);
}

/* Turn an out-of-bound action into an error. */
static void error_if_out_of_bound(int field_id, int info) {

  if (yac_cis_action_out_of_bound(info)) {
    cpl_error(
      "field '%s' was put past the end of the run; the component's time loop "
      "and the configured end date disagree",
      yac_cget_field_name_from_field_id(field_id));
  }
}

/* Field role queries; valid after cpl_enddef. */
static int field_is_source(int field_id) {
  return yac_cget_role_from_field_id(field_id) == YAC_EXCHANGE_TYPE_SOURCE;
}

static int field_is_target(int field_id) {
  return yac_cget_role_from_field_id(field_id) == YAC_EXCHANGE_TYPE_TARGET;
}

MPI_Comm cpl_init(char const * comp_name, char const * config_filename) {

  yac_cinit();
  yac_cread_config_yaml(config_filename);

  state.comp_name = comp_name;
  yac_cdef_comp(state.comp_name, &state.comp_id);

  MPI_Comm comp_comm;
  yac_cget_comp_comm(state.comp_id, &comp_comm);
  int comp_rank;
  MPI_Comm_rank(comp_comm, &comp_rank);
  is_root = comp_rank == 0;
  return comp_comm;
}

void cpl_def_domain(
  char const * grid_name, struct icon_grid const * grid) {

  /* This library wants the vertex count stated per cell. */
  int * num_vertices_per_cell =
    malloc((size_t)grid->num_cells * sizeof(*num_vertices_per_cell));
  if ((num_vertices_per_cell == NULL) && (grid->num_cells > 0)) {
    fprintf(stderr, "ERROR: out of memory\n");
    exit(EXIT_FAILURE);
  }
  for (int i = 0; i < grid->num_cells; ++i)
    num_vertices_per_cell[i] = NBR_VERTICES_PER_CELL;

  state.grid_name = grid_name;
  yac_cdef_grid_unstruct(
    state.grid_name, grid->num_vertices, grid->num_cells,
    num_vertices_per_cell, grid->x_vertices, grid->y_vertices,
    grid->cell_to_vertex, &state.grid_id);

  free(num_vertices_per_cell);

  /* Global indices for point deduplication across processes. */
  yac_cset_global_index(
    grid->global_cell_id, YAC_LOCATION_CELL, state.grid_id);
  yac_cset_global_index(
    grid->global_vertex_id, YAC_LOCATION_CORNER, state.grid_id);

  /* Core mask: owned land cells only. The coastline mask in
   * coupling_ocn.c is a separate per-field mask. */
  int * cell_is_core = cell_is_land(grid);
  for (int i = 0; i < grid->num_cells; ++i)
    cell_is_core[i] = cell_is_core[i] && grid->cell_is_owned[i];
  yac_cset_core_mask(cell_is_core, YAC_LOCATION_CELL, state.grid_id);
  free(cell_is_core);

  /* The cell centres this component's fields live on. */
  yac_cdef_points_unstruct(
    state.grid_id, grid->num_cells, YAC_LOCATION_CELL, grid->x_cells,
    grid->y_cells, &state.point_id);
}

void cpl_sync_def(void) {

  yac_csync_def();
}

/* Seconds in P[nD][T[nH][nM][nS]], or -1.0 if it is not of that form. A
 * minimal parser, enough for this example; a real model would use a calendar
 * library such as mtime. */
static double fixed_duration_to_seconds(char const * duration) {

  /* Designators in the order ISO 8601 requires; D before T, the rest after. */
  static char const designators[] = "DHMS";
  static double const seconds_per_unit[] = {86400.0, 3600.0, 60.0, 1.0};
  enum {FIRST_TIME_DESIGNATOR = 1};

  if (*duration != 'P') return -1.0;

  char const * c = duration + 1;
  double seconds = 0.0;
  int next_designator = 0;
  int in_time_part = 0;
  int num_components = 0;

  while (*c != '\0') {

    if (!in_time_part && (*c == 'T')) {
      in_time_part = 1;
      next_designator = FIRST_TIME_DESIGNATOR;
      ++c;
      /* A T must be followed by a component. */
      if (*c == '\0') return -1.0;
      continue;
    }

    if (!isdigit((unsigned char)*c)) return -1.0;

    char * end;
    double const value = strtod(c, &end);
    if (*end == '\0') return -1.0;

    char const * designator = strchr(designators + next_designator, *end);
    if (designator == NULL) return -1.0;

    int const index = (int)(designator - designators);
    if (in_time_part != (index >= FIRST_TIME_DESIGNATOR)) return -1.0;

    seconds += value * seconds_per_unit[index];
    next_designator = index + 1;
    ++num_components;
    c = end + 1;
  }

  return (num_components > 0)?seconds:-1.0;
}

static double timestep_to_seconds(char const * timestep) {

  double const seconds = fixed_duration_to_seconds(timestep);

  if (seconds <= 0.0)
    cpl_error(
      "time step '%s' is not a positive duration of the form "
      "P[nD][T[nH][nM][nS]]", timestep);

  return seconds;
}

char const * cpl_get_field_timestep_from_name(
  char const * comp_name, char const * grid_name, char const * field_name,
  double * seconds) {

  /* Check the partner exists before querying its field. */
  int const nbr_comps = yac_cget_nbr_comps();
  char const ** comp_names = malloc((size_t)nbr_comps * sizeof(*comp_names));
  if ((comp_names == NULL) && (nbr_comps > 0)) {
    fprintf(stderr, "ERROR: out of memory\n");
    exit(EXIT_FAILURE);
  }
  yac_cget_comp_names(nbr_comps, comp_names);

  int partner_is_in_run = 0;
  for (int i = 0; i < nbr_comps; ++i)
    partner_is_in_run = partner_is_in_run || !strcmp(comp_names[i], comp_name);
  free(comp_names);

  char const * timestep =
    partner_is_in_run?
      yac_cget_field_timestep(comp_name, grid_name, field_name):NULL;

  if (timestep == NULL)
    cpl_error(
      "%s/%s/%s defines no time step; this component has no clock of its own "
      "and takes its time step from there", comp_name, grid_name, field_name);

  *seconds = timestep_to_seconds(timestep);

  return timestep;
}

int cpl_def_cell_mask(int num_points, int const * is_valid) {

  int mask_id;
  yac_cdef_mask(
    state.grid_id, num_points, YAC_LOCATION_CELL, is_valid, &mask_id);
  return mask_id;
}

int cpl_def_field(
  char const * field_name, char const * timestep, char const * metadata,
  int mask) {

  int field_id;

  if (mask == CPL_NO_MASK)
    yac_cdef_field(
      field_name, state.comp_id, &state.point_id, 1, 1, timestep,
      YAC_TIME_UNIT_ISO_FORMAT, &field_id);
  else
    yac_cdef_field_mask(
      field_name, state.comp_id, &state.point_id, &mask, 1, 1, timestep,
      YAC_TIME_UNIT_ISO_FORMAT, &field_id);

  if (metadata)
    yac_cdef_field_metadata(
      state.comp_name, state.grid_name, field_name, metadata);

  return field_id;
}

void cpl_enddef(void) {

  yac_cenddef();
}

void cpl_warn_if_not_source(int field_id) {

  if (!field_is_source(field_id)) {
    char message[256];
    snprintf(
      message, sizeof(message),
      "%s is the source of no couple, nobody receives it",
      yac_cget_field_name_from_field_id(field_id));
    cpl_log(message);
  }
}

void cpl_error_if_not_target(
  int field_id, char const * expected_source) {

  if (!field_is_target(field_id))
    cpl_error(
      "no couple provides '%s'; this component requires it from %s",
      yac_cget_field_name_from_field_id(field_id), expected_source);
}

void cpl_put(int field_id, double * values, int * sent) {

  int info, ierror;
  yac_cput_(field_id, 1, values, &info, &ierror);
  error_if_out_of_bound(field_id, info);

  if (sent != NULL)
    *sent =
      (info == YAC_ACTION_COUPLING) || (info == YAC_ACTION_PUT_FOR_RESTART);
}

int cpl_get(int field_id, double * values, int * received) {

  int info, ierror;
  yac_cget_(field_id, 1, values, &info, &ierror);

  if (received != NULL) {
    *received = !yac_cis_action_update_only(info);
  }

  /* No more data once the field's clock has reached the end of the run. */
  return
    !yac_cis_action_for_restart(info) && !yac_cis_action_out_of_bound(info);
}

void cpl_finalise(void) { yac_cfinalize(); }

void cpl_log(char const * message) {

  if (is_root) printf(" [%s] %s\n", state.comp_name, message);
}
