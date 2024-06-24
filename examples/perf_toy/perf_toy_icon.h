// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @brief Initializes ICON grid data and registers it with YAC.
 *
 * @param[in]  comp_id            The component ID.
 * @param[in]  icon_grid_filename The filename of the ICON grid.
 * @param[out] cell_point_id      Pointer to the cell point ID.
 * @param[out] corner_point_id    Pointer to the corner point ID.
 */
void init_icon(
  int comp_id, char const * icon_grid_filename,
  int * cell_point_id, int * corner_point_id);
