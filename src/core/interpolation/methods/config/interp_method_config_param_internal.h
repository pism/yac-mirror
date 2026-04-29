// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_INTERNAL_H
#define INTERP_METHOD_CONFIG_PARAM_INTERNAL_H

#include <stddef.h>
#include "interpolation/methods/config/interp_method_config_param.h"

struct yac_interp_method_config_param;

struct yac_interp_method_config_param_vtable {

  // General parameter operations
  enum yac_interp_method_config_param_type (*get_type)(
    const struct yac_interp_method_config_param *param);
  int (*is_default)(const struct yac_interp_method_config_param *param);
  const char *(*get_name)(const struct yac_interp_method_config_param *param);

  // Destructor
  void (*delete)(struct yac_interp_method_config_param *param);

  // For struct and list parameters, get the number of subparameters
  // and their names
  int (*get_sub_count)(const struct yac_interp_method_config_param *param,
                       size_t *count);
  int (*get_sub_by_name)(const struct yac_interp_method_config_param *param,
                         const char *name,
                         struct yac_interp_method_config_param **sub_param);
  int (*get_sub_by_index)(struct yac_interp_method_config_param *param, size_t idx,
                          struct yac_interp_method_config_param **sub_param);

  // For list parameters, manipulate the elements
  int (*append)(struct yac_interp_method_config_param *param,
                struct yac_interp_method_config_param **sub_param);

  // For scalar parameters, set/get the value as a string
  int (*set_scalar)(struct yac_interp_method_config_param *param,
                    const char *value_str,
                    enum yac_interp_method_config_param_source source);
  int (*get_scalar)(const struct yac_interp_method_config_param *param,
                    char *buf, size_t buflen,
                    enum yac_interp_method_config_param_source source);

  // Optional: set/get as int/double (only if supported by parameter)
  int (*set_scalar_int)(struct yac_interp_method_config_param *param,
                        int value,
                        enum yac_interp_method_config_param_source source);
  int (*set_scalar_dble)(struct yac_interp_method_config_param *param,
                         double value,
                         enum yac_interp_method_config_param_source source);
  int (*get_scalar_int)(const struct yac_interp_method_config_param *param,
                        int *value,
                        enum yac_interp_method_config_param_source source);
  int (*get_scalar_dble)(const struct yac_interp_method_config_param *param,
                         double *value,
                         enum yac_interp_method_config_param_source source);
};

void yac_interp_method_config_param_set_error(const char *msg);

/**
 * Parse a double from @p value_str.
 *
 * @param value_str   string to parse; if NULL the call fails with an error
 * @param param_name  name of the parameter, used in error messages
 * @param value       receives the parsed double on success
 * @return            0 on success, 1 on parse error (error message is set)
 */
int yac_interp_method_config_param_parse_dble(
  const char *value_str, const char *param_name, double *value);

/**
 * Format a double scalar value into @p buf
 *
 * @param buf          target output buffer
 * @param buflen       size of @p buf in bytes
 * @param value        value to be formatted
 * @param value_desc   description of the value for error messages
 * @param param_name   parameter name for error messages (can be NULL)
 * @return             0 on success, 1 on failure (error message is set)
 * @remark The formatting tries to use the highest significant-digit precision
 *         that still fits into the buffer, but will fail if the buffer is too
 *         small to hold the shortest possible representation of the value.
 */
int yac_interp_method_config_param_format_scalar_dble(
  char *buf, size_t buflen, double value, const char *value_desc,
  const char *param_name);

/**
 * Utility functions for warpping angle values to the standard range
 * [-pi, pi) radians.
 *
 * @param value         angle value to be wrapped
 * @param param_name    parameter name for error messages (can be NULL)
 * @return              wrapped angle value
 */
double yac_wrap_rad(double value, char const * param_name);

/**
 * Utility functions for warpping angle values to the standard range
 * [-180, 180) degrees.
 *
 * @param value         angle value to be wrapped
 * @param param_name    parameter name for error messages (can be NULL)
 * @return              wrapped angle value
 */
double yac_wrap_deg(double value, char const * param_name);

/**
 * Convert degrees to radians
 *
 * Will try to use a precise value from math.h if available, otherwise falls
 * back to the standard formula.
 * All angles are automatically warped to the range [-180, 180) degrees or
 * [-pi, pi) radians by the caller, so no special handling for values
 * outside that range is needed here.
 *
 * @param deg        angle in degrees
 * @param param_name parameter name for error messages (can be NULL)
 * @return           angle in radians
 */
double yac_deg_to_rad(double deg, char const * param_name);

/**
 * Convert radians to degrees
 *
 * Will try to use a precise value from math.h if available, otherwise falls
 * back to the standard formula.
 * All angles are automatically warped to the range [-180, 180) degrees or
 * [-pi, pi) radians by the caller, so no special handling for values
 * outside that range is needed here.
 *
 * @param rad        angle in radians
 * @param param_name parameter name for error messages (can be NULL)
 * @return           angle in degrees
 */
double yac_rad_to_deg(double rad, char const * param_name);

#define YAC_INTERP_METHOD_CONFIG_PARAM_CHECK_BASIC(CALLER) \
  YAC_ASSERT(name, "ERROR(" CALLER "): name is NULL"); \
  YAC_ASSERT(name[0] != '\0', "ERROR(" CALLER "): name is empty string"); \
  YAC_ASSERT_F( \
    value_ptr, "ERROR(" CALLER "): value_ptr is NULL for parameter '%s'", name);

#define ERROR_BUF_SIZE (256)

#endif // INTERP_METHOD_CONFIG_PARAM_INTERNAL_H
