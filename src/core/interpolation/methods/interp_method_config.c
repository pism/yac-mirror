// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "utils_common.h"
#include "parameter/param.h"
#include "parameter/param_utils.h"
#include "yac_mpi_internal.h"

#include "interp_method_config.h"
#include "interp_method_config_internal.h"
#include "interp_method_avg.h"
#include "interp_method_check.h"
#include "interp_method_conserv.h"
#include "interp_method_creep.h"
#include "interp_method_ncc.h"
#include "interp_method_nnn.h"
#include "interp_method_dnn.h"
#include "interp_method_fixed.h"
#include "interp_method_file.h"
#include "interp_method_hcsbb.h"
#include "interp_method_spmap.h"
#include "interp_method_callback.h"
#include "parameter/param.h"
#include "yac_assert.h"
#include "utils_common.h"

typedef struct yac_interp_method_config *(*interp_method_default_ctor)(void);

static interp_method_default_ctor const interp_method_default_ctors[] = {
  [YAC_AVERAGE]                   = yac_interp_method_config_default_avg_new,
  [YAC_NEAREST_CORNER_CELLS]      = yac_interp_method_config_default_ncc_new,
  [YAC_N_NEAREST_NEIGHBOR]        = yac_interp_method_config_default_nnn_new,
  [YAC_RADIAL_BASIS_FUNCTION]     = yac_interp_method_config_default_rbf_new,
  [YAC_DISTANCE_NEAREST_NEIGHBOR] = yac_interp_method_config_default_dnn_new,
  [YAC_CONSERVATIVE]              = yac_interp_method_config_default_conserv_new,
  [YAC_FIXED_VALUE]               = yac_interp_method_config_default_fixed_new,
  [YAC_USER_FILE]                 = yac_interp_method_config_default_file_new,
  [YAC_CHECK]                     = yac_interp_method_config_default_check_new,
  [YAC_BERNSTEIN_BEZIER]          = yac_interp_method_config_default_hcsbb_new,
  [YAC_CREEP]                     = yac_interp_method_config_default_creep_new,
  [YAC_USER_CALLBACK]             = yac_interp_method_config_default_callback_new,
  [YAC_SOURCE_TO_TARGET_MAP]      = yac_interp_method_config_default_spmap_new,
};

DEF_NAME_TYPE_PAIRS(
  interp_method_name_ctor_map,
  DEF_NAME_TYPE_PAIR(average,              YAC_AVERAGE),
  DEF_NAME_TYPE_PAIR(avg,                  YAC_AVERAGE),
  DEF_NAME_TYPE_PAIR(ncc,                  YAC_NEAREST_CORNER_CELLS),
  DEF_NAME_TYPE_PAIR(nnn,                  YAC_N_NEAREST_NEIGHBOR),
  DEF_NAME_TYPE_PAIR(rbf,                  YAC_RADIAL_BASIS_FUNCTION),
  DEF_NAME_TYPE_PAIR(dnn,                  YAC_DISTANCE_NEAREST_NEIGHBOR),
  DEF_NAME_TYPE_PAIR(conservative,         YAC_CONSERVATIVE),
  DEF_NAME_TYPE_PAIR(conserv,              YAC_CONSERVATIVE),
  DEF_NAME_TYPE_PAIR(fixed,                YAC_FIXED_VALUE),
  DEF_NAME_TYPE_PAIR(user_file,            YAC_USER_FILE),
  DEF_NAME_TYPE_PAIR(file,                 YAC_USER_FILE),
  DEF_NAME_TYPE_PAIR(check,                YAC_CHECK),
  DEF_NAME_TYPE_PAIR(bernstein_bezier,     YAC_BERNSTEIN_BEZIER),
  DEF_NAME_TYPE_PAIR(hcsbb,                YAC_BERNSTEIN_BEZIER),
  DEF_NAME_TYPE_PAIR(creep,                YAC_CREEP),
  DEF_NAME_TYPE_PAIR(user_callback,        YAC_USER_CALLBACK),
  DEF_NAME_TYPE_PAIR(callback,             YAC_USER_CALLBACK),
  DEF_NAME_TYPE_PAIR(source_to_target_map, YAC_SOURCE_TO_TARGET_MAP),
  DEF_NAME_TYPE_PAIR(spmap,                YAC_SOURCE_TO_TARGET_MAP))

