// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include <mpi.h>

#include "utils_common.h"
#include "grids/grid_cell.h"
#include "grids/basic_grid_data.h"

#define TO_POINTER(a) (utest_to_pointer(&a, sizeof(a)))

struct yac_grid_cell utest_generate_cell_deg(
  double * lon, double * lat, enum yac_edge_type * edge_type,
  size_t num_corners);
struct yac_grid_cell utest_generate_cell_rad(
  double * lon, double * lat, enum yac_edge_type * edge_type,
  size_t num_corners);
struct yac_grid_cell utest_generate_cell_3d(
  yac_coordinate_pointer coords, enum yac_edge_type * edge_type,
  size_t num_corners);
int utest_intersect(enum yac_edge_type edge_type_a,
              double lon_a, double lat_a, double lon_b, double lat_b,
              enum yac_edge_type edge_type_b,
              double lon_c, double lat_c, double lon_d, double lat_d,
              double * intersection);
void * utest_to_pointer(void * data, size_t size_data);
int utest_double_are_equal(double a, double b);
int utest_double_are_unequal(double a, double b);
void utest_set_even_io_rank_list(MPI_Comm comm);
void utest_clear_yac_io_env();
void utest_check_basic_grid_data(
  struct yac_basic_grid_data grid_a, struct yac_basic_grid_data grid_b,
  char const * grid_name);

#endif // TEST_COMMON_H

