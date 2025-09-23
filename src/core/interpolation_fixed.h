// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERPOLATION_FIXED_H
#define INTERPOLATION_FIXED_H

#include "interpolation_internal.h"
#include "collection_selection.h"

struct yac_interpolation_type * yac_interpolation_fixed_new(
  struct yac_collection_selection const * collection_selection,
  double value, size_t count, size_t const * pos);

#endif // INTERPOLATION_FIXED_H
