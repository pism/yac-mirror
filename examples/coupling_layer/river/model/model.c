// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/** \example coupling_layer/river/model/model.c
 * The hydrology model of the `coupling_layer` example, in C: it collects the
 * surface runoff the atmosphere produces over land and releases it into the
 * ocean at the coast.
 *
 * Like `atmosphere/model/model.F90` and `ocean/model/model.F90` it contains
 * no `yac_` symbol, no id, no action code and no coupling library constant.
 * Its coupling layer is in `coupler.[ch]` (the wrapper), `coupling.[ch]` (the
 * basic module) and `coupling_atm.[ch]` / `coupling_ocn.[ch]` (one per
 * partner).
 *
 * Unlike the Fortran models, this component has no clock of its own: it runs
 * at the atmosphere's runoff rate and stops when the coupled system stops
 * providing data.
 *
 * (the whole example can be found
 *  [here](https://gitlab.dkrz.de/dkrz-sw/yac/-/tree/master/examples/coupling_layer))
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "icon_reader.h"
#include "coupling.h"
#include "coupling_atm.h"
#include "coupling_ocn.h"

#define COMP_NAME "river"

/* Mean time, in seconds, the water held in a cell stays there. */
#define RESIDENCE_TIME (3600.0)

static void parse_arguments(
  int argc, char ** argv, char const ** config_filename,
  char const ** grid_filename);

int main(int argc, char ** argv) {

  MPI_Init(NULL, NULL);

  /* ---- Read basic configuration  --------------------------------------- */
  char const * config_filename;
  char const * grid_filename;
  parse_arguments(argc, argv, &config_filename, &grid_filename);

  /* ---- initialisation, before the model has a grid --------------------- */

  /* No communicator: the library splits MPI_COMM_WORLD itself. */
  MPI_Comm comp_comm = river_coupling_init(COMP_NAME, config_filename);

  /* ---- the model builds its grid --------------------------------------- */
  struct icon_grid grid;
  read_icon_grid(&grid, RIVER_GRID_NAME, grid_filename, comp_comm);

  /* ---- setup, once the grid exists -------------------------------------- */
  double const dt = river_coupling_setup(&grid);

  /* From the model's own communicator and grid. */
  int comp_rank;
  MPI_Comm_rank(comp_comm, &comp_rank);
  int const is_root = comp_rank == 0;
  int const num_cells = grid.num_cells;

  double * runoff = malloc((size_t)num_cells * sizeof(*runoff));
  double * storage = malloc((size_t)num_cells * sizeof(*storage));
  double * discharge = malloc((size_t)num_cells * sizeof(*discharge));
  if ((runoff == NULL) || (storage == NULL) || (discharge == NULL)) {
    fprintf(stderr, "ERROR: out of memory\n");
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  /* Every buffer initialised before the loop. */
  for (int i = 0; i < num_cells; ++i) {
    runoff[i] = 0.0;
    storage[i] = 0.0;
    discharge[i] = 0.0;
  }

  /* First exchange before the loop: no lag on the atmosphere-to-river couple.
   * The couple to the ocean lags by one step. */
  int runoff_received;
  int more_runoff = river_atm_exchange(runoff, &runoff_received);

  int * is_coast = cell_is_coast(&grid);

  /* Total coastal cells across all processes. */
  int local_num_coast = 0;
  for (int i = 0; i < num_cells; ++i)
    if (grid.cell_is_owned[i] && is_coast[i])
      ++local_num_coast;
  int num_coast;
  MPI_Allreduce(
    &local_num_coast, &num_coast, 1, MPI_INT, MPI_SUM,
    comp_comm);

  /* Without a coast there is nowhere for the water to go. */
  if (is_root && (num_coast == 0)) {
    fprintf(stderr, "ERROR: [%s] grid contains no coastal cells\n", COMP_NAME);
    MPI_Abort(comp_comm, 1);
  }

  if (is_root) printf(" [%s] starting time loop\n", COMP_NAME);

  /* ---- the time loop, on the coupled system's clock ---------------------- */
  /* Runs as long as the atmosphere provides runoff. */
  int step = 0;
  while (more_runoff) {
    ++step;

    /* Stand-in routing: a lumped catchment with a linear reservoir per cell.
     * Interior water reaches the sea through coastal cells. Runoff and
     * discharge are fluxes; storage is mass per area. */
    double local_inland_release = 0.0;
    for (int i = 0; i < num_cells; ++i) {

      /* Halo cells hold nothing (excluded by the core mask). */
      discharge[i] = 0.0;
      if (!grid.cell_is_owned[i]) continue;

      storage[i] += dt * runoff[i];

      /* Implicit in time: stable for any dt. */
      double const released = storage[i] * dt / (RESIDENCE_TIME + dt);
      storage[i] -= released;
      if (is_coast[i]) discharge[i] = released / dt;
      else local_inland_release += released / dt;
    }

    /* Inland release shared evenly over coastal cells. */
    double inland_release;
    MPI_Allreduce(
      &local_inland_release, &inland_release, 1, MPI_DOUBLE, MPI_SUM,
      comp_comm);

    double local_discharge = 0.0;
    for (int i = 0; i < num_cells; ++i) {
      if (!grid.cell_is_owned[i] || !is_coast[i]) continue;
      discharge[i] += inland_release / (double)num_coast;
      local_discharge += discharge[i];
    }

    /* Send the discharge at the coast to the ocean component. */
    river_ocn_exchange(discharge);

    double total_discharge;
    MPI_Reduce(
      &local_discharge, &total_discharge, 1, MPI_DOUBLE, MPI_SUM, 0,
      comp_comm);

    if (is_root)
      printf(
        " [%s] step %d (t = %6.0f s): runoff received %d, "
        "discharge at the coast %11.4e\n",
        COMP_NAME, step, step * dt, runoff_received, total_discharge);

    /* Receive the next step's runoff; the return value ends the loop. */
    more_runoff = river_atm_exchange(runoff, &runoff_received);
  }

  /* ---- finalisation ----------------------------------------------------- */
  free(runoff);
  free(storage);
  free(discharge);
  free(is_coast);
  icon_grid_cleanup(&grid);
  MPI_Comm_free(&comp_comm);
  river_coupling_finalise();

  MPI_Finalize();

  return EXIT_SUCCESS;
}

/* -c <coupling configuration file> -g <ICON grid file> */
static void parse_arguments(
  int argc, char ** argv, char const ** config_filename,
  char const ** grid_filename) {

  *config_filename = "coupling_layer.yaml";
  *grid_filename = "icon_grid_R02B01.nc";

  for (int i = 1; i + 1 < argc; i += 2) {
    if (!strcmp(argv[i], "-c")) {
      *config_filename = argv[i+1];
    } else if (!strcmp(argv[i], "-g")) {
      *grid_filename = argv[i+1];
    } else {
      fprintf(stderr, "ERROR: unknown argument %s\n", argv[i]);
      MPI_Abort(MPI_COMM_WORLD, 1);
    }
  }
}
