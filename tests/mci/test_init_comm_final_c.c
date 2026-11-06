// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <mpi.h>
#include <yaxt.h>

#include "tests.h"
#include "yac.h"

/** \file test_init_comm_final_c.c
 *  \test
 * Tests that yac_cinit_comm_instance properly balances the internal
 * MPI reference count.
 *
 * Each sub-test defines a component and calls enddef to trigger MPI
 * collective operations.
 * Without balanced reference counting, yac_ccleanup_instance /
 * yac_cfinalize_instance / yac_cfinalize leave a stale internal
 * reference count behind, which the last sub-test detects, because
 * the new instance then does not re-initialise yaxt.
 */

static void use_instance(int yac_id) {
  int comp_id;
  yac_cdef_comp_instance(yac_id, "comp_a", &comp_id);
  yac_cenddef_instance(yac_id);
}

int main(void) {

  MPI_Init(NULL, NULL);

  int size;
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (size != 2) {
    PUT_ERR("ERROR: need exactly 2 processes");
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);

  MPI_Comm yac_comm;
  MPI_Comm_dup(MPI_COMM_WORLD, &yac_comm);

  { // cleanup followed by re-init
    int yac_id;
    yac_cinit_comm_instance(yac_comm, &yac_id);
    use_instance(yac_id);
    yac_ccleanup_instance(yac_id);
  }

  { // second instance after cleanup
    int yac_id;
    yac_cinit_comm_instance(yac_comm, &yac_id);
    use_instance(yac_id);
    yac_cfinalize_instance(yac_id);
  }

  { // two simultaneous instances finalized in order; without the
    // yac_mpi_cleanup in yac_cfinalize_instance for non-last
    // instances, the first finalize does not decrement init_count
    // and the last cleanup skips freeing the comm_buffer
    xt_initialize(yac_comm);
    int yac_id1, yac_id2;
    yac_cinit_comm_instance(yac_comm, &yac_id1);
    yac_cinit_comm_instance(yac_comm, &yac_id2);
    use_instance(yac_id1);
    yac_cfinalize_instance(yac_id1);
    yac_cfinalize_instance(yac_id2);
    xt_finalize();
  }

  { // default instance finalized while another instance is still active;
    // without the yac_mpi_cleanup in yac_cfinalize for non-last
    // instances, yac_cfinalize does not drop its reference
    xt_initialize(yac_comm);
    int yac_id;
    yac_cinit_comm(yac_comm);
    yac_cinit_comm_instance(yac_comm, &yac_id);
    use_instance(yac_cget_default_instance_id());
    yac_cfinalize();
    if (yac_cdefault_instance_defined())
      PUT_ERR("ERROR: default instance still defined after yac_cfinalize");
    yac_cfinalize_instance(yac_id);
    xt_finalize();
  }

  { // all previous instances have been finalized and yaxt was finalized by
    // the user, hence a new instance has to re-initialise yaxt; if any of
    // the finalize calls above did not drop its reference, the stale yaxt
    // reference count prevents this
    int yac_id;
    yac_cinit_comm_instance(yac_comm, &yac_id);
    if (!xt_initialized() || xt_finalized()) {
      PUT_ERR("ERROR: yaxt not re-initialised by new instance");
    } else {
      use_instance(yac_id);
    }
    yac_cfinalize_instance(yac_id);
  }

  MPI_Comm_free(&yac_comm);
  MPI_Finalize();

  return TEST_EXIT_CODE;
}
