/**
 * @file config_yaml.c
 *
 * @copyright Copyright  (C)  2022 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Moritz Hanke <hanke@dkrz.de>
 *
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 *         Moritz Hanke <hanke@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Rene Redler <rene.redler@mpimet.mpg.de>
 *             Teresa Holfeld <teresa.holfeld@zmaw.de>
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libfyaml.h>

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "utils.h"
#include "config_yaml.h"
#include "interp_method_avg.h"
#include "interp_method_conserv.h"
#include "interp_method_creep.h"
#include "interp_method_spmap.h"

typedef struct fy_document * fy_document_t;
typedef struct fy_node * fy_node_t;
typedef struct fy_node_pair * fy_node_pair_t;

struct transient_couple_buffer {
  struct {
    char const * comp_name;
    char const * grid_name;
    char const * field_name;
    int lag;
  } src, tgt;
  char const * coupling_period;
  enum yac_reduction_type time_reduction;
  struct yac_interp_stack_config interp_stack;
  char const * weight_file_name;
  int mapping_on_source;
};

struct name_type_pair {
  const char * name;
  int type;
};

enum yaml_base_key_types {
  START_DATE,
  END_DATE,
  CALENDAR,
  TIMESTEP_UNIT,
  COUPLING,
};

enum yaml_couple_key_types {
  SOURCE_COMPONENT,
  SOURCE_GRID,
  SOURCE_FIELD,
  TARGET_COMPONENT,
  TARGET_GRID,
  TARGET_FIELD,
  COUPLING_PERIOD,
  TIME_REDUCTION,
  SOURCE_LAG,
  TARGET_LAG,
  WEIGHT_FILE_NAME,
  MAPPING_SIDE,
  INTERPOLATION
};

#define CAST_NAME_TYPE_PAIRS(...) (struct name_type_pair[]) {__VA_ARGS__}
#define COUNT_NAME_TYPE_PAIRS(...) \
  sizeof(CAST_NAME_TYPE_PAIRS(__VA_ARGS__)) / sizeof(struct name_type_pair)
#define DEF_NAME_TYPE_PAIR(NAME, TYPE) {.name = #NAME, .type = TYPE}
#define DEF_NAME_TYPE_PAIRS(NAME, ...) \
  static const struct name_type_pair NAME [] = {__VA_ARGS__}; \
  static const size_t num_ ## NAME = COUNT_NAME_TYPE_PAIRS(__VA_ARGS__);

DEF_NAME_TYPE_PAIRS(
  yaml_base_keys,
  DEF_NAME_TYPE_PAIR(start_date,    START_DATE),
  DEF_NAME_TYPE_PAIR(end_date,      END_DATE),
  DEF_NAME_TYPE_PAIR(calendar,      CALENDAR),
  DEF_NAME_TYPE_PAIR(timestep_unit, TIMESTEP_UNIT),
  DEF_NAME_TYPE_PAIR(coupling,      COUPLING));

DEF_NAME_TYPE_PAIRS(
  yaml_couple_keys,
  DEF_NAME_TYPE_PAIR(src_component,    SOURCE_COMPONENT),
  DEF_NAME_TYPE_PAIR(src_grid,         SOURCE_GRID),
  DEF_NAME_TYPE_PAIR(src_field,        SOURCE_FIELD),
  DEF_NAME_TYPE_PAIR(tgt_component,    TARGET_COMPONENT),
  DEF_NAME_TYPE_PAIR(tgt_grid,         TARGET_GRID),
  DEF_NAME_TYPE_PAIR(tgt_field,        TARGET_FIELD),
  DEF_NAME_TYPE_PAIR(coupling_period,  COUPLING_PERIOD),
  DEF_NAME_TYPE_PAIR(time_reduction,   TIME_REDUCTION),
  DEF_NAME_TYPE_PAIR(src_lag,          SOURCE_LAG),
  DEF_NAME_TYPE_PAIR(tgt_lag,          TARGET_LAG),
  DEF_NAME_TYPE_PAIR(weight_file_name, WEIGHT_FILE_NAME),
  DEF_NAME_TYPE_PAIR(mapping_side,     MAPPING_SIDE),
  DEF_NAME_TYPE_PAIR(interpolation,    INTERPOLATION));

DEF_NAME_TYPE_PAIRS(
  bool_names,
  DEF_NAME_TYPE_PAIR(true,  true),
  DEF_NAME_TYPE_PAIR(TRUE,  true),
  DEF_NAME_TYPE_PAIR(yes,   true),
  DEF_NAME_TYPE_PAIR(YES,   true),
  DEF_NAME_TYPE_PAIR(false, false),
  DEF_NAME_TYPE_PAIR(FALSE, false),
  DEF_NAME_TYPE_PAIR(no,    false),
  DEF_NAME_TYPE_PAIR(NO,    false));

union interp_method_parameter_value {
  int enum_value;
  int int_value;
  double dble_value;
  int bool_value;
  char const * str_value;
};

struct interp_method_parameter {

  char const * name;
  enum {
    ENUM_PARAM,
    INT_PARAM,
    DBLE_PARAM,
    BOOL_PARAM,
    STR_PARAM,
  } type;

  union {
    struct { // enum
      struct name_type_pair const * valid_values;
      size_t num_valid_values;
    } enum_param;
    struct { // integer
      int valid_min, valid_max;
    } int_param;
    struct { // double
      double valid_min, valid_max;
    } dble_param;
    struct { // bool
    } bool_param;
    struct { // string
      size_t max_str_len;
    } str_param;
  } data;
  union interp_method_parameter_value const default_value;
};

#define DEF_INTERP_METHOD_FUNC(NAME, FUNC) \
  static void add_interp_method_ ## NAME ( \
    struct transient_couple_buffer * transient_buffer, \
    union interp_method_parameter_value * parameters, \
    char const * yaml_filename) { \
    (void)parameters; \
    (void)yaml_filename; \
    {FUNC} }

#define DEF_ENUM_PARAM(NAME, DEFAULT, ...) \
  {.name = #NAME, \
   .type = ENUM_PARAM, \
   .data.enum_param.valid_values = CAST_NAME_TYPE_PAIRS(__VA_ARGS__), \
   .data.enum_param.num_valid_values = COUNT_NAME_TYPE_PAIRS(__VA_ARGS__), \
   .default_value.enum_value = DEFAULT}
#define DEF_INT_PARAM(NAME, DEFAULT, VALID_MIN, VALID_MAX) \
  {.name = #NAME, \
   .type = INT_PARAM, \
   .data.int_param.valid_min = (VALID_MIN), \
   .data.int_param.valid_max = (VALID_MAX), \
   .default_value.int_value = (DEFAULT)}
#define DEF_DBLE_PARAM(NAME, DEFAULT, VALID_MIN, VALID_MAX) \
  {.name = #NAME, \
   .type = DBLE_PARAM, \
   .data.dble_param.valid_min = (VALID_MIN), \
   .data.dble_param.valid_max = (VALID_MAX), \
   .default_value.dble_value = (DEFAULT)}
#define DEF_BOOL_PARAM(NAME, DEFAULT) \
  {.name = #NAME, \
   .type = BOOL_PARAM, \
   .default_value.bool_value = (DEFAULT)}
#define DEF_STR_PARAM(NAME, DEFAULT, MAX_STR_LEN) \
  {.name = #NAME, \
   .type = STR_PARAM, \
   .data.str_param.max_str_len = (MAX_STR_LEN), \
   .default_value.str_value = (DEFAULT)}
#define DEF_INTERP_METHOD_PARAM(NAME, ...) \
  static struct interp_method_parameter \
    interp_method_parameters_ ## NAME [] = {__VA_ARGS__};

#define DEF_INTERP_METHOD(NAME, FUNC, ...) \
  DEF_INTERP_METHOD_FUNC(NAME, FUNC); \
  DEF_INTERP_METHOD_PARAM(NAME, __VA_ARGS__)

// interpolation method average
DEF_INTERP_METHOD(
  average,
  yac_interp_stack_config_add_average(
    &transient_buffer->interp_stack,
    parameters[0].enum_value, parameters[1].bool_value);,
  DEF_ENUM_PARAM(
    weighted, AVG,
    DEF_NAME_TYPE_PAIR(distance_weighted, DIST),
    DEF_NAME_TYPE_PAIR(arithmetic_average, AVG),
    DEF_NAME_TYPE_PAIR(barycentric_coordinate, BARY)),
  DEF_BOOL_PARAM(partial_coverage, false));

// interpolation method n-nearest neighbor
DEF_INTERP_METHOD(
  nnn,
  yac_interp_stack_config_add_nnn(
    &transient_buffer->interp_stack,
    parameters[0].enum_value, (size_t)parameters[1].int_value,
    parameters[2].dble_value);,
  DEF_ENUM_PARAM(
    weighted, NNN_AVG,
    DEF_NAME_TYPE_PAIR(distance_weighted,  NNN_DIST),
    DEF_NAME_TYPE_PAIR(gauss_weighted,     NNN_GAUSS),
    DEF_NAME_TYPE_PAIR(arithmetic_average, NNN_AVG)),
  DEF_INT_PARAM(n, 1, 1, INT_MAX),
  DEF_DBLE_PARAM(gauss_scale, YAC_DEFAULT_GAUSS_SCALE, -DBL_MAX, DBL_MAX));

// interpolation method conservative
DEF_INTERP_METHOD(
  conservative,
  yac_interp_stack_config_add_conservative(
    &transient_buffer->interp_stack,
    parameters[0].int_value,
    parameters[1].bool_value,
    parameters[2].bool_value,
    parameters[3].enum_value);,
  DEF_INT_PARAM(order, 1, 1, 2),
  DEF_BOOL_PARAM(enforced_conservation, false),
  DEF_BOOL_PARAM(partial_coverage, false),
  DEF_ENUM_PARAM(
    normalisation, CONSERV_DESTAREA,
    DEF_NAME_TYPE_PAIR(fracarea, CONSERV_FRACAREA),
    DEF_NAME_TYPE_PAIR(destarea,CONSERV_DESTAREA)));

// interpolation method source to target mapping
DEF_INTERP_METHOD(
  source_to_target_map,
  yac_interp_stack_config_add_spmap(
    &transient_buffer->interp_stack,
    parameters[0].dble_value,
    parameters[1].dble_value,
    parameters[2].enum_value);,
  DEF_DBLE_PARAM(spread_distance, YAC_DEFAULT_SPREAD_DISTANCE, 0.0, 89.9999),
  DEF_DBLE_PARAM(max_search_distance, YAC_DEFAULT_MAX_SEARCH_DISTANCE, 0.0, 179.9999),
  DEF_ENUM_PARAM(
    weighted, SPMAP_AVG,
    DEF_NAME_TYPE_PAIR(distance_weighted, SPMAP_DIST),
    DEF_NAME_TYPE_PAIR(arithmetic_average, SPMAP_AVG)));

// interpolation method fixed
DEF_INTERP_METHOD(
  fixed,
  YAC_ASSERT_F(
    parameters[0].dble_value != DBL_MAX,
    "ERROR(add_interp_method_fixed): "
    "parameter \"user_value\" of interpolation method \"fixed\" is unset "
    "in YAML configuration file \"%s\"", yaml_filename);
  yac_interp_stack_config_add_fixed(
    &transient_buffer->interp_stack,
    parameters[0].dble_value);,
  DEF_DBLE_PARAM(user_value, DBL_MAX, -DBL_MAX, DBL_MAX));

// interpolation method user file
DEF_INTERP_METHOD(
  user_file,
  YAC_ASSERT_F(
    parameters[0].str_value,
    "ERROR(add_interp_method_user_file): "
    "parameter \"filename\" of interpolation method \"user file\" is unset "
    "in YAML configuration file \"%s\"",  yaml_filename);
  YAC_ASSERT_F(
    transient_buffer->src.grid_name,
    "ERROR(add_interp_method_user_file): "
    "source grid name has to be defined before "
    "the definition of interpolation method \"user_file\""
    "in YAML configuration file \"%s\"", yaml_filename);
  YAC_ASSERT_F(
    transient_buffer->tgt.grid_name,
    "ERROR(add_interp_method_user_file): "
    "target grid name has to be defined before "
    "the definition of interpolation method \"user_file\""
    "in YAML configuration file \"%s\"", yaml_filename);
  yac_interp_stack_config_add_user_file(
    &transient_buffer->interp_stack,
    (char*)(parameters[0].str_value),
    (char*)(transient_buffer->src.grid_name),
    (char*)(transient_buffer->tgt.grid_name),
    parameters[1].int_value);,
  DEF_STR_PARAM(filename, NULL, MAX_FILE_NAME_LENGTH),
  DEF_INT_PARAM(io_proc_step, -1, -1, INT_MAX));

// interpolation method check
DEF_INTERP_METHOD(
  check,
  yac_interp_stack_config_add_check(
    &transient_buffer->interp_stack,
    (char*)(parameters[0].str_value),
    (char*)(parameters[1].str_value));,
  DEF_STR_PARAM(constructor_key, "", MAX_ROUTINE_NAME_LENGTH),
  DEF_STR_PARAM(do_search_key, "", MAX_ROUTINE_NAME_LENGTH));

// interpolation method Bernstein Bezier
DEF_INTERP_METHOD(
  bernstein_bezier,
  yac_interp_stack_config_add_hcsbb(&transient_buffer->interp_stack);)

// interpolation method radial basis function
DEF_INTERP_METHOD(
  rbf,
  yac_interp_stack_config_add_nnn(
    &transient_buffer->interp_stack,
    NNN_RBF,
    (size_t)parameters[0].int_value,
    parameters[1].dble_value);,
  DEF_INT_PARAM(n, 9, 1, INT_MAX),
  DEF_DBLE_PARAM(rbf_scale, YAC_DEFAULT_RBF_SCALE, -DBL_MAX, DBL_MAX),
  DEF_ENUM_PARAM(rbf_kernel, 0, DEF_NAME_TYPE_PAIR(gauss_kernel, 0)));

// interpolation method creep
DEF_INTERP_METHOD(
  creep,
  yac_interp_stack_config_add_creep(
    &transient_buffer->interp_stack, parameters[0].int_value);,
  DEF_INT_PARAM(creep_distance, -1, -1, INT_MAX));

// interpolation method user_callback
DEF_INTERP_METHOD(
  user_callback,
  YAC_ASSERT_F(
    parameters[0].str_value,
    "ERROR(add_interp_method_user_callback): "
    "parameter \"func_compute_weights\" "
    "of interpolation method \"user callback\" is unset "
    "in YAML configuration file \"%s\"", yaml_filename);
  yac_interp_stack_config_add_user_callback(
    &transient_buffer->interp_stack,
    (char*)(parameters[0].str_value));,
  DEF_STR_PARAM(func_compute_weights, NULL, MAX_ROUTINE_NAME_LENGTH));


#define ADD_INTERPOLATION(NAME) \
{.name = #NAME , \
 .add_interpolation = add_interp_method_ ## NAME , \
 .parameters = interp_method_parameters_ ## NAME , \
 .num_parameters = \
   sizeof(interp_method_parameters_ ## NAME ) / \
   sizeof(interp_method_parameters_ ## NAME [0])}
#define ADD_INTERPOLATION_NO_PARAM(NAME) \
{.name = #NAME , \
 .add_interpolation = add_interp_method_ ## NAME , \
 .parameters = NULL , .num_parameters = 0 }

struct {
  char const * name;
  void(*add_interpolation)(
    struct transient_couple_buffer * transient_buffer,
    union interp_method_parameter_value * parameters,
    char const * yaml_filename);
  struct interp_method_parameter const * parameters;
  size_t num_parameters;
} const interpolation_methods[] =
  {ADD_INTERPOLATION(average),
   ADD_INTERPOLATION(nnn),
   ADD_INTERPOLATION(conservative),
   ADD_INTERPOLATION(source_to_target_map),
   ADD_INTERPOLATION(fixed),
   ADD_INTERPOLATION(user_file),
   ADD_INTERPOLATION(check),
   ADD_INTERPOLATION_NO_PARAM(bernstein_bezier),
   ADD_INTERPOLATION(rbf),
   ADD_INTERPOLATION(creep),
   ADD_INTERPOLATION(user_callback)};
size_t num_interpolation_methods =
  sizeof(interpolation_methods)/sizeof(interpolation_methods[0]);

#undef ADD_INTERPOLATION_NO_PARAM
#undef ADD_INTERPOLATION

static const struct name_type_pair timestep_units[] =
  {{.name = "millisecond", .type = C_MILLISECOND},
   {.name = "second", .type = C_SECOND},
   {.name = "minute", .type = C_MINUTE},
   {.name = "hour", .type = C_HOUR},
   {.name = "day", .type = C_DAY},
   {.name = "month", .type = C_MONTH},
   {.name = "year", .type = C_YEAR},
   {.name = "ISO_format", .type = C_ISO_FORMAT}};
static const int num_timestep_units =
  sizeof(timestep_units)/sizeof(timestep_units[0]);

static const struct name_type_pair time_operations[] =
  {{.name = "accumulate", .type = ACCUMULATE},
   {.name = "average", .type = TIME_AVERAGE},
   {.name = "minimum", .type = TIME_MINIMUM},
   {.name = "maximum", .type = TIME_MAXIMUM},
  {.name = "none", .type = INSTANT}};
static const int num_time_operations =
  sizeof(time_operations)/sizeof(time_operations[0]);

static const struct name_type_pair calendar_types[] =
  {{.name = "proleptic-gregorian", .type = PROLEPTIC_GREGORIAN},
   {.name = "360d", .type = YEAR_OF_360_DAYS},
   {.name = "365d", .type = YEAR_OF_365_DAYS}};
static const int num_calendar_types =
  sizeof(calendar_types)/sizeof(calendar_types[0]);

static char const * name_type_pair_get_name(
  struct name_type_pair const * pairs, size_t count, int type) {

  char const * name = NULL;
  for (size_t i = 0; (i < count) && (name == NULL); ++i)
    if (pairs[i].type == type) name = pairs[i].name;
  return name;
}

static int name_type_pair_get_type(
  struct name_type_pair const * pairs, size_t count, char const * name) {

  int type = INT_MAX;
  if (name != NULL)
    for (size_t i = 0; (i < count) && (type == INT_MAX); ++i)
      if (!strcmp(pairs[i].name, name)) type = pairs[i].type;
  return type;
}

static char const * yaml_parse_string_value(
  fy_node_t value_node, char const * name, char const * yaml_filename) {

  YAC_ASSERT_F(
    value_node && fy_node_is_scalar(value_node),
    "ERROR(yaml_parse_string_value): "
    "unsupported node type for \"%s\" "
    "in YAML configuration file \"%s\" "
    "(the node is expected to be scalar)", name, yaml_filename);

  return fy_node_get_scalar0(value_node);
}

static calendarType yaml_parse_calendar_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {

  char const * calendar_name =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  int calendar_type =
    name_type_pair_get_type(
      calendar_types, num_calendar_types, calendar_name);

  YAC_ASSERT_F(
    calendar_type != INT_MAX,
    "ERROR(yaml_parse_calendar_value): "
    "\"%s\" is not a valid calendar name in YAML configuration file \"%s\"",
    calendar_name, yaml_filename);

  return (calendarType)calendar_type;
}

static enum yac_time_unit_type yaml_parse_timestep_unit_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {

  char const * timestep_unit_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  int timestep_unit =
    name_type_pair_get_type(
      timestep_units, num_timestep_units, timestep_unit_str);

  YAC_ASSERT_F(
    timestep_unit != INT_MAX,
    "ERROR(yaml_parse_timestep_unit_value): "
    "\"%s\" is not a valid time step unit in YAML configuration file \"%s\"",
    timestep_unit_str, yaml_filename);

  return (enum yac_time_unit_type)timestep_unit;
}

static enum yac_reduction_type yaml_parse_time_reduction_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {

  char const * time_reduction_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  int time_reduction =
    name_type_pair_get_type(
      time_operations, num_time_operations, time_reduction_str);

  YAC_ASSERT_F(
    time_reduction != INT_MAX,
    "ERROR(yaml_parse_time_reduction_value): "
    "\"%s\" is not a valid time reduction type in "
    "YAML configuration file \"%s\"", time_reduction_str, yaml_filename);

  return (enum yac_reduction_type)time_reduction;
}

static int yaml_parse_integer_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {

  char const * integer_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  char * endptr;
  long int long_value = strtol(integer_str, &endptr, 10);

  YAC_ASSERT_F(
    (endptr != integer_str) && (*endptr == '\0') &&
    (long_value >= INT_MIN) && (long_value <= INT_MAX),
    "ERROR(yaml_parse_integer_value): "
    "\"%s\" is not a valid integer value in "
    "YAML configuration file \"%s\"", integer_str, yaml_filename);

  return (int)long_value;
}

static double yaml_parse_double_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {

  char const * double_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  char * endptr;
  double dble_value = strtod(double_str, &endptr);

  YAC_ASSERT_F(
    (endptr != double_str) && (*endptr == '\0'),
    "ERROR(yaml_parse_double_value): "
    "\"%s\" is not a valid double value in "
    "YAML configuration file \"%s\"", double_str, yaml_filename);

  return dble_value;
}

static int yaml_parse_enum_value(
  struct name_type_pair const * valid_values, size_t num_valid_values,
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {

  char const * value_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  int value =
    name_type_pair_get_type(
      valid_values, num_valid_values, value_str);

  YAC_ASSERT_F(
    value != INT_MAX,
    "ERROR(yaml_parse_enum_value): "
    "\"%s\" is not a valid enum value for \"%s\" "
    "in YAML configuration file \"%s\"",
    value_str, key_name, yaml_filename);

  return value;
}

static void yaml_parse_base_interp_method_node(
  char const ** interpolation_type_str, fy_node_t * parameter_node,
  fy_node_t interp_method_node, char const * yaml_filename) {

  YAC_ASSERT_F(
    fy_node_is_scalar(interp_method_node) ||
    fy_node_is_mapping(interp_method_node),
    "ERROR(yaml_parse_base_interp_method_node): "
    "unsupported interpolation method node type in "
    "YAML configuration file \"%s\" "
    "(interpolation methods are expected to be defined as either scalar "
    "or maps)", yaml_filename)

  switch(fy_node_get_type(interp_method_node)) {
    default:
    case (FYNT_SCALAR):
      *interpolation_type_str =
        yaml_parse_string_value(
          interp_method_node, "interpolation method name", yaml_filename);
      *parameter_node = NULL;
      break;

    case (FYNT_MAPPING):

      YAC_ASSERT_F(
        fy_node_mapping_item_count(interp_method_node) == 1,
        "ERROR(yaml_parse_base_interp_method_node): "
        "base interpolation method node is only allowed to have one pair "
        "in YAML configuration file \"%s\"", yaml_filename);

      fy_node_pair_t base_interp_method_pair =
        fy_node_mapping_get_by_index(interp_method_node, 0);

      fy_node_t base_interp_method_key_node =
        fy_node_pair_key(base_interp_method_pair);

      *interpolation_type_str =
        yaml_parse_string_value(
          base_interp_method_key_node, "interpolation method name",
          yaml_filename);

      fy_node_t base_interp_method_value_node =
        fy_node_pair_value(base_interp_method_pair);

      YAC_ASSERT_F(
        fy_node_is_mapping(base_interp_method_value_node),
        "ERROR(yaml_parse_base_interp_method_node): "
        "unsupported base interpolation method value node type "
        "for interpolation method \"%s\" "
        "in YAML configuration file \"%s\" "
        "(interpolation method parameters are expected to be "
        "defined as maps)", *interpolation_type_str, yaml_filename);

      *parameter_node = base_interp_method_value_node;
      break;
  }
}

static union interp_method_parameter_value
  yaml_parse_interp_method_parameter_value(
  struct interp_method_parameter const * parameter,
  fy_node_t value_node, char const * interpolation_name,
  char const * yaml_filename) {

  YAC_ASSERT_F(
    (parameter->type == ENUM_PARAM) ||
    (parameter->type == INT_PARAM) ||
    (parameter->type == DBLE_PARAM) ||
    (parameter->type == BOOL_PARAM) ||
    (parameter->type == STR_PARAM),
    "ERROR(yaml_parse_interp_method_parameter_value): "
    "unsupported parameter type for interpolation method \"%s\" "
    "in YAML configuration file \"%s\"",
    interpolation_name, yaml_filename);

  union interp_method_parameter_value parameter_value;

  switch(parameter->type) {
    default:
    case (ENUM_PARAM):
      parameter_value.enum_value =
        yaml_parse_enum_value(
          parameter->data.enum_param.valid_values,
          parameter->data.enum_param.num_valid_values,
          value_node, "interpolation method enum parameter value",
          yaml_filename);
      break;
    case (INT_PARAM): {
      int value =
        yaml_parse_integer_value(
          value_node, "interpolation method integer parameter value",
          yaml_filename);
      YAC_ASSERT_F(
        (value >= parameter->data.int_param.valid_min) &&
        (value <= parameter->data.int_param.valid_max),
        "ERROR(yaml_parse_interp_method_parameter_value): "
        "\"%d\" is not a valid integer parameter value for parameter \"%s\" "
        "of interpolation method \"%s\" "
        "in YAML configuration file \"%s\" "
        "(valid range: %d <= value <= %d)",
        value, parameter->name, interpolation_name, yaml_filename,
        parameter->data.int_param.valid_min,
        parameter->data.int_param.valid_max);
      parameter_value.int_value = value;
      break;
    }
    case (DBLE_PARAM): {
      double value =
        yaml_parse_double_value(
          value_node, "interpolation method double parameter value",
          yaml_filename);
      YAC_ASSERT_F(
        (value >= parameter->data.dble_param.valid_min) &&
        (value <= parameter->data.dble_param.valid_max),
        "ERROR(yaml_parse_interp_method_parameter_value): "
        "\"%lf\" is not a valid double parameter value for parameter \"%s\" "
        "of interpolation method \"%s\" "
        "in YAML configuration file \"%s\" "
        "(valid range: %e <= value <= %e)",
        value, parameter->name, interpolation_name, yaml_filename,
        parameter->data.dble_param.valid_min,
        parameter->data.dble_param.valid_max);
      parameter_value.dble_value = value;
      break;
    }
    case (BOOL_PARAM):
      parameter_value.bool_value =
        yaml_parse_enum_value(
          bool_names, num_bool_names, value_node,
          "interpolation method bool parameter value", yaml_filename);
      break;
    case (STR_PARAM): {
      char const * value =
        yaml_parse_string_value(
          value_node, "interpolation method string parameter value",
          yaml_filename);
      YAC_ASSERT_F(
        strlen(value) < parameter->data.str_param.max_str_len,
        "ERROR(yaml_parse_interp_method_parameter_value): "
        "\"%s\" is not a valid string parameter value for parameter \"%s\" "
        "of interpolation method \"%s\" "
        "in YAML configuration file \"%s\" "
        "(maximum string length: %d)",
        value, parameter->name, interpolation_name, yaml_filename,
        (int)(parameter->data.str_param.max_str_len - 1));
      parameter_value.str_value = value;
      break;
    }
  };

  return parameter_value;
}

static void yaml_parse_interp_method_parameter(
  union interp_method_parameter_value * parameter_values,
  struct interp_method_parameter const * parameters, size_t num_parameters,
  fy_node_pair_t parameter_pair, char const * interpolation_name,
  char const * yaml_filename) {

  char const * parameter_name =
    yaml_parse_string_value(
      fy_node_pair_key(parameter_pair),
      "interpolation method parameter name", yaml_filename);

  int found_flag = 0;
  for (int i = 0; (i < num_parameters) && !found_flag; ++i) {
    if (!strcmp(parameter_name, parameters[i].name)) {
      parameter_values[i] =
        yaml_parse_interp_method_parameter_value(
          &parameters[i], fy_node_pair_value(parameter_pair),
          interpolation_name, yaml_filename);
      found_flag = 1;
    }
  }

  YAC_ASSERT_F(
    found_flag,
    "ERROR(yaml_parse_interp_method_parameter): "
    "\"%s\" is not a valid parameter for "
    "interpolation method \"%s\" "
    "in YAML configuration file \"%s\"",
    parameter_name, interpolation_name, yaml_filename);
}

static void yaml_parse_interp_method_parameters(
  union interp_method_parameter_value * parameter_values,
  struct interp_method_parameter const * parameters, size_t num_parameters,
  fy_node_t parameter_node, char const * interpolation_name,
  char const * yaml_filename) {

  // set default parameter values
  for (size_t i = 0; i < num_parameters; ++i)
    parameter_values[i] = parameters[i].default_value;

  // if there are no parameters
  if (!parameter_node) return;

  YAC_ASSERT_F(
    fy_node_is_mapping(parameter_node),
    "ERROR(yaml_parse_interp_method_parameters): "
    "unsupported interpolation method parameter node type "
    "for interpolation method \"%s\" "
    "in YAML configuration file \"%s\" "
    "(interpolation method parameters are expected to be defined as maps)",
    interpolation_name, yaml_filename);

  // parse parameter
  void * iter = NULL;
  fy_node_pair_t pair;
  while ((pair = fy_node_mapping_iterate(parameter_node, &iter)))
    yaml_parse_interp_method_parameter(
      parameter_values, parameters, num_parameters,
      pair, interpolation_name, yaml_filename);
}

static void yaml_parse_interp_method(
  struct transient_couple_buffer * transient_buffer,
  fy_node_t interp_method_node, char const * yaml_filename) {

  char const * interpolation_type_str;
  fy_node_t parameter_node;

  yaml_parse_base_interp_method_node(
    &interpolation_type_str, &parameter_node,
    interp_method_node, yaml_filename);

  int found_flag = 0;
  for (int i = 0; (i < num_interpolation_methods) && (!found_flag); ++i) {
    if (!strcmp(interpolation_type_str, interpolation_methods[i].name)) {
      // parse interpolation method parameters
      union interp_method_parameter_value
        parameter_values[interpolation_methods[i].num_parameters];
      yaml_parse_interp_method_parameters(
        parameter_values, interpolation_methods[i].parameters,
        interpolation_methods[i].num_parameters, parameter_node,
        interpolation_methods[i].name, yaml_filename);
      interpolation_methods[i].add_interpolation(
        transient_buffer, parameter_values, yaml_filename);
      found_flag = 1;
    }
  }

  YAC_ASSERT_F(
    found_flag,
    "ERROR(yaml_parse_interp_method): "
    "\"%s\" is not a valid interpolation method "
    "in YAML configuration file \"%s\"",
    interpolation_type_str, yaml_filename);
}

static void yaml_parse_interp_stack_value(
  struct transient_couple_buffer * transient_buffer,
  fy_node_t interp_stack_node, char const * yaml_filename) {

  YAC_ASSERT_F(
    fy_node_is_sequence(interp_stack_node),
    "ERROR(yaml_parse_interp_stack_value): "
    "unsupported interpolation stack node type in "
    "YAML configuration file \"%s\" "
    "(interpolation stacks are expected to be defined as a sequence)",
    yaml_filename);

  // parse couplings
  void * iter = NULL;
  fy_node_t interp_stack_item;
  while ((interp_stack_item =
            fy_node_sequence_iterate(interp_stack_node, &iter)))
    yaml_parse_interp_method(
      transient_buffer, interp_stack_item, yaml_filename);
}

static void yaml_parse_couple_map_pair(
  struct transient_couple_buffer * transient_buffer,
  fy_node_pair_t couple_pair, const char * yaml_filename) {

  enum yaml_couple_key_types couple_key_type =
    (enum yaml_couple_key_types)
      yaml_parse_enum_value(
        yaml_couple_keys, num_yaml_couple_keys,
        fy_node_pair_key(couple_pair),
        "couple configuration parameter name", yaml_filename);
  char const * couple_key_name =
    name_type_pair_get_name(
      yaml_couple_keys, num_yaml_couple_keys, couple_key_type);

  fy_node_t value_node = fy_node_pair_value(couple_pair);

  switch (couple_key_type) {
    default:
    case (SOURCE_COMPONENT):
      transient_buffer->src.comp_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (SOURCE_GRID):
      transient_buffer->src.grid_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (SOURCE_FIELD):
      transient_buffer->src.field_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_COMPONENT):
      transient_buffer->tgt.comp_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_GRID):
      transient_buffer->tgt.grid_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_FIELD):
      transient_buffer->tgt.field_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (COUPLING_PERIOD):
      transient_buffer->coupling_period =
        yaml_parse_string_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (TIME_REDUCTION):
      transient_buffer->time_reduction =
        yaml_parse_time_reduction_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (SOURCE_LAG):
      transient_buffer->src.lag =
        yaml_parse_integer_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_LAG):
      transient_buffer->tgt.lag =
        yaml_parse_integer_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (WEIGHT_FILE_NAME):
      transient_buffer->weight_file_name =
        yaml_parse_string_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (MAPPING_SIDE): {
      transient_buffer->mapping_on_source =
        yaml_parse_enum_value(
          (struct name_type_pair[])
            {{.name = "source", .type = 1},
             {.name = "target", .type = 0}},
          2, value_node, couple_key_name, yaml_filename);
      break;
    }
    case (INTERPOLATION):
      yaml_parse_interp_stack_value(
        transient_buffer, value_node, yaml_filename);
      break;
  }
}

static void yaml_parse_couple(
  struct yac_couple_config * couple_config, fy_node_t couple_node,
  char const * yaml_filename) {

  YAC_ASSERT_F(
    fy_node_is_mapping(couple_node),
    "ERROR(yaml_parse_couple): "
    "unsupported YAML configuration file \"%s\" "
    "(couples are expected to be defined as a mapping)", yaml_filename)

  // initialise transient configuration buffer with default values
  struct transient_couple_buffer transient_buffer = {
    .src.comp_name = NULL,
    .src.grid_name = NULL,
    .src.field_name = NULL,
    .tgt.comp_name = NULL,
    .tgt.grid_name = NULL,
    .tgt.field_name = NULL,
    .coupling_period = NULL,
    .time_reduction = INSTANT,
    .interp_stack = yac_interp_stack_config_new(),
    .src.lag = 0,
    .tgt.lag = 0,
    .weight_file_name = NULL,
    .mapping_on_source = 1};

  // parse couple
  void * iter = NULL;
  fy_node_pair_t pair;
  while ((pair = fy_node_mapping_iterate(couple_node, &iter)))
    yaml_parse_couple_map_pair(
      &transient_buffer, pair, yaml_filename);

  YAC_ASSERT(
    transient_buffer.src.comp_name,
    "ERROR(yaml_parse_couple): missing source component name")
  YAC_ASSERT_F(
    transient_buffer.src.grid_name, "ERROR(yaml_parse_couple): "
    "missing source grid name (component \"%s\")",
    transient_buffer.src.comp_name)
  YAC_ASSERT_F(
    transient_buffer.src.field_name, "ERROR(yaml_parse_couple): "
    "missing source field name (component \"%s\" grid \"%s\")",
    transient_buffer.src.comp_name, transient_buffer.src.grid_name)
  YAC_ASSERT(
    transient_buffer.tgt.comp_name,
    "ERROR(yaml_parse_couple): missing target component name")
  YAC_ASSERT_F(
    transient_buffer.tgt.grid_name, "ERROR(yaml_parse_couple): "
    "missing target grid name (component \"%s\")",
    transient_buffer.tgt.comp_name)
  YAC_ASSERT_F(
    transient_buffer.tgt.field_name, "ERROR(yaml_parse_couple): "
    "missing target field name (component \"%s\" grid \"%s\")",
    transient_buffer.tgt.comp_name, transient_buffer.tgt.grid_name)
  YAC_ASSERT_F(
    transient_buffer.coupling_period, "ERROR(yaml_parse_couple): "
    "missing coupling period (source field \"%s\" target field \"%s\")",
    transient_buffer.src.field_name, transient_buffer.tgt.field_name)

  yac_couple_config_def_couple(
    couple_config,
    transient_buffer.src.comp_name,
    transient_buffer.src.grid_name,
    transient_buffer.src.field_name,
    transient_buffer.tgt.comp_name,
    transient_buffer.tgt.grid_name,
    transient_buffer.tgt.field_name,
    transient_buffer.coupling_period,
    transient_buffer.time_reduction,
    transient_buffer.interp_stack,
    transient_buffer.src.lag,
    transient_buffer.tgt.lag,
    transient_buffer.weight_file_name,
    transient_buffer.mapping_on_source);

  // cleanup
  yac_interp_stack_config_delete(transient_buffer.interp_stack);
}

static void yaml_parse_coupling(
  struct yac_couple_config * couple_config,
  fy_node_t coupling_node, char const * yaml_filename) {

  // check if the coupling node is empty -> nothing to be read
  if (!coupling_node) return;

  YAC_ASSERT_F(
    fy_node_is_sequence(coupling_node),
    "ERROR(yaml_parse_coupling): "
    "unsupported YAML configuration file \"%s\" "
    "(couplings are expected to be defined as a sequence)", yaml_filename);

  // parse couplings
  void * iter = NULL;
  fy_node_t couple_node;
  while ((couple_node = fy_node_sequence_iterate(coupling_node, &iter)))
    yaml_parse_couple(couple_config, couple_node, yaml_filename);
}

static void yaml_parse_base_map_pair(
  struct yac_couple_config * couple_config, fy_node_pair_t base_pair,
  const char * yaml_filename) {

  fy_node_t key_node = fy_node_pair_key(base_pair);

  YAC_ASSERT_F(
    fy_node_is_scalar(key_node),
    "ERROR(yaml_parse_base_map_pair): "
    "unsupported key node type in YAML configuration file \"%s\" "
    "(key nodes are expected to be scalar nodes)",
    yaml_filename);

  char const * base_key_name = fy_node_get_scalar0(key_node);
  int base_key_type =
    name_type_pair_get_type(
      yaml_base_keys, num_yaml_base_keys, base_key_name);

  YAC_ASSERT_F(
    (base_key_type == INT_MAX) ||
    (base_key_type == START_DATE) ||
    (base_key_type == END_DATE) ||
    (base_key_type == CALENDAR) ||
    (base_key_type == TIMESTEP_UNIT) ||
    (base_key_type == COUPLING),
    "ERROR(yaml_parse_base_map_pair): "
    "unsupported base key name \"%s\" in YAML configuration file \"%s\"",
    base_key_name, yaml_filename);

  fy_node_t value_node = fy_node_pair_value(base_pair);

  switch (base_key_type) {
    case (START_DATE):
      yac_couple_config_set_datetime(
        couple_config,
        yaml_parse_string_value(
          value_node, base_key_name, yaml_filename),
        yac_couple_config_get_end_datetime(couple_config));
      break;
    case (END_DATE):
      yac_couple_config_set_datetime(
        couple_config,
        yac_couple_config_get_start_datetime(couple_config),
        yaml_parse_string_value(
          value_node, base_key_name, yaml_filename));
      break;
    case (CALENDAR):
      yac_couple_config_set_calendar(
        couple_config,
        yaml_parse_calendar_value(
          value_node, base_key_name, yaml_filename));
      break;
    case (TIMESTEP_UNIT):
      yac_couple_config_set_timestep_unit(
        couple_config,
        yaml_parse_timestep_unit_value(
          value_node, base_key_name, yaml_filename));
      break;
    case (COUPLING):
      yaml_parse_coupling(
        couple_config, value_node, yaml_filename);
      break;
    default:
      // nothing to be done
      break;
  }
}

static void yaml_parse_document(
  struct yac_couple_config * couple_config, fy_document_t document,
  const char * yaml_filename) {

  // get root node of document
  fy_node_t root_node = fy_document_root(document);

  // if the configuration file is empty
  if (!root_node) return;

  YAC_ASSERT_F(
    fy_node_is_mapping(root_node),
    "ERROR(yaml_parse_document): "
    "unsupported YAML configuration file format in file \"%s\"",
    yaml_filename);

  // parse base root mappings
  void * iter = NULL;
  fy_node_pair_t pair;
  while ((pair = fy_node_mapping_iterate(root_node, &iter)))
    yaml_parse_base_map_pair(couple_config, pair, yaml_filename);
}

void yac_yaml_read_coupling(
  struct yac_couple_config * couple_config, const char * yaml_filename) {

  // check whether the yaml configuration file exists
  YAC_ASSERT_F(
    yac_file_exists(yaml_filename),
    "ERROR(yac_yaml_read_coupling): "
    "YAML configuration file could not be found \"%s\"", yaml_filename);

  // open yaml configuration file
  FILE * config_file = xfopen(yaml_filename, "r");
  YAC_ASSERT_F(
    config_file,
    "ERROR(yac_yaml_read_coupling): "
    "could not open YAML configuration file \"%s\"", yaml_filename);

  // parse yaml configuration file into document
  fy_document_t document =
    fy_document_build_from_fp(NULL, config_file);
  YAC_ASSERT_F(
    document,
    "ERROR(yac_yaml_read_coupling): "
    "could not parse YAML configuration file \"%s\"", yaml_filename);

  // resolve anchors and merge keys
  YAC_ASSERT_F(
    !fy_document_resolve(document),
    "ERROR(yac_yaml_read_coupling): "
    "could not resolve anchors and merge keys "
    "in YAML configuration file \"%s\"", yaml_filename);

  // parse document into couple configuration
  yaml_parse_document(couple_config, document, yaml_filename);

  // cleanup
  fy_document_destroy(document);
  xfclose(config_file);

  return;
}
