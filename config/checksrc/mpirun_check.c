// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/* run-time settings/expectations for configure-time checks
 * acx_mpi_job_count=1
 * Program to check if mpirun works
 */

#include <mpi.h>

int main (void) {

  MPI_Init(NULL, NULL);

  MPI_Finalize();

  return EXIT_SUCCESS;
}
