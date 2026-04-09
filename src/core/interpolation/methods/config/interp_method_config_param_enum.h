// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_ENUM_H
#define INTERP_METHOD_CONFIG_PARAM_ENUM_H

#include "interp_method_config_param_internal.h"
#include "utils_common.h"
#include <stddef.h>


/**
 * @brief Create a new enum parameter for configuration.
 *
 * This parameter type allows selection from a fixed set of named integer
 * values (enums).
 *
 * Special handling:
 *   - String-based getters/setters operate using the enum name
 *     (e.g., "conservative").
 *   - Int-based getters/setters operate using the enum integer value.
 *   - Conversion between string and int is handled internally using the
 *     provided enum_table.
 *   - Invalid names or values will result in an error.
 *
 * @param name            Name of the parameter (must not be NULL or empty)
 * @param value_ptr       Pointer to the integer value to be set/read
 * @param default_value   Default enum value (must be present in enum_table,
 *                                            ignored if has_default is false)
 * @param enum_table      Array of name/type pairs defining the enum
 * @param enum_table_size Number of entries in enum_table (must be > 0)
 * @param has_default     If true, parameter has a default value;
 *                        if false, value is undefined until set
 * @param is_defined      If true, initial value is considered defined;
 *                        if false, initial value is considered undefined and
 *                        user must set it before getting
 * @return                New parameter handle
 */
struct yac_interp_method_config_param *yac_interp_method_config_param_enum_new(
  const char *name, int *value_ptr, int default_value,
  struct yac_name_type_pair const *enum_table,
  size_t enum_table_size, int has_default, int is_defined);

#endif // INTERP_METHOD_CONFIG_PARAM_ENUM_H
