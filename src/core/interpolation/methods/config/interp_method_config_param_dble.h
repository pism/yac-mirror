// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_DBLE_H
#define INTERP_METHOD_CONFIG_PARAM_DBLE_H

#include "interp_method_config_param.h"

/**
 * @brief Create a double parameter
 *
 * @param name Name of the parameter
 * @param value_ptr Pointer to the double value
 * @param default_value Default value (ignored if has_default is false)
 * @param value_min Minimum allowed value (inclusive)
 * @param value_max Maximum allowed value (inclusive)
 * @param allow_nan Allow NaN values (true/false)
 * @param allow_inf Allow Inf values (true/false)
 * @param has_default If true, parameter has a default value;
 *                    if false, value is undefined until set
 * @param is_defined If true, initial value is considered defined;
 *                   if false, initial value is considered undefined and user
 *                   must set it before getting
 * @return Pointer to new parameter handle
 */
struct yac_interp_method_config_param *yac_interp_method_config_param_dble_new(
  const char *name, double *value_ptr, double default_value,
  double value_min, double value_max, int allow_nan, int allow_inf,
  int has_default, int is_defined);

#endif // INTERP_METHOD_CONFIG_PARAM_DBLE_H