#define YAC_ASSERT_VTABLE_FUNC(CONFIG, FUNC) \
  YAC_ASSERT_FUNC( \
    (CONFIG)->vtable, "yac_interp_method_config_" #FUNC, "vtable is NULL"); \
  YAC_ASSERT_FUNC( \
    (CONFIG)->vtable->FUNC, "yac_interp_method_config_" #FUNC, \
    #FUNC " function pointer is NULL")

void yac_interp_method_config_delete(struct yac_interp_method_config *config) {
  if (config) {
    if (config->root_param_cache != NULL) {
      yac_param_delete(config->root_param_cache);
      config->root_param_cache = NULL;
    }
    YAC_ASSERT_VTABLE_FUNC(config, delete);
    config->vtable->delete(config);
  }
}

struct yac_interp_method_config *yac_interp_method_config_copy(
    const struct yac_interp_method_config *config) {
  struct yac_interp_method_config * copy = NULL;
  if (config) {
    YAC_ASSERT_VTABLE_FUNC(config, copy);
    copy = config->vtable->copy(config);
  }
  return copy;
}

static int yac_interp_method_config_undefined_compare(
    void const *a, void const *b) {
  UNUSED(a);
  UNUSED(b);
  return 0;
}

int yac_interp_method_config_compare(
    const struct yac_interp_method_config *a,
    const struct yac_interp_method_config *b) {
  enum yac_interpolation_list a_type = YAC_UNDEFINED;
  enum yac_interpolation_list b_type = YAC_UNDEFINED;
  int (*compare)(void const *, void const *) =
    yac_interp_method_config_undefined_compare;
  if (a) {
    YAC_ASSERT_VTABLE_FUNC(a, get_type);
    YAC_ASSERT_VTABLE_FUNC(a, compare);
    a_type = a->vtable->get_type();
    compare = a->vtable->compare;
  }
  if (b) {
    YAC_ASSERT_VTABLE_FUNC(b, get_type);
    b_type = b->vtable->get_type();
  }
  if (a_type != b_type) {
    return ((a_type > b_type) - (a_type < b_type));
  }
  return compare(a, b);
}

size_t yac_interp_method_config_get_pack_size(
    const struct yac_interp_method_config *config, MPI_Comm comm) {

  int type_pack_size = 0;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &type_pack_size), comm);
  size_t pack_size = (size_t)type_pack_size;

  if (config != NULL) {

    struct yac_param * root_param = yac_interp_method_config_get_param(config);
    YAC_ASSERT(root_param != NULL, "failed to get method parameter tree");

    pack_size += yac_param_get_pack_size(root_param, comm, __func__);
  }

  return pack_size;
}

void yac_interp_method_config_pack(
    const struct yac_interp_method_config *config,
    void *buffer, int buffer_size, int *position, MPI_Comm comm) {

  int type = YAC_UNDEFINED;
  if (config != NULL) {
    YAC_ASSERT_VTABLE_FUNC(config, get_type);
    type = (int)config->vtable->get_type();
  }
  yac_mpi_call(
    MPI_Pack(&type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  if (config == NULL) return;

  struct yac_param * root_param = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root_param != NULL, "failed to get method parameter tree");

  yac_param_pack(root_param, buffer, buffer_size, position, comm, __func__);
}

struct yac_interp_method_config *yac_interp_method_config_unpack(
    void *buffer, int buffer_size, int *position, MPI_Comm comm) {

  int type = YAC_UNDEFINED;
  yac_mpi_call(
    MPI_Unpack(buffer, buffer_size, position, &type, 1, MPI_INT, comm), comm);
  if (type == YAC_UNDEFINED) return NULL;

  char const * method_name =
    yac_name_type_pair_get_name(
      interp_method_name_ctor_map, interp_method_name_ctor_map_size, type);
  YAC_ASSERT_F(method_name != NULL, "invalid method type %d", type);

  struct yac_interp_method_config * config =
    yac_interp_method_config_default_from_name_new(method_name);

  struct yac_param * root_param = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root_param != NULL, "failed to get method parameter tree");

  yac_param_unpack(root_param, buffer, buffer_size, position, comm, __func__);

  return config;
}

enum yac_interpolation_list yac_interp_method_config_get_type(
  struct yac_interp_method_config const *config) {

  enum yac_interpolation_list type = YAC_UNDEFINED;
  if (config) {
    YAC_ASSERT_VTABLE_FUNC(config, get_type);
    type = config->vtable->get_type();
  }
  return type;
}

struct yac_param;
struct yac_param *yac_interp_method_config_get_param(
  struct yac_interp_method_config const *config) {
  struct yac_param *param = NULL;
  if (config) {
    if (config->root_param_cache == NULL) {
      YAC_ASSERT_VTABLE_FUNC(config, get_param);
      ((struct yac_interp_method_config *)config)->root_param_cache =
        config->vtable->get_param(config);
    }
    param = config->root_param_cache;
  }
  return param;
}

