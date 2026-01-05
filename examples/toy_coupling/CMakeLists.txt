# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

if(YAC_ENABLE_MCI)
  add_executable(toy_coupling.x toy_coupling.c)
  target_link_libraries(toy_coupling.x yac_core yac_mci yac_utils)
endif()

configure_file(
  toy_coupling.sh.in
  toy_coupling.sh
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

add_test(NAME toy_coupling COMMAND toy_coupling.sh)

set_tests_properties(
  toy_coupling
  PROPERTIES LABELS
             examples
             PROCESSORS
             2
             SKIP_RETURN_CODE
             77
             ENVIRONMENT
             "OMP_NUM_THREADS=2"
             DISABLED
             $<NOT:$<BOOL:${YAC_ENABLE_EXAMPLES_TESTS}>>
)
