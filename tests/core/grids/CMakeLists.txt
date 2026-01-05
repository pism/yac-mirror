# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

list(APPEND YAC_TEST_DEFAULT_LABELS "core/grids")
list(APPEND YAC_TEST_DEFAULT_LINK yac_utils)

yac_add_test(NAME test_basic_grid)
yac_add_test(NAME test_basic_grid_data)
yac_add_test(NAME test_dist_grid_utils)
yac_add_test(
  NAME test_basic_grid_parallel
  LINK tests_file_common yaxt::yaxt_c
  MPI_PROCS 3
)
yac_add_test(
  NAME test_dist_grid_pair_parallel
  LINK yaxt::yaxt_c NetCDF::NetCDF_C
  MPI_PROCS 17
)
