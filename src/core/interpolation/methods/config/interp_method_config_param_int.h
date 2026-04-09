// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_INT_H
#define INTERP_METHOD_CONFIG_PARAM_INT_H

#include "interp_method_config_param.h"

/**
 * @brief Create an int parameter
 *
 * @param name Name of the parameter (copied internally, may be NULL for unnamed)
 * @param value_ptr Pointer to the int value
 * @param default_value Default value (ignored if has_default is false)
 * @param value_min Minimum allowed value (inclusive)
 * @param value_max Maximum allowed value (inclusive)
 * @param has_default If true, parameter has a default value;
 *        if false, value is undefined until set
 * @param is_defined If true, initial value is considered defined;
 *                   if false, initial value is considered undefined and user
 *                   must set it before getting
 * @return Pointer to new parameter handle
 */
struct yac_interp_method_config_param *yac_interp_method_config_param_int_new(
  const char *name, int *value_ptr, int default_value,
  int value_min, int value_max, int has_default, int is_defined);

#endif // INTERP_METHOD_CONFIG_PARAM_INT_H
