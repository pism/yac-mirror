! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> \file test_core_version.F90
!! \test
!! Test for correct setting of YAC core version.

#include "yac_config.h"
#include "yac_core_version_check.h"

#include "test_macros.inc"

program test_core_version

  use utest
  use yac_core, only : yac_get_core_version_c

  implicit none

  character(len=1024) :: macro_version
  character(len=:), allocatable :: function_version
  logical :: yac_core_version_is_greater_equal

  call utest_start_test("yac_core_version")

  allocate(character(32) :: function_version)
  function_version = yac_get_core_version_c()

  call test(allocated(function_version))

  if (allocated(function_version)) then
    write(macro_version, '(A,I0,A,I0,A,I0,A)') &
      "v", YAC_CORE_VERSION_MAJOR, ".", &
          YAC_CORE_VERSION_MINOR, ".", &
          YAC_CORE_VERSION_PATCH, &
          YAC_CORE_VERSION_TWEAK
    call test(TRIM(macro_version) == TRIM(function_version))

    write(macro_version, '(A,A)') "v", YAC_CORE_VERSION
    call test(TRIM(macro_version) == TRIM(function_version))

    print *, 'YAC Core Version: ' // TRIM(function_version)
  end if

# if YAC_CORE_VERSION_GREATER_EQUAL(YAC_CORE_VERSION_MAJOR-1, YAC_CORE_VERSION_MINOR, YAC_CORE_VERSION_PATCH)
  yac_core_version_is_greater_equal = .TRUE.
# else
  yac_core_version_is_greater_equal = .FALSE.
# endif
  call test(yac_core_version_is_greater_equal)

# if YAC_CORE_VERSION_GREATER_EQUAL(YAC_CORE_VERSION_MAJOR, YAC_CORE_VERSION_MINOR-1, YAC_CORE_VERSION_PATCH)
  yac_core_version_is_greater_equal = .TRUE.
# else
  yac_core_version_is_greater_equal = .FALSE.
# endif
  call test(yac_core_version_is_greater_equal)

# if YAC_CORE_VERSION_GREATER_EQUAL(YAC_CORE_VERSION_MAJOR, YAC_CORE_VERSION_MINOR, YAC_CORE_VERSION_PATCH-1)
  yac_core_version_is_greater_equal = .TRUE.
# else
  yac_core_version_is_greater_equal = .FALSE.
# endif
  call test(yac_core_version_is_greater_equal)

# if YAC_CORE_VERSION_GREATER_EQUAL(YAC_CORE_VERSION_MAJOR, YAC_CORE_VERSION_MINOR, YAC_CORE_VERSION_PATCH)
  yac_core_version_is_greater_equal = .TRUE.
# else
  yac_core_version_is_greater_equal = .FALSE.
# endif
  call test(yac_core_version_is_greater_equal)

# if YAC_CORE_VERSION_GREATER_EQUAL(YAC_CORE_VERSION_MAJOR, YAC_CORE_VERSION_MINOR, YAC_CORE_VERSION_PATCH+1)
  yac_core_version_is_greater_equal = .TRUE.
# else
  yac_core_version_is_greater_equal = .FALSE.
# endif
  call test(.NOT. yac_core_version_is_greater_equal)

# if YAC_CORE_VERSION_GREATER_EQUAL(YAC_CORE_VERSION_MAJOR, YAC_CORE_VERSION_MINOR+1, YAC_CORE_VERSION_PATCH)
  yac_core_version_is_greater_equal = .TRUE.
# else
  yac_core_version_is_greater_equal = .FALSE.
# endif
  call test(.NOT. yac_core_version_is_greater_equal)

# if YAC_CORE_VERSION_GREATER_EQUAL(YAC_CORE_VERSION_MAJOR+1, YAC_CORE_VERSION_MINOR, YAC_CORE_VERSION_PATCH)
  yac_core_version_is_greater_equal = .TRUE.
# else
  yac_core_version_is_greater_equal = .FALSE.
# endif
  call test(.NOT. yac_core_version_is_greater_equal)

  call utest_stop_test

  call utest_exit_tests

end program test_core_version
