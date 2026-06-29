// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "param_dble.h"
#include "param_internal.h"
#include "utils_common.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <limits.h>

struct yac_param_dble {
  const struct yac_param_vtable *vtable;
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

static enum yac_param_type
  yac_param_dble_get_type(
  const struct yac_param *param) {
  UNUSED(param);
  return YAC_PARAM_TYPE_SCALAR;
}

static int yac_param_dble_is_default(
  const struct yac_param *param) {
  const struct yac_param_dble *self =
    (const struct yac_param_dble *)param;
  // Use memcmp to ensure correct working even in case one of the two values
  // is nan
  if (!self->has_default) return 0;
  return memcmp(self->value_ptr, &self->default_value, sizeof(double)) == 0;
}

static const char *yac_param_dble_get_name(
  const struct yac_param *param) {
  const struct yac_param_dble *self =
    (const struct yac_param_dble *)param;
  return self->name;
}

static int yac_param_dble_set_scalar_dble(
  struct yac_param *param, double value) {
  struct yac_param_dble *self =
    (struct yac_param_dble *)param;
  YAC_PARAM_ASSERT(
    self->allow_nan || !isnan(value),
    "value %g is not allowed (NaN) for parameter '%s'",
    value, self->name);
  YAC_PARAM_ASSERT(
    self->allow_inf || !isinf(value),
    "value %g is not allowed (Inf) for parameter '%s'",
    value, self->name);
  YAC_PARAM_ASSERT(
    isnan(value) || isinf(value) ||
      ((value >= self->value_min) && (value <= self->value_max)),
    "value %g out of range [%g, %g] for parameter '%s'",
    value, self->value_min, self->value_max, self->name);
  *(self->value_ptr) = value;
  self->is_defined = 1;
  return 0;
}

static int yac_param_dble_set_scalar(
  struct yac_param *param, const char *value_str) {
  struct yac_param_dble *self =
    (struct yac_param_dble *)param;
  double value;
  if (yac_param_parse_dble(
        value_str, self->name, &value)) return 1;
  return
    yac_param_dble_set_scalar_dble(param, value);
}

static int yac_param_dble_get_scalar_dble(
  const struct yac_param *param, double *value) {
  const struct yac_param_dble *self =
    (const struct yac_param_dble *)param;
  YAC_ASSERT(
    value,
    "ERROR(yac_param_dble_get_scalar_dble): value is NULL");
  YAC_PARAM_ASSERT(
    self->has_default || self->is_defined,
    "value for parameter '%s' is undefined, user must set it first",
    self->name);
  *value = *(self->value_ptr);
  return 0;
}

static int yac_param_dble_get_scalar(
  const struct yac_param *param, char *buf, size_t buflen) {
  double value;
  int ret =
    yac_param_dble_get_scalar_dble(param, &value);
  if (ret) return ret;
  YAC_ASSERT(
    buf, "ERROR(yac_param_dble_get_scalar): buf is NULL");
  const struct yac_param_dble *self =
    (const struct yac_param_dble *)param;
  return yac_param_format_scalar_dble(
    buf, buflen, value, "value", self->name);
}

static int yac_param_dble_set_scalar_int(
  struct yac_param *param, int value) {
  return yac_param_dble_set_scalar_dble(param, (double)value);
}

static int yac_param_dble_get_scalar_int(
  const struct yac_param *param, int *value) {
  double dval;
  int ret = yac_param_dble_get_scalar_dble(param, &dval);
  if (!ret) {
    YAC_PARAM_ASSERT(
      (fmod(dval, 1.0) == 0.0) &&
      (dval >= (double)INT_MIN) && (dval <= (double)INT_MAX),
      "value %g cannot be converted to integer without loss "
      "for parameter '%s'",
      dval, yac_param_get_name(param));
    *value = (int)dval;
  }
  return ret;
}

static void yac_param_dble_delete(
  struct yac_param *param) {
  struct yac_param_dble *self =
    (struct yac_param_dble *)param;
  free(self->name);
  free(param);
}

static const struct yac_param_vtable
  yac_param_dble_vtable = {
  .get_type = yac_param_dble_get_type,
  .is_default = yac_param_dble_is_default,
  .get_name = yac_param_dble_get_name,
  .delete = yac_param_dble_delete,
  .get_sub_count = NULL,
  .get_sub_by_name = NULL,
  .get_sub_by_index = NULL,
  .append = NULL,
  .set_scalar = yac_param_dble_set_scalar,
  .get_scalar = yac_param_dble_get_scalar,
  .set_scalar_int = yac_param_dble_set_scalar_int,
  .set_scalar_dble = yac_param_dble_set_scalar_dble,
  .get_scalar_int = yac_param_dble_get_scalar_int,
  .get_scalar_dble = yac_param_dble_get_scalar_dble
};

struct yac_param *yac_param_dble_new(
  const char *name, double *value_ptr, double default_value,
  double value_min, double value_max, int allow_nan, int allow_inf,
  int has_default, int is_defined) {

  YAC_PARAM_CHECK_BASIC(
    "yac_param_dble_new");
  YAC_ASSERT_F(
    value_min <= value_max,
    "ERROR(yac_param_dble_new): "
    "value_min (%g) > value_max (%g) for parameter '%s'",
    value_min, value_max, name);
  int default_is_nan = isnan(default_value);
  int default_is_inf = isinf(default_value);
  YAC_ASSERT_F(
    !has_default || (allow_nan || !default_is_nan),
    "ERROR(yac_param_dble_new): "
    "default_value is NaN but allow_nan is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !has_default || (allow_inf || !default_is_inf),
    "ERROR(yac_param_dble_new): "
    "default_value is Inf but allow_inf is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !has_default ||
    (default_is_nan || default_is_inf ||
      (default_value >= value_min && default_value <= value_max)),
    "ERROR(yac_param_dble_new): "
    "default_value %g out of range [%g, %g] for parameter '%s'",
      default_value, value_min, value_max, name);
  int initial_is_nan = isnan(*value_ptr);
  int initial_is_inf = isinf(*value_ptr);
  YAC_ASSERT_F(
    !is_defined || (allow_nan || !initial_is_nan),
    "ERROR(yac_param_dble_new): "
    "initial value is NaN but allow_nan is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !is_defined || (allow_inf || !initial_is_inf),
    "ERROR(yac_param_dble_new): "
    "initial value is Inf but allow_inf is false for parameter '%s'",
    name);
  YAC_ASSERT_F(
    !is_defined ||
    (initial_is_nan || initial_is_inf ||
      ((*value_ptr >= value_min) && (*value_ptr <= value_max))),
    "ERROR(yac_param_dble_new): "
    "initial value %g out of range [%g, %g] for parameter '%s'",
    *value_ptr, value_min, value_max, name);
  struct yac_param_dble *self = xmalloc(1 * sizeof(*self));
  self->vtable = &yac_param_dble_vtable;
  self->name = xstrdup(name);
  self->value_ptr = value_ptr;
  self->default_value = default_value;
  self->value_min = value_min;
  self->value_max = value_max;
  self->allow_nan = allow_nan;
  self->allow_inf = allow_inf;
  self->has_default = has_default;
  self->is_defined = is_defined;
  return (struct yac_param *)self;
}
