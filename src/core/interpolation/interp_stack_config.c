// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <math.h>
#include <string.h>
#include <limits.h>

#include "geometry.h"
#include "yac_mpi_internal.h"
#include "interp_stack_config.h"
#include "methods/interp_method_avg.h"
#include "methods/interp_method_check.h"
#include "methods/interp_method_conserv.h"
#include "methods/interp_method_creep.h"
#include "methods/interp_method_ncc.h"
#include "methods/interp_method_nnn.h"
#include "methods/interp_method_dnn.h"
#include "methods/interp_method_fixed.h"
#include "methods/interp_method_file.h"
#include "methods/interp_method_hcsbb.h"
#include "methods/interp_method_spmap.h"
#include "methods/interp_method_callback.h"
#include "methods/interp_method_config.h"

union yac_interp_stack_config_entry {
 struct interp_method_config *config;
};

struct yac_interp_stack_config {
  struct interp_method_config **config;
  size_t size;
};

struct yac_interp_stack_config * yac_interp_stack_config_copy(
  struct yac_interp_stack_config * interp_stack) {

  struct yac_interp_stack_config * interp_stack_copy =
    xmalloc(1 * sizeof(*interp_stack_copy));
  interp_stack_copy->size = interp_stack->size;
  interp_stack_copy->config =
    xmalloc(interp_stack_copy->size * sizeof(*(interp_stack_copy->config)));
  for (size_t i = 0; i < interp_stack_copy->size; ++i)
    interp_stack_copy->config[i] =
      interp_method_config_copy(interp_stack->config[i]);
  return interp_stack_copy;
}

int yac_interp_stack_config_compare(void const * a_, void const * b_) {

  struct yac_interp_stack_config const * a =
   (struct yac_interp_stack_config const *)a_;
  struct yac_interp_stack_config const * b =
   (struct yac_interp_stack_config const *)b_;

  int ret;
  if ((ret = (a->size > b->size) - (a->size < b->size))) return ret;

  size_t stack_size = a->size;
  for (size_t method_idx = 0; method_idx < stack_size; ++method_idx)
    if ((ret = interp_method_config_compare(
             a->config[method_idx], b->config[method_idx])))
      return ret;
  return 0;
}

struct interp_method ** yac_interp_stack_config_generate(
  struct yac_interp_stack_config * interp_stack) {

  size_t interp_stack_size = interp_stack->size;
  struct interp_method ** method_stack =
    xmalloc((interp_stack_size + 1) * sizeof(*method_stack));
  method_stack[interp_stack_size] = NULL;

  for (size_t i = 0; i < interp_stack_size; ++i) {
    method_stack[i] = interp_method_config_generate(interp_stack->config[i]);
  }
  return method_stack;
}

size_t yac_interp_stack_config_get_pack_size(
  struct yac_interp_stack_config * interp_stack, MPI_Comm comm) {

  int size_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &size_pack_size), comm);

  size_t config_pack_size = 0;

  for (size_t i = 0; i < interp_stack->size; ++i)
    config_pack_size +=
      interp_method_config_get_pack_size(interp_stack->config[i], comm);
  return (size_t)size_pack_size + config_pack_size;
}

void yac_interp_stack_config_pack(
  struct yac_interp_stack_config * interp_stack,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int stack_size = (int)(interp_stack->size);
  yac_mpi_call(
    MPI_Pack(
      &stack_size, 1, MPI_INT,
      buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < interp_stack->size; ++i)
    interp_method_config_pack(
      interp_stack->config[i], buffer, buffer_size, position, comm);
}

struct yac_interp_stack_config * yac_interp_stack_config_unpack(
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int stack_size;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &stack_size, 1, MPI_INT, comm), comm);

  YAC_ASSERT(
    stack_size >= 0,
    "ERROR(yac_interp_stack_config_unpack_interp_stack): invalid stack size")

  struct yac_interp_stack_config * interp_stack =
    yac_interp_stack_config_new();

  interp_stack->size = (size_t)stack_size;
  interp_stack->config =
    xmalloc((size_t)stack_size * sizeof(*interp_stack->config));

  for (int i = 0; i < stack_size; ++i)
    interp_stack->config[i] =
      interp_method_config_unpack(buffer, buffer_size, position, comm);
  return interp_stack;
}

struct yac_interp_stack_config * yac_interp_stack_config_new() {

