// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interp_method_config_param_dble.h"
#include "interp_method_config_param_internal.h"
#include "utils_common.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

struct yac_interp_method_config_param_dble {
  const struct yac_interp_method_config_param_vtable *vtable;
  char *name;
  double *value_ptr;
  double default_value;
  double value_min;
  double value_max;
  int allow_nan;
  int allow_inf;
  int has_default;
  int is_defined;
};

static enum yac_interp_method_config_param_type
  yac_interp_method_config_param_dble_get_type(
  const struct yac_interp_method_config_param *param) {
  UNUSED(param);
  return YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_SCALAR;
}

static int yac_interp_method_config_param_dble_is_default(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_dble *self =
    (const struct yac_interp_method_config_param_dble *)param;
  // Use memcmp to ensure correct working even in case one of the two values
  // is nan
  if (!self->has_default) return 0;
  return memcmp(self->value_ptr, &self->default_value, sizeof(double)) == 0;
}

static const char *yac_interp_method_config_param_dble_get_name(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_dble *self =
    (const struct yac_interp_method_config_param_dble *)param;
  return self->name;
}

static int yac_interp_method_config_param_dble_set_scalar_dble(
  struct yac_interp_method_config_param *param, double value,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  struct yac_interp_method_config_param_dble *self =
    (struct yac_interp_method_config_param_dble *)param;
  if (!self->allow_nan && isnan(value)) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "value %g is not allowed (NaN) for parameter '%s'",
      value, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  if (!self->allow_inf && isinf(value)) {
    char msg[128];
    snprintf(msg, sizeof(msg),
      "value %g is not allowed (Inf) for parameter '%s'",
      value, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  if (!isnan(value) && !isinf(value) &&
      (value < self->value_min || value > self->value_max)) {
    char msg[ERROR_BUF_SIZE];
    snprintf(msg, sizeof(msg),
      "value %g out of range [%g, %g] for parameter '%s'",
      value, self->value_min, self->value_max, self->name);
    yac_interp_method_config_param_set_error(msg);
    return 1;
  }
  *(self->value_ptr) = value;
  self->is_defined = 1;
  return 0;
}

static int yac_interp_method_config_param_dble_set_scalar(
  struct yac_interp_method_config_param *param, const char *value_str,
  enum yac_interp_method_config_param_source source) {
  struct yac_interp_method_config_param_dble *self =
    (struct yac_interp_method_config_param_dble *)param;
  double value;
  if (yac_interp_method_config_param_parse_dble(
        value_str, self->name, &value)) return 1;
  return
    yac_interp_method_config_param_dble_set_scalar_dble(param, value, source);
}

static int yac_interp_method_config_param_dble_get_scalar_dble(
  const struct yac_interp_method_config_param *param, double *value,
  enum yac_interp_method_config_param_source source) {
  UNUSED(source);
  const struct yac_interp_method_config_param_dble *self =
    (const struct yac_interp_method_config_param_dble *)param;
  YAC_ASSERT(
    value,
    "ERROR(yac_interp_method_config_param_dble_get_scalar_dble): value is NULL");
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

static int yac_interp_method_config_param_dble_get_scalar(
  const struct yac_interp_method_config_param *param, char *buf, size_t buflen,
  enum yac_interp_method_config_param_source source) {
  double value;
  int ret =
    yac_interp_method_config_param_dble_get_scalar_dble(param, &value, source);
  if (ret) return ret;
  YAC_ASSERT(
    buf, "ERROR(yac_interp_method_config_param_dble_get_scalar): buf is NULL");
  const struct yac_interp_method_config_param_dble *self =
    (const struct yac_interp_method_config_param_dble *)param;
  return yac_interp_method_config_param_format_scalar_dble(
    buf, buflen, value, "value", self->name);
}

static void yac_interp_method_config_param_dble_delete(
  struct yac_interp_method_config_param *param) {
  struct yac_interp_method_config_param_dble *self =
    (struct yac_interp_method_config_param_dble *)param;
  free(self->name);
  free(param);
}

static const struct yac_interp_method_config_param_vtable
  yac_interp_method_config_param_dble_vtable = {
  .get_type = yac_interp_method_config_param_dble_get_type,
  .is_default = yac_interp_method_config_param_dble_is_default,
  .get_name = yac_interp_method_config_param_dble_get_name,
  .delete = yac_interp_method_config_param_dble_delete,
  .get_sub_count = NULL,
  .get_sub_by_name = NULL,
  .get_sub_by_index = NULL,
  .append = NULL,
  .set_scalar = yac_interp_method_config_param_dble_set_scalar,
  .get_scalar = yac_interp_method_config_param_dble_get_scalar,
  .set_scalar_int = NULL,
  .set_scalar_dble = yac_interp_method_config_param_dble_set_scalar_dble,
  .get_scalar_int = NULL,
  .get_scalar_dble = yac_interp_method_config_param_dble_get_scalar_dble
};

struct yac_interp_method_config_param *yac_interp_method_config_param_dble_new(
  const char *name, double *value_ptr, double default_value,
  double value_min, double value_max, int allow_nan, int allow_inf,
  int has_default, int is_defined) {

  YAC_INTERP_METHOD_CONFIG_PARAM_CHECK_BASIC(
    "yac_interp_method_config_param_dble_new");
  YAC_ASSERT_F(
    value_min <= value_max,
    "ERROR(yac_interp_method_config_param_dble_new): "
    "value_min (%g) > value_max (%g) for parameter '%s'",
    value_min, value_max, name);
  int default_is_nan = isnan(default_value);
  int default_is_inf = isinf(default_value);
  YAC_ASSERT_F(
    !has_default || (allow_nan || !default_is_nan),
    "ERROR(yac_interp_method_config_param_dble_new): "
    "default_value is NaN but allow_nan is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !has_default || (allow_inf || !default_is_inf),
    "ERROR(yac_interp_method_config_param_dble_new): "
    "default_value is Inf but allow_inf is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !has_default ||
    (default_is_nan || default_is_inf ||
      (default_value >= value_min && default_value <= value_max)),
    "ERROR(yac_interp_method_config_param_dble_new): "
    "default_value %g out of range [%g, %g] for parameter '%s'",
      default_value, value_min, value_max, name);
  int initial_is_nan = isnan(*value_ptr);
  int initial_is_inf = isinf(*value_ptr);
  YAC_ASSERT_F(
    !is_defined || (allow_nan || !initial_is_nan),
    "ERROR(yac_interp_method_config_param_dble_new): "
    "initial value is NaN but allow_nan is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !is_defined || (allow_inf || !initial_is_inf),
    "ERROR(yac_interp_method_config_param_dble_new): "
    "initial value is Inf but allow_inf is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !is_defined ||
    (initial_is_nan || initial_is_inf ||
      ((*value_ptr >= value_min) && (*value_ptr <= value_max))),
    "ERROR(yac_interp_method_config_param_dble_new): "
    "initial value %g out of range [%g, %g] for parameter '%s'",
    *value_ptr, value_min, value_max, name);
  struct yac_interp_method_config_param_dble *self = xmalloc(1 * sizeof(*self));
  self->vtable = &yac_interp_method_config_param_dble_vtable;
  self->name = xstrdup(name);
  self->value_ptr = value_ptr;
  self->default_value = default_value;
  self->value_min = value_min;
  self->value_max = value_max;
  self->allow_nan = allow_nan;
  self->allow_inf = allow_inf;
  self->has_default = has_default;
  self->is_defined = is_defined;
  return (struct yac_interp_method_config_param *)self;
}
