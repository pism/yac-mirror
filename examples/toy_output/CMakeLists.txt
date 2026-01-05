# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

if(YAC_ENABLE_MCI AND YAC_ENABLE_NETCDF)
  add_executable(toy_output.x toy_output.c)
  target_link_libraries(toy_output.x yac_mci NetCDF::NetCDF_C)
endif()
