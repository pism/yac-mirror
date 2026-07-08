// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "param_int.h"
#include "param_internal.h"
#include "utils_common.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <limits.h>

struct yac_param_int {
  const struct yac_param_vtable *vtable;
  char *name;
  int *value_ptr;
  int default_value;
  int value_min;
  int value_max;
  int has_default;
  int is_defined;
};

static enum yac_param_type
  yac_param_int_get_type(
  const struct yac_param *param) {
  UNUSED(param);
  return YAC_PARAM_TYPE_SCALAR;
}

static int yac_param_int_is_default(
  const struct yac_param *param) {
  const struct yac_param_int *self =
    (const struct yac_param_int *)param;
  if (!self->has_default) return 0;
  return *(self->value_ptr) == self->default_value;
}

static const char *yac_param_int_get_name(
  const struct yac_param *param) {
  const struct yac_param_int *self =
    (const struct yac_param_int *)param;
  return self->name;
}

static int yac_param_int_set_scalar_int(
  struct yac_param *param, int value) {
  struct yac_param_int *self =
    (struct yac_param_int *)param;
  YAC_PARAM_ASSERT(
    (value >= self->value_min) && (value <= self->value_max),
    "value %d out of range [%d, %d] for parameter '%s'",
    value, self->value_min, self->value_max, self->name);
  *(self->value_ptr) = value;
  self->is_defined = 1;
  return 0;
}

static int yac_param_int_set_scalar(
  struct yac_param *param, const char *value_str) {
  struct yac_param_int *self =
    (struct yac_param_int *)param;
  YAC_PARAM_ASSERT(
    value_str,
    "No value provided for int parameter '%s'", self->name);
  char *endptr = NULL;
  long value = strtol(value_str, &endptr, 10);

  YAC_PARAM_ASSERT(
    (endptr != value_str) && (*endptr == '\0'),
    "'%s' is not a valid int for parameter '%s'", value_str, self->name);
  // Use int-based setter for range check and assignment
  return
    yac_param_int_set_scalar_int(param, (int)value);
}

static int yac_param_int_get_scalar_int(
  const struct yac_param *param, int *value) {
  const struct yac_param_int *self =
    (const struct yac_param_int *)param;
  YAC_ASSERT(value, "value is NULL");
  YAC_PARAM_ASSERT(
    self->has_default || self->is_defined,
    "value for parameter '%s' is undefined, has to be set first",
    self->name);
  *value = *(self->value_ptr);
  return 0;
}

static int yac_param_int_get_scalar(
  const struct yac_param *param, char *buf, size_t buflen) {
  int value;
  int rc = yac_param_int_get_scalar_int(param, &value);
  if (rc != 0) return rc;
  YAC_ASSERT(buf, "buf is NULL");
  int n = snprintf(buf, buflen, "%d", value);
  const struct yac_param_int *self =
    (const struct yac_param_int *)param;
  YAC_PARAM_ASSERT(
    (n >= 0) && ((size_t)n < buflen),
    "buffer too small for value %d of parameter '%s'",
    value, self->name);
  return 0;
}

static int yac_param_int_get_scalar_kind(
  const struct yac_param *param,
  enum yac_param_scalar_kind *scalar_kind) {
  UNUSED(param);
  *scalar_kind = YAC_PARAM_SCALAR_KIND_INT;
  return 0;
}

static void yac_param_int_delete(
  struct yac_param *param) {
  struct yac_param_int *self =
    (struct yac_param_int *)param;
  free(self->name);
  free(param);
}

static int yac_param_int_set_scalar_dble(
  struct yac_param *param, double value) {
  YAC_PARAM_ASSERT(
    (fmod(value, 1.0) == 0.0) &&
    (value >= (double)INT_MIN) && (value <= (double)INT_MAX),
    "value %g cannot be converted to integer without loss "
    "for parameter '%s'",
    value, yac_param_get_name(param));
  return yac_param_int_set_scalar_int(param, (int)value);
}

static int yac_param_int_get_scalar_dble(
  const struct yac_param *param, double *value) {
  int ival;
  int ret = yac_param_int_get_scalar_int(param, &ival);
  if (!ret) {
    *value = (double)ival;
  }
  return ret;
}

static const struct yac_param_vtable
  yac_param_int_vtable = {
  .get_type = yac_param_int_get_type,
  .is_default = yac_param_int_is_default,
  .get_name = yac_param_int_get_name,
  .delete = yac_param_int_delete,
  .get_sub_count = NULL,
  .get_sub_by_name = NULL,
  .get_sub_by_index = NULL,
  .append = NULL,
  .set_scalar = yac_param_int_set_scalar,
  .get_scalar = yac_param_int_get_scalar,
  .get_scalar_kind = yac_param_int_get_scalar_kind,
  .set_scalar_int = yac_param_int_set_scalar_int,
  .set_scalar_dble = yac_param_int_set_scalar_dble,
  .get_scalar_int = yac_param_int_get_scalar_int,
  .get_scalar_dble = yac_param_int_get_scalar_dble
};

struct yac_param *yac_param_int_new(
  const char *name, int *value_ptr, int default_value,
  int value_min, int value_max, int has_default, int is_defined) {

  YAC_PARAM_CHECK_BASIC();
  YAC_ASSERT_F(
    value_min <= value_max,
    "value_min (%d) > value_max (%d) for parameter '%s'",
    value_min, value_max, name);
  YAC_ASSERT_F(
    !has_default ||
    ((default_value >= value_min) && (default_value <= value_max)),
    "default_value %d out of range [%d, %d] for parameter '%s'",
    default_value, value_min, value_max, name);
  YAC_ASSERT_F(
    !is_defined || ((*value_ptr >= value_min) && (*value_ptr <= value_max)),
    "initial value %d out of range [%d, %d] for parameter '%s'",
    *value_ptr, value_min, value_max, name);
  struct yac_param_int *self = xmalloc(1 * sizeof(*self));
  self->vtable = &yac_param_int_vtable;
  self->name = xstrdup(name);
  self->value_ptr = value_ptr;
  self->default_value = default_value;
  self->value_min = value_min;
  self->value_max = value_max;
  self->has_default = has_default;
  self->is_defined = is_defined;
  return (struct yac_param *)self;
}
