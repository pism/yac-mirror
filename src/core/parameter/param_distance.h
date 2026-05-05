// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PARAM_DISTANCE_H
#define YAC_PARAM_DISTANCE_H

#include "param.h"

/**
 * @brief Create a distance parameter (stored in radians)
 *
 * Special handling of the 'source' parameter:
 *   - For all setters/getters,
 *     - If `source` == \ref YAC_PARAM_SOURCE_PARSER,
 *       the value is expected/provided in degrees and is converted
 *       to/from radians internally.
 *     - If `source` == \ref YAC_PARAM_SOURCE_UI, the value
 *       is expected/provided in radians (no conversion).
 *
 * @param name Name of the parameter
 * @param value_ptr Pointer to the double value (in radians)
 * @param default_value Default value (in radians, ignored if has_default is false)
 * @param value_min Minimum allowed value (inclusive, in radians, must be >= 0)
 * @param value_max Maximum allowed value (inclusive, in radians, must be <= M_PI)
 * @param has_default If true, parameter has a default value;
 *                    if false, value is undefined until set
 * @param is_defined If true, initial value is considered defined;
 *                   if false, initial value is considered undefined and user
 *                   must set it before getting
 *
 * Requirements:
 *   - value_min >= 0
 *   - value_max <= M_PI
 *   - value_min <= value_max
 *
 * @return Pointer to new parameter handle
 */
struct yac_param *
  yac_param_distance_new(
  const char *name, double *value_ptr, double default_value,
  double value_min, double value_max, int has_default, int is_defined);

#endif // YAC_PARAM_DISTANCE_H
