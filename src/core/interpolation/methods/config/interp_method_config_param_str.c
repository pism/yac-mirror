// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interp_method_config_param_str.h"
#include "interp_method_config_param_internal.h"
#include "utils_common.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct yac_interp_method_config_param_str {
  const struct yac_interp_method_config_param_vtable *vtable;
  char *name;
  char **value_ptr;
  char *default_value;
  int allow_NULL;
  int allow_empty;
  size_t max_str_len;
  int has_default;
  int is_defined;
};

static enum yac_interp_method_config_param_type
  yac_interp_method_config_param_str_get_type(
  const struct yac_interp_method_config_param *param) {
  UNUSED(param);
  return YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_SCALAR;
}
/**
 * @brief Check if the string parameter is at its default value.
 *
 * This function compares the current value (*value_ptr) to the default_value.
 * - If allow_NULL is true, both *value_ptr and default_value may be NULL.
 *   - If both are NULL, returns 1 (at default).
 *   - If only one is NULL, returns 0 (not at default).
 * - If both are non-NULL, compares the strings with strcmp.
 *
 * @param param Parameter handle (must be a string parameter)
 * @return 1 if at default, 0 if not
 */
static int yac_interp_method_config_param_str_is_default(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_str *self =
    (const struct yac_interp_method_config_param_str *)param;
  if (!self->has_default) return 0;
  // If one is NULL but not the other, not at default
  if (!*self->value_ptr ^ !self->default_value) return 0;
  // Both are NULL (allowed if allow_NULL), treat as default
  if (!*self->value_ptr) return 1;
  // Both non-NULL, compare string contents
  return strcmp(*self->value_ptr, self->default_value) == 0;
}

static const char *yac_interp_method_config_param_str_get_name(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_str *self =
    (const struct yac_interp_method_config_param_str *)param;
  return self->name;
}

