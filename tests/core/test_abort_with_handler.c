// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <setjmp.h>
#include <string.h>

#include <mpi.h>

#include "tests.h"
#include "ppm/core.h"

/** \file test_abort_with_handler.c
 * \test
 * This test checks that yac_abort_with_handler calls the given abort
 * handler with the default communicator and not the currently set one.
 */

static jmp_buf utest_jmp_env;

static int utest_handler_called;
static MPI_Comm utest_comm;
static char const * utest_msg;
static char const * utest_source;
static int utest_line;

static void utest_handler(
  MPI_Comm comm, const char * msg, const char * source, int line)
  __attribute__((noreturn));
static void utest_set_handler(
  MPI_Comm comm, const char * msg, const char * source, int line)
  __attribute__((noreturn));

static void utest_handler(
  MPI_Comm comm, const char * msg, const char * source, int line) {

  utest_handler_called = 1;
  utest_comm = comm;
  utest_msg = msg;
  utest_source = source;
  utest_line = line;
  longjmp(utest_jmp_env, 1);
}

// Installed as the currently set abort handler; yac_abort_with_handler must
// not call it.
// GCOVR_EXCL_START
static void utest_set_handler(
  MPI_Comm comm, const char * msg, const char * source, int line) {

  UNUSED(comm);
  UNUSED(msg);
  UNUSED(source);
  UNUSED(line);
  PUT_ERR("ERROR: currently set abort handler was called");
  longjmp(utest_jmp_env, 1);
}
// GCOVR_EXCL_STOP

static void utest_check(MPI_Comm ref_comm, char const * test_name) {

  char const * ref_msg = "reference message";
  char const * ref_source = "reference source";
  int const ref_line = 42;

  utest_handler_called = 0;
  utest_comm = MPI_COMM_NULL;
  utest_msg = NULL;
  utest_source = NULL;
  utest_line = -1;

  if (!setjmp(utest_jmp_env))
    yac_abort_with_handler(
      utest_handler, ref_msg, ref_source, ref_line);

  if (!utest_handler_called)
    PUT_ERR_F("ERROR in %s: given handler was not called", test_name);
  if (utest_comm != ref_comm)
    PUT_ERR_F("ERROR in %s: wrong communicator", test_name);
  if ((utest_msg == NULL) || strcmp(utest_msg, ref_msg))
    PUT_ERR_F("ERROR in %s: wrong message", test_name);
  if ((utest_source == NULL) || strcmp(utest_source, ref_source))
    PUT_ERR_F("ERROR in %s: wrong source", test_name);
  if (utest_line != ref_line)
    PUT_ERR_F("ERROR in %s: wrong line", test_name);
}

int main(void) {

  MPI_Init(NULL, NULL);

  yac_set_abort_handler(utest_set_handler);

  utest_check(MPI_COMM_WORLD, "default communicator");

  MPI_Comm comm;
  MPI_Comm_dup(MPI_COMM_WORLD, &comm);

  yac_set_default_comm(comm);
  utest_check(comm, "communicator set with yac_set_default_comm");

  yac_set_default_comm(MPI_COMM_WORLD);
  yac_restore_default_abort_handler();

  MPI_Comm_free(&comm);

  MPI_Finalize();

  return TEST_EXIT_CODE;
}