  struct yac_interp_stack_config * interp_stack_config =
    xmalloc(1 * sizeof(*interp_stack_config));
  interp_stack_config->config = NULL;
  interp_stack_config->size = 0;

  return interp_stack_config;
}

void yac_interp_stack_config_delete(
  struct yac_interp_stack_config * interp_stack_config) {
  for (size_t i = 0; i < interp_stack_config->size; ++i)
    interp_method_config_delete(interp_stack_config->config[i]);
  free(interp_stack_config->config);
  free(interp_stack_config);
}

static void yac_interp_stack_config_add(
  struct yac_interp_stack_config * interp_stack_config,
  struct interp_method_config * method_config) {
  interp_stack_config->size++;
  interp_stack_config->config =
    xrealloc(
      interp_stack_config->config,
      interp_stack_config->size * sizeof(*(interp_stack_config->config)));
  interp_stack_config->config[interp_stack_config->size - 1] = method_config;
}

void yac_interp_stack_config_add_average(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_avg_weight_type reduction_type, int partial_coverage) {
  struct yac_interp_method_avg_config config_avg;
  config_avg.weight_type = reduction_type;
  config_avg.partial_coverage = partial_coverage;
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_avg_new(&config_avg));
}

void yac_interp_stack_config_add_average_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int reduction_type, int partial_coverage) {

  YAC_ASSERT(
    (reduction_type == YAC_INTERP_AVG_ARITHMETIC) ||
    (reduction_type == YAC_INTERP_AVG_DIST) ||
    (reduction_type == YAC_INTERP_AVG_BARY),
    "ERROR(yac_interp_stack_config_add_average_f2c): "
    "reduction_type must be one of "
    "YAC_INTERP_AVG_ARITHMETIC/YAC_INTERP_AVG_DIST/YAC_INTERP_AVG_BARY");

  yac_interp_stack_config_add_average(
    interp_stack_config, (enum yac_interp_avg_weight_type)reduction_type,
    partial_coverage);
}

void yac_interp_stack_config_add_ncc(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_ncc_weight_type weight_type, int partial_coverage) {
  struct yac_interp_method_ncc_config config_ncc;
  config_ncc.weight_type = weight_type;
  config_ncc.partial_coverage = partial_coverage;
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_ncc_new(&config_ncc));
}

void yac_interp_stack_config_add_ncc_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int weight_type, int partial_coverage) {

  YAC_ASSERT(
    (weight_type == YAC_INTERP_NCC_AVG) ||
    (weight_type == YAC_INTERP_NCC_DIST),
    "ERROR(yac_interp_stack_config_add_ncc_f2c): "
    "weight_type must be one of "
    "YAC_INTERP_NCC_AVG/YAC_INTERP_NCC_DIST");

  yac_interp_stack_config_add_ncc(
    interp_stack_config, (enum yac_interp_ncc_weight_type)weight_type,
    partial_coverage);
}

void yac_interp_stack_config_add_dnn(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_dnn_weight_type type,
  enum yac_interp_dnn_search_distance_type search_distance_type,
  double search_distance, double scale) {
  struct yac_interp_method_dnn_config config_dnn;
  config_dnn.type = type;
  config_dnn.search_distance_type = search_distance_type;
  switch (search_distance_type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_add_dnn): invalid search distance type");
    case YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED:
      config_dnn.search_distance.fixed = search_distance;
      break;
    case YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA:
      config_dnn.search_distance.scale = search_distance;
      break;
  }
  switch (type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_add_dnn): invalid weight type");
    case YAC_INTERP_DNN_WEIGHT_AVG: {__attribute__((fallthrough));}
    case YAC_INTERP_DNN_WEIGHT_DIST:
      config_dnn.scale.rbf = YAC_INTERP_DNN_DUMMY_SCALE;
      break;
    case YAC_INTERP_DNN_WEIGHT_RBF:
      config_dnn.scale.rbf = scale;
      break;
    case YAC_INTERP_DNN_WEIGHT_GAUSS:
      config_dnn.scale.gauss = scale;
      break;
  }
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_dnn_new(&config_dnn));
}

