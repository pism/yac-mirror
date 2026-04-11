// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <limits.h>
#include <stdlib.h>
#include <string.h>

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
    YAC_ASSERT_VTABLE_FUNC(config, get_param);
    param = config->vtable->get_param(config);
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

  return interp_method_default_ctors[type]();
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
