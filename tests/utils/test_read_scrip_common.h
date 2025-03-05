// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef TEST_READ_SCRIP_COMMON_H

void write_dummy_grid_file(
  char * grid_name, char * grid_filename, char * mask_filename,
  int with_corners, size_t num_lon, size_t num_lat,
  double lon_range[2], double lat_range[2]);

#endif // TEST_READ_SCRIP_COMMON_H
