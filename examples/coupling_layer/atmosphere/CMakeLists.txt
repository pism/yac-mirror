# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

add_executable(cpl_atmosphere.x
  ../common/icon_reader_mod.F90
  coupling/coupler_yac_mod.F90
  coupling/coupler_none_mod.F90
  coupling/coupler_mod.F90
  model/grid_names_mod.F90
  model/var_list_mod.F90
  coupling/coupling_ocean_mod.F90
  coupling/coupling_river_mod.F90
  coupling/coupling_radiation_mod.F90
  coupling/coupling_output_mod.F90
  coupling/coupling_mod.F90
  model/model.F90)
# Which coupling library the atmosphere's coupler module wraps. This one
# definition is the whole of the build-time choice; nothing above
# coupling/coupler_mod.F90 is affected by it. Leaving it out selects
# coupling/coupler_none_mod.F90 instead, which is how this component would be
# built to run standalone, linking no Model Coupling Interface at all.
# Both implementations are compiled either way, so the one that is not
# selected cannot quietly stop compiling.
target_compile_definitions(cpl_atmosphere.x PRIVATE USE_COUPLER_YAC HAVE_YAC)
target_link_libraries(cpl_atmosphere.x yac_mci yac_utils MPI::MPI_Fortran)
set_target_properties(cpl_atmosphere.x PROPERTIES
  Fortran_MODULE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/mod")