static int yac_interp_method_config_param_str_set_scalar(
  struct yac_interp_method_config_param *param, const char *value_str,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  struct yac_interp_method_config_param_str *self =
    (struct yac_interp_method_config_param_str *)param;

  // Check if value_str is NULL
  if (!value_str) {
    if (self->allow_NULL) {
      free(*self->value_ptr);
      *self->value_ptr = NULL;
      self->is_defined = 1;
      return 0;
    } else {
      char msg[ERROR_BUF_SIZE];
      snprintf(msg, sizeof(msg),
        "NULL value not allowed for parameter '%s'", self->name);
      yac_interp_method_config_param_set_error(msg);
      return 1;
    }
  }
  size_t len = strlen(value_str);

  // Check if empty string is allowed
  if (len == 0) {
    if (self->allow_empty) {
      free(*self->value_ptr);
      *self->value_ptr = xstrdup(value_str);
      self->is_defined = 1;
      return 0;
    } else {
      char msg[ERROR_BUF_SIZE];
      snprintf(msg, sizeof(msg),
        "empty string not allowed for parameter '%s'", self->name);
      yac_interp_method_config_param_set_error(msg);
      return 1;
    }
  }

  // Check if string length exceeds max_str_len
  if (len > self->max_str_len) {
    char msg[ERROR_BUF_SIZE];
    snprintf(msg, sizeof(msg),
      "string length %zu exceeds max_str_len %zu for parameter '%s'",
      len, self->max_str_len, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  free(*self->value_ptr);
  *self->value_ptr = xstrdup(value_str);
  self->is_defined = 1;
  return 0;
}

static int yac_interp_method_config_param_str_get_scalar(
  const struct yac_interp_method_config_param *param, char *buf, size_t buflen,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  const struct yac_interp_method_config_param_str *self =
    (const struct yac_interp_method_config_param_str *)param;
  YAC_ASSERT(
    buf, "ERROR(yac_interp_method_config_param_str_get_scalar): buf is NULL");

  // Check if value is defined (either has default or has been set)
  if (!self->has_default && !self->is_defined) {
    char msg[ERROR_BUF_SIZE];
    snprintf(msg, sizeof(msg),
      "value for parameter '%s' is undefined, user must set it first",
      self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }

  // If value is NULL, check if NULL is allowed
  if (!*self->value_ptr) {
    if (!self->allow_NULL) {
      char msg[ERROR_BUF_SIZE];
      snprintf(msg, sizeof(msg),
        "NULL value not allowed for parameter '%s'", self->name);
      yac_interp_method_config_param_set_error(msg);
      return 1;
    }
    if (buflen > 0) buf[0] = '\0';
    return 0;
  }
  size_t len = strlen(*self->value_ptr);

  // Check if empty string is allowed
  if (len == 0 && !self->allow_empty) {
    char msg[ERROR_BUF_SIZE];
    snprintf(msg, sizeof(msg),
      "empty string not allowed for parameter '%s'", self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }

  // Check if buffer is large enough for the string value
  if (len + 1 > buflen) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "buffer too small for value of parameter '%s'",
      self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }

  // Copy the string value to the buffer (len + 1 <= buflen is guaranteed above)
  memcpy(buf, *self->value_ptr, len + 1);
  return 0;
}

static void yac_interp_method_config_param_str_delete(
  struct yac_interp_method_config_param *param) {
  struct yac_interp_method_config_param_str *self =
    (struct yac_interp_method_config_param_str *)param;
  free(self->name);
  free(self->default_value);
  free(param);
}

static const struct yac_interp_method_config_param_vtable
  yac_interp_method_config_param_str_vtable = {
  .get_type = yac_interp_method_config_param_str_get_type,
  .is_default = yac_interp_method_config_param_str_is_default,
  .get_name = yac_interp_method_config_param_str_get_name,
  .delete = yac_interp_method_config_param_str_delete,
  .get_sub_count = NULL,
  .get_sub_by_name = NULL,
  .get_sub_by_index = NULL,
  .append = NULL,
  .set_scalar = yac_interp_method_config_param_str_set_scalar,
  .get_scalar = yac_interp_method_config_param_str_get_scalar,
  .set_scalar_int = NULL,
  .set_scalar_dble = NULL,
  .get_scalar_int = NULL,
  .get_scalar_dble = NULL
};

struct yac_interp_method_config_param *yac_interp_method_config_param_str_new(
  const char *name, char **value_ptr, const char *default_value,
  int allow_NULL, int allow_empty, size_t max_str_len, int has_default,
  int is_defined) {

  YAC_INTERP_METHOD_CONFIG_PARAM_CHECK_BASIC(
    "yac_interp_method_config_param_str_new");
  YAC_ASSERT_F(
    !has_default || (allow_NULL || default_value),
    "ERROR(yac_interp_method_config_param_str_new): "
    "default_value is NULL but allow_NULL is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !has_default || !default_value || allow_empty ||
    (strlen(default_value) > 0),
    "ERROR(yac_interp_method_config_param_str_new): "
    "default_value is empty but allow_empty is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !has_default || !default_value || (strlen(default_value) <= max_str_len),
    "ERROR(yac_interp_method_config_param_str_new): "
    "default_value length %zu exceeds max_str_len %zu for parameter '%s'",
    default_value ? strlen(default_value) : 0, max_str_len, name);
  YAC_ASSERT_F(
    !is_defined || *value_ptr || allow_NULL,
    "ERROR(yac_interp_method_config_param_str_new): "
    "initial value is NULL but allow_NULL is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !is_defined || !*value_ptr || allow_empty || ((*value_ptr)[0] != '\0'),
    "ERROR(yac_interp_method_config_param_str_new): "
    "initial value is empty but allow_empty is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !is_defined || !*value_ptr || (strlen(*value_ptr) <= max_str_len),
    "ERROR(yac_interp_method_config_param_str_new): "
    "initial value length %zu exceeds max_str_len %zu for parameter '%s'",
    (is_defined && *value_ptr) ? strlen(*value_ptr) : 0, max_str_len, name);
  struct yac_interp_method_config_param_str *self = xmalloc(1 * sizeof(*self));
  self->vtable = &yac_interp_method_config_param_str_vtable;
  self->name = xstrdup(name);
  self->value_ptr = value_ptr;
  self->default_value =
    (has_default && default_value) ? xstrdup(default_value) : NULL;
  self->allow_NULL = allow_NULL;
  self->allow_empty = allow_empty;
  self->max_str_len = max_str_len;
  self->has_default = has_default;
  self->is_defined = is_defined;
  return (struct yac_interp_method_config_param *)self;
}
