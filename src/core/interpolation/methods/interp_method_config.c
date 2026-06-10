// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "utils_common.h"
#include "parameter/param.h"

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

static struct yac_name_type_pair const interp_method_name_ctor_map[] = {
  {"average",              YAC_AVERAGE},
  {"avg",                  YAC_AVERAGE},
  {"ncc",                  YAC_NEAREST_CORNER_CELLS},
  {"nnn",                  YAC_N_NEAREST_NEIGHBOR},
  {"rbf",                  YAC_RADIAL_BASIS_FUNCTION},
  {"dnn",                  YAC_DISTANCE_NEAREST_NEIGHBOR},
  {"conservative",         YAC_CONSERVATIVE},
  {"conserv",              YAC_CONSERVATIVE},
  {"fixed",                YAC_FIXED_VALUE},
  {"user_file",            YAC_USER_FILE},
  {"file",                 YAC_USER_FILE},
  {"check",                YAC_CHECK},
  {"bernstein_bezier",     YAC_BERNSTEIN_BEZIER},
  {"hcsbb",                YAC_BERNSTEIN_BEZIER},
  {"creep",                YAC_CREEP},
  {"user_callback",        YAC_USER_CALLBACK},
  {"callback",             YAC_USER_CALLBACK},
  {"source_to_target_map", YAC_SOURCE_TO_TARGET_MAP},
  {"spmap",                YAC_SOURCE_TO_TARGET_MAP},
};