void yac_interp_stack_config_add_dnn_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int type, int search_distance_type, double search_distance, double scale) {

  YAC_ASSERT(
    (type == YAC_INTERP_DNN_WEIGHT_AVG) ||
    (type == YAC_INTERP_DNN_WEIGHT_DIST) ||
    (type == YAC_INTERP_DNN_WEIGHT_GAUSS) ||
    (type == YAC_INTERP_DNN_WEIGHT_RBF),
    "ERROR(yac_interp_stack_config_add_dnn_f2c): "
    "type must be one of YAC_INTERP_DNN_WEIGHT_AVG/YAC_INTERP_DNN_WEIGHT_DIST/"
    "YAC_INTERP_DNN_WEIGHT_GAUSS/YAC_INTERP_DNN_WEIGHT_RBF.")

  YAC_ASSERT(
    (search_distance_type == YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED) ||
    (search_distance_type == YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA),
    "ERROR(yac_interp_stack_config_add_dnn_f2c): "
    "search_distance_type must be one of "
    "YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED/YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA.")

  yac_interp_stack_config_add_dnn(
    interp_stack_config, (enum yac_interp_dnn_weight_type)type,
    (enum yac_interp_dnn_search_distance_type)search_distance_type, search_distance, scale);
}

void yac_interp_stack_config_add_nnn(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_nnn_weight_type type, size_t n,
  double max_search_distance, double scale) {
  struct yac_interp_method_nnn_config config_nnn;
  config_nnn.type = type;
  config_nnn.n = n;
  config_nnn.max_search_distance = max_search_distance;
  config_nnn.data.rbf_scale = scale;
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_nnn_new(&config_nnn));
}

void yac_interp_stack_config_add_rbf(
  struct yac_interp_stack_config * interp_stack_config,
  size_t n, double max_search_distance, double scale) {

  yac_interp_stack_config_add_nnn(
    interp_stack_config, YAC_INTERP_NNN_RBF, n, max_search_distance, scale);
}
void yac_interp_stack_config_add_nnn_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int type, size_t n, double max_search_distance, double scale) {

  YAC_ASSERT(
    (type == YAC_INTERP_NNN_AVG) ||
    (type == YAC_INTERP_NNN_DIST) ||
    (type == YAC_INTERP_NNN_GAUSS) ||
    (type == YAC_INTERP_NNN_RBF) ||
    (type == YAC_INTERP_NNN_ZERO),
    "ERROR(yac_interp_stack_config_add_nnn_f2c): "
    "type must be one of YAC_INTERP_NNN_AVG/YAC_INTERP_NNN_DIST/"
    "YAC_INTERP_NNN_GAUSS/YAC_INTERP_NNN_RBF/YAC_INTERP_NNN_ZERO.")

  yac_interp_stack_config_add_nnn(
    interp_stack_config, (enum yac_interp_nnn_weight_type)type, n,
    max_search_distance, scale);
}

void yac_interp_stack_config_add_conservative(
  struct yac_interp_stack_config * interp_stack_config,
  int order, int enforced_conserv, int partial_coverage,
  enum yac_interp_method_conserv_normalisation normalisation) {

  YAC_ASSERT_F(
    (order == 1) || (order == 2),
    "ERROR(yac_interp_stack_config_add_conservative): "
    "order must be 1 (first order) or 2 (second order), got %d", order)

  struct yac_interp_method_conserv_config config_conservative;
  config_conservative.order = order;
  config_conservative.enforced_conserv = enforced_conserv;
  config_conservative.partial_coverage = partial_coverage;
  config_conservative.normalisation = normalisation;
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_conserv_new(&config_conservative));
}

void yac_interp_stack_config_add_conservative_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int order, int enforced_conserv, int partial_coverage,
  int normalisation) {

  YAC_ASSERT(
    (normalisation == YAC_INTERP_CONSERV_DESTAREA) ||
    (normalisation == YAC_INTERP_CONSERV_FRACAREA),
    "ERROR(yac_interp_stack_config_add_conservative_f2c): "
    "type must be one of "
    "YAC_INTERP_CONSERV_DESTAREA/YAC_INTERP_CONSERV_FRACAREA.")

  yac_interp_stack_config_add_conservative(
    interp_stack_config, order, enforced_conserv, partial_coverage,
    (enum yac_interp_method_conserv_normalisation)normalisation);
}

