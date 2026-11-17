# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Each component has its own CMakeLists.txt, so that the build of a single
# component can be read -- and copied -- without the others.

# The ICON grid reader needs the utilities library and NetCDF.
if(YAC_ENABLE_MCI AND YAC_ENABLE_NETCDF)

  if(YAC_ENABLE_FORTRAN)
    add_subdirectory(atmosphere)
    add_subdirectory(ocean)
  endif()

  add_subdirectory(river)

endif()

set(srcdir ${CMAKE_CURRENT_SOURCE_DIR})

foreach(_script coupling_layer coupling_layer_uncoupled)
  configure_file(
    ${_script}.sh.in
    ${_script}.sh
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
endforeach()

# The full experiment: all components, eight processes.
add_test(NAME coupling_layer COMMAND coupling_layer.sh)
set_tests_properties(
  coupling_layer
  PROPERTIES LABELS
             examples
             PROCESSORS
             8
             SKIP_RETURN_CODE
             77
             DISABLED
             $<NOT:$<BOOL:${YAC_ENABLE_EXAMPLES_TESTS}>>
)

# The same executables with nothing coupled, which is the case a coupling
# layer is most likely to get wrong. A separate script rather than a second
# launch in the first one, because it needs neither the Python bindings nor
# netCDF4 and should still run where those are missing.
add_test(NAME coupling_layer_uncoupled COMMAND coupling_layer_uncoupled.sh)
set_tests_properties(
  coupling_layer_uncoupled
  PROPERTIES LABELS
             examples
             PROCESSORS
             2
             SKIP_RETURN_CODE
             77
             DISABLED
             $<NOT:$<BOOL:${YAC_ENABLE_EXAMPLES_TESTS}>>
)
