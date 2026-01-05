# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

find_path(
  YAXT_C_INCLUDE_DIR
  NAMES yaxt.h
  DOC "yaxt C include dir"
)

find_library(
  YAXT_C_LIBRARY
  NAMES yaxt_c
  DOC "yaxt C Library"
)

mark_as_advanced(YAXT_C_INCLUDE_DIR YAXT_C_LIBRARY)

find_path(
  YAXT_Fortran_INCLUDE_DIR
  NAMES yaxt.mod
  HINTS ${YAXT_C_INCLUDE_DIR}
)

find_library(
  YAXT_Fortran_LIBRARY
  NAMES yaxt
  DOC "yaxt Fortran Library"
)

mark_as_advanced(YAXT_Fortran_INCLUDE_DIR YAXT_Fortran_LIBRARY)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(
  yaxt
  REQUIRED_VARS
    YAXT_C_LIBRARY
    YAXT_C_INCLUDE_DIR
    YAXT_Fortran_INCLUDE_DIR
    YAXT_Fortran_LIBRARY
)

if(YAXT_FOUND)
  if(NOT TARGET yaxt::yaxt_c)
    get_filename_component(YAXT_DIR "${YAXT_C_INCLUDE_DIR}" DIRECTORY)
    add_library(yaxt::yaxt_c UNKNOWN IMPORTED)
    target_include_directories(yaxt::yaxt_c INTERFACE "${YAXT_C_INCLUDE_DIR}")
    set_property(
      TARGET yaxt::yaxt_c PROPERTY IMPORTED_LOCATION "${YAXT_C_LIBRARY}"
    )
  endif()

  if(NOT TARGET yaxt::yaxt_fortran)
    add_library(yaxt::yaxt_fortran UNKNOWN IMPORTED)
    target_include_directories(
      yaxt::yaxt_fortran
      INTERFACE
        "$<BUILD_INTERFACE:$<$<COMPILE_LANGUAGE:Fortran>:${YAXT_Fortran_INCLUDE_DIR}>>"
    )
    set_property(
      TARGET yaxt::yaxt_fortran
      PROPERTY IMPORTED_LOCATION "${YAXT_Fortran_LIBRARY}"
    )
    target_link_libraries(yaxt::yaxt_fortran INTERFACE yaxt::yaxt_c)
  endif()
endif()