static struct yac_spmap_cell_area_config * generate_spmap_cell_area_config(
  double sphere_radius, char const * filename,
  char const * varname, int min_global_id, char const * type) {

  YAC_ASSERT_F(
    (sphere_radius == 0.0) ||
    ((sphere_radius != 0.0) &&
     ((filename == NULL) && (varname == NULL))),
    "ERROR(generate_spmap_cell_area_config): "
    "%s sphere_radius != 0.0, but filename and varname are not NULL", type);
  YAC_ASSERT_F(
    (sphere_radius != 0.0) ||
    ((sphere_radius == 0.0) &&
     ((filename != NULL) && (strlen(filename) > 0) && (filename[0] != '\0') &&
      (varname != NULL) && (strlen(varname) > 0) && (varname[0] != '\0'))),
    "ERROR(generate_spmap_cell_area_config): "
    "%s sphere_radius == 0.0, but filename and/or varname are invalid", type);

  return
    (sphere_radius != 0.0)?
      yac_spmap_cell_area_config_yac_new(sphere_radius):
      yac_spmap_cell_area_config_file_new(filename, varname, min_global_id);
}

static void yac_interp_stack_config_add_spmap_ext_(
  struct yac_interp_stack_config * interp_stack_config,
  struct yac_interp_spmap_config * default_config,
  struct yac_spmap_overwrite_config ** overwrite_configs) {

  struct yac_interp_method_spmap_config spmap_cfg;
  spmap_cfg.default_config = default_config;
  spmap_cfg.overwrite_configs =
    (struct yac_spmap_overwrite_config const * const *)overwrite_configs;
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_spmap_new(&spmap_cfg));
}

void yac_interp_stack_config_add_spmap_ext(
  struct yac_interp_stack_config * interp_stack_config,
  struct yac_interp_spmap_config * default_config,
  struct yac_spmap_overwrite_config ** overwrite_configs) {

  yac_interp_stack_config_add_spmap_ext_(
    interp_stack_config,
    yac_interp_spmap_config_copy(default_config),
    yac_spmap_overwrite_configs_copy(
      (struct yac_spmap_overwrite_config const * const *)
        overwrite_configs));
}

void yac_interp_stack_config_add_spmap(
  struct yac_interp_stack_config * interp_stack_config,
  double spread_distance, double max_search_distance,
  enum yac_interp_spmap_weight_type weight_type,
  enum yac_interp_spmap_scale_type scale_type,
  double src_sphere_radius, char const * src_filename,
  char const * src_varname, int src_min_global_id,
  double tgt_sphere_radius, char const * tgt_filename,
  char const * tgt_varname, int tgt_min_global_id) {

  struct yac_spmap_cell_area_config * src_cell_area_config =
    generate_spmap_cell_area_config(
      src_sphere_radius, src_filename, src_varname,
      src_min_global_id, "source");
  struct yac_spmap_cell_area_config * tgt_cell_area_config =
    generate_spmap_cell_area_config(
      tgt_sphere_radius, tgt_filename, tgt_varname,
      tgt_min_global_id, "target");
  struct yac_spmap_scale_config * scale_config =
    yac_spmap_scale_config_new(
      scale_type, src_cell_area_config, tgt_cell_area_config);
  struct yac_interp_spmap_config * default_config =
    yac_interp_spmap_config_new(
      spread_distance, max_search_distance, weight_type, scale_config);

  yac_spmap_scale_config_delete(scale_config);
  yac_spmap_cell_area_config_delete(src_cell_area_config);
  yac_spmap_cell_area_config_delete(tgt_cell_area_config);

  struct yac_spmap_overwrite_config ** overwrite_configs = NULL;

  yac_interp_stack_config_add_spmap_ext_(
    interp_stack_config, default_config, overwrite_configs);
}

