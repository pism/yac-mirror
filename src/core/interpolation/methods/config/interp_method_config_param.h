// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * \file interp_method_config_param.h
 * @brief Generic parameter interface for interpolation method configuration
 *        in YAC.
 *
 * This header defines the public API for representing, accessing, and
 * manipulating generic configuration parameters for interpolation methods in
 * YAC. It provides an abstract, type-safe interface for scalar, struct, and
 * list parameters, enabling flexible configuration management, introspection,
 * and serialization.
 *
 * The parameter API allows users and internal routines to:
 *   - Query parameter types and names
 *   - Access and modify scalar, struct, and list values
 *   - Traverse nested configuration structures
 *   - Set and retrieve values in a type-safe manner (int, double, string)
 *   - Handle errors and default values robustly
 *
 *
 * The parameter type allows for abstract access to interpolation method
 * parameters without the need for interpolation-specific datatypes. Parameters
 * are referenced via strings.
 *
 * Parameter handles are opaque and managed by the library. All memory
 * management is handled via the provided API functions.
 */

#ifndef INTERP_METHOD_CONFIG_PARAM_H
#define INTERP_METHOD_CONFIG_PARAM_H

#include <stddef.h>

// Opaque handle for a parameter (scalar, struct, or list)
struct yac_interp_method_config_param;

// Parameter type enumeration
/**
 * @enum yac_interp_method_config_param_type
 * @brief Parameter type for generic configuration interface.
 *
 * - INVALID: Uninitialized or error state
 * - EMPTY:   No value (used for optional/absent parameters)
 * - SCALAR:  Single value (int, double, enum, string, etc.)
 * - STRUCT:  Named collection of subparameters
 * - LIST:    Ordered collection of parameters of the same type
 */
enum yac_interp_method_config_param_type {
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_INVALID = 0,
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_EMPTY,
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_SCALAR,
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_STRUCT,
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_LIST
};

// Source of value for set/get operations
enum yac_interp_method_config_param_source {
  YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE_PARSER = 0,
  YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE_UI = 1
};

//------------------------------------------------------------------------------
// General parameter access functions
//------------------------------------------------------------------------------

/**
 * @brief Get the type of a parameter.
 *
 * Returns the type of the parameter referenced by the handle. This can be
 * used to determine if the parameter is a scalar, struct, list, or empty.
 *
 * @param param Parameter handle
 * @return Parameter type (see yac_interp_method_config_param_type)
 */
enum yac_interp_method_config_param_type
yac_interp_method_config_param_get_type(
  const struct yac_interp_method_config_param *param);

/**
 * @brief Check whether a parameter is at its default value.
 *
 * Returns 1 if the parameter is currently set to its default value, 0 if not.
 * On error (e.g., invalid handle), returns -1 and sets an error message.
 *
 * @param param Parameter handle
 * @return 1 if at default, 0 if not, -1 on error
 */
int yac_interp_method_config_param_is_default(
  const struct yac_interp_method_config_param *param);

/**
 * @brief Get the name of the current parameter.
 *
 * Returns the name of the parameter referenced by the handle. For root or
 * unnamed parameters, returns NULL. The returned pointer is valid until the
 * next API call in the same thread.
 *
 * @param param Parameter handle
 * @return Name of the parameter, or NULL if unnamed/root
 */
const char *yac_interp_method_config_param_get_name(
  const struct yac_interp_method_config_param *param);

//------------------------------------------------------------------------------
// Struct and list access functions
//------------------------------------------------------------------------------

