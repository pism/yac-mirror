// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>

#include "tests.h"
#include "yac.h"
#include "yac_mpi.h"
#include "yac_mpi_internal.h"

/** \file test_init_comm_final_2_c.c
 *  \test
 * Tests the internal MPI reference counting of yac_cinit_comm_instance in
 * case MPI was initialised by YAC.
 *
 * A first instance initialises MPI and is cleaned up again, while the core
 * interface holds its own reference to MPI. A second instance is then
 * initialised with a user communicator and cleaned up.
 *
 * The core user holds the internal communication buffer throughout. If
 * yac_cinit_comm_instance does not take its own reference, the cleanup of
 * the second instance drops the last but one reference and aborts,
 * because the buffer is still in use.
 */

static void use_instance(int yac_id) {
  int comp_id;
  yac_cdef_comp_instance(yac_id, "comp_a", &comp_id);
  yac_cenddef_instance(yac_id);
}

int main(void) {

  int mpi_initialized, mpi_finalized;

  // MPI has to be initialised by YAC, so it must not be running yet
  MPI_Initialized(&mpi_initialized);
  if (mpi_initialized) PUT_ERR("ERROR: MPI initialised before YAC");

  // first instance: initialises MPI (reference count: 1)
  int yac_id;
  yac_cinit_instance(&yac_id);

  MPI_Initialized(&mpi_initialized);
  if (!mpi_initialized) PUT_ERR("ERROR: YAC did not initialise MPI");

  // core user takes its own reference to MPI (reference count: 2)
  yac_mpi_init();

  // the core user occupies the internal communication buffer until it
  // releases its reference; yac_mpi_cleanup aborts if the last reference
  // is dropped while the buffer is still in use
  size_t * sendcounts, * recvcounts, * sdispls, * rdispls;
  yac_get_comm_buffers(
    1, &sendcounts, &recvcounts, &sdispls, &rdispls, MPI_COMM_WORLD);

  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);

  // cleanup of the first instance must neither finalise MPI nor free the
  // buffer, since the core user still holds a reference
  // (reference count: 1)
  use_instance(yac_id);
  yac_ccleanup_instance(yac_id);

  // second instance on a user communicator, which takes its own reference
  // (reference count: 2); the instance works on its own copy of the
  // communicator, so the user communicator can be freed right away
  MPI_Comm user_comm;
  MPI_Comm_dup(MPI_COMM_WORLD, &user_comm);
  yac_cinit_comm_instance(user_comm, &yac_id);
  MPI_Comm_free(&user_comm);

  // cleanup of the second instance drops its reference (reference count: 1);
  // without its own reference, this would drop the reference of the core
  // user instead and abort because the buffer is still in use
  use_instance(yac_id);
  yac_ccleanup_instance(yac_id);

  MPI_Finalized(&mpi_finalized);
  if (mpi_finalized) PUT_ERR("ERROR: MPI finalised by instance cleanup");

  // core user releases the buffer and its reference (reference count: 0);
  // since YAC initialised MPI, this also finalises MPI
  yac_free_comm_buffers(sendcounts, recvcounts, sdispls, rdispls);
  yac_mpi_finalize();

  MPI_Finalized(&mpi_finalized);
  if (!mpi_finalized) {
    PUT_ERR("ERROR: MPI was initialised by YAC but not finalised");
    MPI_Finalize();
  }

  return TEST_EXIT_CODE;
}
