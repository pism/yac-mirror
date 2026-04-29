// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interp_method_config_param_list.h"
#include "interp_method_config_param_internal.h"
#include "utils_common.h"
#include <string.h>

struct yac_interp_method_config_param_list {
  const struct yac_interp_method_config_param_vtable *vtable;
  char *name;
  void ***list; // pointer to NULL-terminated array of element pointers
  size_t size;
  struct yac_interp_method_config_param **params;
  yac_interp_method_config_param_factory_ptr default_factory;
};

static enum yac_interp_method_config_param_type
yac_interp_method_config_param_list_get_type(
  const struct yac_interp_method_config_param *param) {
  UNUSED(param);
  return YAC_INTERP_METHOD_CONFIG_PARAM_TYPE_LIST;
}

static int yac_interp_method_config_param_list_is_default(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_list *self =
    (const struct yac_interp_method_config_param_list *)param;
  return (self->size == 0) ? 1 : 0;
}

static const char *yac_interp_method_config_param_list_get_name(
  const struct yac_interp_method_config_param *param) {
  const struct yac_interp_method_config_param_list *self =
    (const struct yac_interp_method_config_param_list *)param;
  return self->name;
}

static int yac_interp_method_config_param_list_get_sub_count(
  const struct yac_interp_method_config_param *param, size_t *count) {
  const struct yac_interp_method_config_param_list *self =
    (const struct yac_interp_method_config_param_list *)param;
  YAC_ASSERT(
    count,
    "ERROR(yac_interp_method_config_param_list_get_sub_count): count is NULL");
  *count = self->size;
  return 0;
}

static int yac_interp_method_config_param_list_get_sub_by_index(
  struct yac_interp_method_config_param *param, size_t idx,
  struct yac_interp_method_config_param **sub_param) {
  struct yac_interp_method_config_param_list *self =
    (struct yac_interp_method_config_param_list *)param;
  YAC_ASSERT(
    sub_param,
    "ERROR(yac_interp_method_config_param_list_get_sub_by_index): "
    "sub_param is NULL");
  if (idx >= self->size) {
    char msg[ERROR_BUF_SIZE];
    snprintf(msg, sizeof(msg),
      "idx %zu exceeds list size (%zu) for parameter '%s'",
      idx, self->size, self->name);
    yac_interp_method_config_param_set_error(msg);
    *sub_param = NULL;
    return 1;
  }
  *sub_param = self->params[idx];
  return 0;
}

static int yac_interp_method_config_param_list_append(
  struct yac_interp_method_config_param *param,
  struct yac_interp_method_config_param **sub_param) {
  struct yac_interp_method_config_param_list *self =
    (struct yac_interp_method_config_param_list *)param;
  YAC_ASSERT(
    sub_param,
    "ERROR(yac_interp_method_config_param_list_append): sub_param is NULL");

  void *new_element = NULL;
  struct yac_interp_method_config_param *new_param = NULL;
  int ret = self->default_factory(&new_element, &new_param);
  if (ret != 0 || !new_param) {
    yac_interp_method_config_param_set_error(
      "default_factory failed");
    return 1;
  }

  size_t n = self->size;
  self->params =
    xrealloc(self->params, (n + 2) * sizeof(*self->params));
  self->params[n] = new_param;
  self->params[n + 1] = NULL;

  void **old_list = *self->list;
  size_t list_n = self->size;
  void **new_list =
    xrealloc(old_list, (list_n + 2) * sizeof(void *));
  new_list[list_n] = new_element;
  new_list[list_n + 1] = NULL;
  *self->list = new_list;
  self->size++;

  *sub_param = new_param;
  return 0;
}

static void yac_interp_method_config_param_list_delete(
  struct yac_interp_method_config_param *param) {
  struct yac_interp_method_config_param_list *self =
    (struct yac_interp_method_config_param_list *)param;

  if (self->params) {
    for (size_t i = 0; i < self->size; ++i)
      yac_interp_method_config_param_delete(self->params[i]);
    free(self->params);
  }

  free(self->name);
  free(param);
}

static const struct yac_interp_method_config_param_vtable
yac_interp_method_config_param_list_vtable = {
  .get_type         = yac_interp_method_config_param_list_get_type,
  .is_default       = yac_interp_method_config_param_list_is_default,
  .get_name         = yac_interp_method_config_param_list_get_name,
  .delete           = yac_interp_method_config_param_list_delete,
  .get_sub_count    = yac_interp_method_config_param_list_get_sub_count,
  .get_sub_by_name  = NULL,
  .get_sub_by_index = yac_interp_method_config_param_list_get_sub_by_index,
  .append           = yac_interp_method_config_param_list_append,
  .set_scalar       = NULL,
  .get_scalar       = NULL,
  .set_scalar_int   = NULL,
  .set_scalar_dble  = NULL,
  .get_scalar_int   = NULL,
  .get_scalar_dble  = NULL
};

/* ------------------------------------------------------------------ */
/* Public constructors                                                  */
/* ------------------------------------------------------------------ */

struct yac_interp_method_config_param * yac_interp_method_config_param_list_new(
  const char *name,
  void ***list,
  yac_interp_method_config_param_factory_ptr default_factory,
  yac_interp_method_config_param_element_get_param_ptr element_get_param) {

  YAC_ASSERT(
    name,
    "ERROR(yac_interp_method_config_param_list_new): name is NULL");
  YAC_ASSERT(
    name[0] != '\0',
    "ERROR(yac_interp_method_config_param_list_new): name is empty");
  YAC_ASSERT(
    list,
    "ERROR(yac_interp_method_config_param_list_new): list is NULL");
  YAC_ASSERT(
    default_factory,
    "ERROR(yac_interp_method_config_param_list_new): "
    "default_factory is NULL");
  YAC_ASSERT(
    (element_get_param != NULL) || (*list == NULL),
    "ERROR(yac_interp_method_config_param_list_new): "
    "element_get_param is NULL, but *list is not NULL");

  struct yac_interp_method_config_param_list *self =
    xmalloc(1 * sizeof(*self));
  self->vtable             = &yac_interp_method_config_param_list_vtable;
  self->name               = xstrdup(name);
  self->list               = list;
  self->size               = 0;
  self->default_factory    = default_factory;
  self->params             = NULL;

  void **arr = *list;
  size_t n = 0;
  if (arr) while (arr[n]) ++n;
  self->size = n;
  if (n > 0) {
    self->params = xmalloc((n + 1) * sizeof(*self->params));
    for (size_t i = 0; i < n; ++i) {
      int ret = element_get_param(arr[i], &self->params[i]);
      YAC_ASSERT(
        ret == 0,
        "ERROR(yac_interp_method_config_param_list_new): "
        "element_get_param failed for existing element");
    }
    self->params[n] = NULL;
  }
  return (struct yac_interp_method_config_param *)self;
}
