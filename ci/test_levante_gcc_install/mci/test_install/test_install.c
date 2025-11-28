// SPDX-FileCopyrightText: Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * hello world program; we are actually interested in testing correct
 * functioning of #include "..." if YAC was installed under `--prefix`
 */

#include "yac.h"
#include "yac_utils.h"

#include <stdio.h>

int main (int argc, char *argv[]) {
  // dummy function call to ensure linking works
  printf("YAC version: %s\n", yac_cget_version());
  return 0;
}
