// SPDX-FileCopyrightText: Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * hello world program; we are actually interested in testing correct
 * functioning of #include "..." if YAC was installed under `--prefix`
 */

#include "yac_core.h"
#include "yac_config.h"

int main (int argc, char *argv[]) {
  // dummy function call to ensure linking works
  char const * loc_str = yac_loc2str(YAC_LOC_CELL);
  return 0;
}
