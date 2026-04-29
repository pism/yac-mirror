// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interp_method_config_param_bool.h"
#include "interp_method_config_param_internal.h"
#include "utils_common.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>

static const struct yac_name_type_pair bool_table[] = {
  {"false", 0},
  {"False", 0},
  {"FALSE", 0},
  {"no", 0},
  {"NO", 0},
  {"0", 0},
  {"true", 1},
  {"True", 1},
  {"TRUE", 1},
  {"yes", 1},
  {"YES", 1},
  {"1", 1},
};
enum {BOOL_TABLE_SIZE = sizeof(bool_table) / sizeof(bool_table[0])};

struct yac_interp_method_config_param_bool {
  const struct yac_interp_method_config_param_vtable *vtable;
  char *name;
  int *value_ptr;
  int default_value;
  int has_default;
  int is_defined;
};

static enum yac_interp_method_config_param_type
  yac_interp_method_config_param_bool_get_type(
  const struct yac_interp_method_config_param *param) {
  UNUSED(param);
  return YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_SCALAR;
}

static int yac_interp_method_config_param_bool_is_default(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_bool *self =
    (const struct yac_interp_method_config_param_bool *)param;
  if (!self->has_default) return 0;
  return *(self->value_ptr) == self->default_value;
}

static const char *yac_interp_method_config_param_bool_get_name(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_bool *self =
    (const struct yac_interp_method_config_param_bool *)param;
  return self->name;
}

static int yac_interp_method_config_param_bool_set_scalar(
  struct yac_interp_method_config_param *param, const char *value_str,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  struct yac_interp_method_config_param_bool *self =
    (struct yac_interp_method_config_param_bool *)param;
  if (value_str == NULL) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "No value provided for boolean parameter '%s'", self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  int value =
    yac_name_type_pair_get_type(bool_table, BOOL_TABLE_SIZE, value_str);
  if (value == INT_MAX) {
    char msg[ERROR_BUF_SIZE];
    snprintf(msg, sizeof(msg),
      "'%s' is not a valid bool value for parameter '%s'",
      value_str, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  *(self->value_ptr) = value;
  self->is_defined = 1;
  return 0;
}

static int yac_interp_method_config_param_bool_get_scalar(
  const struct yac_interp_method_config_param *param, char *buf, size_t buflen,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  const struct yac_interp_method_config_param_bool *self =
    (const struct yac_interp_method_config_param_bool *)param;
  if (!self || !self->value_ptr || !buf) return 1;
  if (!self->has_default && !self->is_defined) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "value for parameter '%s' is undefined, user must set it first",
      self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  // Use yac_name_type_pair_get_name to get the canonical string for the value
  const char *str =
    yac_name_type_pair_get_name(
      bool_table, BOOL_TABLE_SIZE, *(self->value_ptr));
  YAC_ASSERT(
    str, "ERROR(yac_interp_method_config_param_bool_get_scalar): "
    "internal error");
  YAC_ASSERT(
    str, "ERROR(yac_interp_method_config_param_bool_get_scalar): buf is NULL");
  int n = snprintf(buf, buflen, "%s", str);
  if (n < 0 || (size_t)n >= buflen) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "buffer too small for value '%s' of parameter '%s'", str, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  return 0;
}

// int setter for bool
static int yac_interp_method_config_param_bool_set_scalar_int(
  struct yac_interp_method_config_param *param, int value,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  struct yac_interp_method_config_param_bool *self =
    (struct yac_interp_method_config_param_bool *)param;
  *(self->value_ptr) = (value != 0);
  self->is_defined = 1;
  return 0;
}

// int getter for bool
static int yac_interp_method_config_param_bool_get_scalar_int(
  const struct yac_interp_method_config_param *param, int *value,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  const struct yac_interp_method_config_param_bool *self =
    (const struct yac_interp_method_config_param_bool *)param;
  YAC_ASSERT(
    value, "ERROR(yac_interp_method_config_param_bool_get_scalar): "
    "value is NULL");
  if (!self->has_default && !self->is_defined) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "value for parameter '%s' is undefined, user must set it first",
      self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  *value = *(self->value_ptr);
  return 0;
}

static void yac_interp_method_config_param_bool_delete(
  struct yac_interp_method_config_param *param) {
  struct yac_interp_method_config_param_bool *self =
    (struct yac_interp_method_config_param_bool *)param;
  free(self->name);
  free(param);
}

static const struct yac_interp_method_config_param_vtable
  yac_interp_method_config_param_bool_vtable = {
  .get_type = yac_interp_method_config_param_bool_get_type,
  .is_default = yac_interp_method_config_param_bool_is_default,
  .get_name = yac_interp_method_config_param_bool_get_name,
  .delete = yac_interp_method_config_param_bool_delete,
  .get_sub_count = NULL,
  .get_sub_by_name = NULL,
  .get_sub_by_index = NULL,
  .append = NULL,
  .set_scalar = yac_interp_method_config_param_bool_set_scalar,
  .get_scalar = yac_interp_method_config_param_bool_get_scalar,
  .set_scalar_int = yac_interp_method_config_param_bool_set_scalar_int,
  .set_scalar_dble = NULL,
  .get_scalar_int = yac_interp_method_config_param_bool_get_scalar_int,
  .get_scalar_dble = NULL
};

struct yac_interp_method_config_param *yac_interp_method_config_param_bool_new(
  const char *name, int *value_ptr, int default_value, int has_default,
  int is_defined) {

  YAC_INTERP_METHOD_CONFIG_PARAM_CHECK_BASIC(
    "yac_interp_method_config_param_bool_new");
  YAC_ASSERT_F(
    !is_defined || ((*value_ptr == 0) || (*value_ptr == 1)),
    "ERROR(yac_interp_method_config_param_bool_new): "
    "initial value %d is not a valid bool for parameter '%s'",
    *value_ptr, name);
  struct yac_interp_method_config_param_bool *self = xmalloc(1 * sizeof(*self));
  self->vtable = &yac_interp_method_config_param_bool_vtable;
  self->name = xstrdup(name);
  self->value_ptr = value_ptr;
  self->default_value = default_value;
  self->has_default = has_default;
  self->is_defined = is_defined;
  return (struct yac_interp_method_config_param *)self;
}
