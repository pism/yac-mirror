# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

add_executable(cpl_river.x
  ../common/icon_reader.c
  coupling/coupler.c
  coupling/coupling.c
  coupling/coupling_atm.c
  coupling/coupling_ocn.c
  model/model.c)
target_include_directories(cpl_river.x PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../common"
  "${CMAKE_CURRENT_SOURCE_DIR}/coupling")
target_link_libraries(cpl_river.x yac_mci yac_utils)