void yac_interp_stack_config_add_spmap_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  double spread_distance, double max_search_distance,
  int weight_type, int scale_type,
  double src_sphere_radius, char const * src_filename,
  char const * src_varname, int src_min_global_id,
  double tgt_sphere_radius, char const * tgt_filename,
  char const * tgt_varname, int tgt_min_global_id) {

  YAC_ASSERT(
    (weight_type == YAC_INTERP_SPMAP_AVG) ||
    (weight_type == YAC_INTERP_SPMAP_DIST),
    "ERROR(yac_interp_stack_config_add_spmap_f2c): "
    "weight_type must be one of "
    "YAC_INTERP_SPMAP_AVG/YAC_INTERP_SPMAP_DIST.")

  YAC_ASSERT(
    (scale_type == YAC_INTERP_SPMAP_NONE) ||
    (scale_type == YAC_INTERP_SPMAP_SRCAREA) ||
    (scale_type == YAC_INTERP_SPMAP_INVTGTAREA) ||
    (scale_type == YAC_INTERP_SPMAP_FRACAREA),
    "ERROR(yac_interp_stack_config_add_spmap_f2c): "
    "scale_type must be one of "
    "YAC_INTERP_SPMAP_NONE/YAC_INTERP_SPMAP_SRCAREA/"
    "YAC_INTERP_SPMAP_INVTGTAREA/YAC_INTERP_SPMAP_FRACAREA.")

  if (src_filename && (src_filename[0] == '\0')) src_filename = NULL;
  if (src_varname && (src_varname[0] == '\0')) src_varname = NULL;
  if (tgt_filename && (tgt_filename[0] == '\0')) tgt_filename = NULL;
  if (tgt_varname && (tgt_varname[0] == '\0')) tgt_varname = NULL;

  yac_interp_stack_config_add_spmap(
    interp_stack_config, spread_distance, max_search_distance,
    (enum yac_interp_spmap_weight_type)weight_type,
    (enum yac_interp_spmap_scale_type)scale_type,
    src_sphere_radius, src_filename, src_varname, src_min_global_id,
    tgt_sphere_radius, tgt_filename, tgt_varname, tgt_min_global_id);
}

void yac_interp_stack_config_add_hcsbb(
  struct yac_interp_stack_config * interp_stack_config) {

  struct yac_interp_method_hcsbb_config config_hcsbb;
  config_hcsbb._dummy = '\0';
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_hcsbb_new(&config_hcsbb));
}

static void check_string(
  char const * string, char const * file, int line, char const * routine,
  char const * variable) {

  YAC_ASSERT_F(
    string != NULL, "ERROR(%s:%d:%s): %s is NULL",
    file, line, routine, variable)
  YAC_ASSERT_F(
    strlen(string) < YAC_MAX_FILE_NAME_LENGTH,
    "ERROR(%s:%d:%s): %s is too long", file, line, routine, variable)
}

void yac_interp_stack_config_add_user_file(
  struct yac_interp_stack_config * interp_stack_config,
  char const * filename,
  enum yac_interp_file_on_missing_file on_missing_file,
  enum yac_interp_file_on_success on_success) {

  check_string(
    filename, __FILE__, __LINE__,
    "yac_interp_stack_config_add_user_file", "filename");

  struct yac_interp_method_file_config config_user_file;
  config_user_file.on_missing_file = on_missing_file;
  config_user_file.on_success = on_success;
  strncpy(config_user_file.filename, filename, YAC_MAX_FILE_NAME_LENGTH-1);
  config_user_file.filename[YAC_MAX_FILE_NAME_LENGTH-1] = '\0';
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_file_new(&config_user_file));
}

void yac_interp_stack_config_add_user_file_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  char const * filename, int on_missing_file, int on_success) {

  if (filename && (filename[0] == '\0')) filename = NULL;
  YAC_ASSERT(
    (on_missing_file == YAC_INTERP_FILE_MISSING_ERROR) ||
    (on_missing_file == YAC_INTERP_FILE_MISSING_CONT),
    "ERROR(yac_interp_stack_config_add_user_file_f2c): "
    "on_missing_file must be one of "
    "YAC_INTERP_FILE_MISSING_ERROR/YAC_INTERP_FILE_MISSING_CONT.")
  YAC_ASSERT(
    (on_success == YAC_INTERP_FILE_SUCCESS_STOP) ||
    (on_success == YAC_INTERP_FILE_SUCCESS_CONT),
    "ERROR(yac_interp_stack_config_add_user_file_f2c): "
    "on_success must be one of "
    "YAC_INTERP_FILE_SUCCESS_STOP/YAC_INTERP_FILE_SUCCESS_CONT.")

  yac_interp_stack_config_add_user_file(
    interp_stack_config, filename,
    (enum yac_interp_file_on_missing_file)on_missing_file,
    (enum yac_interp_file_on_success)on_success);
}

void yac_interp_stack_config_add_fixed(
  struct yac_interp_stack_config * interp_stack_config, double value) {
  struct yac_interp_method_fixed_config config_fixed;
  config_fixed.value = value;
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_fixed_new(&config_fixed));
}

