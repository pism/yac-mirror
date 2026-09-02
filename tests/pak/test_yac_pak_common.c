// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <mpi.h>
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
  fclose(f);
  return (count > 0) ? count - 1 : 0;
}
