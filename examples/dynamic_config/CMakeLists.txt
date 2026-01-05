# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

if(YAC_ENABLE_MCI)
  add_executable(dynamic_config.x dynamic_config.c)
  target_link_libraries(dynamic_config.x yac_mci)
endif()
configure_file(
  dynamic_config.sh.in
  dynamic_config.sh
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

add_test(NAME dynamic_config COMMAND "dynamic_config.sh")
set_tests_properties(
  dynamic_config
  PROPERTIES LABELS
             examples
             PROCESSORS
             3
             SKIP_RETURN_CODE
             77
             ENVIRONMENT
             "OMP_NUM_THREADS=2"
             DISABLED
             $<NOT:$<BOOL:${YAC_ENABLE_EXAMPLES_TESTS}>>
)