void yac_interp_stack_config_add_check(
  struct yac_interp_stack_config * interp_stack_config,
  char const * constructor_key, char const * do_search_key) {

  YAC_ASSERT_F(
    !constructor_key || strlen(constructor_key) < YAC_MAX_ROUTINE_NAME_LENGTH,
    "ERROR(yac_interp_stack_config_add_check): "
    "constructor_key name \"%s\" is too long "
    "(has to be smaller than %d)", constructor_key, YAC_MAX_ROUTINE_NAME_LENGTH);
  YAC_ASSERT_F(
    !do_search_key || strlen(do_search_key) < YAC_MAX_ROUTINE_NAME_LENGTH,
    "ERROR(yac_interp_stack_config_add_check): "
    "do_search_key name \"%s\" is too long "
    "(has to be smaller than %d)", do_search_key, YAC_MAX_ROUTINE_NAME_LENGTH);

  struct yac_interp_method_check_config config_check;
  if (constructor_key) {
    strncpy(
      config_check.constructor_key, constructor_key,
      YAC_MAX_ROUTINE_NAME_LENGTH-1);
    config_check.constructor_key[YAC_MAX_ROUTINE_NAME_LENGTH-1] = '\0';
  } else {
    memset(config_check.constructor_key, '\0', sizeof(config_check.constructor_key));
  }
  if (do_search_key) {
    strncpy(config_check.do_search_key, do_search_key, YAC_MAX_ROUTINE_NAME_LENGTH-1);
    config_check.do_search_key[YAC_MAX_ROUTINE_NAME_LENGTH-1] = '\0';
  } else {
    memset(config_check.do_search_key, '\0', sizeof(config_check.do_search_key));
  }
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_check_new(&config_check));
}

void yac_interp_stack_config_add_creep(
  struct yac_interp_stack_config * interp_stack_config, int creep_distance) {

  struct yac_interp_method_creep_config config_creep;
  config_creep.creep_distance = creep_distance;
  yac_interp_stack_config_add(
    interp_stack_config, yac_interp_method_config_creep_new(&config_creep));
}

void yac_interp_stack_config_add_user_callback(
  struct yac_interp_stack_config * interp_stack_config,
  char const * func_compute_weights_key) {

  check_string(
    func_compute_weights_key, __FILE__, __LINE__,
    "yac_interp_stack_config_add_user_callback",
    "func_compute_weights_key");

  struct yac_interp_method_callback_config config_user_callback;
  strncpy(
    config_user_callback.func_compute_weights_key, func_compute_weights_key,
    YAC_MAX_ROUTINE_NAME_LENGTH-1);
  config_user_callback.
    func_compute_weights_key[YAC_MAX_ROUTINE_NAME_LENGTH-1] = '\0';
  yac_interp_stack_config_add(
    interp_stack_config,
    yac_interp_method_config_callback_new(&config_user_callback));
}

size_t yac_interp_stack_config_get_size(
  struct yac_interp_stack_config * interp_stack) {

  return interp_stack->size;
}

union yac_interp_stack_config_entry const *
  yac_interp_stack_config_get_entry(
    struct yac_interp_stack_config * interp_stack,
    size_t interp_stack_idx) {

  YAC_ASSERT(
    interp_stack_idx < interp_stack->size,
    "ERROR(yac_interp_stack_config_get_entry): "
    "invalid interpolation stack index");

  return
    (union yac_interp_stack_config_entry *)
      (interp_stack->config[interp_stack_idx]);
}

enum yac_interpolation_list yac_interp_stack_config_entry_get_type(
  union yac_interp_stack_config_entry const * interp_stack_entry) {

  struct interp_method_config const * config =
    (struct interp_method_config const *)interp_stack_entry;
  return interp_method_config_get_type(config);
}

void yac_interp_stack_config_entry_get_average(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_avg_weight_type * reduction_type,
  int * partial_coverage) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_AVERAGE,
    "ERROR(yac_interp_stack_config_entry_get_average): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_avg_config *config_avg =
    interp_method_config_get(config);
  *reduction_type = config_avg->weight_type;
  *partial_coverage = config_avg->partial_coverage;
}

void yac_interp_stack_config_entry_get_ncc(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_ncc_weight_type * type, int * partial_coverage) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_NEAREST_CORNER_CELLS,
    "ERROR(yac_interp_stack_config_entry_get_ncc): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_ncc_config *config_ncc =
    interp_method_config_get(config);
  *type = config_ncc->weight_type;
  *partial_coverage = config_ncc->partial_coverage;
}

