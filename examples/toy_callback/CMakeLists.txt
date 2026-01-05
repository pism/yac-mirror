# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

if(YAC_ENABLE_MCI)
  add_executable(toy_cube_callback.x toy_cube_callback.c)
  target_link_libraries(toy_cube_callback.x yac_mci yaxt::yaxt_c yac_utils)
  add_executable(toy_icon_callback.x toy_icon_callback.c)
  target_link_libraries(toy_icon_callback.x yac_mci yaxt::yaxt_c yac_utils)
endif()

configure_file(
  toy_callback.sh.in
  toy_callback.sh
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

add_test(NAME toy_callback COMMAND toy_callback.sh)
set_tests_properties(
  toy_callback
  PROPERTIES LABLES
             examples
             PROCESSORS
             5
             SKIP_RETURN_CODE
             77
             ENVIRONMENT
             "OMP_NUM_THREADS=2"
             DISABLED
             $<NOT:$<BOOL:${YAC_ENABLE_EXAMPLES_TESTS}>>
)
