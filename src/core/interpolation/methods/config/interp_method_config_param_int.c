// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interp_method_config_param_int.h"
#include "interp_method_config_param_internal.h"
#include "utils_common.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct yac_interp_method_config_param_int {
  const struct yac_interp_method_config_param_vtable *vtable;
  char *name;
  int *value_ptr;
  int default_value;
  int value_min;
  int value_max;
  int has_default;
  int is_defined;
};

static enum yac_interp_method_config_param_type
  yac_interp_method_config_param_int_get_type(
  const struct yac_interp_method_config_param *param) {
  UNUSED(param);
  return YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_SCALAR;
}

static int yac_interp_method_config_param_int_is_default(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_int *self =
    (const struct yac_interp_method_config_param_int *)param;
  if (!self->has_default) return 0;
  return *(self->value_ptr) == self->default_value;
}

static const char *yac_interp_method_config_param_int_get_name(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_int *self =
    (const struct yac_interp_method_config_param_int *)param;
  return self->name;
}

static int yac_interp_method_config_param_int_set_scalar_int(
  struct yac_interp_method_config_param *param, int value,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  struct yac_interp_method_config_param_int *self =
    (struct yac_interp_method_config_param_int *)param;
  if ((value < self->value_min) || (value > self->value_max)) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "value %d out of range [%d, %d] for parameter '%s'",
      value, self->value_min, self->value_max, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  *(self->value_ptr) = value;
  self->is_defined = 1;
  return 0;
}

static int yac_interp_method_config_param_int_set_scalar(
  struct yac_interp_method_config_param *param, const char *value_str,
  enum yac_interp_method_config_param_source source) {
  struct yac_interp_method_config_param_int *self =
    (struct yac_interp_method_config_param_int *)param;
  if (!value_str) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "No value provided for int parameter '%s'", self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  char *endptr = NULL;
  long value = strtol(value_str, &endptr, 10);

  if ((endptr == value_str) || (*endptr != '\0')) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "'%s' is not a valid int for parameter '%s'", value_str, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  // Use int-based setter for range check and assignment
  return
    yac_interp_method_config_param_int_set_scalar_int(param, (int)value, source);
}

static int yac_interp_method_config_param_int_get_scalar_int(
  const struct yac_interp_method_config_param *param, int *value,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  const struct yac_interp_method_config_param_int *self =
    (const struct yac_interp_method_config_param_int *)param;
  YAC_ASSERT(
    value,
    "ERROR(yac_interp_method_config_param_int_get_scalar_int): value is NULL");
  if (!self->has_default && !self->is_defined) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "value for parameter '%s' is undefined, has to be set first",
      self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  *value = *(self->value_ptr);
  return 0;
}

static int yac_interp_method_config_param_int_get_scalar(
  const struct yac_interp_method_config_param *param, char *buf, size_t buflen,
  enum yac_interp_method_config_param_source source) {
  int value;
  int rc = yac_interp_method_config_param_int_get_scalar_int(param, &value, source);
  if (rc != 0) return rc;
  YAC_ASSERT(
    buf, "ERROR(yac_interp_method_config_param_int_get_scalar): buf is NULL");
  int n = snprintf(buf, buflen, "%d", value);
  if ((n < 0) || ((size_t)n >= buflen)) {
    const struct yac_interp_method_config_param_int *self =
      (const struct yac_interp_method_config_param_int *)param;
    char msg[128];
    snprintf(msg, sizeof(msg),
      "buffer too small for value %d of parameter '%s'",
      value, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  return 0;
}

static void yac_interp_method_config_param_int_delete(
  struct yac_interp_method_config_param *param) {
  struct yac_interp_method_config_param_int *self =
    (struct yac_interp_method_config_param_int *)param;
  free(self->name);
  free(param);
}

static const struct yac_interp_method_config_param_vtable
  yac_interp_method_config_param_int_vtable = {
  .get_type = yac_interp_method_config_param_int_get_type,
  .is_default = yac_interp_method_config_param_int_is_default,
  .get_name = yac_interp_method_config_param_int_get_name,
  .delete = yac_interp_method_config_param_int_delete,
  .get_sub_count = NULL,
  .get_sub_by_name = NULL,
  .get_sub_by_index = NULL,
  .append = NULL,
  .set_scalar = yac_interp_method_config_param_int_set_scalar,
  .get_scalar = yac_interp_method_config_param_int_get_scalar,
  .set_scalar_int = yac_interp_method_config_param_int_set_scalar_int,
  .set_scalar_dble = NULL,
  .get_scalar_int = yac_interp_method_config_param_int_get_scalar_int,
  .get_scalar_dble = NULL
};

struct yac_interp_method_config_param *yac_interp_method_config_param_int_new(
  const char *name, int *value_ptr, int default_value,
  int value_min, int value_max, int has_default, int is_defined) {

  YAC_INTERP_METHOD_CONFIG_PARAM_CHECK_BASIC(
    "yac_interp_method_config_param_int_new");
  YAC_ASSERT_F(
    value_min <= value_max,
    "ERROR(yac_interp_method_config_param_int_new): "
    "value_min (%d) > value_max (%d) for parameter '%s'",
    value_min, value_max, name);
  YAC_ASSERT_F(
    !has_default ||
    ((default_value >= value_min) && (default_value <= value_max)),
    "ERROR(yac_interp_method_config_param_int_new): "
    "default_value %d out of range [%d, %d] for parameter '%s'",
    default_value, value_min, value_max, name);
  YAC_ASSERT_F(
    !is_defined || ((*value_ptr >= value_min) && (*value_ptr <= value_max)),
    "ERROR(yac_interp_method_config_param_int_new): "
    "initial value %d out of range [%d, %d] for parameter '%s'",
    *value_ptr, value_min, value_max, name);
  struct yac_interp_method_config_param_int *self = xmalloc(1 * sizeof(*self));
  self->vtable = &yac_interp_method_config_param_int_vtable;
  self->name = xstrdup(name);
  self->value_ptr = value_ptr;
  self->default_value = default_value;
  self->value_min = value_min;
  self->value_max = value_max;
  self->has_default = has_default;
  self->is_defined = is_defined;
  return (struct yac_interp_method_config_param *)self;
}
