# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

if(YAC_ENABLE_MCI AND YAC_ENABLE_NETCDF)
  add_executable(OASIS3_MCT_example.x OASIS3_MCT_example.c)
  target_link_libraries(OASIS3_MCT_example.x yac_mci yac_utils)
endif()

configure_file(
  OASIS3_MCT_example.sh.in
  OASIS3_MCT_example.sh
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
add_test(NAME OASIS3_MCT_example COMMAND OASIS3_MCT_example.sh)
set_tests_properties(
  OASIS3_MCT_example
  PROPERTIES LABELS
             examples
             PROCESSORS
             38
             SKIP_RETURN_CODE
             77
             ENVIRONMENT
             "OMP_NUM_THREADS=2"
             DISABLED
             $<NOT:$<BOOL:${YAC_ENABLE_EXAMPLES_TESTS}>>
)
