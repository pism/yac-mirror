# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Add compiler-specific flags for Fortran long line support Note: Multiple
# add_compile_options calls are used instead of multi-line generator expressions
# to avoid CMake parsing issues with nested expressions
add_compile_options(
  $<$<COMPILE_LANGUAGE:Fortran>:$<$<Fortran_COMPILER_ID:GNU>:-ffree-line-length-none>>
)
add_compile_options(
  $<$<COMPILE_LANGUAGE:Fortran>:$<$<OR:$<Fortran_COMPILER_ID:NVHPC>,$<Fortran_COMPILER_ID:PGI>>:-Mextend>>
)
add_compile_options(
  $<$<COMPILE_LANGUAGE:Fortran>:$<$<OR:$<Fortran_COMPILER_ID:Intel>,$<Fortran_COMPILER_ID:IntelLLVM>>:-extend-source>>
)
add_compile_options(
  $<$<COMPILE_LANGUAGE:Fortran>:$<$<Fortran_COMPILER_ID:XL>:-qfree=f90>>
)
