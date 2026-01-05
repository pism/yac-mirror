# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

include(CheckFortranSourceCompiles)

function(check_fortran_long_lines)
  set(FORTRAN_LONG_LINE_SOURCE
      "
program test_long_lines
  implicit none
  integer :: i
  i = LEN(\"1234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890\")
  print *, i
end program
"
  )

  # Try known compiler flags
  set(LONG_LINE_FLAGS
      "NO_FLAG" # no flag
      "-ffree-line-length-none" # GNU
      "-Mextend" # NVIDIA / PGI
      "-extend_source" # Intel classic
      "-qfree=f90" # IBM XL
  )

  foreach(flag ${LONG_LINE_FLAGS})
    if(NOT flag STREQUAL "NO_FLAG")
      set(CMAKE_REQUIRED_FLAGS "${flag}")
    endif()
    check_fortran_source_compiles(
      "${FORTRAN_LONG_LINE_SOURCE}"
      FORTRAN_SUPPORTS_LONG_LINES_WITH_FLAG
      SRC_EXT
      "F90"
    )
    if(FORTRAN_SUPPORTS_LONG_LINES_WITH_FLAG)
      message(STATUS "For Fortran long line support using: ${flag}")
      if(flag STREQUAL "NO_FLAG")
        set(FORTRAN_LONG_LINE_FLAG
            ""
            CACHE STRING "Flag needed for Fortran long line support"
        )
      else()
        set(FORTRAN_LONG_LINE_FLAG
            "${flag}"
            CACHE STRING "Flag needed for Fortran long line support"
        )
      endif()
      mark_as_advanced(FORTRAN_LONG_LINE_FLAG)
      break()
    endif()
    unset(FORTRAN_SUPPORTS_LONG_LINES_WITH_FLAG CACHE)
  endforeach()
endfunction()

if(NOT DEFINED CACHE{FORTRAN_LONG_LINE_FLAG})
  check_fortran_long_lines()
endif()

if(DEFINED CACHE{FORTRAN_LONG_LINE_FLAG})
  add_compile_options($<$<COMPILE_LANGUAGE:Fortran>:${FORTRAN_LONG_LINE_FLAG}>)
else()
  message(
    FATAL_ERROR
      "The compiler does not support long lines. Please provide necessary compiler flags or use another compiler."
  )
endif()