/**
 * @brief Get the number of subparameters.
 *
 * For struct parameters, sets `count` to the number of named subparameters.
 * For list parameters, sets `count` to the current number of elements in the
 * list.
 * For oneof parameters, sets `count` to one.
 * For scalar or empty parameters, sets `count` to 0 and sets an error message.
 *
 * @param param Parameter handle
 * @param[out] count Pointer to output count
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_get_sub_count(
  const struct yac_interp_method_config_param *param, size_t *count);

/**
 * @brief Get a handle to a subparameter by name.
 *
 * For struct parameters, returns a handle to the subparameter with the given
 * name via the output pointer.
 * For list parameters, returns a handle to the subparameter with the given
 * name.
 * For oneof parameters, returns a handle to the subparameter with the given
 * name, if it is the active one; otherwise returns an error.
 *
 * Note: The returned sub_param handle is managed internally and must NOT be
 * freed or deleted by the caller.
 *
 * @param param Parameter handle
 * @param name  Subparameter name
 * @param[out] sub_param Pointer to output handle
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_get_sub_by_name(
  struct yac_interp_method_config_param *param, const char *name,
  struct yac_interp_method_config_param **sub_param);

/**
 * @brief Get a handle to a subparameter by index.
 *
 * For struct and list parameters, returns a handle to the i'th subparameter
 * (0 <= idx < sub_count) via the output pointer.
 * For oneof parameters, returns a handle to the active subparameter, if idx=0.
 *
 * Note: The returned sub_param handle is managed internally and must NOT be
 * freed or deleted by the caller.
 *
 * @param param Parameter handle
 * @param idx   Subparameter index
 * @param[out] sub_param Pointer to output handle
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_get_sub_by_index(
  struct yac_interp_method_config_param *param, size_t idx,
  struct yac_interp_method_config_param **sub_param);

//------------------------------------------------------------------------------
// List manipulation functions for list parameters
//------------------------------------------------------------------------------

/**
 * @brief Append a new default subparameter to a list parameter
 *        and return a handle to it.
 *
 * For list parameters, appends a new subparameter generated by the
 * default_factory function provided at list construction. Returns a handle
 * to the new subparameter via the output pointer.
 *
 * @param param          Parameter handle (must be a list)
 * @param[out] sub_param Pointer to output handle for the new subparameter
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_append(
  struct yac_interp_method_config_param *param,
  struct yac_interp_method_config_param **sub_param);

//------------------------------------------------------------------------------
// Scalar parameter access functions
//------------------------------------------------------------------------------

/**
 * @brief Set the value of a scalar parameter from a string.
 *
 * The value string is parsed and converted to the parameter's type internally.
 * For example, "42" for an integer, "3.14" for a double, or "foo" for a string.
 * On error (e.g., invalid format), returns nonzero and sets an error message.
 *
 * @param param Parameter handle
 * @param value_str String representation of the value
 * @param source Source of the value (parser, ui)
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_set_scalar(
  struct yac_interp_method_config_param *param, const char *value_str,
  enum yac_interp_method_config_param_source source);

/**
 * @brief Get the value of a scalar parameter as a string.
 *
 * The value is converted to a string representation and written to the output
 * buffer. The output buffer must be large enough to hold the value and a null
 * terminator. On error, returns nonzero and sets an error message.
 *
 * @param param Parameter handle
 * @param[out] buf Output buffer for string value
 * @param buflen  Size of output buffer
 * @param source Source of the value (parser, ui)
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_get_scalar(
  const struct yac_interp_method_config_param *param, char *buf, size_t buflen,
  enum yac_interp_method_config_param_source source);

/**
 * @brief Set the value of a scalar parameter as an int.
 *
 * Only works if the parameter supports integer assignment. On error or if not
 * supported, returns nonzero and sets an error message.
 *
 * @param param Parameter handle
 * @param value Integer value to set
 * @param source Source of the value (parser, ui)
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_set_scalar_int(
  struct yac_interp_method_config_param *param, int value,
  enum yac_interp_method_config_param_source source);

/**
 * @brief Set the value of a scalar parameter as a double.
 *
 * Only works if the parameter supports double assignment. On error or if not
 * supported, returns nonzero and sets an error message.
 *
 * @param param Parameter handle
 * @param value Double value to set
 * @param source Source of the value (parser, ui)
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_set_scalar_dble(
  struct yac_interp_method_config_param *param, double value,
  enum yac_interp_method_config_param_source source);

/**
 * @brief Get the value of a scalar parameter as an int.
 *
 * Only works if the parameter supports integer retrieval. On error or if not
 * supported, returns nonzero and sets an error message.
 *
 * @param param Parameter handle
 * @param[out] value Pointer to output integer value
 * @param source Source of the value (parser, ui)
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_get_scalar_int(
  const struct yac_interp_method_config_param *param, int *value,
  enum yac_interp_method_config_param_source source);

/**
 * @brief Get the value of a scalar parameter as a double.
 *
 * Only works if the parameter supports double retrieval. On error or if not
 * supported, returns nonzero and sets an error message.
 *
 * @param param Parameter handle
 * @param[out] value Pointer to output double value
 * @param source Source of the value (parser, ui)
 * @return 0 on success, nonzero on error
 */
int yac_interp_method_config_param_get_scalar_dble(
  const struct yac_interp_method_config_param *param, double *value,
  enum yac_interp_method_config_param_source source);

//------------------------------------------------------------------------------
// Error handling and cleanup
//------------------------------------------------------------------------------

/**
 * @brief Retrieve the last error message for the calling thread.
 *
 * If a parameter API function returns an error, this function returns a
 * pointer to a thread-local buffer containing a human-readable error message.
 * The pointer is valid until the next API call in the same thread.
 *
 * @return Pointer to the last error message string (never NULL).
 */
const char *yac_interp_method_config_param_get_last_error(void);

// Delete a parameter handle (if needed)
void yac_interp_method_config_param_delete(
  struct yac_interp_method_config_param *param);

#endif // INTERP_METHOD_CONFIG_PARAM_H
