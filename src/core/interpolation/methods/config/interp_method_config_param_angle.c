// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "interp_method_config_param_angle.h"
#include "interp_method_config_param_dble.h"
#include "interp_method_config_param_internal.h"
#include "ppm/core.h"
#include "yac_assert.h"

struct yac_interp_method_config_param_angle {
  const struct yac_interp_method_config_param_vtable *vtable;
  struct yac_interp_method_config_param *dble_param;
};

static enum yac_interp_method_config_param_type
  yac_interp_method_config_param_angle_get_type(
  const struct yac_interp_method_config_param *param) {
  UNUSED(param);
  return YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_SCALAR;
}

static int yac_interp_method_config_param_angle_is_default(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_angle *self =
    (const struct yac_interp_method_config_param_angle *)param;
  return yac_interp_method_config_param_is_default(self->dble_param);
}

static const char *yac_interp_method_config_param_angle_get_name(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_angle *self =
    (const struct yac_interp_method_config_param_angle *)param;
  return yac_interp_method_config_param_get_name(self->dble_param);
}

static void yac_interp_method_config_param_angle_delete(
  struct yac_interp_method_config_param *param) {
  struct yac_interp_method_config_param_angle *self =
    (struct yac_interp_method_config_param_angle *)param;
  yac_interp_method_config_param_delete(self->dble_param);
  free(self);
}

static int yac_interp_method_config_param_angle_set_scalar_dble(
  struct yac_interp_method_config_param *param, double value,
  enum yac_interp_method_config_param_source source) {
  struct yac_interp_method_config_param_angle *self =
    (struct yac_interp_method_config_param_angle *)param;
  char const * param_name = yac_interp_method_config_param_get_name(param);

  if (source == YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE_PARSER) {
    value = yac_deg_to_rad(value, param_name);
  } else {
    value = yac_wrap_rad(value, param_name);
  }

  return yac_interp_method_config_param_set_scalar_dble(
    self->dble_param, value, source);
}

static int yac_interp_method_config_param_angle_set_scalar(
  struct yac_interp_method_config_param *param, const char *value_str,
  enum yac_interp_method_config_param_source source) {
  double value;
  if (yac_interp_method_config_param_parse_dble(
        value_str, yac_interp_method_config_param_get_name(param),
        &value)) return 1;
  return
    yac_interp_method_config_param_angle_set_scalar_dble(param, value, source);
}

static int yac_interp_method_config_param_angle_get_scalar_dble(
  const struct yac_interp_method_config_param *param, double *value,
  enum yac_interp_method_config_param_source source) {
  const struct yac_interp_method_config_param_angle *self =
    (const struct yac_interp_method_config_param_angle *)param;
  int ret = yac_interp_method_config_param_get_scalar_dble(
    self->dble_param, value, source);
  if (!ret && (source == YAC_INTERP_METHOD_CONFIG_PARAM_SOURCE_PARSER)) {
    *value =
      yac_rad_to_deg(*value, yac_interp_method_config_param_get_name(param));
  }
  return ret;
}

static int yac_interp_method_config_param_angle_get_scalar(
  const struct yac_interp_method_config_param *param, char *buf, size_t buflen,
  enum yac_interp_method_config_param_source source) {
  double value;
  int ret = yac_interp_method_config_param_angle_get_scalar_dble(
    param, &value, source);
  if (!ret) {
    ret =
      yac_interp_method_config_param_format_scalar_dble(
        buf, buflen, value, "angle value",
        yac_interp_method_config_param_get_name(param));
  }
  return ret;
}

static const struct yac_interp_method_config_param_vtable
  yac_interp_method_config_param_angle_vtable = {
  .get_type = yac_interp_method_config_param_angle_get_type,
  .is_default = yac_interp_method_config_param_angle_is_default,
  .get_name = yac_interp_method_config_param_angle_get_name,
  .delete = yac_interp_method_config_param_angle_delete,
  .get_sub_count = NULL,
  .get_sub_by_name = NULL,
  .get_sub_by_index = NULL,
  .append = NULL,
  .set_scalar = yac_interp_method_config_param_angle_set_scalar,
  .get_scalar = yac_interp_method_config_param_angle_get_scalar,
  .set_scalar_int = NULL,
  .set_scalar_dble = yac_interp_method_config_param_angle_set_scalar_dble,
  .get_scalar_int = NULL,
  .get_scalar_dble = yac_interp_method_config_param_angle_get_scalar_dble
};

struct yac_interp_method_config_param *yac_interp_method_config_param_angle_new(
  const char *name, double *value_ptr, double default_value,
  double value_min, double value_max, int has_default, int is_defined) {


  YAC_INTERP_METHOD_CONFIG_PARAM_CHECK_BASIC(
    "yac_interp_method_config_param_angle_new");
  YAC_ASSERT_F(
    is_defined || (!isnan(*value_ptr) && !isinf(*value_ptr)),
    "ERROR(yac_interp_method_config_param_angle_new): initial value (%g) is not "
    "finite for parameter '%s'",
    *value_ptr, name);
  YAC_ASSERT_F(
    !isnan(value_min) && isfinite(value_min),
    "ERROR(yac_interp_method_config_param_angle_new): value_min (%g) is not "
    "finite for parameter '%s'",
    value_min, name);
  YAC_ASSERT_F(
    !isnan(value_max) && isfinite(value_max),
    "ERROR(yac_interp_method_config_param_angle_new): value_max (%g) is not "
    "finite for parameter '%s'",
    value_max, name);
  YAC_ASSERT_F(
    has_default || !isnan(default_value) || !isinf(default_value),
    "ERROR(yac_interp_method_config_param_angle_new): default_value (%g) is not "
    "finite for parameter '%s' (has_default is false)",
    default_value, name);
  YAC_ASSERT_F(
    value_min <= value_max,
    "ERROR(yac_interp_method_config_param_angle_new): value_min (%g) is greater "
    "than value_max (%g) for parameter '%s'",
    value_min, value_max, name);

  if (has_default) default_value = yac_wrap_rad(default_value, name);

  if (is_defined) *value_ptr = yac_wrap_rad(*value_ptr, name);

  struct yac_interp_method_config_param_angle *self = malloc(sizeof(*self));
  self->vtable = &yac_interp_method_config_param_angle_vtable;
  self->dble_param =
    yac_interp_method_config_param_dble_new(
      name, value_ptr, default_value, value_min, value_max, 0, 0, has_default,
      is_defined);
  return (struct yac_interp_method_config_param *)self;
}