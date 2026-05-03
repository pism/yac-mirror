// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_H
#define INTERP_METHOD_CONFIG_PARAM_H

#include <stddef.h>

/**
 * \defgroup interp_method_config_param_group Interpolation Method Configuration Parameters
 *
 * \brief Generic, type-safe parameter interface for interpolation method
 *        configuration in YAC.
 *
 * \section icparam_overview Overview
 *
 * The interpolation method configuration parameter API provides an abstract,
 * type-safe interface for representing, accessing, and manipulating
 * configuration parameters of interpolation methods. Parameters can be
 * scalars (integer, double, boolean, string, enum, distance, angle), ordered
 * lists, fixed-field structs, or one-of discriminated unions. All parameter
 * handles are opaque and managed by the library.
 *
 * The central (base) type is \ref yac_interp_method_config_param.
 *
 * \section icparam_constructors Parameter constructors
 *
 * Various parameter types are supported, each with its own constructor
 * function. These constructors allocate and initialize parameter objects,
 * which can then be manipulated through the generic interface.
 *
 * \subsection icparam_scalar_factories Scalar parameter constructors
 *
 * | Constructor | Notes |
 * |-------------|-------|
 * | \ref yac_interp_method_config_param_int_new      | Integer value |
 * | \ref yac_interp_method_config_param_dble_new     | Double value |
 * | \ref yac_interp_method_config_param_bool_new     | Boolean value |
 * | \ref yac_interp_method_config_param_str_new      | String value |
 * | \ref yac_interp_method_config_param_enum_new     | Enumeration value |
 * | \ref yac_interp_method_config_param_distance_new | Non-negative distance |
 * | \ref yac_interp_method_config_param_angle_new    | Angle; values are wrapped to \f$[-\pi, \pi)\f$; used for coordinate definition |
 *
 * @remark Distances and angles are internally stored in radians. When
 *         setting/getting these parameters, the `source` argument controls
 *         unit conversion (see @ref yac_interp_method_config_param_source).
 *
 * \subsection icparam_composite_factories Composite parameter constructors
 *
 * | Constructor | Notes |
 * |-------------|-------|
 * | \ref yac_interp_method_config_param_struct_new | Bundles named sub-parameters |
 * | \ref yac_interp_method_config_param_oneof_new  | Discriminated union |
 * | \ref yac_interp_method_config_param_list_new   | Growable list; `NULL`-terminated |
 *
 * \section icparam_access Accessing and modifying parameter functions
 *
 * | Function | Notes |
 * |----------|-------|
 * | \ref yac_interp_method_config_param_get_type         | Get \ref yac_interp_method_config_param_type "parameter type" |
 * | \ref yac_interp_method_config_param_is_default       | Check if parameter is at default value |
 * | \ref yac_interp_method_config_param_get_name         | Get parameter name (if any) |
 * | \ref yac_interp_method_config_param_get_sub_count    | Get number of subparameters (for struct/list/oneof) |
 * | \ref yac_interp_method_config_param_get_sub_by_name  | Get subparameter by name (for struct/oneof) |
 * | \ref yac_interp_method_config_param_get_sub_by_index | Get subparameter by index (for struct/list/oneof) |
 * | \ref yac_interp_method_config_param_append           | Append new subparameter to list parameter |
 * | \ref yac_interp_method_config_param_set_scalar       | Set scalar parameter value from string |
 * | \ref yac_interp_method_config_param_get_scalar       | Get scalar parameter value as string |
 * | \ref yac_interp_method_config_param_set_scalar_int   | Set scalar parameter value as int |
 * | \ref yac_interp_method_config_param_get_scalar_int   | Get scalar parameter value as int |
 * | \ref yac_interp_method_config_param_set_scalar_dble  | Set scalar parameter value as double |
 * | \ref yac_interp_method_config_param_get_scalar_dble  | Get scalar parameter value as double |
 *
 * \section icparam_errors Error handling
 *
 * All API functions return `0` on success and a nonzero value on error.
 * The per-thread error message can be retrieved with
 * \ref yac_interp_method_config_param_get_last_error.
 *
 * \section icparam_lifetime Ownership and lifetime
 *
 * Scalar parameters do **not** own the data they point to. The caller
 * must ensure the backing storage outlives the parameter. Composite
 * parameters (struct, list, oneof) take ownership of their sub-parameter
 * objects and delete them when \ref yac_interp_method_config_param_delete is
 * called on the parent.
 *
 * \section icparam_example Example
 *
 * \dontinclude test_interp_method_config_param.c
 *
 * The following example demonstrates how to use the parameter API to build a
 * parameter tree for a hypothetical interpolation method configuration struct,
 * and how to manipulate it through the generic interface.
 *
 * __The datatype for which we want to build a parameter tree is defined as
 * follows:__
 *
 * The data type contains two scalar fields (`count` and `distance`) and a
 * the `sub` field, which can be one of two different sub-structs
 * (`dummy_sub_a` or `dummy_sub_b`). Each of these sub-structs has its own
 * set of scalar fields.
 *
 * \skip struct dummy_config {
 * \until };
 *
 * __Loopup table for the `sub` field type:__
 *
 * Makes use of the \ref yac_name_type_pair type, which allows to associate
 * multiple names with each sub-parameter type.
 *
 * \skip struct yac_name_type_pair dummy_option_types
 * \until sizeof(dummy_option_types)
 *
 * __Default values for the parameters:__
 *
 * \skip DUMMY_COUNT_DEFAULT
 * \until DUMMY_NAME_DEFAULT
 *
 * __Helper functions:__
 *
 * | Function | Notes |
 * |----------|-------|
 * | \ref dummy_sub_build_param | Builds the parameter tree for a given `dummy_sub` struct, which is the \ref dummy_config.sub "sub" field of \ref dummy_config. |
 * | \ref dummy_sub_factory | The one-of factory for generating the `sub` field and its associated paramter tree. |
 * | \ref dummy_config_get_param | Builds the root parameter tree for \ref dummy_config. |
 *
 * __Definition of the actual object and initialization:__
 *
 * \skip struct dummy_config cfg
 * \until };
 *
 * __Creating the parameter tree for the `dummy_config` object:__
 *
 * \skip config_param
 * \until dummy_config_get_param
 *
 * __Setting some parameter values through the generic interface:__
 *
 * Setting the `distance` parameter to 10 degrees
 * (which is converted to radians internally):
 *
 * \skip dist_param
 * \until YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE
 *
 * Setting the `sub` field to the `dummy_sub_b` variant and setting its `name`
 * parameter to `"test_name"`:
 *
 * \skip sub_param
 * \until YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE
 *
 * __Accessing data through the generic interface:__
 *
 * Getting the `count` parameter value as an integer and printing it:
 *
 * \skip count_value
 * \until print
 *
 * __Deleting the parameter tree:__
 *
 * \skipline yac_interp_method_config_param_delete
 *
 * __Print state of the `dummy_config` object after modifications:__
 *
 * \skip printf
 * \until printf("cfg.sub = NULL\n");
 * \until }
 */

// Opaque handle for a parameter (scalar, struct, or list)
struct yac_interp_method_config_param;

//! Parameter type for generic configuration interface.
enum yac_interp_method_config_param_type {
  //! Uninitialized or error state
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_INVALID = 0,
  //! No value (used for optional/absent parameters)
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_EMPTY,
  //! Single typed value (e.g., int, double, string, enum)
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_SCALAR,
  //! Named, fixed set of subparameters
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_STRUCT,
  //! Ordered, growable list of subparameters
  YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_LIST
};

/**
 * @brief Source of value for set/get operations
 *        (relevant for distance/angle parameters)
 */
enum yac_interp_method_config_param_source {
  /**
   * Getter/setter is called by the parser;
   * values are in external (parser) units (e.g., degrees)
   */
  YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE_PARSER = 0,
  /**
   * Getter/setter is called by the UI;
   * values are in internal units (e.g., radians)
   */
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
