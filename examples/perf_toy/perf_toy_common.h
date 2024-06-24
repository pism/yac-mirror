// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>

/**
 * @brief Starts a timer and returns a pointer to the timer data.
 *
 * @param[in] comm The MPI communicator.
 * @param[in] fmt  The format string for the timer label.
 * @param[in] ...  Additional arguments for the format string.
 * @return A pointer to the timer data.
 */
void * start_timer(MPI_Comm comm, char const * fmt, ...);

/**
 * @brief Stops the timer and prints the timing results.
 *
 * @param[in] timer A pointer to the timer data.
 * @remark This is a collective operation for all processes in the communicator
 *         used to start the timer.
 * @remark The timing results are printed to stderr by the root process of the
 *         communicator.
 */
void stop_timer(void * timer);

/**
 * @brief Initializes grid data and registers it with YAC.
 *
 * @param[in]  comp_id         The component ID.
 * @param[in]  grid_name       The name of the grid.
 * @param[in]  grid_filename   The filename of the grid.
 * @param[out] cell_point_id   Pointer to the cell center point ID.
 * @param[out] corner_point_id Pointer to the corner point ID.
 * @remark Supports all grid files that can be read by
 *         \ref yac_read_icon_grid_information_parallel
 * @remark The grid file is read by and decomposed among all processes of the
 *         component communicator.
 */
void init_grid(
  int comp_id, char const * grid_name, char const * grid_filename,
  int * cell_point_id, int * corner_point_id);