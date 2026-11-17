// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>

#include "icon_reader.h"
#include "coupler.h"
#include "coupling_ocn.h"

#define OCN_COMP_NAME "ocean"
#define OCN_GRID_NAME "ocean_grid"

#define FIELD_DISCHARGE "river_discharge"

static int discharge_field_id = -1;

/* The discharge field runs at the time step the basic coupling module
 * found. */
void river_ocn_setup_post_sync_def(
  struct icon_grid const * grid, char const * timestep) {

  /* Discharge exists only on coastal cells. The mask is local to this module
   * because no other partner uses it. */
  int * is_coast = cell_is_coast(grid);
  int coast_mask = cpl_def_cell_mask(grid->num_cells, is_coast);
  free(is_coast);

  discharge_field_id =
    cpl_def_field(
      FIELD_DISCHARGE, timestep,
      "units: kg m-2 s-1\n"
      "standard_name: water_flux_into_sea_water_from_rivers",
      coast_mask);
}

void river_ocn_setup_post_enddef(void) {

  /* Optional: an uncoupled discharge is legitimate. */
  cpl_warn_if_not_source(discharge_field_id);
}

void river_ocn_exchange(double * discharge_values) {

  cpl_put(discharge_field_id, discharge_values, NULL);
}
