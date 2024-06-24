// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @brief Initializes cube grid data and registers it with YAC.
 *
 * @param[in]  comp_id         The component ID.
 * @param[in]  n_cube          The edge length of the cube.
 * @param[out] cell_point_id   Pointer to the cell point ID.
 * @param[out] corner_point_id Pointer to the corner point ID.
 * @remark The global number of cells is `6 * n_cube ^ 2`.
 */
void init_cube(
  int comp_id, size_t n_cube, int * cell_point_id, int * corner_point_id);
