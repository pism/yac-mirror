// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

//#ifndef INTERP_METHOD_CONFIG_PARAM_BOOL_H
#ifndef INTERP_METHOD_CONFIG_PARAM_BOOL_H
#define INTERP_METHOD_CONFIG_PARAM_BOOL_H

#include "interp_method_config_param.h"

/**
 * @brief Create a bool parameter (backed by int)
 *
 * @param name Name of the parameter
 *             (copied internally, may be NULL for unnamed)
 * @param value_ptr Pointer to the int value (0 = false, 1 = true)
 * @param default_value Default value (0 or 1, ignored if has_default is false)
 * @param has_default If true, parameter has a default value; if false,
 *                    value is undefined until set
 * @param is_defined If true, initial value is considered defined (0 or 1);
 *                   if false, initial value is considered undefined and user
 *                   must set it before getting
 * @return Pointer to new parameter handle
 */
struct yac_interp_method_config_param * yac_interp_method_config_param_bool_new(
  const char *name, int *value_ptr, int default_value, int has_default,
  int is_defined);

#endif // INTERP_METHOD_CONFIG_PARAM_BOOL_H
