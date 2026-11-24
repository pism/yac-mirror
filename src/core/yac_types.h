// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_TYPES_H
#define YAC_TYPES_H

// YAC PUBLIC HEADER START

#include <stddef.h>

#include "yac_config.h"

// Global index type for YAC
typedef YAC_INT yac_int;

// MPI Datatype for integers of type yac_int
#define yac_int_dt YAC_INT_MPIDT

// types for 3D coordinate arrays
typedef double(*yac_coordinate_pointer)[3];
typedef double const (* yac_const_coordinate_pointer)[3] ;

// type for storing an array for two indices
typedef size_t (* yac_size_t_2_pointer)[2];

// YAC PUBLIC HEADER STOP

#include <stdint.h>

/**
 * Integer type of distributed sort keys (see \ref yac_dist_sort_new)
 */
typedef int64_t yac_key_type;

//! smallest valid key value of \ref yac_key_type
#define YAC_KEY_TYPE_MIN INT64_MIN

//! largest valid key value of \ref yac_key_type
#define YAC_KEY_TYPE_MAX (INT64_MAX - 1)

//! reserved value of \ref yac_key_type (e.g. marks unset key values)
#define YAC_KEY_TYPE_UNSET INT64_MAX

#endif // YAC_TYPES_H
