# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

add_executable(cpl_ocean.x
  ../common/icon_reader_mod.F90
  coupling/coupler_base_mod.F90
  coupling/coupler_yac_mod.F90
  coupling/coupler_none_mod.F90
  coupling/coupler_mod.F90
  coupling/coupling_atm_mod.F90
  coupling/coupling_river_mod.F90
  coupling/coupling_mod.F90
  model/model.F90)
# As for the atmosphere: leaving this out compiles the ocean with
# coupling/coupler_none_mod.F90 alone, which needs no Model Coupling Interface.
# Unlike in the atmosphere, this implementation is part of the ocean in every
# build, because the ocean can also select it at run time.
target_compile_definitions(cpl_ocean.x PRIVATE USE_COUPLER_YAC HAVE_YAC)
target_link_libraries(cpl_ocean.x yac_mci yac_utils MPI::MPI_Fortran)
set_target_properties(cpl_ocean.x PROPERTIES
  Fortran_MODULE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/mod")
