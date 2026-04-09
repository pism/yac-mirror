// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_STR_H
#define INTERP_METHOD_CONFIG_PARAM_STR_H

#include "interp_method_config_param.h"
#include <stddef.h>

/**
 * @brief Create a string parameter
 *
 * @param name Name of the parameter
 * @param value_ptr Pointer to the string value
 * @param default_value Default string value (copied internally,
 *                                            ignored if has_default is false)
 * @param allow_NULL Allow NULL value_ptr (1 = allow, 0 = error)
 * @param allow_empty Allow empty string (value[0] == '\0')
 * @param max_str_len Maximum allowed string length (excluding null terminator)
 * @param has_default If true, parameter has a default value;
 *                    if false, value is undefined until set
 * @param is_defined If true, initial value is considered defined
 *                   (can be NULL or empty depending on allow_NULL and
 *                    allow_empty); if false, initial value is considered
 *                    undefined and user must set it before getting
 * @return Pointer to new parameter handle
 */
struct yac_interp_method_config_param *yac_interp_method_config_param_str_new(
  const char *name, char **value_ptr, const char *default_value,
  int allow_NULL, int allow_empty, size_t max_str_len, int has_default,
  int is_defined);

#endif // INTERP_METHOD_CONFIG_PARAM_STR_H
