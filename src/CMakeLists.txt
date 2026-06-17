# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

add_subdirectory(core)
add_subdirectory(pak)
add_subdirectory(utils)

if(YAC_ENABLE_MCI)
  add_subdirectory(mci)
endif()

add_subdirectory(pkgconfig)