struct yac_interp_method_config *yac_interp_method_config_default_from_name_new(
  char const *method_name) {

  YAC_ASSERT(method_name != NULL, "method_name is NULL");

  int type_int =
    yac_name_type_pair_get_type(
      interp_method_name_ctor_map, interp_method_name_ctor_map_size,
      method_name);
  YAC_ASSERT_F(
    type_int != INT_MAX, "unknown interpolation method name \"%s\"",
    method_name);

  enum yac_interpolation_list type = (enum yac_interpolation_list)type_int;
  YAC_ASSERT_F(
    type != YAC_UNDEFINED, "method name \"%s\" maps to YAC_UNDEFINED",
    method_name);

  YAC_ASSERT_F(
    type < YAC_LAST, "method name \"%s\" maps to invalid type %d",
    method_name, type);

  interp_method_default_ctor ctor = interp_method_default_ctors[type];
  YAC_ASSERT_F(
    ctor != NULL, "method name \"%s\" maps to NULL constructor", method_name);

  struct yac_interp_method_config * config = ctor();

  return config;
}

struct interp_method *yac_interp_method_config_generate(
  const struct yac_interp_method_config *config) {
  struct interp_method * method = NULL;
  if (config) {
    YAC_ASSERT_VTABLE_FUNC(config, generate);
    method = config->vtable->generate(config);
  }
  return method;
}

//------------------------------------------------------------------------------
// User-oriented parameter access convenience functions
//------------------------------------------------------------------------------

// Maximum length of a single path component (incl. NUL terminator).
#define YAC_PARAM_PATH_COMPONENT_MAX 128

/**
 * Return non-zero if `str` is a valid non-negative decimal integer and store
 * the parsed value in `*idx`.
 */
static int parse_index(char const * str, size_t * idx) {
  if (!str || !*str) return 0;
  for (char const * p = str; *p; ++p)
    if (*p < '0' || *p > '9') return 0;
  unsigned long v = strtoul(str, NULL, 10);
  *idx = (size_t)v;
  return 1;
}

/**
 * Navigate the parameter tree by the dot-separated `path` starting from
 * `root`. Named components are resolved via yac_param_get_sub_by_name;
 * purely-numeric components are resolved via yac_param_get_sub_by_index so
 * that list elements can be addressed (e.g. "overwrite.0.spread_distance").
 * Aborts via YAC_ASSERT on any navigation error.
 *
 * Returns the leaf param handle (NOT owned by caller; lives inside the tree
 * rooted at `root`).
 */
static struct yac_param * navigate_param_path(
  struct yac_param * root, char const * path, char const * routine) {

  struct yac_param * current = root;

  // Walk the dot-separated path component by component without modifying the
  // original string (strtok would modify it).
  char const * seg_start = path;
  while (1) {
    char const * dot = strchr(seg_start, '.');
    size_t seg_len = dot ? (size_t)(dot - seg_start) : strlen(seg_start);

    YAC_ASSERT_F_FUNC(
      seg_len > 0 && seg_len < YAC_PARAM_PATH_COMPONENT_MAX, routine,
      "invalid path component length in path \"%s\"", path);

    char component[YAC_PARAM_PATH_COMPONENT_MAX];
    memcpy(component, seg_start, seg_len);
    component[seg_len] = '\0';

    struct yac_param * sub = NULL;
    size_t idx;
    if (parse_index(component, &idx)) {
      int ierr = yac_param_get_sub_by_index(current, idx, &sub);
      YAC_ASSERT_F_FUNC(
        ierr == 0, routine,
        "failed to navigate to index %zu in path \"%s\": %s",
        idx, path, yac_param_get_last_error());
    } else {
      int ierr = yac_param_get_sub_by_name(current, component, &sub);
      YAC_ASSERT_F_FUNC(
        ierr == 0, routine,
        "failed to navigate to \"%s\" in path \"%s\": %s",
        component, path, yac_param_get_last_error());
    }
    current = sub;

    if (!dot) break;
    seg_start = dot + 1;
  }
  return current;
}

void yac_interp_method_config_set_param_str(
  struct yac_interp_method_config *config,
  char const *path, char const *value) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");
  YAC_ASSERT(value != NULL, "value is NULL");

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root != NULL, "failed to get parameter tree");

  struct yac_param * target =
    navigate_param_path(root, path, "yac_interp_method_config_set_param_str");
  int ierr = yac_param_set_scalar(target, value);
  YAC_ASSERT_F(
    ierr == 0, "failed to set \"%s\" to \"%s\": %s",
    path, value, yac_param_get_last_error());
}

