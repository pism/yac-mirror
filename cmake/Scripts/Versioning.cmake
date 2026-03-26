# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

#[=======================================================================[.rst:
SetVersion
------------

Provides a function to set version variables

.. command:: set_version

  Set a version containg MAJOR, MINOR, PATCH, and TWEAK components::

  set_version(<prefix> MAJOR MINOR PATCH TWEAK)

  ``<prefix>``
  Prefix for output variables. The function will set:
    - ${prefix}
    - ${prefix}_MAJOR
    - ${prefix}_MINOR
    - ${prefix}_PATCH
    - ${prefix}_TWEAK (may be empty)

  Example::

    set_version("MY_LIB_VERSION" 1 2 3 p4)
    # Sets: MY_LIB_VERSION="1.2.3p4"
    #       MY_LIB_VERSION_MAJOR=1
    #       MY_LIB_VERSION_MINOR=2
    #       MY_LIB_VERSION_PATCH=3
    #       MY_LIB_VERSION_TWEAK=p4

#]=======================================================================]

function(set_version prefix MAJOR MINOR PATCH TWEAK)
  # Extract all numeric components Set individual version components in parent
  # scope
  set(${prefix}_MAJOR
      ${MAJOR}
      PARENT_SCOPE
  )
  set(${prefix}_MINOR
      ${MINOR}
      PARENT_SCOPE
  )
  set(${prefix}_PATCH
      ${PATCH}
      PARENT_SCOPE
  )
  set(${prefix}_TWEAK
      ${TWEAK}
      PARENT_SCOPE
  )

  # Construct full version string
  set(version_string "${MAJOR}.${MINOR}.${PATCH}")
  if(TWEAK)
    set(version_string "${version_string}${TWEAK}")
    string(REGEX MATCH "[0-9]+" TWEAK_NUMBER ${TWEAK})
    set(${prefix}_TWEAK_NUMBER
        ${TWEAK_NUMBER}
        PARENT_SCOPE
    )
  else()
    set(${prefix}_TWEAK_NUMBER
        0
        PARENT_SCOPE
    )
  endif()

  # Set the main version variable in parent scope
  set(${prefix}
      ${version_string}
      PARENT_SCOPE
  )

  message("${prefix}: ${version_string}")
endfunction()
