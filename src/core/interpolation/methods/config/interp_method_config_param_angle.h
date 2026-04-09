// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_ANGLE_H
#define INTERP_METHOD_CONFIG_PARAM_ANGLE_H

#include "interp_method_config_param.h"

/**
 * @brief Create an angle parameter (stored in radians)
 *
 * Special handling of the 'source' parameter:
 *   - For all setters/getters,
 *     - If `source` == \ref YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE_PARSER,
 *       the value is expected/provided in degrees and is converted
 *       to/from radians internally.
 *     - If `source` == \ref YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE_UI, the value
 *       is expected/provided in radians (no conversion).
 *
 * Wrapping:
 *   - All values provided via setter interfaces are wrapped to `[-PI; PI)`
 *     before range validation and storage.
 *   - If `has_default` is non-zero, `default_value` is wrapped accordingly.
 *   - If `is_defined` is non-zero, the current value behind `value_ptr` is
 *     wrapped accordingly.
 *
 * @param name Name of the parameter
 * @param value_ptr Pointer to the double value (in radians)
 * @param default_value Default value
 *                      (in radians, ignored if has_default is false)
 * @param value_min Minimum allowed value (inclusive, in radians)
 * @param value_max Maximum allowed value (inclusive, in radians)
 * @param has_default If true, parameter has a default value;
 *                    if false, value is undefined until set
 * @param is_defined If true, initial value is considered defined;
 *                   if false, initial value is considered undefined and user
 *                   must set it before getting
 *
 * @return Pointer to new parameter handle
 */
struct yac_interp_method_config_param *yac_interp_method_config_param_angle_new(
  const char *name, double *value_ptr, double default_value,
  double value_min, double value_max, int has_default, int is_defined);

#endif // INTERP_METHOD_CONFIG_PARAM_ANGLE_H