void yac_interp_stack_config_entry_get_dnn(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_dnn_weight_type * type,
  enum yac_interp_dnn_search_distance_type * search_distance_type,
  double * search_distance, double * scale) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_DISTANCE_NEAREST_NEIGHBOR,
    "ERROR(yac_interp_stack_config_entry_get_dnn): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_dnn_config *config_dnn =
    interp_method_config_get(config);
  *type = config_dnn->type;
  *search_distance_type = config_dnn->search_distance_type;
  switch (*search_distance_type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_entry_get_dnn): "
      "invalid search distance type");
    case YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED:
      *search_distance = config_dnn->search_distance.fixed;
      break;
    case YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA:
      *search_distance = config_dnn->search_distance.scale;
      break;
  }
  switch (*type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_entry_get_dnn): "
      "invalid weight type");
    case YAC_INTERP_DNN_WEIGHT_AVG: {__attribute__((fallthrough));}
    case YAC_INTERP_DNN_WEIGHT_DIST:
      *scale = YAC_INTERP_DNN_DUMMY_SCALE;
      break;
    case YAC_INTERP_DNN_WEIGHT_RBF:
      *scale = config_dnn->scale.rbf;
      break;
    case YAC_INTERP_DNN_WEIGHT_GAUSS:
      *scale = config_dnn->scale.gauss;
      break;
  }
}

void yac_interp_stack_config_entry_get_nnn(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_nnn_weight_type * type, size_t * n,
  double * max_search_distance, double * scale) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_N_NEAREST_NEIGHBOR ||
    interp_method_config_get_type(config) == YAC_RADIAL_BASIS_FUNCTION,
    "ERROR(yac_interp_stack_config_entry_get_nnn): "
    "wrong interpolation stack entry type");
  const struct yac_interp_method_nnn_config *config_nnn =
    interp_method_config_get(config);
  *type = config_nnn->type;
  *n = config_nnn->n;
  *max_search_distance = config_nnn->max_search_distance;
  *scale = config_nnn->data.rbf_scale;
}

void yac_interp_stack_config_entry_get_rbf(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  size_t * n, double * max_search_distance, double * scale) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_RADIAL_BASIS_FUNCTION,
    "ERROR(yac_interp_stack_config_entry_get_rbf): "
    "wrong interpolation stack entry type");
  const struct yac_interp_method_nnn_config *config_nnn =
    interp_method_config_get(config);
  *n = config_nnn->n;
  *max_search_distance = config_nnn->max_search_distance;
  *scale = config_nnn->data.rbf_scale;
}

void yac_interp_stack_config_entry_get_conservative(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  int * order, int * enforced_conserv, int * partial_coverage,
  enum yac_interp_method_conserv_normalisation * normalisation) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_CONSERVATIVE,
    "ERROR(yac_interp_stack_config_entry_get_conservative): "
    "wrong interpolation stack entry type");
  const struct yac_interp_method_conserv_config *config_conserv =
    interp_method_config_get(config);
  *order = config_conserv->order;
  *enforced_conserv = config_conserv->enforced_conserv;
  *partial_coverage = config_conserv->partial_coverage;
  *normalisation = config_conserv->normalisation;
}

void yac_interp_stack_config_entry_get_spmap_ext(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  struct yac_interp_spmap_config const ** default_config,
  struct yac_spmap_overwrite_config const *** overwrite_configs) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_SOURCE_TO_TARGET_MAP,
    "ERROR(yac_interp_stack_config_entry_get_spmap_ext): "
    "wrong interpolation stack entry type");
  const struct yac_interp_method_spmap_config *config_spmap =
    interp_method_config_get(config);
  *default_config = config_spmap->default_config;
  *overwrite_configs =
    (struct yac_spmap_overwrite_config const **)config_spmap->overwrite_configs;
}

static void yac_interp_stack_config_entry_get_spmap_cell_area_config(
  struct yac_spmap_cell_area_config const * config, double * sphere_radius,
  char const ** filename, char const ** varname, int * min_global_id,
  char const * desc) {

  enum yac_interp_spmap_cell_area_provider type =
    yac_spmap_cell_area_config_get_type(config);

  switch(type) {
    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(yac_interp_stack_config_entry_get_spmap_cell_area_config): "
      "invalid cell area configuration type (%s)", desc);
    case(YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      *sphere_radius = YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT;
      *filename = yac_spmap_cell_area_config_get_filename(config);
      *varname = yac_spmap_cell_area_config_get_varname(config);
      *min_global_id =
        (int)yac_spmap_cell_area_config_get_min_global_id(config);
      break;
    }
    case(YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      *sphere_radius = yac_spmap_cell_area_config_get_sphere_radius(config);
      *filename = YAC_INTERP_SPMAP_FILENAME_DEFAULT;
      *varname = YAC_INTERP_SPMAP_VARNAME_DEFAULT;
      *min_global_id = YAC_INTERP_SPMAP_MIN_GLOBAL_ID_DEFAULT;
      break;
    }
  }
}

