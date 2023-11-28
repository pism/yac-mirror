// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef TEST_FUNCTION
#define TEST_FUNCTION
#include <math.h>
#include "basic_grid.h"
#include "geometry.h"

double yac_test_func(double lon, double lat);
double yac_test_func_deg(double lon, double lat);
double yac_test_ana_fcos(double lon, double lat);
double yac_test_ana_fcossin(double lon, double lat);
double yac_test_one(double lon, double lat);
double yac_test_gulfstream(double lon, double lat);
double yac_test_harmonic(double lon, double lat);
double yac_test_vortex(double lon, double lat);

#endif // TEST_FUNCTION

