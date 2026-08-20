// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include <mpi.h>
#include <yaxt.h>

#include "tests.h"
#include "test_common.h"
#include "instance.h"
#include "yac.h"
#include "yac_mpi.h"
#include "dist_grid_utils.h"
#include "weight_file_common.h"
#include "grid_file_common.h"
#include "config_yaml.h"
#include "interpolation/methods/interp_method_callback.h"
#include "event.h"
#include "geometry.h"
#include "fields.h"
#include "collection_selection_internal.h"

/** \file test_instance_parallel1.c
 *  \test
 * This example show how to set up a YAC instance. It uses three
 * processes.
 */

static void utest_compute_weights_callback(
  double const tgt_coords[3], int src_cell_id, size_t src_cell_idx,
  int const ** global_results_points, double ** result_weights,
  size_t * result_count, void * user_data);

static void utest_do_search_callback(yac_int const * global_ids,
  double const (*coordinates_xyz)[3], size_t count, void * user_data);

int main(int argc, char** argv) {

  enum {NUM_PROCS = 3};

  MPI_Init(NULL, NULL);
  xt_initialize(MPI_COMM_WORLD);
  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (size != NUM_PROCS) {

    PUT_ERR("ERROR: wrong number of processes\n");
    return TEST_EXIT_CODE;
  }

  if (argc != 2) {
    PUT_ERR("ERROR: missing config file directory");
    xt_finalize();
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
  int collection_size = 1;
  char const * timestep_iso8601 = yac_time_to_ISO("1", C_SECOND);

  { // tests with instance_test_1_1.yaml

    { // no process defines a components
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      int compare_result;
      MPI_Comm_compare(
        MPI_COMM_WORLD, yac_instance_get_comm(instance), &compare_result);
      if (compare_result != MPI_CONGRUENT)
        PUT_ERR("error in yac_instance_get_comm");

      struct yac_couple_config * couple_config =
        yac_couple_config_new();
      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_1.yaml");
      yac_yaml_read_coupling(
        couple_config, yaml_filename, YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);
      yac_instance_set_couple_config(instance, couple_config);

      yac_instance_def_components(instance, NULL, 0);

      yac_instance_setup(instance, NULL, 0);

      yac_instance_delete(instance);
    }

    { // first two process define component comp_1 and last defines comp_2
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);
      yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);

      char const * component_names[2] = {"comp_1", "comp_2"};
      yac_instance_def_components(
        instance, &(component_names[rank >> 1]), 1);

      size_t num_vertices[2] = {2,2};
      int cyclic[2] = {0,0};
      double coordinates_x[3][2] = {{0,1},{1,2},{0.5,1.5}};
      double coordinates_y[3][2] = {{0,1},{0,1},{0,1}};
      yac_int global_cell_ids [3][1] = {{0},{1},{0}};
      yac_int global_corner_ids[3][4] = {{0,1,3,4},{1,2,4,5},{0,1,2,3}};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x[rank], coordinates_y[rank]);
      grid_data.cell_ids = TO_POINTER(global_cell_ids[rank]);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids[rank]);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      char * grid_name[2] = {"grid1", "grid2"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[rank>>1], grid_data);

      struct yac_interp_field interp_fields[1];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;

      yac_instance_add_field(
        instance, "field_1", component_names[rank >> 1], grid,
        interp_fields, 1, collection_size, timestep_iso8601);

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_1.yaml");
      char const * grid_filename = "instance_test_1_1_grid2.nc";
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      yac_couple_config_set_grid_output_filename(
        yac_instance_get_couple_config(instance), "grid2", grid_filename);
      free(yaml_filename);

      yac_instance_setup(instance, &grid, 1);

      yac_instance_delete(instance);

      yac_basic_grid_delete(grid);

      MPI_Barrier(MPI_COMM_WORLD);
      if (rank == 0) {

        unlink("comp_1.err");
        unlink("comp_2.err");
        unlink("comp_1.log");
        unlink("comp_2.log");

        utest_check_grid_file(
          grid_filename, "grid2", 1, 4,
          (double[]){0,0,1,1}, (double[]){0.5,1.5,1.5,0.5}, NULL, NULL,
          (int[]){0}, (int[]){1}, NULL, NULL, NULL, NULL);
        unlink(grid_filename);
      }
      MPI_Barrier(MPI_COMM_WORLD);
    }
  }

  { // tests with instance_test_1_2.yaml

    { // each process has its own component and data exchange occurs in a
      // round robin fashion
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      char const * component_names[3] = {"comp_1", "comp_2", "comp_3"};
      yac_instance_def_components(
        instance, &(component_names[rank]), 1);

      size_t num_vertices[2] = {2,2};
      int cyclic[2] = {0,0};
      double coordinates_x[2] = {0,1};
      double coordinates_y[2] = {0,1};
      yac_int global_cell_ids [1] = {0};
      yac_int global_corner_ids[4] = {0,1,2,3};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x, coordinates_y);
      grid_data.cell_ids = TO_POINTER(global_cell_ids);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      char * grid_name[3] = {"grid1", "grid2", "grid3"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[rank], grid_data);

      struct yac_interp_field interp_fields[1];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;

      char * field_name[3] = {"field_1", "field_2", "field_3"};
      yac_instance_add_field(
        instance, field_name[rank], component_names[0], grid,
        interp_fields, 1, collection_size, timestep_iso8601);
      yac_instance_add_field(
        instance, field_name[(rank + 2) % 3], component_names[rank], grid,
        interp_fields, 1, collection_size, timestep_iso8601);

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_2.yaml");
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);

      yac_instance_setup(instance, &grid, 1);

      yac_instance_delete(instance);

      yac_basic_grid_delete(grid);
    }
  }

  { // tests with instance_test_1_3.yaml

    { // each process has its own component and data exchange occurs in a
      // round robin fashion
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      char const * component_names[3] = {"comp_1", "comp_2", "comp_3"};
      yac_instance_def_components(
        instance, &(component_names[rank]), 1);

      size_t num_vertices[2] = {2,2};
      int cyclic[2] = {0,0};
      double coordinates_x[2] = {0,1};
      double coordinates_y[2] = {0,1};
      yac_int global_cell_ids [1] = {0};
      yac_int global_corner_ids[4] = {0,1,2,3};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x, coordinates_y);
      grid_data.cell_ids = TO_POINTER(global_cell_ids);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      char * grid_name[3] = {"grid1", "grid2", "grid3"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[rank], grid_data);

      struct yac_interp_field interp_fields[1];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;

      char * field_name[6] = {"field_1", "field_2", "field_3",
                              "field_4", "field_5", "field_6"};
      yac_instance_add_field(
        instance, field_name[rank], component_names[rank], grid,
        interp_fields, 1, collection_size, timestep_iso8601);
      yac_instance_add_field(
        instance, field_name[(rank + 2) % 3], component_names[rank], grid,
        interp_fields, 1, collection_size, timestep_iso8601);
      yac_instance_add_field(
        instance, field_name[rank + 3], component_names[rank], grid,
        interp_fields, 1, collection_size, timestep_iso8601);
      yac_instance_add_field(
        instance, field_name[((rank + 2) % 3) + 3], component_names[rank], grid,
        interp_fields, 1, collection_size, timestep_iso8601);

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_3.yaml");
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);

      yac_instance_setup(instance, &grid, 1);

      yac_instance_delete(instance);

      yac_basic_grid_delete(grid);
    }
  }

  { // tests with instance_test_1_4.yaml

    { // each process has its own component
      // process one has one field that is to be sent to both other
      // processes in the same put
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      char const * component_names[3] = {"comp_1", "comp_2", "comp_3"};
      yac_instance_def_components(
        instance, &(component_names[rank]), 1);

      size_t num_vertices[2] = {2,2};
      int cyclic[2] = {0,0};
      double coordinates_x[2] = {0,1};
      double coordinates_y[2] = {0,1};
      yac_int global_cell_ids [1] = {0};
      yac_int global_corner_ids[4] = {0,1,2,3};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x, coordinates_y);
      grid_data.cell_ids = TO_POINTER(global_cell_ids);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      char * grid_name[3] = {"grid1", "grid2", "grid3"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[rank], grid_data);

      struct yac_interp_field interp_fields[1];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;

      yac_instance_add_field(
        instance, "field_1", component_names[rank], grid,
        interp_fields, 1, collection_size, timestep_iso8601);

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_4.yaml");
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);

      yac_instance_setup(instance, &grid, 1);

      yac_instance_delete(instance);

      yac_basic_grid_delete(grid);
    }
  }

  { // tests with instance_test_1_5.yaml

    { // each process has its own component
      // process one has one field that is to be sent to both other
      // processes in the same put
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      char const * component_names[3] = {"comp_1", "comp_2", "comp_3"};
      yac_instance_def_components(
        instance, &(component_names[rank]), 1);

      size_t num_vertices[2] = {5,5};
      int cyclic[2] = {0,0};
      double coordinates_x[5] = {0,1,2,3,4};
      double coordinates_y[5] = {0,1,2,3,4};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x, coordinates_y);

      char * grid_name[3] = {"grid1", "grid2", "grid3"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[rank], grid_data);

      struct yac_interp_field interp_fields[1];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;

      yac_instance_add_field(
        instance, "field_1", component_names[rank], grid,
        interp_fields, 1, collection_size, timestep_iso8601);

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_5.yaml");
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);

      yac_instance_setup(instance, &grid, 1);

      yac_instance_delete(instance);

      yac_basic_grid_delete(grid);
    }
  }

  { // tests with instance_test_1_6.yaml

    { // first two process define component comp_1 and last defines comp_2
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      char const * component_names[2] = {"comp_1", "comp_2"};
      yac_instance_def_components(
        instance, &(component_names[rank >> 1]), 1);

      size_t num_vertices[2] = {2,2};
      int cyclic[2] = {0,0};
      double coordinates_x[3][2] = {{0,1},{1,2},{0.5,1.5}};
      double coordinates_y[3][2] = {{0,1},{0,1},{0,1}};
      yac_int global_cell_ids [3][1] = {{0},{1},{0}};
      yac_int global_corner_ids[3][4] = {{0,1,3,4},{1,2,4,5},{0,1,2,3}};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x[rank], coordinates_y[rank]);
      grid_data.cell_ids = TO_POINTER(global_cell_ids[rank]);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids[rank]);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      char * grid_name[2] = {"grid1", "grid2"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[rank>>1], grid_data);

      struct yac_interp_field interp_fields[1];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;

      char * weight_file_name = "test_instance_parallel1_weight_file.nc";

      // delete weight file if it extists
      if (rank == 0) unlink(weight_file_name);

      yac_instance_add_field(
        instance, "field_1", component_names[rank >> 1], grid,
        interp_fields, 1, collection_size, timestep_iso8601);

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_6.yaml");
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);

      yac_instance_setup(instance, &grid, 1);

      // ensure that the weight file has been written
      MPI_Barrier(MPI_COMM_WORLD);

      // check whether weight file exists
      if (rank == 0) {
        if (access(weight_file_name, F_OK ) == -1)
          PUT_ERR("weight file is missing\n");
        // delete weight file if it extists
        unlink(weight_file_name);
      }

      yac_instance_delete(instance);

      yac_basic_grid_delete(grid);
    }
  }

  { // tests with instance_test_1_7.yaml

    { // first two process define component comp_1 and last defines comp_2
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      char const * component_names[2] = {"comp_1", "comp_2"};
      yac_instance_def_components(
        instance, &(component_names[rank >> 1]), 1);

      size_t num_vertices[2] = {2,2};
      int cyclic[2] = {0,0};
      double coordinates_x[3][2] = {{0,1},{1,2},{0.5,1.5}};
      double coordinates_y[3][2] = {{0,1},{0,1},{0,1}};
      yac_int global_cell_ids [3][1] = {{0},{1},{0}};
      yac_int global_corner_ids[3][4] = {{0,1,3,4},{1,2,4,5},{0,1,2,3}};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x[rank], coordinates_y[rank]);
      grid_data.cell_ids = TO_POINTER(global_cell_ids[rank]);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids[rank]);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      char * grid_name[2] = {"grid1", "grid2"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[rank>>1], grid_data);

      struct yac_interp_field interp_fields[1];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;

      char * field_name[3] = {"field_1", "field_2", "field_3"};

      // field_2 and field_3 share a weight file, but differ in their
      // on-existing behaviour
      char * weight_file_name[3] =
        {NULL, "test_instance_parallel1_weight_file_1.nc",
         "test_instance_parallel1_weight_file_1.nc"};

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_7.yaml");
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);

      // delete weight file if it exists
      for (unsigned i = 0; i < 3; ++i) {

        if ((rank == 0) && (weight_file_name[i] != NULL))
          unlink(weight_file_name[i]);

        yac_instance_add_field(
          instance, field_name[i], component_names[rank >> 1], grid,
          interp_fields, 1, collection_size, timestep_iso8601);
      }

      yac_instance_setup(instance, &grid, 1);

      // ensure that the weight file has been written
      MPI_Barrier(MPI_COMM_WORLD);

      // check whether weight file exists
      if (rank == 0) {
        for (unsigned i = 0; i < 3; ++i) {
          if (weight_file_name[i] == NULL) continue;
          if (access(weight_file_name[i], F_OK ) == -1)
            PUT_ERR("weight file is missing\n");
        }
        // delete weight files if they exist
        // (some fields may share a weight file)
        for (unsigned i = 0; i < 3; ++i)
          if (weight_file_name[i] != NULL) unlink(weight_file_name[i]);
      }

      yac_instance_delete(instance);

      yac_basic_grid_delete(grid);
    }
  }

  { // tests with instance_test_1_8.yaml

    { // all processes define comp_1, but the yaml lists comp_1 and comp_2
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      char const * component_names[1] = {"comp_1"};
      yac_instance_def_components(instance, component_names, 1);

      size_t num_vertices[2] = {2,2};
      int cyclic[2] = {0,0};
      double coordinates_x[3][2] = {{0,1},{1,2},{2,3}};
      double coordinates_y[3][2] = {{0,1},{0,1},{0,1}};
      yac_int global_cell_ids [3][1] = {{0},{1},{2}};
      yac_int global_corner_ids[3][4] = {{0,1,4,5},{1,2,5,6},{2,3,6,7}};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x[rank], coordinates_y[rank]);
      grid_data.cell_ids = TO_POINTER(global_cell_ids[rank]);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids[rank]);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      char * grid_name[1] = {"grid1"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[0], grid_data);

      struct yac_interp_field interp_fields[1];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;

      char * field_name[3] = {"field_1", "field_2", "field_3"};

      for (unsigned i = 0; i < 3; ++i)
        yac_instance_add_field(
          instance, field_name[i], component_names[0], grid,
          interp_fields, 1, collection_size, timestep_iso8601);

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_8.yaml");
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);

      yac_instance_setup(instance, &grid, 1);

      yac_instance_delete(instance);

      yac_basic_grid_delete(grid);
    }
  }

  { // tests with instance_test_1_9.yaml

    { // tests various interpolation methods
      struct yac_instance * instance =
        yac_instance_new(MPI_COMM_WORLD);

      int comp_idx = rank >> 1;
      char const * component_names[2] = {"comp_1", "comp_2"};
      yac_instance_def_components(
        instance, &(component_names[comp_idx]), 1);

      double coordinates_x[5] = {0.0,1.0,2.0,3.0,4.0};
      double coordinates_y[5] = {0.0,1.0,2.0,3.0,4.0};
      size_t const num_cells[2] = {4,4};
      size_t local_start[3][2] = {{0,0},{2,0}, {0,0}};
      size_t local_count[3][2] = {{2,4},{2,4}, {4,4}};
      int with_halo = 0;
      for (size_t i = 0; i < 5; ++i) coordinates_x[i] *= YAC_RAD;
      for (size_t i = 0; i < 5; ++i) coordinates_y[i] *= YAC_RAD;

      struct yac_basic_grid_data grid_data =
        utest_generate_basic_grid_data_reg2d(
          coordinates_x, coordinates_y, num_cells,
          local_start[rank], local_count[rank], with_halo);

      char * grid_name[2] = {"grid1", "grid2"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[comp_idx], grid_data);

      yac_coordinate_pointer cell_middle_points =
        xmalloc(grid_data.num_cells * sizeof(*cell_middle_points));
      for (size_t i = 0; i < grid_data.num_cells; ++i) {
        for (size_t j = 0; j < 3; ++j) cell_middle_points[i][j] = 0.0;
        for (int j = 0; j < grid_data.num_vertices_per_cell[i]; ++j)
          for (size_t k = 0; k < 3; ++k)
            cell_middle_points[i][k] +=
              grid_data.vertex_coordinates[
                grid_data.cell_to_vertex[
                  grid_data.cell_to_vertex_offsets[i] + j]][k];
        normalise_vector(cell_middle_points[i]);
      }

      struct yac_interp_field interp_fields[2];
      interp_fields[0].location = YAC_LOC_CORNER;
      interp_fields[0].coordinates_idx = SIZE_MAX;
      interp_fields[0].masks_idx = SIZE_MAX;
      interp_fields[1].location = YAC_LOC_CELL;
      interp_fields[1].coordinates_idx =
        yac_basic_grid_add_coordinates(
          grid, YAC_LOC_CELL, cell_middle_points, grid_data.num_cells);
      interp_fields[1].masks_idx = SIZE_MAX;
      free(cell_middle_points);

      char const * weight_file_name = "instance_test_1_9.nc";
      if (rank == 0) {

        int src_indices[] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
        int tgt_indices[] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
        double weights[] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
        size_t num_links = 16;
        enum yac_location src_locations[1] = {YAC_LOC_CELL};
        enum yac_location tgt_location = YAC_LOC_CELL;
        unsigned num_src_fields = 1;
        int num_links_per_field[1] = {num_links};
        int * tgt_id_fixed = NULL;
        size_t num_fixed_tgt = 0;
        double * fixed_values = NULL;
        int * num_tgt_per_fixed_value = NULL;
        size_t num_fixed_values = 0;

        utest_write_weight_file(
          weight_file_name, src_indices, tgt_indices, weights, num_links,
          src_locations, num_src_fields, num_links_per_field, tgt_id_fixed,
          num_fixed_tgt, fixed_values, num_tgt_per_fixed_value,
          num_fixed_values, tgt_location, grid_name[0], grid_name[1]);
      }

      // register weight computation callback routine
      if (comp_idx == 0)
        yac_cadd_compute_weights_callback(
          utest_compute_weights_callback, NULL, "compute_weights_callback");

      char * field_name[] = {"AVG_ARITHMETIC",
                             "AVG_DIST",
                             "AVG_BARY",
                             "4NN_ARITHMETIC",
                             "4NN_DIST",
                             "4NN_GAUSS",
                             "HCSBB",
                             "RBF_4_GAUSS",
                             "FIXED",
                             "SPMAP",
                             "CONSERV_FRACAREA",
                             "CONSERV_DESTAREA",
                             "CONSERV2ND",
                             "USER_FILE",
                             "CREEP",
                             "USER_CALLBACK"};
      size_t const field_count = 16;

      for (size_t i = 0; i < 9; ++i)
        yac_instance_add_field(
          instance, field_name[i], component_names[comp_idx], grid,
          &(interp_fields[0]), 1, collection_size, timestep_iso8601);
      for (size_t i = 9; i < 15; ++i)
        yac_instance_add_field(
          instance, field_name[i], component_names[comp_idx], grid,
          &(interp_fields[1]), 1, collection_size, timestep_iso8601);

      // two source fields and one target field
      if (comp_idx == 0) {
        for (size_t i = 15; i < field_count; ++i)
          yac_instance_add_field(
            instance, field_name[i], component_names[comp_idx], grid,
            &(interp_fields[0]), 2, collection_size, timestep_iso8601);
      } else {
        for (size_t i = 15; i < field_count; ++i)
          yac_instance_add_field(
            instance, field_name[i], component_names[comp_idx], grid,
            &(interp_fields[0]), 1, collection_size, timestep_iso8601);
      }

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_9.yaml");
      yac_yaml_read_coupling(
        yac_instance_get_couple_config(instance), yaml_filename,
        YAC_YAML_PARSER_DEFAULT);
      free(yaml_filename);

      yac_instance_setup(instance, &grid, 1);

      yac_instance_delete(instance);
      if (rank == 0) unlink(weight_file_name);

      yac_basic_grid_delete(grid);
    }
  }

  { // tests with instance_test_1_10.yaml

    { // first two process define component comp_1 and last defines comp_2
      // configuration file contains a coupling, however only source field
      // is defined

      size_t num_vertices[2] = {2,2};
      int cyclic[2] = {0,0};
      double coordinates_x[3][2] = {{0,1},{1,2},{0.5,1.5}};
      double coordinates_y[3][2] = {{0,1},{0,1},{0,1}};
      yac_int global_cell_ids [3][1] = {{0},{1},{0}};
      yac_int global_corner_ids[3][4] = {{0,1,3,4},{1,2,4,5},{0,1,2,3}};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x[rank], coordinates_y[rank]);
      grid_data.cell_ids = TO_POINTER(global_cell_ids[rank]);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids[rank]);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      char * grid_name[2] = {"grid1", "grid2"};
      struct yac_basic_grid * grid =
        yac_basic_grid_new(grid_name[rank>>1], grid_data);

      // define field only on source/target component
      for (int i = 0; i < 2; ++i) {

        struct yac_instance * instance =
          yac_instance_new(MPI_COMM_WORLD);

        char const * component_names[2] = {"comp_1", "comp_2"};
        yac_instance_def_components(
          instance, &(component_names[rank >> 1]), 1);

        if ((rank >> 1) == i) {

          struct yac_interp_field interp_fields[1];
          interp_fields[0].location = YAC_LOC_CORNER;
          interp_fields[0].coordinates_idx = SIZE_MAX;
          interp_fields[0].masks_idx = SIZE_MAX;

          yac_instance_add_field(
            instance, "field", component_names[rank >> 1], grid,
            interp_fields, 1, collection_size, timestep_iso8601);
        }

      char * yaml_filename =
        strcat(
          strcpy(
            malloc(strlen(argv[1]) + 32), argv[1]), "instance_test_1_10.yaml");
        yac_yaml_read_coupling(
          yac_instance_get_couple_config(instance), yaml_filename,
          YAC_YAML_PARSER_DEFAULT);
        free(yaml_filename);

        yac_instance_setup(instance, &grid, 1);

        yac_instance_delete(instance);
      }

      yac_basic_grid_delete(grid);
    }
  }

  { // test case where multiple target components share the same grid

    size_t num_vertices[2] = {2,2};
    int cyclic[2] = {0,0};
    double coordinates_x[2] = {0,1};
    double coordinates_y[2] = {0,1};
    yac_int global_cell_ids [1] = {0};
    yac_int global_corner_ids[4] = {0,1,2,3};
    int cell_core_mask[1] = {1};

    struct yac_basic_grid_data src_grid_data =
      yac_generate_basic_grid_data_reg_2d_deg(
        num_vertices, cyclic, coordinates_x, coordinates_y);
    src_grid_data.cell_ids = TO_POINTER(global_cell_ids);
    src_grid_data.vertex_ids = TO_POINTER(global_corner_ids);
    src_grid_data.core_cell_mask = TO_POINTER(cell_core_mask);
    struct yac_basic_grid_data tgt_grid_data =
      yac_generate_basic_grid_data_reg_2d_deg(
        num_vertices, cyclic, coordinates_x, coordinates_y);
    tgt_grid_data.cell_ids = TO_POINTER(global_cell_ids);
    tgt_grid_data.vertex_ids = TO_POINTER(global_corner_ids);
    tgt_grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

    char const * src_grid_name = "src_grid";
    char const * tgt_grid_name = "tgt_grid";
    struct yac_basic_grid * src_grid =
      yac_basic_grid_new(src_grid_name, src_grid_data);
    struct yac_basic_grid * tgt_grid =
      yac_basic_grid_new(tgt_grid_name, tgt_grid_data);

    struct yac_instance * instance =
      yac_instance_new(MPI_COMM_WORLD);

    char * src_component_name = "src_comp";
    char tgt_component_name[32];
    char const * component_names[2] = {src_component_name, tgt_component_name};
    sprintf(tgt_component_name, "tgt_comp_%d", rank);
    yac_instance_def_components(instance, component_names, 2);

    struct yac_interp_field interp_fields[1] =
      {{.location = YAC_LOC_CORNER,
        .coordinates_idx = SIZE_MAX,
        .masks_idx = SIZE_MAX}};

    char const * src_field_name = "src_field";
    char tgt_field_name[32];
    sprintf(tgt_field_name, "tgt_field_%d", rank);
    struct coupling_field * src_field =
      yac_instance_add_field(
        instance, src_field_name, src_component_name, src_grid,
        interp_fields, 1, collection_size, timestep_iso8601);
    struct coupling_field * tgt_field =
      yac_instance_add_field(
        instance, tgt_field_name, tgt_component_name, tgt_grid,
        interp_fields, 1, collection_size, timestep_iso8601);

    yac_instance_def_datetime(
      instance, "2008-03-09T16:05:07", "2008-03-10T16:05:07");
    struct yac_interp_stack_config * interp_stack =
      yac_interp_stack_config_new();
    char * coupling_period = strdup(yac_time_to_ISO("60", C_SECOND));
    int do_search_count = 0;
    yac_interp_method_check_add_do_search_callback(
      utest_do_search_callback, &do_search_count, "do_search_key");
    yac_interp_stack_config_add_check(interp_stack, NULL, "do_search_key");
    yac_interp_stack_config_add_nnn(
      interp_stack, YAC_INTERP_NNN_WEIGHTED_DEFAULT,
      YAC_INTERP_NNN_N_DEFAULT, YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT,
      YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT);
    yac_interp_stack_config_add_fixed(interp_stack, -1.0);
    yac_instance_def_couple(
      instance, src_component_name, src_grid_name, src_field_name,
      tgt_component_name, tgt_grid_name, tgt_field_name,
      coupling_period, YAC_REDUCTION_TIME_NONE, interp_stack, 60, 60,
      NULL, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE, 0, 1.0, 0.0, 0,
      NULL, NULL, NULL, NULL, 0);
    yac_interp_stack_config_delete(interp_stack);
    free(coupling_period);

    struct yac_basic_grid * grids[2] = {src_grid, tgt_grid};
    yac_instance_setup(instance, grids, 2);

    // weight should only be calculated once
    if (do_search_count != 1) PUT_ERR("ERROR in yac_instance_setup");

    for (unsigned put_idx = 0;
         put_idx < yac_get_coupling_field_num_puts(src_field); ++put_idx) {

      double *** send_field =
        yac_get_coupling_field_put_op_send_field_acc(src_field, put_idx);
      for (int i = 0; i < 4; ++i) send_field[0][0][i] = (double)i;
      yac_interpolation_execute_put(
        yac_get_coupling_field_put_op_interpolation(
          src_field, put_idx), send_field);
    }

    {
      double recv_field_data[4] = {-1.0, -1.0, -1.0, -1.0};
      double * recv_field = recv_field_data;
      yac_interpolation_execute_get(
        yac_get_coupling_field_get_op_interpolation(tgt_field), &recv_field);

      for (int i = 0; i < 4;++i)
        if (recv_field[i] != (double)i)
          PUT_ERR("ERROR in yac_instance_setup");
    }

    yac_instance_delete(instance);

    yac_basic_grid_delete(src_grid);
    yac_basic_grid_delete(tgt_grid);
  }

  { // test case where multiple source and target components share the same grid

    size_t num_vertices[2] = {2,2};
    int cyclic[2] = {0,0};
    double coordinates_x[2] = {0,1};
    double coordinates_y[2] = {0,1};
    yac_int global_cell_ids [1] = {0};
    yac_int global_corner_ids[4] = {0,1,2,3};
    int cell_core_mask[1] = {1};

    struct yac_basic_grid_data src_grid_data =
      yac_generate_basic_grid_data_reg_2d_deg(
        num_vertices, cyclic, coordinates_x, coordinates_y);
    src_grid_data.cell_ids = TO_POINTER(global_cell_ids);
    src_grid_data.vertex_ids = TO_POINTER(global_corner_ids);
    src_grid_data.core_cell_mask = TO_POINTER(cell_core_mask);
    struct yac_basic_grid_data tgt_grid_data =
      yac_generate_basic_grid_data_reg_2d_deg(
        num_vertices, cyclic, coordinates_x, coordinates_y);
    tgt_grid_data.cell_ids = TO_POINTER(global_cell_ids);
    tgt_grid_data.vertex_ids = TO_POINTER(global_corner_ids);
    tgt_grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

    char const * src_grid_name = "src_grid";
    char const * tgt_grid_name = "tgt_grid";
    struct yac_basic_grid * src_grid =
      yac_basic_grid_new(src_grid_name, src_grid_data);
    struct yac_basic_grid * tgt_grid =
      yac_basic_grid_new(tgt_grid_name, tgt_grid_data);

    struct yac_instance * instance =
      yac_instance_new(MPI_COMM_WORLD);

    char src_component_name[32];
    char tgt_component_name[32];
    char const * component_names[2] = {src_component_name, tgt_component_name};
    sprintf(src_component_name, "src_comp_%d", rank);
    sprintf(tgt_component_name, "tgt_comp_%d", rank);
    yac_instance_def_components(instance, component_names, 2);

    struct yac_interp_field interp_fields[1] =
      {{.location = YAC_LOC_CORNER,
        .coordinates_idx = SIZE_MAX,
        .masks_idx = SIZE_MAX}};

    char const * src_field_name = "src_field";
    char const * tgt_field_name = "tgt_field";
    struct coupling_field * src_field =
      yac_instance_add_field(
        instance, src_field_name, src_component_name, src_grid,
        interp_fields, 1, collection_size, timestep_iso8601);
    struct coupling_field * tgt_field =
      yac_instance_add_field(
        instance, tgt_field_name, tgt_component_name, tgt_grid,
        interp_fields, 1, collection_size, timestep_iso8601);

    yac_instance_def_datetime(
      instance, "2008-03-09T16:05:07", "2008-03-10T16:05:07");
    struct yac_interp_stack_config * interp_stack =
      yac_interp_stack_config_new();
    char * coupling_period = strdup(yac_time_to_ISO("60", C_SECOND));
    int do_search_count = 0;
    yac_interp_method_check_add_do_search_callback(
      utest_do_search_callback, &do_search_count, "do_search_key_2");
    yac_interp_stack_config_add_check(interp_stack, NULL, "do_search_key_2");
    yac_interp_stack_config_add_nnn(
      interp_stack, YAC_INTERP_NNN_WEIGHTED_DEFAULT,
      YAC_INTERP_NNN_N_DEFAULT, YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT,
      YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT);
    yac_interp_stack_config_add_fixed(interp_stack, -1.0);
    yac_instance_def_couple(
      instance, src_component_name, src_grid_name, src_field_name,
      tgt_component_name, tgt_grid_name, tgt_field_name,
      coupling_period, YAC_REDUCTION_TIME_NONE, interp_stack, 60, 60,
      NULL, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE, 0, 1.0, 0.0, 0,
      NULL, NULL, NULL, NULL, 0);
    yac_interp_stack_config_delete(interp_stack);
    free(coupling_period);

    struct yac_basic_grid * grids[2] = {src_grid, tgt_grid};
    yac_instance_setup(instance, grids, 2);

    // weight should only be calculated once
    if (do_search_count != 1) PUT_ERR("ERROR in yac_instance_setup");

    for (unsigned put_idx = 0;
         put_idx < yac_get_coupling_field_num_puts(src_field); ++put_idx) {

      double *** send_field =
        yac_get_coupling_field_put_op_send_field_acc(src_field, put_idx);
      for (int i = 0; i < 4; ++i)
        send_field[0][0][i] = (double)(i + rank * NUM_PROCS);
      yac_interpolation_execute_put(
        yac_get_coupling_field_put_op_interpolation(
          src_field, put_idx), send_field);
    }

    {
      double recv_field_data[4] = {-1.0, -1.0, -1.0, -1.0};
      double * recv_field = recv_field_data;
      yac_interpolation_execute_get(
        yac_get_coupling_field_get_op_interpolation(tgt_field),
        &recv_field);

      for (int i = 0; i < 4;++i)
        if (recv_field[i] != (double)(i + rank * NUM_PROCS))
          PUT_ERR("ERROR in yac_instance_setup");
    }

    yac_instance_delete(instance);

    yac_basic_grid_delete(src_grid);
    yac_basic_grid_delete(tgt_grid);
  }

  { // test case where a single source field is received by three different
    // target fields on the same target component with different collection
    // selections (all, first, last)

    enum {SRC_COLLECTION_SIZE = 4, SRC_RANK = 0, TGT_RANK = 1};
    int is_src = (rank == SRC_RANK);
    int is_tgt = (rank == TGT_RANK);

    // Simple 2x2 grid for each
    size_t num_vertices[2] = {2, 2};
    int cyclic[2] = {0, 0};
    double coordinates_x[2] = {0, 1};
    double coordinates_y[2] = {0, 1};
    yac_int global_cell_ids[1] = {0};
    yac_int global_corner_ids[4] = {0, 1, 2, 3};
    int cell_core_mask[1] = {1};

    struct yac_basic_grid_data grid_data =
      yac_generate_basic_grid_data_reg_2d_deg(
        num_vertices, cyclic, coordinates_x, coordinates_y);
    grid_data.cell_ids = TO_POINTER(global_cell_ids);
    grid_data.vertex_ids = TO_POINTER(global_corner_ids);
    grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

    char const * src_grid_name = "src_grid";
    char const * tgt_grid_name = "tgt_grid";
    struct yac_basic_grid * grid;
    if (is_src || is_tgt) {
      grid = yac_basic_grid_new(
        is_src ? src_grid_name : tgt_grid_name, grid_data);
    } else {
      grid = yac_basic_grid_new("empty_grid", grid_data);
    }

    // Setup: 3 procs, each with its own component and grid
    struct yac_instance *instance = yac_instance_new(MPI_COMM_WORLD);

    char const *component_names[3] = {"src_comp", "tgt_comp", "dummy_comp"};
    yac_instance_def_components(
      instance, &component_names[rank], 1);

    struct yac_interp_field interp_fields[1] =
      {{.location = YAC_LOC_CORNER,
        .coordinates_idx = SIZE_MAX,
        .masks_idx = SIZE_MAX}};

    struct coupling_field * src_field = NULL;
    if (is_src) {
      // Add source field to src_comp
      src_field = yac_instance_add_field(
        instance, "src_field", component_names[0], grid,
        interp_fields, 1, SRC_COLLECTION_SIZE, timestep_iso8601);
    }

    struct coupling_field * tgt_field_all = NULL;
    struct coupling_field * tgt_field_first = NULL;
    struct coupling_field * tgt_field_last = NULL;
    if (is_tgt) {

      // define three different collection selections for target fields
      struct yac_collection_selection * collection_selection_all =
        yac_collection_selection_new(SRC_COLLECTION_SIZE, NULL);
      struct yac_collection_selection * collection_selection_first =
        yac_collection_selection_new(1, (size_t[]){0});
      struct yac_collection_selection * collection_selection_last =
        yac_collection_selection_new(1, (size_t[]){SRC_COLLECTION_SIZE-1});

      // Add three target fields to tgt_comp,
      // each with different collection selection
      tgt_field_all =
        yac_instance_add_field(
          instance, "tgt_field_all", component_names[1], grid,
          interp_fields, 1,
          yac_collection_selection_get_collection_size(
            collection_selection_all), timestep_iso8601);
      tgt_field_first =
        yac_instance_add_field(
          instance, "tgt_field_first", component_names[1], grid,
          interp_fields, 1,
          yac_collection_selection_get_collection_size(
            collection_selection_first), timestep_iso8601);
      tgt_field_last =
        yac_instance_add_field(
          instance, "tgt_field_last", component_names[1], grid,
          interp_fields, 1,
          yac_collection_selection_get_collection_size(
            collection_selection_last), timestep_iso8601);

      // Define datetime and coupling
      yac_instance_def_datetime(
        instance, "2008-03-09T16:05:07", "2008-03-10T16:05:07");
      struct yac_interp_stack_config *interp_stack =
        yac_interp_stack_config_new();
      yac_interp_stack_config_add_nnn(
        interp_stack, YAC_INTERP_NNN_WEIGHTED_DEFAULT,
        1, YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT,
        YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT);
      char *coupling_period = strdup(yac_time_to_ISO("60", C_SECOND));

      // Define three couples, each with different collection selection
      yac_instance_def_couple(
        instance, component_names[0], src_grid_name, "src_field",
        component_names[1], tgt_grid_name, "tgt_field_all",
        coupling_period, YAC_REDUCTION_TIME_NONE, interp_stack, 60, 60,
        NULL, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE, 0, 1.0, 0.0, 0,
        NULL, NULL, NULL, collection_selection_all, 0);
      yac_instance_def_couple(
        instance, component_names[0], src_grid_name, "src_field",
        component_names[1], tgt_grid_name, "tgt_field_first",
        coupling_period, YAC_REDUCTION_TIME_NONE, interp_stack, 60, 60,
        NULL, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE, 0, 1.0, 0.0, 0,
        NULL, NULL, NULL, collection_selection_first, 0);
      yac_instance_def_couple(
        instance, component_names[0], src_grid_name, "src_field",
        component_names[1], tgt_grid_name, "tgt_field_last",
        coupling_period, YAC_REDUCTION_TIME_NONE, interp_stack, 60, 60,
        NULL, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE, 0, 1.0, 0.0, 0,
        NULL, NULL, NULL, collection_selection_last, 0);

      yac_collection_selection_delete(collection_selection_all);
      yac_collection_selection_delete(collection_selection_first);
      yac_collection_selection_delete(collection_selection_last);
      yac_interp_stack_config_delete(interp_stack);
      free(coupling_period);
    }

    // Setup instance
    // (includes weight calculation and setting up of exchange patterns)
    yac_instance_setup(instance, &grid, 1);

    // Only source
    if (is_src) {
      for (unsigned put_idx = 0;
           put_idx < yac_get_coupling_field_num_puts(src_field); ++put_idx) {
      double ***send_field =
        yac_get_coupling_field_put_op_send_field_acc(src_field, put_idx);
      for (size_t i = 0; i < SRC_COLLECTION_SIZE; ++i) {
        for (size_t j = 0; j < 4; ++j) {
          send_field[i][0][j] = (double)(i * 4 + j);
        }
      }
      yac_interpolation_execute_put(
        yac_get_coupling_field_put_op_interpolation(src_field, put_idx),
        send_field);
      }
    }

    // Only target
    if (is_tgt) {
      // ALL: should receive whole source collection
      double recv_field_all[SRC_COLLECTION_SIZE][4];
      double *recv_ptr_all[SRC_COLLECTION_SIZE];
      for (size_t i = 0; i < SRC_COLLECTION_SIZE; ++i) {
        for (size_t j = 0; j < 4; ++j) {
          recv_field_all[i][j] = -1.0;
        }
        recv_ptr_all[i] = recv_field_all[i];
      }
      yac_interpolation_execute_get(
        yac_get_coupling_field_get_op_interpolation(tgt_field_all),
        recv_ptr_all);
      for (size_t i = 0; i < SRC_COLLECTION_SIZE; ++i) {
        for (int j = 0; j < 4; ++j) {
          if (recv_field_all[i][j] != (double)(i * 4 + j))
            PUT_ERR("ERROR in tgt_field_all");
        }
      }

      // FIRST: should receive first entry from the source collection
      double recv_field_first[4] = {-1.0, -1.0, -1.0, -1.0};
      double *recv_ptr_first = recv_field_first;
      yac_interpolation_execute_get(
        yac_get_coupling_field_get_op_interpolation(tgt_field_first),
        &recv_ptr_first);
      for (int i = 0; i < 4; ++i){
        if (recv_field_first[i] != (double)i)
          PUT_ERR("ERROR in tgt_field_first");
      }

      // LAST: should receive last entry from the source collection
      double recv_field_last[4] = {-1.0, -1.0, -1.0, -1.0};
      double *recv_ptr_last = recv_field_last;
      yac_interpolation_execute_get(
        yac_get_coupling_field_get_op_interpolation(tgt_field_last),
        &recv_ptr_last);
      for (int i = 0; i < 4; ++i) {
        if (recv_field_last[i] != (double)((SRC_COLLECTION_SIZE - 1) * 4 + i))
          PUT_ERR("ERROR in tgt_field_last");
      }
    }

    yac_instance_delete(instance);
    yac_basic_grid_delete(grid);
  }

    { // test for yac_instance_def_sync_comps
      // * each of the three process defines its own component
      // * each component adds one field
      // * the first two components synchronise definitions

      char const *comp_names[3] = {"comp_0", "comp_1", "comp_2"};
      char const *grid_names[3] = {"grid_0", "grid_1", "grid_2"};
      char const *field_names[3] = {"field_0", "field_1", "field_2"};
      struct yac_instance *instance = yac_instance_new(MPI_COMM_WORLD);

      // Each process defines its own component
      yac_instance_def_components(instance, &comp_names[rank], 1);

      // Each process defines a simple 2x2 grid
      size_t num_vertices[2] = {2, 2};
      int cyclic[2] = {0, 0};
      double coordinates_x[2] = {0, 1};
      double coordinates_y[2] = {0, 1};
      yac_int global_cell_ids[1] = {0};
      yac_int global_corner_ids[4] = {0, 1, 2, 3};
      int cell_core_mask[1] = {1};

      struct yac_basic_grid_data grid_data =
        yac_generate_basic_grid_data_reg_2d_deg(
          num_vertices, cyclic, coordinates_x, coordinates_y);
      grid_data.cell_ids = TO_POINTER(global_cell_ids);
      grid_data.vertex_ids = TO_POINTER(global_corner_ids);
      grid_data.core_cell_mask = TO_POINTER(cell_core_mask);

      struct yac_basic_grid *grid =
        yac_basic_grid_new(grid_names[rank], grid_data);

      struct yac_interp_field interp_fields[1] = {
        {.location = YAC_LOC_CORNER,
         .coordinates_idx = SIZE_MAX,
         .masks_idx = SIZE_MAX}};

      yac_instance_add_field(
        instance, field_names[rank], comp_names[rank], grid,
        interp_fields, 1, collection_size, timestep_iso8601);

      for (int test_idx = 0; test_idx < 3; ++test_idx) {

        switch (test_idx) {

          default:
          case (0): {
            // no synchronisation in the first iteration
            break;
          }
          case (1): {
            // sychronisation between first two components in second iteration
            if (rank < 2){
              yac_instance_sync_def_comps(instance, &(comp_names[0]), 2);
            }
            break;
          }
          case (2): {
            // sychronisation between last two components in theird iteration
            if (rank > 0) {
              yac_instance_sync_def_comps(instance, &(comp_names[1]), 2);
            }
            break;
          }
        }

        // get couple_config
        struct yac_couple_config *couple_config =
          yac_instance_get_couple_config(instance);

        // Check for "known" fields in the couple_config
        int found_field[3];
        for (size_t i = 0; i < 3; ++i) {
          size_t comp_idx =
            yac_couple_config_get_component_idx(couple_config, comp_names[i]);
          switch (yac_couple_config_get_num_fields(couple_config, comp_idx)) {
            case (0):
              found_field[i] = 0;
              break;
            case (1):
              if (strcmp(
                    field_names[i],
                    yac_couple_config_get_field_name(couple_config, i, 0))) {
                      PUT_ERR("ERROR in yac_instance_sync_def_comps");
              } else {
                found_field[i] = 1;
              }
              break;
            default:
              PUT_ERR("ERROR in yac_instance_sync_def_comps");
              break;
          }
        }

        // Check results
        {
          int ref_found_field[3][3][3] = {{{1,0,0},{0,1,0},{0,0,1}},
                                          {{1,1,0},{1,1,0},{0,0,1}},
                                          {{1,1,0},{1,1,1},{1,1,1}}};
          for (size_t i = 0; i < 3; ++i) {
            if (ref_found_field[test_idx][rank][i] != found_field[i]) {
              PUT_ERR("ERROR in yac_instance_def_sync_comps");
            }
          }
        }
      } // for test_idx

      yac_instance_setup(instance, &grid, 1);

      yac_instance_delete(instance);
      yac_basic_grid_delete(grid);
    }

  xt_finalize();
  MPI_Finalize();

  return TEST_EXIT_CODE;
}

static void utest_compute_weights_callback(
  double const tgt_coords[3], int src_cell_id, size_t src_cell_idx,
  int const ** global_results_points, double ** result_weights,
  size_t * result_count, void * user_data) {

  UNUSED(tgt_coords);
  UNUSED(src_cell_id);
  UNUSED(src_cell_idx);
  UNUSED(user_data);

  for (size_t i = 0; i < 2; ++i) {
    global_results_points[i] = NULL;
    result_weights[i] = NULL;
    result_count[i] = 0;
  }
}

static void utest_do_search_callback(
  yac_int const * global_ids, double const (*coordinates_xyz)[3],
  size_t count, void * user_data) {

  UNUSED(global_ids);
  UNUSED(coordinates_xyz);
  UNUSED(count);

  int * call_count = user_data;
  *call_count += 1;
}
