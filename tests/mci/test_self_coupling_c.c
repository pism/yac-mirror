// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>
#include <stdio.h>

#include "tests.h"
#include "yac.h"

/** \file test_self_coupling_c.c
 *  \test
 * Regression test for a self-coupling bug in generate_interpolations()
 * (src/mci/instance.c).
 *
 * When both sides of a grid pair share the same name and the local process
 * does not own that grid, get_basic_grid() used to be called twice, returning
 * two distinct yac_basic_grid_empty_new() pointers. yac_dist_grid_pair_new()
 * then aborted with "both grids use that same name but point to different
 * basic grids".
 *
 * Layout (2 MPI processes):
 *   rank 0 - comp_a: owns grid_a; fields src_field, tgt_field
 *   rank 1 - comp_b: owns grid_b (no coupled fields; its presence forces
 *             all ranks to participate in yac_cenddef(), which is where
 *             the bug triggered on rank 1)
 *
 * Coupling:
 *   self-coupling: (comp_a, grid_a, src_field) -> (comp_a, grid_a, tgt_field)
 */

#define YAC_RAD (0.01745329251994329576923690768489) // M_PI / 180

int main(void) {

  yac_cinit();
  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
  yac_cdef_datetime("2000-01-01T00:00:00", "2001-01-01T00:00:00");

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

  if (comm_size != 2) {
    if (comm_rank == 0)
      fputs("This test requires exactly 2 MPI processes\n", stderr);
    yac_cfinalize();
    return TEST_EXIT_CODE;
  }

  int is_comp_b = (comm_rank == 1);

  int comp_id;
  yac_cdef_comp(is_comp_b ? "comp_b" : "comp_a", &comp_id);

  enum { NX = 3, NY = 3, NUM_CELLS = NX * NY };
  double x_verts[NX + 1], y_verts[NY + 1];
  double x_cells[NX],     y_cells[NY];
  for (int i = 0; i <= NX; ++i) x_verts[i] = (double)i * YAC_RAD;
  for (int j = 0; j <= NY; ++j) y_verts[j] = (double)j * YAC_RAD;
  for (int i = 0; i < NX;  ++i) x_cells[i] = (0.5 + i) * YAC_RAD;
  for (int j = 0; j < NY;  ++j) y_cells[j] = (0.5 + j) * YAC_RAD;

  int grid_id, point_id;
  yac_cdef_grid_reg2d(
    is_comp_b ? "grid_b" : "grid_a",
    (int[2]){NX + 1, NY + 1}, (int[2]){0, 0},
    x_verts, y_verts, &grid_id);
  yac_cdef_points_reg2d(
    grid_id, (int[2]){NX, NY}, YAC_LOCATION_CELL,
    x_cells, y_cells, &point_id);

  int src_field_id = -1, tgt_field_id = -1;
  if (!is_comp_b) {
    yac_cdef_field(
      "src_field", comp_id, &point_id, 1, 1, "1",
      YAC_TIME_UNIT_SECOND, &src_field_id);
    yac_cdef_field(
      "tgt_field", comp_id, &point_id, 1, 1, "1",
      YAC_TIME_UNIT_SECOND, &tgt_field_id);
  }

  int interp_stack;
  yac_cget_interp_stack_config(&interp_stack);
  yac_cadd_interp_stack_config_nnn(interp_stack, YAC_NNN_AVG, 1, 0.0, 0.0);
  yac_cdef_couple(
    "comp_a", "grid_a", "src_field",
    "comp_a", "grid_a", "tgt_field",
    "1", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_NONE,
    interp_stack, 0, 0);
  yac_cfree_interp_stack_config(interp_stack);

  // Before the fix this aborted on rank 1 with:
  // "both grids use that same name but point to different basic grids"
  yac_cenddef();

  if (!is_comp_b) {
    double src_data[NUM_CELLS], tgt_data[NUM_CELLS];
    for (int i = 0; i < NUM_CELLS; ++i) {
      src_data[i] = (double)i;
      tgt_data[i] = -1.0;
    }
    int send_info, recv_info, ierr;
    yac_cexchange_(
      src_field_id, tgt_field_id, 1,
      src_data, tgt_data, &send_info, &recv_info, &ierr);
    if (send_info != YAC_ACTION_COUPLING)
      PUT_ERR("wrong send_info in self-coupling exchange");
    if (recv_info != YAC_ACTION_COUPLING)
      PUT_ERR("wrong recv_info in self-coupling exchange");
    if (ierr)
      PUT_ERR("error in self-coupling exchange");
    for (int i = 0; i < NUM_CELLS; ++i)
      if (tgt_data[i] != src_data[i])
        PUT_ERR("wrong value in self-coupled tgt_field");
  }

  yac_cfinalize();

  return TEST_EXIT_CODE;
}
