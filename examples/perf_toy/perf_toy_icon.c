// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "perf_toy_icon.h"
#include "perf_toy_common.h"

void init_icon(
  int comp_id, char const * icon_grid_filename,
  int * cell_point_id, int * corner_point_id) {

  // initialize grid data and register it with YAC
  init_grid(
    comp_id, "icon_grid", icon_grid_filename, cell_point_id, corner_point_id);
}
