// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <mpi.h>

#include "io_utils.h"
#include "tests.h"
#include "yac_pak_file.h"
#include "test_yac_pak_common.h"

void utest_clear_trace_env(void) {

  unsetenv("YAC_PAK_TRACE");
  unsetenv("YAC_PAK_TRACE_LEVEL");
  unsetenv("YAC_PAK_TRACE_DIR");
  unsetenv("YAC_PAK_TRACE_SETUP");
  unsetenv("YAC_PAK_TRACE_CAPACITY");
  unsetenv("YAC_PAK_TRACE_STRIDE");
  unsetenv("YAC_PAK_TRACE_AUTOFLUSH");
  unsetenv("YAC_PAK_TRACE_FLUSH_TIME");
  unsetenv("YAC_PAK_TRACE_CONFIG");
  unsetenv("YAC_PAK_TRACE_WRITE_MODE");
  unsetenv("YAC_PAK_TRACE_VERBOSE");

  MPI_Barrier(MPI_COMM_WORLD);
}

int utest_count_data_lines(char const *path) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  int count = 0;
  char line[1024];
  while (fgets(line, sizeof(line), f)) {
    if (line[0] != '#' && line[0] != '\n' && line[0] != '\r')
      count++;
  }
  yac_pak_file_close(f, path);
  return (count > 0) ? count - 1 : 0;
}

/* yac_file_contains aborts on a file that is not there, which in a test
 * skips the cleanup of the case it fails in: the trace directory stays
 * behind, yac_pak_new gives the next case that asks for it a numeric suffix
 * instead, and the case after the failing one then reports a file of its own
 * as missing. Report the absence and carry on, so that a failure stays where
 * it happened. A needle is never found in a file that does not exist, hence
 * the 0. */
int utest_file_contains(char const *path, char const *needle) {

  if (!yac_file_exists(path)) {
    PUT_ERR_F("  FAIL: file \"%s\" does not exist", path);
    return 0;
  }
  return yac_file_contains(path, needle);
}
