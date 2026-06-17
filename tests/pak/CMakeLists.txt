# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

set(YAC_TEST_DEFAULT_LABELS "pak")
set(YAC_TEST_DEFAULT_LINK yac_pak)

yac_add_test(NAME "test_yac_pak_basic")
yac_add_test(
  NAME "test_yac_pak_tracing"
  MPI_PROCS 4
)
yac_add_test(
  NAME "test_yac_pak_mci"
  LINK tests_common yac_pak yac_mci
  MPI_PROCS 2
)