#define YAC_ASSERT_VTABLE_FUNC(CONFIG, FUNC) \
  YAC_ASSERT((CONFIG)->vtable, \
    "ERROR(yac_interp_method_config_" #FUNC "): vtable is NULL"); \
  YAC_ASSERT((CONFIG)->vtable->FUNC, \
    "ERROR(yac_interp_method_config_" #FUNC "): " #FUNC " function pointer is NULL")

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
  int type_size = 0;
  MPI_Pack_size(1, MPI_INT, comm, &type_size);
  size_t config_pack_size = 0;
  if (config) {
    YAC_ASSERT_VTABLE_FUNC(config, get_pack_size);
    config_pack_size = config->vtable->get_pack_size(config, comm);
  }
  return (size_t)type_size + config_pack_size;
}

void yac_interp_method_config_pack(
    const struct yac_interp_method_config *config,
    void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  int type = YAC_UNDEFINED;
  if (config) {
    YAC_ASSERT_VTABLE_FUNC(config, get_type);
    type = (int)config->vtable->get_type();
  }
  MPI_Pack(&type, 1, MPI_INT, buffer, buffer_size, position, comm);
  if (config) {
    YAC_ASSERT_VTABLE_FUNC(config, pack);
    config->vtable->pack(config, buffer, buffer_size, position, comm);
  }
}

struct yac_interp_method_config *yac_interp_method_config_unpack(
    void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  int type;
  MPI_Unpack(buffer, buffer_size, position, &type, 1, MPI_INT, comm);
  struct yac_interp_method_config * config = NULL;
  switch ((enum yac_interpolation_list)type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_method_config_unpack): invalid method type");
#define YAC_INTERP_METHOD_DISPATCH(ENUM_TYPE, TYPE) \
    case (ENUM_TYPE): \
      config = \
        yac_interp_method_config_ ## TYPE ## _unpack( \
          buffer, buffer_size, position, comm); \
      break;
    YAC_INTERP_METHOD_DISPATCH(YAC_CONSERVATIVE, conserv)
    YAC_INTERP_METHOD_DISPATCH(YAC_AVERAGE, avg)
    YAC_INTERP_METHOD_DISPATCH(YAC_USER_CALLBACK, callback)
    YAC_INTERP_METHOD_DISPATCH(YAC_CHECK, check)
    YAC_INTERP_METHOD_DISPATCH(YAC_CREEP, creep)
    YAC_INTERP_METHOD_DISPATCH(YAC_DISTANCE_NEAREST_NEIGHBOR, dnn)
    YAC_INTERP_METHOD_DISPATCH(YAC_USER_FILE, file)
    YAC_INTERP_METHOD_DISPATCH(YAC_FIXED_VALUE, fixed)
    YAC_INTERP_METHOD_DISPATCH(YAC_BERNSTEIN_BEZIER, hcsbb)
    YAC_INTERP_METHOD_DISPATCH(YAC_NEAREST_CORNER_CELLS, ncc)
    YAC_INTERP_METHOD_DISPATCH(YAC_RADIAL_BASIS_FUNCTION, nnn)
    YAC_INTERP_METHOD_DISPATCH(YAC_N_NEAREST_NEIGHBOR, nnn)
    YAC_INTERP_METHOD_DISPATCH(YAC_SOURCE_TO_TARGET_MAP, spmap)
#undef YAC_INTERP_METHOD_DISPATCH
    case (YAC_UNDEFINED):
      config = NULL;
      break;
  }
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

  YAC_ASSERT(
    method_name != NULL,
    "ERROR(yac_interp_method_config_default_from_name_new): method_name is NULL");

  int type_int = yac_name_type_pair_get_type(
    interp_method_name_ctor_map,
    sizeof(interp_method_name_ctor_map) /
      sizeof(interp_method_name_ctor_map[0]),
    method_name);
  YAC_ASSERT_F(
    type_int != INT_MAX,
    "ERROR(yac_interp_method_config_default_from_name_new): "
    "unknown interpolation method name \"%s\"", method_name);

  enum yac_interpolation_list type = (enum yac_interpolation_list)type_int;
  YAC_ASSERT_F(
    type != YAC_UNDEFINED,
    "ERROR(yac_interp_method_config_default_from_name_new): "
    "method name \"%s\" maps to YAC_UNDEFINED", method_name);

  YAC_ASSERT_F(
    type < YAC_LAST,
    "ERROR(yac_interp_method_config_default_from_name_new): "
    "method name \"%s\" maps to invalid type %d", method_name, type);

  interp_method_default_ctor ctor = interp_method_default_ctors[type];
  YAC_ASSERT_F(
    ctor != NULL,
    "ERROR(yac_interp_method_config_default_from_name_new): "
    "method name \"%s\" maps to NULL constructor", method_name);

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
  struct yac_param * root,
  char const * path,
  char const * routine) {

  struct yac_param * current = root;

  // Walk the dot-separated path component by component without modifying the
  // original string (strtok would modify it).
  char const * seg_start = path;
  while (1) {
    char const * dot = strchr(seg_start, '.');
    size_t seg_len = dot ? (size_t)(dot - seg_start) : strlen(seg_start);

    YAC_ASSERT_F(
      seg_len > 0 && seg_len < YAC_PARAM_PATH_COMPONENT_MAX,
      "ERROR(%s): invalid path component length in path \"%s\"",
      routine, path);

    char component[YAC_PARAM_PATH_COMPONENT_MAX];
    memcpy(component, seg_start, seg_len);
    component[seg_len] = '\0';

    struct yac_param * sub = NULL;
    size_t idx;
    if (parse_index(component, &idx)) {
      int ierr = yac_param_get_sub_by_index(current, idx, &sub);
      YAC_ASSERT_F(
        ierr == 0,
        "ERROR(%s): failed to navigate to index %zu in path \"%s\": %s",
        routine, idx, path, yac_param_get_last_error());
    } else {
      int ierr = yac_param_get_sub_by_name(current, component, &sub);
      YAC_ASSERT_F(
        ierr == 0,
        "ERROR(%s): failed to navigate to \"%s\" in path \"%s\": %s",
        routine, component, path, yac_param_get_last_error());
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

  char const * const routine = "yac_interp_method_config_set_param_str";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);
  YAC_ASSERT_F(value != NULL, "ERROR(%s): value is NULL", routine);

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root != NULL, "ERROR(%s): failed to get parameter tree", routine);

  struct yac_param * target = navigate_param_path(root, path, routine);
  int ierr = yac_param_set_scalar(target, value);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to set \"%s\" to \"%s\": %s",
    routine, path, value, yac_param_get_last_error());
}

void yac_interp_method_config_set_param_int(
  struct yac_interp_method_config *config,
  char const *path, int value) {

  char const * const routine = "yac_interp_method_config_set_param_int";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root != NULL, "ERROR(%s): failed to get parameter tree", routine);

  struct yac_param * target = navigate_param_path(root, path, routine);
  int ierr = yac_param_set_scalar_int(target, value);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to set \"%s\" to %d: %s",
    routine, path, value, yac_param_get_last_error());
}

