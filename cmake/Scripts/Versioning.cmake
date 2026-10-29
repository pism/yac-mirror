# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

#[=======================================================================[.rst:

Versioning
----------

Provides version-related variables for the YAC project.

#]=======================================================================]

if(YAC_VERSION_TWEAK GREATER 0)
  set(YAC_TWEAK_SUFFIX "p${PROJECT_VERSION_TWEAK}")
else()
  set(YAC_TWEAK_SUFFIX "")
endif()

set(YAC_VERSION_STRING
    "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}${YAC_TWEAK_SUFFIX}${YAC_VERSION_SUFFIX}"
)

if(YAC_CORE_VERSION_TWEAK GREATER 0)
  set(YAC_CORE_TWEAK_SUFFIX "p${YAC_CORE_VERSION_TWEAK}")
else()
  set(YAC_CORE_TWEAK_SUFFIX "")
endif()

# NOTE: unlike YAC_VERSION, YAC_CORE_VERSION is not overwritten by the project()
# call (the project is not named YAC_CORE), so it can hold the human-readable
# version directly. pkg-config files and tests/core's version test substitute
# this variable and expect it to match what is compiled into the library (see
# YAC_CORE_VERSION in yac_config.h).
set(YAC_CORE_VERSION
    "${YAC_CORE_VERSION_MAJOR}.${YAC_CORE_VERSION_MINOR}.${YAC_CORE_VERSION_PATCH}${YAC_CORE_TWEAK_SUFFIX}${YAC_VERSION_SUFFIX}"
)
