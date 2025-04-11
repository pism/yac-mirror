! Copyright (c) 2024 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

#define TEST_PRECISION SELECTED_REAL_KIND(6, 37)
! #define TEST_GET_ASYNC

PROGRAM dummy_coupling_real

#include "test_dummy_coupling.inc"

END PROGRAM dummy_coupling_real
