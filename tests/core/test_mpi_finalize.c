// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdio.h>
#include <string.h>
#include <mpi.h>
#include "tests.h"
#include "test_expect_abort.h"
#include "yac_mpi.h"

/** \file test_mpi_finalize.c
 *  \test
 * Checks the reference counting of yac_mpi_init, yac_mpi_cleanup, and
 * yac_mpi_finalize. Each scenario finalises MPI and therefore runs in its own
 * process; the scenario is selected by the first argument:
 * - yac:       MPI initialised by YAC, finalised with the last reference,
 *              surplus yac_mpi_finalize is a no-op
 * - cleanup:   yac_mpi_finalize after the last reference was released by
 *              yac_mpi_cleanup (as in yac_cinit, yac_ccleanup, yac_cfinalize)
 * - user:      MPI initialised by the user is not finalised by YAC
 * - unmatched: yac_mpi_cleanup without a matching yac_mpi_init aborts
 */

static int mpi_is_finalized(void) {
  int flag;
  MPI_Finalized(&flag);
  return flag;
}

static int mpi_is_initialized(void) {
  int flag;
  MPI_Initialized(&flag);
  return flag;
}

static void test_mpi_initialised_by_yac(void) {

  yac_mpi_init();
  if (!mpi_is_initialized()) {
    PUT_ERR("ERROR: yac_mpi_init did not initialise MPI\n");
  }
  yac_mpi_init();

  yac_mpi_finalize();
  if (mpi_is_finalized()) {
    PUT_ERR("ERROR: MPI finalised while a reference is still held\n");
  }

  yac_mpi_finalize();
  if (!mpi_is_finalized()) {
    PUT_ERR("ERROR: MPI not finalised with the last reference\n");
  }

  // a second MPI_Finalize would abort
  yac_mpi_finalize();
}

static void test_finalize_after_cleanup(void) {

  yac_mpi_init();
  yac_mpi_cleanup();
  if (mpi_is_finalized()) {
    PUT_ERR("ERROR: MPI finalised by yac_mpi_cleanup\n");
  }

  yac_mpi_finalize();
  if (!mpi_is_finalized()) {
    PUT_ERR("ERROR: MPI not finalised after yac_mpi_cleanup\n");
  }
}

static void test_mpi_initialised_by_user(void) {

  MPI_Init(NULL, NULL);

  yac_mpi_init();
  yac_mpi_init();
  yac_mpi_finalize();
  yac_mpi_finalize();
  yac_mpi_finalize();
  if (mpi_is_finalized()) {
    PUT_ERR("ERROR: YAC finalised MPI initialised by the user\n");
  }

  // the reference count did not drop below zero
  yac_mpi_init();
  yac_mpi_cleanup();

  MPI_Finalize();
}

static void test_unmatched_cleanup(void) {

  MPI_Init(NULL, NULL);

  int test_failed;
  YAC_TEST_EXPECT_ABORT_SERIAL(
    test_failed, YAC_TEST_ABORT_EXPECTED,
    "yac_mpi_cleanup called without matching yac_mpi_init",
    yac_mpi_cleanup());
  if (test_failed) {
    INC_ERR;
  }

  MPI_Finalize();
}

int main(int argc, char ** argv) {

  if (argc != 2) {
    PUT_ERR("ERROR: missing scenario argument\n");
    return TEST_EXIT_CODE;
  }

  char const * scenario = argv[1];
  if (!strcmp(scenario, "yac")) {
    test_mpi_initialised_by_yac();
  } else if (!strcmp(scenario, "cleanup")) {
    test_finalize_after_cleanup();
  } else if (!strcmp(scenario, "user")) {
    test_mpi_initialised_by_user();
  } else if (!strcmp(scenario, "unmatched")) {
    test_unmatched_cleanup();
  } else {
    PUT_ERR("ERROR: unknown scenario\n");
  }

  return TEST_EXIT_CODE;
}
