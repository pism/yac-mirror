# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

if(YAC_ENABLE_MCI)
  add_executable(toy_icon_runoff_atm.x toy_icon_runoff_atm.c)
  target_link_libraries(toy_icon_runoff_atm.x yac_mci yac_utils)

  add_executable(toy_icon_runoff_ocn.x toy_icon_runoff_ocn.c)
  target_link_libraries(toy_icon_runoff_ocn.x yac_mci yac_utils)
endif()

configure_file(
  toy_icon_runoff.sh.in
  toy_icon_runoff.sh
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

add_test(NAME toy_icon_runoff COMMAND toy_icon_runoff.sh)
set_tests_properties(
  toy_icon_runoff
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
