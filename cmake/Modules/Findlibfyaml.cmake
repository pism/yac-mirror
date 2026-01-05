# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

find_library(
  libfyaml_LIBRARIES
  NAMES fyaml
  DOC "libfyaml libraries"
)
mark_as_advanced(libfyaml_LIBRARIES)

find_path(
  libfyaml_INCLUDE_DIRS
  NAMES libfyaml.h
  DOC "libfyaml include directories"
)
mark_as_advanced(libfyaml_INCLUDE_DIRS)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(
  libfyaml REQUIRED_VARS libfyaml_LIBRARIES libfyaml_INCLUDE_DIRS
)

if(libfyaml_FOUND AND NOT TARGET libfyaml::libfyaml)
  get_filename_component(libfyaml_DIR "${libfyaml_INCLUDE_DIRS}" DIRECTORY)
  add_library(libfyaml::libfyaml UNKNOWN IMPORTED)
  target_include_directories(
    libfyaml::libfyaml INTERFACE "${libfyaml_INCLUDE_DIRS}"
  )
  set_property(
    TARGET libfyaml::libfyaml
    PROPERTY IMPORTED_LOCATION "${libfyaml_LIBRARIES}"
  )
endif()
