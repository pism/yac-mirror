// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "perf_toy_common.h"
#include "perf_toy_icon.h"
#include "perf_toy_cube.h"
#include "yac.h"
#include "yac_utils.h"

static void parse_arguments(
  int argc, char ** argv, char const ** configFilename,
  char const ** icon_grid_filename, size_t * cube_n);

int main (int argc, char *argv[]) {

  // Initialisation of MPI
  MPI_Init (NULL, NULL);

  // Parse command line arguments
  char const * configFilename = "perf_toy.yaml"; // default configuration file
  char const * icon_grid_filename = "icon_grid_R02B01.nc"; // default grid file
  size_t cube_n = 7; //default cube edge length
  parse_arguments(argc, argv, &configFilename, &icon_grid_filename, &cube_n);

  // Determine process role
  int world_rank, world_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &world_size);
  int comp_idx = world_rank >= (world_size / 2);

  // Initialise YAC, register components, and read coupling configuration
  void * init_timer =
    start_timer(
      MPI_COMM_WORLD, "%s;%d;%s;%s;%zu",
      "init", world_size, configFilename, icon_grid_filename, cube_n);
  int comp_id;
  char const * comp_names[2] = {"CUBE", "ICON"};
  yac_cinit ();
  yac_cread_config_yaml(configFilename);
  yac_cdef_comp(comp_names[comp_idx], &comp_id);
  stop_timer(init_timer);

  // register grid data
  int cell_point_id, corner_point_id;
  if (comp_idx) {
    init_icon(comp_id, icon_grid_filename, &cell_point_id, &corner_point_id);
  } else {
    init_cube(comp_id, cube_n, &cell_point_id, &corner_point_id);
  }

  // define fields
  char const * field_names[2] = {"cube_out", "icon_out"};
  int field_id_out, field_id_in;
  yac_cdef_field(
    field_names[comp_idx], comp_id, &cell_point_id, 1, 1, "1",
    YAC_TIME_UNIT_SECOND, &field_id_out);
  yac_cdef_field(
    field_names[comp_idx^1], comp_id, &cell_point_id, 1, 1, "1",
    YAC_TIME_UNIT_SECOND, &field_id_in);

  // setup for exchanges
  void * enddef_timer =
    start_timer(
      MPI_COMM_WORLD, "%s;%d;%s;%s;%zu",
      "enddef", world_size, configFilename, icon_grid_filename, cube_n);
  yac_cenddef ( );
  stop_timer(enddef_timer);

  yac_cfinalize();
  MPI_Finalize();

  return EXIT_SUCCESS;
}

// redefine YAC assert macros
#undef YAC_ASSERT
#define STR_USAGE \
  "Usage: %s -c configFilename -i iconGridFilename -n cube edge lengt\n"
#define YAC_ASSERT(exp, msg) \
  { \
    if(!((exp))) { \
      fprintf(stderr, "ERROR: %s\n" STR_USAGE, msg, argv[0]); \
      exit(EXIT_FAILURE); \
    } \
  }

static void parse_arguments(
  int argc, char ** argv, char const ** configFilename,
  char const ** icon_grid_filename, size_t * cube_n) {

  int opt;
  while ((opt = getopt(argc, argv, "c:i:n:")) != -1) {
    YAC_ASSERT_F(
      (opt == 'c') || (opt == 'i') || (opt == 'n'),
      "invalid command argument \"%c\"", (char)opt)
    switch (opt) {
      default:
      case 'c':
        *configFilename = optarg;
        break;
      case 'i':
        *icon_grid_filename = optarg;
        break;
      case 'n':
        *cube_n = atoi(optarg);
        YAC_ASSERT(*cube_n > 0, "invalid cube edge length");
        break;
    }
  }
}
