/**
 * @file config_yaml.c
 *
 * @copyright Copyright  (C)  2021 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *                                 Moritz Hanke <hanke@dkrz.de>
 *
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 *         Teresa Holfeld <teresa.holfeld@zmaw.de>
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

#include <yaml.h>

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include "utils.h"
#include "config_xml.h"
#include "interp_method_avg.h"
#include "interp_method_conserv.h"
#include "interp_method_creep.h"
#include "interp_method_spmap.h"

struct transient_couple_buffer {
  char const * src_comp_name;
  char const * src_grid_name;
  char const * src_field_name;
  char const * tgt_comp_name;
  char const * tgt_grid_name;
  char const * tgt_field_name;
  char const * coupling_period;
  enum yac_reduction_type time_reduction;
  struct yac_interp_stack_config interp_stack;
  int src_lag;
  int tgt_lag;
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

static const struct name_type_pair yaml_base_keys[] =
  {{.name = "start_date",    .type = START_DATE},
   {.name = "end_date",      .type = END_DATE},
   {.name = "calendar",      .type = CALENDAR},
   {.name = "timestep_unit", .type = TIMESTEP_UNIT},
   {.name = "coupling",      .type = COUPLING}};
static const int num_yaml_base_keys =
  sizeof(yaml_base_keys) / sizeof(yaml_base_keys[0]);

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

static const struct name_type_pair yaml_couple_keys[] =
  {{.name = "src_component",     .type = SOURCE_COMPONENT},
   {.name = "src_grid",          .type = SOURCE_GRID},
   {.name = "src_field",         .type = SOURCE_FIELD},
   {.name = "tgt_component",     .type = TARGET_COMPONENT},
   {.name = "tgt_grid",          .type = TARGET_GRID},
   {.name = "tgt_field",         .type = TARGET_FIELD},
   {.name = "coupling_period",   .type = COUPLING_PERIOD},
   {.name = "time_reduction",    .type = TIME_REDUCTION},
   {.name = "src_lag",           .type = SOURCE_LAG},
   {.name = "tgt_lag",           .type = TARGET_LAG},
   {.name = "weight_file_name",  .type = WEIGHT_FILE_NAME},
   {.name = "mapping_side",      .type = MAPPING_SIDE},
   {.name = "interpolation",     .type = INTERPOLATION}};
static const int num_yaml_couple_keys =
  sizeof(yaml_couple_keys) / sizeof(yaml_couple_keys[0]);

static const struct name_type_pair bool_names[] =
  {{.name = "true", .type = true},
   {.name = "TRUE", .type = true},
   {.name = "yes", .type = true},
   {.name = "YES", .type = true},
   {.name = "false", .type = false},
   {.name = "FALSE", .type = false},
   {.name = "no", .type = false},
   {.name = "NO", .type = false}};
static const int num_bool_names = sizeof(bool_names) / sizeof(bool_names[0]);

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

// interpolation method average
static void add_interp_method_average(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  UNUSED(yaml_filename);
  yac_interp_stack_config_add_average(
    &transient_buffer->interp_stack,
    parameters[0].enum_value, parameters[1].bool_value);}
static struct interp_method_parameter interp_method_parameters_average[] =
  {{.name = "weighted",
   .type = ENUM_PARAM,
   .data.enum_param.valid_values =
       (struct name_type_pair[])
         {{.name = "distance_weighted", .type = DIST},
          {.name = "arithmetic_average", .type = AVG},
          {.name = "barycentric_coordinate", .type = BARY}},
   .data.enum_param.num_valid_values = 3,
   .default_value.enum_value = AVG}, // default value
  {.name = "partial_coverage",
   .type = BOOL_PARAM,
   .default_value.bool_value = false}};  // default value

// interpolation method n-nearest neighbor
static void add_interp_method_nnn(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  UNUSED(yaml_filename);
  yac_interp_stack_config_add_nnn(
    &transient_buffer->interp_stack,
    parameters[0].enum_value, (size_t)parameters[1].int_value,
    parameters[2].dble_value);}
static struct interp_method_parameter interp_method_parameters_nnn[] =
  {{.name = "weighted",
   .type = ENUM_PARAM,
   .data.enum_param.valid_values =
       (struct name_type_pair[])
         {{.name = "distance_weighted",  .type = NNN_DIST},
          {.name = "gauss_weighted",     .type = NNN_GAUSS},
          {.name = "arithmetic_average", .type = NNN_AVG}},
   .data.enum_param.num_valid_values = 3,
   .default_value.enum_value = NNN_AVG}, // default value
  {.name = "n",
   .type = INT_PARAM,
   .data.int_param.valid_min = 1,
   .data.int_param.valid_max = INT_MAX,
   .default_value.int_value = 1}, // default value
  {.name = "gauss_scale",
   .type = DBLE_PARAM,
   .data.dble_param.valid_min = -DBL_MAX,
   .data.dble_param.valid_max = DBL_MAX,
   .default_value.dble_value = YAC_DEFAULT_GAUSS_SCALE}};  // default value

// interpolation method conservative
static void add_interp_method_conservative(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  UNUSED(yaml_filename);
  yac_interp_stack_config_add_conservative(
    &transient_buffer->interp_stack,
    parameters[0].int_value,
    parameters[1].bool_value,
    parameters[2].bool_value,
    parameters[3].enum_value);}
static struct interp_method_parameter interp_method_parameters_conservative[] =
  {{.name = "order",
   .type = INT_PARAM,
   .data.int_param.valid_min = 1,
   .data.int_param.valid_max = 2,
   .default_value.int_value = 1}, // default value
  {.name = "enforced_conservation",
   .type = BOOL_PARAM,
   .default_value.bool_value = false}, // default value
  {.name = "partial_coverage",
   .type = BOOL_PARAM,
   .default_value.bool_value = false}, // default value
  {.name = "normalisation",
   .type = ENUM_PARAM,
   .data.enum_param.valid_values =
       (struct name_type_pair[])
         {{.name = "fracarea",  .type = CONSERV_FRACAREA},
          {.name = "destarea",  .type = CONSERV_DESTAREA}},
   .data.enum_param.num_valid_values = 2,
   .default_value.enum_value = CONSERV_DESTAREA}};  // default value

// interpolation method source to target mapping
static void add_interp_method_source_to_target_map(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  UNUSED(yaml_filename);
  yac_interp_stack_config_add_spmap(
    &transient_buffer->interp_stack,
    parameters[0].dble_value,
    parameters[1].dble_value,
    parameters[2].enum_value);}
static struct interp_method_parameter
  interp_method_parameters_source_to_target_map[] =
  {{.name = "spread_distance",
   .type = DBLE_PARAM,
   .data.dble_param.valid_min = 0.0,
   .data.dble_param.valid_max = 89.9999,
   .default_value.dble_value = YAC_DEFAULT_SPREAD_DISTANCE}, // default value
  {.name = "max_search_distance",
   .type = DBLE_PARAM,
   .data.dble_param.valid_min = 0.0,
   .data.dble_param.valid_max = 179.9999,
   .default_value.dble_value = YAC_DEFAULT_MAX_SEARCH_DISTANCE}, // default value
  {.name = "weighted",
   .type = ENUM_PARAM,
   .data.enum_param.valid_values =
       (struct name_type_pair[])
         {{.name = "distance_weighted",  .type = SPMAP_DIST},
          {.name = "arithmetic_average",  .type = SPMAP_AVG}},
   .data.enum_param.num_valid_values = 2,
   .default_value.enum_value = SPMAP_AVG}};  // default value

// interpolation method fixed
static void add_interp_method_fixed(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  YAC_ASSERT_F(
    parameters[0].dble_value != DBL_MAX,
    "ERROR(add_interp_method_fixed): "
    "parameter \"user_value\" of interpolation method \"fixed\" is unset "
    "in YAML configuration file \"%s\"", yaml_filename);
  yac_interp_stack_config_add_fixed(
    &transient_buffer->interp_stack,
    parameters[0].dble_value);}
static struct interp_method_parameter
  interp_method_parameters_fixed[] =
  {{.name = "user_value",
   .type = DBLE_PARAM,
   .data.dble_param.valid_min = -DBL_MAX,
   .data.dble_param.valid_max = DBL_MAX,
   .default_value.dble_value = DBL_MAX}}; // default value

// interpolation method user file
static void add_interp_method_user_file(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  YAC_ASSERT_F(
    parameters[0].str_value,
    "ERROR(add_interp_method_user_file): "
    "parameter \"filename\" of interpolation method \"user file\" is unset "
    "in YAML configuration file \"%s\"",  yaml_filename);
  YAC_ASSERT_F(
    transient_buffer->src_grid_name,
    "ERROR(add_interp_method_user_file): "
    "source grid name has to be defined before "
    "the definition of interpolation method \"user_file\""
    "in YAML configuration file \"%s\"", yaml_filename);
  YAC_ASSERT_F(
    transient_buffer->tgt_grid_name,
    "ERROR(add_interp_method_user_file): "
    "target grid name has to be defined before "
    "the definition of interpolation method \"user_file\""
    "in YAML configuration file \"%s\"", yaml_filename);
  yac_interp_stack_config_add_user_file(
    &transient_buffer->interp_stack,
    (char*)(parameters[0].str_value),
    (char*)(transient_buffer->src_grid_name),
    (char*)(transient_buffer->tgt_grid_name),
    parameters[1].int_value);}
static struct interp_method_parameter
  interp_method_parameters_user_file[] =
  {{.name = "filename",
   .type = STR_PARAM,
   .data.str_param.max_str_len = MAX_FILE_NAME_LENGTH,
   .default_value.str_value = NULL}, // default value
  {.name = "io_proc_step",
   .type = INT_PARAM,
   .data.int_param.valid_min = -1,
   .data.int_param.valid_max = INT_MAX,
   .default_value.int_value = -1}}; // default value

// interpolation method check
static void add_interp_method_check(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  UNUSED(yaml_filename);
  yac_interp_stack_config_add_check(
    &transient_buffer->interp_stack,
    (char*)(parameters[0].str_value),
    (char*)(parameters[1].str_value));}
static struct interp_method_parameter
  interp_method_parameters_check[] =
  {{.name = "constructor_key",
    .type = STR_PARAM,
    .data.str_param.max_str_len = MAX_ROUTINE_NAME_LENGTH,
    .default_value.str_value = ""}, // default value
   {.name = "do_search_key",
    .type = STR_PARAM,
    .data.str_param.max_str_len = MAX_ROUTINE_NAME_LENGTH,
    .default_value.str_value = ""}}; // default value

// interpolation method Bernstein Bezier
static void add_interp_method_bernstein_bezier(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  UNUSED(parameters);
  UNUSED(yaml_filename);
  yac_interp_stack_config_add_hcsbb(&transient_buffer->interp_stack);}

// interpolation method radial basis function
static void add_interp_method_rbf(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  UNUSED(yaml_filename);
  yac_interp_stack_config_add_nnn(
    &transient_buffer->interp_stack,
    NNN_RBF,
    (size_t)parameters[0].int_value,
    parameters[1].dble_value);}
static struct interp_method_parameter
  interp_method_parameters_rbf[] =
  {{.name = "n",
   .type = INT_PARAM,
   .data.int_param.valid_min = 1,
   .data.int_param.valid_max = INT_MAX,
   .default_value.int_value = 9}, // default value
  {.name = "rbf_scale",
   .type = DBLE_PARAM,
   .data.dble_param.valid_min = -DBL_MAX,
   .data.dble_param.valid_max = DBL_MAX,
   .default_value.dble_value = YAC_DEFAULT_RBF_SCALE}, // default value
  {.name = "rbf_kernel",
   .type = ENUM_PARAM,
   .data.enum_param.valid_values =
       (struct name_type_pair[])
         {{.name = "gauss_kernel",  .type = 0}},
   .data.enum_param.num_valid_values = 1,
   .default_value.enum_value = 0}};  // default value

// interpolation method creep
static void add_interp_method_creep(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  UNUSED(yaml_filename);
  yac_interp_stack_config_add_creep(
    &transient_buffer->interp_stack, parameters[0].int_value);}
static struct interp_method_parameter
  interp_method_parameters_creep[] =
  {{.name = "creep_distance",
   .type = INT_PARAM,
   .data.int_param.valid_min = -1,
   .data.int_param.valid_max = INT_MAX,
   .default_value.int_value = -1}}; // default value

// interpolation method user_callback
static void add_interp_method_user_callback(
  struct transient_couple_buffer * transient_buffer,
  union interp_method_parameter_value * parameters,
  char const * yaml_filename) {
  YAC_ASSERT_F(
    parameters[0].str_value,
    "ERROR(add_interp_method_user_callback): "
    "parameter \"func_compute_weights\" "
    "of interpolation method \"user callback\" is unset "
    "in YAML configuration file \"%s\"", yaml_filename);
  yac_interp_stack_config_add_user_callback(
    &transient_buffer->interp_stack,
    (char*)(parameters[0].str_value));}
static struct interp_method_parameter
  interp_method_parameters_user_callback[] =
  {{.name = "func_compute_weights",
    .type = STR_PARAM,
    .data.str_param.max_str_len = MAX_ROUTINE_NAME_LENGTH,
    .default_value.str_value = NULL}}; // default value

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

static void check_is_numeric(const char * s, const char * routine_name) {
  char *p;
  YAC_ASSERT_F(
    (s != NULL) && (*s != '\0') && !isspace(*s) &&
    !isnan(strtod(s, &p)) && (*p == '\0'),
    "ERROR(%s): Value '%s' is not a numeric value.", routine_name, s);
}

static char const * yaml_parse_string_value(
  yaml_node_t * value_node, char const * name, char const * yaml_filename) {

  YAC_ASSERT_F(
    (value_node != NULL) && (value_node->type == YAML_SCALAR_NODE),
    "ERROR(yaml_parse_string_value): "
    "unsupported node type for \"%s\" "
    "in YAML configuration file \"%s\" "
    "(the node is expected to be scalar)", name, yaml_filename);

  return (char const *)(value_node->data.scalar.value);
}

static calendarType yaml_parse_calendar_value(
  yaml_node_t * value_node, char const * key_name, char const * yaml_filename) {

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
  yaml_node_t * value_node, char const * key_name,
  char const * yaml_filename) {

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
  yaml_node_t * value_node, char const * key_name,
  char const * yaml_filename) {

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
  yaml_node_t * value_node, char const * key_name,
  char const * yaml_filename) {

  char const * integer_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  char * endptr;
  long int long_value = strtol(integer_str, &endptr, 10);

  YAC_ASSERT_F(
    (endptr != integer_str) && (*endptr == '\0') &&
    (long_value >= INT_MIN) && (long_value <= INT_MAX),
    "ERROR(yaml_parse_integer_value): "
    "\"%s\" is not a valid integer value in "
    "YAML configuration file \"%s\"", integer_str, yaml_filename)

  return (int)long_value;
}

static double yaml_parse_double_value(
  yaml_node_t * value_node, char const * key_name,
  char const * yaml_filename) {

  char const * double_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  char * endptr;
  double dble_value = strtod(double_str, &endptr);

  YAC_ASSERT_F(
    (endptr != double_str) && (*endptr == '\0'),
    "ERROR(yaml_parse_double_value): "
    "\"%s\" is not a valid double value in "
    "YAML configuration file \"%s\"", double_str, yaml_filename)

  return dble_value;
}

static int yaml_parse_enum_value(
  struct name_type_pair const * valid_values, size_t num_valid_values,
  yaml_node_t * value_node, char const * key_name,
  char const * yaml_filename) {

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
  char const ** interpolation_type_str, yaml_node_t ** parameter_node,
   yaml_document_t * document, yaml_node_t * interp_method_node,
  char const * yaml_filename) {

  YAC_ASSERT_F(
    (interp_method_node->type == YAML_SCALAR_NODE) ||
    (interp_method_node->type == YAML_MAPPING_NODE),
    "ERROR(yaml_parse_base_interp_method_node): "
    "unsupported interpolation method node type in "
    "YAML configuration file \"%s\" "
    "(interpolation methods are expected to be defined as either scalar "
    "or maps)", yaml_filename)

  switch(interp_method_node->type) {
    default:
    case (YAML_SCALAR_NODE):
      *interpolation_type_str =
        yaml_parse_string_value(
          interp_method_node, "interpolation method name", yaml_filename);
      *parameter_node = NULL;
      break;

    case (YAML_MAPPING_NODE):

      YAC_ASSERT_F(
        (interp_method_node->data.mapping.pairs.start + 1) ==
        interp_method_node->data.mapping.pairs.top,
        "ERROR(yaml_parse_base_interp_method_node): "
        "base interpolation method node is only allowed to have one pair "
        "in YAML configuration file \"%s\"", yaml_filename);

      yaml_node_pair_t * base_interp_method_pair =
        interp_method_node->data.mapping.pairs.start;

      yaml_node_t * base_interp_method_key_node =
        yaml_document_get_node(document, base_interp_method_pair->key);

      *interpolation_type_str =
        yaml_parse_string_value(
          base_interp_method_key_node, "interpolation method name",
          yaml_filename);

      yaml_node_t * base_interp_method_value_node =
        yaml_document_get_node(document, base_interp_method_pair->value);

      YAC_ASSERT_F(
        base_interp_method_value_node->type == YAML_MAPPING_NODE,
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
  yaml_document_t * document,
  yaml_node_t * value_node, char const * interpolation_name,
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
  yaml_document_t * document, yaml_node_pair_t * parameter_pair,
  char const * interpolation_name, char const * yaml_filename) {

  char const * parameter_name =
    yaml_parse_string_value(
      yaml_document_get_node(document, parameter_pair->key),
      "interpolation method parameter name", yaml_filename);

  int found_flag = 0;
  for (int i = 0; (i < num_parameters) && !found_flag; ++i) {
    if (!strcmp(parameter_name, parameters[i].name)) {
      parameter_values[i] =
        yaml_parse_interp_method_parameter_value(
          &parameters[i], document,
          yaml_document_get_node(document, parameter_pair->value),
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
  yaml_document_t * document, yaml_node_t * parameter_node,
  char const * interpolation_name, char const * yaml_filename) {

  // set default parameter values
  for (size_t i = 0; i < num_parameters; ++i)
    parameter_values[i] = parameters[i].default_value;

  // if there are no parameters
  if (!parameter_node) return;

  YAC_ASSERT_F(
    (parameter_node->type == YAML_MAPPING_NODE),
    "ERROR(yaml_parse_interp_method_parameters): "
    "unsupported interpolation method parameter node type "
    "for interpolation method \"%s\" "
    "in YAML configuration file \"%s\" "
    "(interpolation method parameters are expected to be defined as maps)",
    interpolation_name, yaml_filename);

  // parse parameter
  for (yaml_node_pair_t * pair = parameter_node->data.mapping.pairs.start;
      pair < parameter_node->data.mapping.pairs.top; ++pair)
    yaml_parse_interp_method_parameter(
      parameter_values, parameters, num_parameters,
      document, pair, interpolation_name, yaml_filename);
}

static void yaml_parse_interp_method(
  struct transient_couple_buffer * transient_buffer,
  yaml_document_t * document, yaml_node_t * interp_method_node,
  char const * yaml_filename) {

  char const * interpolation_type_str;
  yaml_node_t * parameter_node;

  yaml_parse_base_interp_method_node(
    &interpolation_type_str, &parameter_node,
    document, interp_method_node, yaml_filename);

  int found_flag = 0;
  for (int i = 0; (i < num_interpolation_methods) && (!found_flag); ++i) {
    if (!strcmp(interpolation_type_str, interpolation_methods[i].name)) {
      // parse interpolation method parameters
      union interp_method_parameter_value
        parameter_values[interpolation_methods[i].num_parameters];
      yaml_parse_interp_method_parameters(
        parameter_values,
        interpolation_methods[i].parameters,
        interpolation_methods[i].num_parameters,
        document, parameter_node,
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
  yaml_document_t * document, yaml_node_t * interp_stack_node,
  char const * yaml_filename) {

  YAC_ASSERT_F(
    interp_stack_node->type == YAML_SEQUENCE_NODE,
    "ERROR(yaml_parse_interp_stack_value): "
    "unsupported interpolation stack node type in "
    "YAML configuration file \"%s\" "
    "(interpolation stacks are expected to be defined as a sequence)",
    yaml_filename);

  // parse couplings
  for (yaml_node_item_t	* interp_stack_item =
         interp_stack_node->data.sequence.items.start;
       interp_stack_item < interp_stack_node->data.sequence.items.top;
       ++interp_stack_item)
    yaml_parse_interp_method(
      transient_buffer, document,
      yaml_document_get_node(document, *interp_stack_item), yaml_filename);
}

static void yaml_parse_couple_map_pair(
  struct transient_couple_buffer * transient_buffer,
  yaml_document_t * document, yaml_node_pair_t * couple_pair,
  const char * yaml_filename) {

  enum yaml_couple_key_types couple_key_type =
    (enum yaml_couple_key_types)
      yaml_parse_enum_value(
        yaml_couple_keys, num_yaml_couple_keys,
        yaml_document_get_node(document, couple_pair->key),
        "couple configuration parameter name", yaml_filename);
  char const * couple_key_name =
    name_type_pair_get_name(
      yaml_couple_keys, num_yaml_couple_keys, couple_key_type);

  yaml_node_t * value_node =
    yaml_document_get_node(document, couple_pair->value);

  switch (couple_key_type) {
    default:
    case (SOURCE_COMPONENT):
      transient_buffer->src_comp_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (SOURCE_GRID):
      transient_buffer->src_grid_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (SOURCE_FIELD):
      transient_buffer->src_field_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_COMPONENT):
      transient_buffer->tgt_comp_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_GRID):
      transient_buffer->tgt_grid_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_FIELD):
      transient_buffer->tgt_field_name =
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
      transient_buffer->src_lag =
        yaml_parse_integer_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_LAG):
      transient_buffer->tgt_lag =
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
        transient_buffer, document, value_node, yaml_filename);
      break;
  }
}

static void yaml_parse_couple(
  struct yac_couple_config * couple_config, yaml_document_t * document,
  yaml_node_t * couple_node, char const * yaml_filename) {

  YAC_ASSERT_F(
    (couple_node != NULL) && (couple_node->type == YAML_MAPPING_NODE),
    "ERROR(yaml_parse_couple): "
    "unsupported YAML configuration file \"%s\" "
    "(couples are expected to be defined as a mapping)", yaml_filename)

  // initialise transient configuration buffer with default values
  struct transient_couple_buffer transient_buffer = {
    .src_comp_name = NULL,
    .src_grid_name = NULL,
    .src_field_name = NULL,
    .tgt_comp_name = NULL,
    .tgt_grid_name = NULL,
    .tgt_field_name = NULL,
    .coupling_period = NULL,
    .time_reduction = INSTANT,
    .interp_stack = yac_interp_stack_config_new(),
    .src_lag = 0,
    .tgt_lag = 0,
    .weight_file_name = NULL,
    .mapping_on_source = 1};

  // parse couple
  for (yaml_node_pair_t * pair = couple_node->data.mapping.pairs.start;
       pair < couple_node->data.mapping.pairs.top; ++pair)
    yaml_parse_couple_map_pair(
      &transient_buffer, document, pair, yaml_filename);

  YAC_ASSERT(
    transient_buffer.src_comp_name,
    "ERROR(yaml_parse_couple): missing source component name")
  YAC_ASSERT_F(
    transient_buffer.src_grid_name, "ERROR(yaml_parse_couple): "
    "missing source grid name (component \"%s\")",
    transient_buffer.src_comp_name)
  YAC_ASSERT_F(
    transient_buffer.src_field_name, "ERROR(yaml_parse_couple): "
    "missing source field name (component \"%s\" grid \"%s\")",
    transient_buffer.src_comp_name, transient_buffer.src_grid_name)
  YAC_ASSERT(
    transient_buffer.tgt_comp_name,
    "ERROR(yaml_parse_couple): missing target component name")
  YAC_ASSERT_F(
    transient_buffer.tgt_grid_name, "ERROR(yaml_parse_couple): "
    "missing target grid name (component \"%s\")", transient_buffer.tgt_comp_name)
  YAC_ASSERT_F(
    transient_buffer.tgt_field_name, "ERROR(yaml_parse_couple): "
    "missing target field name (component \"%s\" grid \"%s\")",
    transient_buffer.tgt_comp_name, transient_buffer.tgt_grid_name)
  YAC_ASSERT_F(
    transient_buffer.coupling_period, "ERROR(yaml_parse_couple): "
    "missing coupling period (source field \"%s\" target field \"%s\")",
    transient_buffer.src_field_name, transient_buffer.tgt_field_name)

  yac_couple_config_def_couple(
    couple_config,
    transient_buffer.src_comp_name,
    transient_buffer.src_grid_name,
    transient_buffer.src_field_name,
    transient_buffer.tgt_comp_name,
    transient_buffer.tgt_grid_name,
    transient_buffer.tgt_field_name,
    transient_buffer.coupling_period,
    transient_buffer.time_reduction,
    transient_buffer.interp_stack,
    transient_buffer.src_lag,
    transient_buffer.tgt_lag,
    transient_buffer.weight_file_name,
    transient_buffer.mapping_on_source);

  // cleanup
  yac_interp_stack_config_delete(transient_buffer.interp_stack);
}

static void yaml_parse_coupling(
  struct yac_couple_config * couple_config, yaml_document_t * document,
  yaml_node_t * coupling_node, char const * yaml_filename) {

  // check if the coupling node is empty -> nothing to be read
  if ((coupling_node == NULL) ||
      ((coupling_node->type == YAML_SCALAR_NODE) &&
       (coupling_node->data.scalar.value[0] == '\0')))
    return;

  YAC_ASSERT_F(
    coupling_node->type == YAML_SEQUENCE_NODE,
    "ERROR(yaml_parse_coupling): "
    "unsupported YAML configuration file \"%s\" "
    "(couplings are expected to be defined as a sequence)", yaml_filename);

  // parse couplings
  for (yaml_node_item_t	* couple_item =
         coupling_node->data.sequence.items.start;
       couple_item < coupling_node->data.sequence.items.top; ++couple_item)
    yaml_parse_couple(
      couple_config, document,
      yaml_document_get_node(document, *couple_item), yaml_filename);
}

static void yaml_parse_base_map_pair(
  struct yac_couple_config * couple_config, yaml_document_t * document,
  yaml_node_pair_t * base_pair, const char * yaml_filename) {

  yaml_node_t * key_node = yaml_document_get_node(document, base_pair->key);

  YAC_ASSERT_F(
    key_node->type == YAML_SCALAR_NODE,
    "ERROR(yaml_parse_base_map_pair): "
    "unsupported key node type in YAML configuration file \"%s\"",
    yaml_filename);

  char const * base_key_name = (char const *)(key_node->data.scalar.value);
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

  yaml_node_t * value_node =
    yaml_document_get_node(document, base_pair->value);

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
        couple_config, document, value_node, yaml_filename);
      break;
    default:
      // nothing to be done
      break;
  }
}

static void yaml_parse_document(
  struct yac_couple_config * couple_config, yaml_document_t * document,
  const char * yaml_filename) {

  // get root node of document
  yaml_node_t * root_node = yaml_document_get_root_node(document);

  // if the configuration file is empty
  if (!root_node) return;

  YAC_ASSERT_F(
    root_node->type == YAML_MAPPING_NODE,
    "ERROR(yaml_parse_document): "
    "unsupported YAML configuration file format in file \"%s\"",
    yaml_filename);

  // parse base root mappings
  for (yaml_node_pair_t * pair = root_node->data.mapping.pairs.start;
       pair < root_node->data.mapping.pairs.top; ++pair)
    yaml_parse_base_map_pair(couple_config, document, pair, yaml_filename);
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

  // initialise parser
  yaml_parser_t parser;
  YAC_ASSERT_F(
    yaml_parser_initialize(&parser),
    "ERROR(yac_yaml_read_coupling): "
    "failed to initialize YAML parser for configuration file \"%s\"",
    yaml_filename);

  // set input file
  yaml_parser_set_input_file(&parser, config_file);

  // load document
  yaml_document_t document;
  YAC_ASSERT_F(
    yaml_parser_load(&parser, &document),
    "ERROR(yac_yaml_read_coupling): "
    "failed to load YAML document of configuration file \"%s\"",
    yaml_filename);

  yaml_parse_document(couple_config, &document, yaml_filename);

  // cleanup
  yaml_document_delete(&document);
  yaml_parser_delete(&parser);
  xfclose(config_file);

  return;
}
