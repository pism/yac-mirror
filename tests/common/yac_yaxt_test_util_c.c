// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>

#include <yaxt.h>

/** \file yac_yaxt_test_util_c.c
 *  \test
 * Test-only helpers that initialise/finalise yaxt directly, bypassing YAC's
 * internal yaxt bookkeeping.
 *
 * Multi-instance MCI tests (and processes that never call yac_init) have to
 * initialise yaxt themselves on the global communicator; see the assertion in
 * yac_yaxt_init (src/core/yac_mpi.c). These wrappers let the Fortran tests do
 * that through the yaxt C API, so that YAC itself does not depend on the yaxt
 * Fortran bindings.
 */

void yac_test_yaxt_init_f2c(MPI_Fint comm) {
  xt_initialize(MPI_Comm_f2c(comm));
}

void yac_test_yaxt_finalize(void) {
  xt_finalize();
}