void yac_interp_stack_config_entry_get_spmap(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  double * spread_distance, double * max_search_distance,
  enum yac_interp_spmap_weight_type * weight_type,
  enum yac_interp_spmap_scale_type * scale_type,
  double * src_sphere_radius, char const ** src_filename,
  char const ** src_varname, int * src_min_global_id,
  double * tgt_sphere_radius, char const ** tgt_filename,
  char const ** tgt_varname, int * tgt_min_global_id) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;

  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_SOURCE_TO_TARGET_MAP,
    "ERROR(yac_interp_stack_config_entry_get_spmap): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_spmap_config *config_spmap =
    interp_method_config_get(config);

  YAC_ASSERT(
    (config_spmap->overwrite_configs == NULL) ||
    (config_spmap->overwrite_configs[0] == NULL),
    "ERROR(yac_interp_stack_config_entry_get_spmap): "
    "contains overwrite configurations, use "
    "yac_interp_stack_config_entry_get_spmap_ext instead");

  *spread_distance =
    yac_interp_spmap_config_get_spread_distance(
      config_spmap->default_config);
  *max_search_distance =
    yac_interp_spmap_config_get_max_search_distance(
      config_spmap->default_config);
  *weight_type =
    yac_interp_spmap_config_get_weight_type(
      config_spmap->default_config);
  struct yac_spmap_scale_config const * scale_config =
    yac_interp_spmap_config_get_scale_config(
      config_spmap->default_config);
  *scale_type = yac_spmap_scale_config_get_type(scale_config);
  yac_interp_stack_config_entry_get_spmap_cell_area_config(
    yac_spmap_scale_config_get_src_cell_area_config(scale_config),
    src_sphere_radius, src_filename, src_varname, src_min_global_id,
    "source");
  yac_interp_stack_config_entry_get_spmap_cell_area_config(
    yac_spmap_scale_config_get_tgt_cell_area_config(scale_config),
    tgt_sphere_radius, tgt_filename, tgt_varname, tgt_min_global_id,
    "target");
}

void yac_interp_stack_config_entry_get_user_file(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** filename,
  enum yac_interp_file_on_missing_file * on_missing_file,
  enum yac_interp_file_on_success * on_success) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_USER_FILE,
    "ERROR(yac_interp_stack_config_entry_get_user_file): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_file_config *config_file =
    interp_method_config_get(config);
  *filename = config_file->filename;
  *on_missing_file = config_file->on_missing_file;
  *on_success = config_file->on_success;
}

void yac_interp_stack_config_entry_get_fixed(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  double * value) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_FIXED_VALUE,
    "ERROR(yac_interp_stack_config_entry_get_fixed): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_fixed_config *config_fixed =
    interp_method_config_get(config);
  *value = config_fixed->value;
}

void yac_interp_stack_config_entry_get_check(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** constructor_key, char const ** do_search_key) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_CHECK,
    "ERROR(yac_interp_stack_config_entry_get_check): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_check_config *config_check =
    interp_method_config_get(config);
  *constructor_key = config_check->constructor_key;
  *do_search_key = config_check->do_search_key;
}

void yac_interp_stack_config_entry_get_creep(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  int * creep_distance) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_CREEP,
    "ERROR(yac_interp_stack_config_entry_get_creep): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_creep_config *config_creep =
    interp_method_config_get(config);
  *creep_distance = config_creep->creep_distance;
}

void yac_interp_stack_config_entry_get_user_callback(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** func_compute_weights_key) {

  const struct interp_method_config *config =
    (const struct interp_method_config *)interp_stack_entry;
  YAC_ASSERT(
    interp_method_config_get_type(config) == YAC_USER_CALLBACK,
    "ERROR(yac_interp_stack_config_entry_get_user_callback): "
    "wrong interpolation stack entry type");

  const struct yac_interp_method_callback_config *config_cb =
    interp_method_config_get(config);
  *func_compute_weights_key = config_cb->func_compute_weights_key;
}
