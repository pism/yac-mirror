# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause
#
# Inspired by the old autotools implementation in YAC by Thomas Jahns

include(CheckCSourceCompiles)

function(detect_mpi_fint_kind)
  # Try known compiler flags
  set(possible_int_types
      "int\;C_INT" "short\;C_SHORT" "long\;C_LONG" "long long\;C_LONG_LONG"
  )

  set(CMAKE_REQUIRED_LIBRARIES "MPI::MPI_C")
  set(CMAKE_TRY_COMPILE_TARGET_TYPE "STATIC_LIBRARY")
  foreach(type_pair ${possible_int_types})
    list(GET type_pair 0 c_type)
    list(GET type_pair 1 f_type)
    check_c_source_compiles(
      "
#include <mpi.h>
extern MPI_Fint foo;
extern ${c_type} foo;
"
      MPI_FINT_IS_${c_type}
    )
    if(MPI_FINT_IS_${c_type})
      message(STATUS "Detected MPI_Fint type: ${f_type}")
      set(YAC_MPI_FINT_FC_KIND
          "${f_type}"
          CACHE STRING "Fortran kind value for MPI_Fint"
      )
      mark_as_advanced(YAC_MPI_FINT_FC_KIND)
      break()
    endif()
  endforeach()
endfunction()

if(NOT DEFINED CACHE{YAC_MPI_FINT_FC_KIND})
  detect_mpi_fint_kind()
endif()

if(DEFINED CACHE{YAC_MPI_FINT_FC_KIND})
  add_compile_definitions("YAC_MPI_FINT_FC_KIND=${YAC_MPI_FINT_FC_KIND}")
else()
  message(FATAL_ERROR "Cannot detect Fortran kind value for MPI_Fint")
endif()
