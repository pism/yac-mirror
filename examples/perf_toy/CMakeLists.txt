# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

if(YAC_ENABLE_MCI)
  add_library(
    perf_toy_common OBJECT perf_toy_common.c perf_toy_cube.c perf_toy_icon.c
  )
  target_link_libraries(
    perf_toy_common PRIVATE MPI::MPI_C yaxt::yaxt_c yac_mci yac_core yac_utils
  )

  add_executable(perf_toy.x perf_toy_main.c)
  target_link_libraries(perf_toy.x yac_mci yac_utils perf_toy_common)
endif()

configure_file(
  perf_toy.sh.in
  perf_toy.sh
  @ONLY
  FILE_PERMISSIONS
  OWNER_READ
  OWNER_WRITE
  OWNER_EXECUTE
  GROUP_READ
  GROUP_EXECUTE
  WORLD_READ
  WORLD_EXECUTE
)

add_test(NAME perf_toy COMMAND perf_toy.sh)
set_tests_properties(
  perf_toy
  PROPERTIES LABELS
             examples
             PROCESSORS
             4
             SKIP_RETURN_CODE
             77
             ENVIRONMENT
             "OMP_NUM_THREADS=2"
             DISABLED
             $<NOT:$<BOOL:${YAC_ENABLE_EXAMPLES_TESTS}>>
)
