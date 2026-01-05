# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

if(YAC_ENABLE_FORTRAN AND YAC_ENABLE_NETCDF)
  add_executable(access_core.x access_core.F90)
  target_link_libraries(access_core.x yac_core yac_utils MPI::MPI_Fortran)
endif()
