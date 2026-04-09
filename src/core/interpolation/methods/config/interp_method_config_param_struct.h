// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_STRUCT_H
#define INTERP_METHOD_CONFIG_PARAM_STRUCT_H

#include "interpolation/methods/config/interp_method_config_param.h"


/**
 * @brief Create a new struct parameter with a given name and subparameters.
 *
 * Allocates and returns a new struct parameter object. The struct parameter
 * will have the specified name and contain the given subparameters as its
 * children.
 *
 * The subparams array must contain pointers to already-allocated parameter
 * objects (e.g., created with yac_interp_method_config_param_int_new, etc).
 * Ownership of the subparams is transferred to the struct parameter: they will
 * be deleted when the struct parameter is deleted.
 *
 * @param name           Name of the struct parameter
 *                       (must not be NULL or empty)
 * @param subparams      Array of pointers to subparameter objects
 * @param subparam_count Number of subparameters in the array
 * @return Pointer to new struct parameter object
 */
struct yac_interp_method_config_param * yac_interp_method_config_param_struct_new(
  const char *name,
  struct yac_interp_method_config_param **subparams,
  size_t subparam_count);

#endif // INTERP_METHOD_CONFIG_PARAM_STRUCT_H
