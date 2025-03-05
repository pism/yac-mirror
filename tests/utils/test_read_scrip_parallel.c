// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <netcdf.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <mpi.h>

#include "tests.h"
#include "test_common.h"
#include "test_read_scrip_common.h"
#include "read_scrip_grid.h"
#include "grid2vtk.h"
#include "io_utils.h"

// #define HAVE_OASIS_FILES
// #define WRITE_VTK_GRID_FILE
#define DUMMY_GRID_NAME ("dummy_grid")

int main(void) {

  MPI_Init(NULL, NULL);

  int comm_size, comm_rank;

  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);

  if ((comm_size != 4) && (comm_rank == 0)) {
    fputs("wrong number of processes (has to be four)\n", stderr);
    exit(EXIT_FAILURE);
  }

#ifdef HAVE_OASIS_FILES
  char * grid_filename = "../examples/OASIS-grid/grids.nc";
  char * mask_filename = "../examples/OASIS-grid/masks_no_atm.nc";
#else
  char * grid_filename = "test_read_scrip_parallel_grids.nc";
  char * mask_filename = "test_read_scrip_parallel_masks.nc";
  if (comm_rank == 0)
    write_dummy_grid_file(
      DUMMY_GRID_NAME, grid_filename, mask_filename, 1,
      360, 180, (double[]){0.0,360.0}, (double[]){-90.0, 90.0});
  MPI_Barrier(MPI_COMM_WORLD);
#endif

  int valid_mask_value = 0;

  if (!yac_file_exists(grid_filename)) return EXIT_FAILURE;
  if (!yac_file_exists(mask_filename)) return EXIT_FAILURE;

  { // read unstructured grid
#ifdef HAVE_OASIS_FILES
    // char * gridname = "bggd";
    // char * gridname = "icoh";
    // char * gridname = "icos";
    // char * gridname = "nogt";
    char * gridname = "sse7";
    // char * gridname = "torc";
    // char * gridname = "ssea";
#else
    char * gridname = DUMMY_GRID_NAME;
#endif

    size_t * duplicated_cell_idx = NULL;
    yac_int * orig_cell_global_ids = NULL;
    size_t nbr_duplicated_cells = 0;

    size_t cell_coord_idx;

    set_even_io_rank_list(MPI_COMM_WORLD);
    struct yac_basic_grid * scrip_grid =
      yac_read_scrip_basic_grid_parallel(
        grid_filename, mask_filename, MPI_COMM_WORLD,
        gridname, valid_mask_value, gridname,
        0, &cell_coord_idx, &duplicated_cell_idx,
        &orig_cell_global_ids, &nbr_duplicated_cells);

#ifdef WRITE_VTK_GRID_FILE
    char vtk_gridname[64];
    snprintf(vtk_gridname, sizeof(vtk_gridname), "%s_%d", gridname, comm_rank);
    yac_write_basic_grid_to_file(scrip_grid, vtk_gridname);
#endif // WRITE_VTK_GRID_FILE

    yac_basic_grid_delete(scrip_grid);
    clear_yac_io_env();
  }

  { // read lon/lat grid
#ifdef HAVE_OASIS_FILES
    // char * gridname = "bggd";
    // char * gridname = "icoh";
    // char * gridname = "icos";
    // char * gridname = "nogt";
    // char * gridname = "sse7";
    char * gridname = "torc";
    // char * gridname = "ssea";
#else
    char * gridname = DUMMY_GRID_NAME;
#endif

    set_even_io_rank_list(MPI_COMM_WORLD);
    struct yac_basic_grid * scrip_grid =
      yac_read_scrip_basic_grid_parallel(
        grid_filename, mask_filename, MPI_COMM_WORLD,
        gridname, valid_mask_value, gridname,
        1, NULL, NULL, NULL, NULL);

#ifdef WRITE_VTK_GRID_FILE
    char vtk_gridname[64];
    snprintf(
      vtk_gridname, sizeof(vtk_gridname), "%s_ll_%d", gridname, comm_rank);
    yac_write_basic_grid_to_file(scrip_grid, vtk_gridname);
#endif // WRITE_VTK_GRID_FILE

    yac_basic_grid_delete(scrip_grid);
    clear_yac_io_env();
  }

#ifndef HAVE_OASIS_FILES
  MPI_Barrier(MPI_COMM_WORLD);
  if (comm_rank == 0) {
    unlink(grid_filename);
    unlink(mask_filename);
  }
#endif

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

