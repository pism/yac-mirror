# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

find_library(
  NetCDF_C_LIBRARIES
  NAMES netcdf
  DOC "NetCDF-C libraries"
)
mark_as_advanced(NetCDF_C_LIBRARIES)

find_path(
  NetCDF_C_INCLUDE_DIRS
  NAMES netcdf.h
  DOC "NetCDF-C include directories"
)
mark_as_advanced(NetCDF_C_INCLUDE_DIRS)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(
  NetCDF REQUIRED_VARS NetCDF_C_LIBRARIES NetCDF_C_INCLUDE_DIRS
)

if(NetCDF_FOUND AND NOT TARGET NetCDF::NetCDF_C)
  get_filename_component(NetCDF_DIR "${NetCDF_C_INCLUDE_DIRS}" DIRECTORY)
  add_library(NetCDF::NetCDF_C UNKNOWN IMPORTED)
  target_include_directories(
    NetCDF::NetCDF_C INTERFACE "${NetCDF_C_INCLUDE_DIRS}"
  )
  set_property(
    TARGET NetCDF::NetCDF_C PROPERTY IMPORTED_LOCATION "${NetCDF_C_LIBRARIES}"
  )
endif()