void yac_interp_method_config_set_param_dble(
  struct yac_interp_method_config *config,
  char const *path, double value) {

  char const * const routine = "yac_interp_method_config_set_param_dble";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root != NULL, "ERROR(%s): failed to get parameter tree", routine);

  struct yac_param * target = navigate_param_path(root, path, routine);
  int ierr = yac_param_set_scalar_dble(target, value);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to set \"%s\": %s",
    routine, path, yac_param_get_last_error());
}

int yac_interp_method_config_get_param_int(
  struct yac_interp_method_config const *config,
  char const *path) {

  char const * const routine = "yac_interp_method_config_get_param_int";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root != NULL, "ERROR(%s): failed to get parameter tree", routine);

  struct yac_param * target = navigate_param_path(root, path, routine);
  int value = INT_MAX;
  int ierr = yac_param_get_scalar_int(target, &value);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get \"%s\" as int: %s",
    routine, path, yac_param_get_last_error());

  return value;
}

double yac_interp_method_config_get_param_dble(
  struct yac_interp_method_config const *config,
  char const *path) {

  char const * const routine = "yac_interp_method_config_get_param_dble";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root != NULL, "ERROR(%s): failed to get parameter tree", routine);

  struct yac_param * target = navigate_param_path(root, path, routine);
  double value = 0.0;
  int ierr = yac_param_get_scalar_dble(target, &value);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get \"%s\" as double: %s",
    routine, path, yac_param_get_last_error());

  return value;
}

char * yac_interp_method_config_get_param_str(
  struct yac_interp_method_config const *config,
  char const *path) {

  char const * const routine = "yac_interp_method_config_get_param_str";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root != NULL, "ERROR(%s): failed to get parameter tree", routine);

  struct yac_param * target = navigate_param_path(root, path, routine);

  // Use a buffer large enough for any reasonable string parameter value.
  char buf[4096];
  int ierr = yac_param_get_scalar(target, buf, sizeof(buf));
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get \"%s\" as string: %s",
    routine, path, yac_param_get_last_error());


  return xstrdup(buf);
}

void yac_interp_method_config_get_param_str_f2c(
  struct yac_interp_method_config const *config,
  char const *path,
  char *buf,
  int buflen) {

  char const * const routine = "yac_interp_method_config_get_param_str_f2c";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);
  YAC_ASSERT_F(buf != NULL, "ERROR(%s): buf is NULL", routine);
  YAC_ASSERT_F(buflen > 0, "ERROR(%s): buflen must be positive", routine);

  char * str = yac_interp_method_config_get_param_str(config, path);
  strncpy(buf, str, (size_t)buflen);
  buf[buflen - 1] = '\0';
  free(str);
}

size_t yac_interp_method_config_get_list_size(
  struct yac_interp_method_config const *config,
  char const *path) {

  char const * const routine = "yac_interp_method_config_get_list_size";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root != NULL, "ERROR(%s): failed to get parameter tree", routine);

  struct yac_param * target = navigate_param_path(root, path, routine);
  size_t count = 0;
  int ierr = yac_param_get_sub_count(target, &count);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get list size at \"%s\": %s",
    routine, path, yac_param_get_last_error());

  return count;
}

size_t yac_interp_method_config_append_list_element(
  struct yac_interp_method_config *config,
  char const *path) {

  char const * const routine = "yac_interp_method_config_append_list_element";
  YAC_ASSERT_F(config != NULL, "ERROR(%s): config is NULL", routine);
  YAC_ASSERT_F(path != NULL, "ERROR(%s): path is NULL", routine);

  struct yac_param * root = yac_interp_method_config_get_param(config);
  YAC_ASSERT_F(root != NULL, "ERROR(%s): failed to get parameter tree", routine);

  struct yac_param * list_node = navigate_param_path(root, path, routine);
  struct yac_param * new_elem = NULL;
  int ierr = yac_param_append(list_node, &new_elem);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to append element to list at \"%s\": %s",
    routine, path, yac_param_get_last_error());

  size_t count = 0;
  ierr = yac_param_get_sub_count(list_node, &count);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get list size after append at \"%s\": %s",
    routine, path, yac_param_get_last_error());

  return count - 1;
}