void yac_interp_method_config_set_param_int(
  struct yac_interp_method_config *config,
  char const *path, int value) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root != NULL, "failed to get parameter tree");

  struct yac_param * target =
    navigate_param_path(root, path, "yac_interp_method_config_set_param_int");
  int ierr = yac_param_set_scalar_int(target, value);
  YAC_ASSERT_F(
    ierr == 0, "failed to set \"%s\" to %d: %s",
    path, value, yac_param_get_last_error());
}

void yac_interp_method_config_set_param_dble(
  struct yac_interp_method_config *config,
  char const *path, double value) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root != NULL, "failed to get parameter tree");

  struct yac_param * target =
    navigate_param_path(root, path, "yac_interp_method_config_set_param_dble");
  int ierr = yac_param_set_scalar_dble(target, value);
  YAC_ASSERT_F(
    ierr == 0, "failed to set \"%s\": %s", path, yac_param_get_last_error());
}

int yac_interp_method_config_get_param_int(
  struct yac_interp_method_config const *config,
  char const *path) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root != NULL, "failed to get parameter tree");

  struct yac_param * target =
    navigate_param_path(root, path, "yac_interp_method_config_get_param_int");
  int value = INT_MAX;
  int ierr = yac_param_get_scalar_int(target, &value);
  YAC_ASSERT_F(
    ierr == 0, "failed to get \"%s\" as int: %s",
    path, yac_param_get_last_error());

  return value;
}

double yac_interp_method_config_get_param_dble(
  struct yac_interp_method_config const *config,
  char const *path) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root != NULL, "failed to get parameter tree");

  struct yac_param * target =
    navigate_param_path(root, path, "yac_interp_method_config_get_param_dble");
  double value = 0.0;
  int ierr = yac_param_get_scalar_dble(target, &value);
  YAC_ASSERT_F(
    ierr == 0, "failed to get \"%s\" as double: %s",
    path, yac_param_get_last_error());

  return value;
}

char * yac_interp_method_config_get_param_str(
  struct yac_interp_method_config const *config,
  char const *path) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root != NULL, "failed to get parameter tree");

  struct yac_param * target =
    navigate_param_path(root, path, "yac_interp_method_config_get_param_str");

  // Use a buffer large enough for any reasonable string parameter value.
  char buf[4096];
  int ierr = yac_param_get_scalar(target, buf, sizeof(buf));
  YAC_ASSERT_F(
    ierr == 0, "failed to get \"%s\" as string: %s",
    path, yac_param_get_last_error());


  return xstrdup(buf);
}

void yac_interp_method_config_get_param_str_f2c(
  struct yac_interp_method_config const *config,
  char const *path,
  char *buf,
  int buflen) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");
  YAC_ASSERT(buf != NULL, "buf is NULL");
  YAC_ASSERT(buflen > 0, "buflen must be positive");

  char * str = yac_interp_method_config_get_param_str(config, path);
  strncpy(buf, str, (size_t)buflen);
  buf[buflen - 1] = '\0';
  free(str);
}

size_t yac_interp_method_config_get_list_size(
  struct yac_interp_method_config const *config,
  char const *path) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root != NULL, "failed to get parameter tree");

  struct yac_param * target =
    navigate_param_path(root, path, "yac_interp_method_config_get_list_size");
  size_t count = 0;
  int ierr = yac_param_get_sub_count(target, &count);
  YAC_ASSERT_F(
    ierr == 0, "failed to get list size at \"%s\": %s",
    path, yac_param_get_last_error());

  return count;
}

size_t yac_interp_method_config_append_list_element(
  struct yac_interp_method_config *config,
  char const *path) {

  YAC_ASSERT(config != NULL, "config is NULL");
  YAC_ASSERT(path != NULL, "path is NULL");

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT(root != NULL, "failed to get parameter tree");

  struct yac_param * list_node =
    navigate_param_path(root, path, "yac_interp_method_config_append_list_element");
  struct yac_param * new_elem = NULL;
  int ierr = yac_param_append(list_node, &new_elem);
  YAC_ASSERT_F(
    ierr == 0, "failed to append element to list at \"%s\": %s",
    path, yac_param_get_last_error());

  size_t count = 0;
  ierr = yac_param_get_sub_count(list_node, &count);
  YAC_ASSERT_F(
    ierr == 0, "failed to get list size after append at \"%s\": %s",
    path, yac_param_get_last_error());

  return count - 1;
}
