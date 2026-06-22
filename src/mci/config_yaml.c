// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

// libfyaml is not very clean...so we have to suppress some warnings

#if defined(__NVCOMPILER)
#  pragma diag_suppress unsigned_compare_with_zero
#elif defined(__GNUC__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wpedantic"
#  pragma GCC diagnostic ignored "-Wall"
#  pragma GCC diagnostic ignored "-Wextra"
#endif
#include <libfyaml.h>
#if defined(__NVCOMPILER)
#  pragma diag_default unsigned_compare_with_zero
#elif defined(__GNUC__)
#  pragma GCC diagnostic pop
#endif

#include <inttypes.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>

#include "yac.h"
#include "utils_mci.h"
#include "config_yaml.h"
#include "mtime_calendar.h"
#include "geometry.h"
#include "io_utils.h"
#include "interpolation/methods/interp_method_config.h"
#include "interpolation/interpolation_internal.h"
#include "interpolation/interp_stack_config.h"
#include "parameter/param.h"
#include "instance.h"
#include "fields.h"
#include "collection_selection_internal.h"

typedef struct fy_document * fy_document_t;
typedef struct fy_node * fy_node_t;
typedef struct fy_node_pair * fy_node_pair_t;

enum {
  EMITTER_DEFAULT = FYECF_DEFAULT,
  EMITTER_JSON = FYECF_MODE_JSON,
  PARSER_DEFAULT = 0,
  PARSER_JSON_AUTO = FYPCF_JSON_AUTO,
  PARSER_JSON_FORCE = FYPCF_JSON_FORCE,
};

int const  YAC_YAML_EMITTER_DEFAULT = EMITTER_DEFAULT;
int const  YAC_YAML_EMITTER_JSON = EMITTER_JSON;
int const  YAC_YAML_PARSER_DEFAULT = PARSER_DEFAULT;
int const  YAC_YAML_PARSER_JSON_AUTO = PARSER_JSON_AUTO;
int const  YAC_YAML_PARSER_JSON_FORCE = PARSER_JSON_FORCE;

char const * yac_time_to_ISO(
  char const * time, enum yac_time_unit_type time_unit);

struct field_couple_buffer {
  struct {
    char const * comp_name;
    char const * grid_name;
    int lag;
  } src;
  struct {
    char const * comp_name;
    struct {
      char const ** name;
      size_t count;
    } grid;
    int lag;
  } tgt;
  char const * coupling_period;
  enum yac_reduction_type time_reduction;
  struct yac_interp_stack_config * interp_stack;
  struct  {
    char const * name;
    enum yac_weight_file_on_existing on_existing;
  } weight_file;
  int mapping_on_source;
  double scale_factor, scale_summand;

  struct field_couple_field_names {
    char const * src, * tgt;
  } * field_names;
  size_t num_field_names;

  char const ** src_mask_names;
  size_t num_src_mask_names;
  char const * tgt_mask_name;

  char const * yaxt_exchanger_name;

  struct yac_collection_selection * collection_selection;

  int use_raw_exchange;
};

enum yaml_base_key_types {
  START_DATE,
  END_DATE,
  CALENDAR,
  TIMESTEP_UNIT,
  COUPLING,
  DEBUG,
};

enum yaml_couple_key_types {
  SOURCE_NAME,
  SOURCE_COMPONENT,
  SOURCE_GRID,
  TARGET_NAMES,
  TARGET_COMPONENT,
  TARGET_GRID,
  FIELD,
  COUPLING_PERIOD,
  TIME_REDUCTION,
  SOURCE_LAG,
  TARGET_LAG,
  WEIGHT_FILE_DATA,
  WEIGHT_FILE_NAME,
  WEIGHT_FILE_ON_EXISTING,
  MAPPING_SIDE,
  SCALE_FACTOR,
  SCALE_SUMMAND,
  INTERPOLATION,
  SOURCE_MASK_NAME,
  SOURCE_MASK_NAMES,
  TARGET_MASK_NAME,
  YAXT_EXCHANGER_NAME,
  COLLECTION_SELECTION,
  USE_RAW_EXCHANGE,
};

enum yaml_debug_key_types {
  GLOBAL_CONFIG,
  GLOBAL_DEFS,
  OUTPUT_GRIDS,
  MISSING_DEF,
  APPLY_COORD_CHECK,
  COORDS_MISMATCH_FATAL
};

enum yaml_debug_sync_loc_key_types {
  SYNC_LOC_DEF_COMP,
  SYNC_LOC_SYNC_DEF,
  SYNC_LOC_ENDDEF,
  SYNC_LOC_COUNT, // has to be the last entry
};

enum yaml_comp_grid_names_key_types {
  COMP_NAME,
  GRID_NAMES,
};

enum yaml_weight_file_data_key_types {
  WEIGHT_FILE_DATA_NAME,
  WEIGHT_FILE_DATA_ON_EXISTING,
};

struct debug_config_file_buffer {
  struct debug_config_file {
    char const * name;
    enum yac_text_filetype type;
    int include_definitions;
  } config_file[SYNC_LOC_COUNT];
  char const * sync_loc_ref[SYNC_LOC_COUNT];
};

enum yaml_debug_output_grid_key_types{
  OUTPUT_GRID_GRID_NAME,
  OUTPUT_GRID_FILE_NAME
};

DEF_NAME_TYPE_PAIRS(
  yaml_base_keys,
  DEF_NAME_TYPE_PAIR(start_date,     START_DATE),
  DEF_NAME_TYPE_PAIR(start_datetime, START_DATE),
  DEF_NAME_TYPE_PAIR(end_date,       END_DATE),
  DEF_NAME_TYPE_PAIR(end_datetime,   END_DATE),
  DEF_NAME_TYPE_PAIR(calendar,       CALENDAR),
  DEF_NAME_TYPE_PAIR(timestep_unit,  TIMESTEP_UNIT),
  DEF_NAME_TYPE_PAIR(coupling,       COUPLING),
  DEF_NAME_TYPE_PAIR(debug,          DEBUG))

DEF_NAME_TYPE_PAIRS(
  yaml_couple_keys,
  DEF_NAME_TYPE_PAIR(source,                  SOURCE_NAME),
  DEF_NAME_TYPE_PAIR(src_component,           SOURCE_COMPONENT),
  DEF_NAME_TYPE_PAIR(src_grid,                SOURCE_GRID),
  DEF_NAME_TYPE_PAIR(target,                  TARGET_NAMES),
  DEF_NAME_TYPE_PAIR(tgt_component,           TARGET_COMPONENT),
  DEF_NAME_TYPE_PAIR(tgt_grid,                TARGET_GRID),
  DEF_NAME_TYPE_PAIR(field,                   FIELD),
  DEF_NAME_TYPE_PAIR(coupling_period,         COUPLING_PERIOD),
  DEF_NAME_TYPE_PAIR(time_reduction,          TIME_REDUCTION),
  DEF_NAME_TYPE_PAIR(src_lag,                 SOURCE_LAG),
  DEF_NAME_TYPE_PAIR(tgt_lag,                 TARGET_LAG),
  DEF_NAME_TYPE_PAIR(weight_file,             WEIGHT_FILE_DATA),
  DEF_NAME_TYPE_PAIR(weight_file_name,        WEIGHT_FILE_NAME),
  DEF_NAME_TYPE_PAIR(weight_file_on_existing, WEIGHT_FILE_ON_EXISTING),
  DEF_NAME_TYPE_PAIR(mapping_side,            MAPPING_SIDE),
  DEF_NAME_TYPE_PAIR(scale_factor,            SCALE_FACTOR),
  DEF_NAME_TYPE_PAIR(scale_summand,           SCALE_SUMMAND),
  DEF_NAME_TYPE_PAIR(interpolation,           INTERPOLATION),
  DEF_NAME_TYPE_PAIR(src_mask_name,           SOURCE_MASK_NAME),
  DEF_NAME_TYPE_PAIR(src_mask_names,          SOURCE_MASK_NAMES),
  DEF_NAME_TYPE_PAIR(tgt_mask_name,           TARGET_MASK_NAME),
  DEF_NAME_TYPE_PAIR(yaxt_exchanger,          YAXT_EXCHANGER_NAME),
  DEF_NAME_TYPE_PAIR(yaxt_exchanger_name,     YAXT_EXCHANGER_NAME),
  DEF_NAME_TYPE_PAIR(collection_selection,    COLLECTION_SELECTION),
  DEF_NAME_TYPE_PAIR(use_raw_exchange,        USE_RAW_EXCHANGE))

DEF_NAME_TYPE_PAIRS(
  yaml_debug_sync_loc_keys,
  DEF_NAME_TYPE_PAIR(def_comp, SYNC_LOC_DEF_COMP),
  DEF_NAME_TYPE_PAIR(DEF_COMP, SYNC_LOC_DEF_COMP),
  DEF_NAME_TYPE_PAIR(def_comps, SYNC_LOC_DEF_COMP),
  DEF_NAME_TYPE_PAIR(DEF_COMPS, SYNC_LOC_DEF_COMP),
  DEF_NAME_TYPE_PAIR(sync_def, SYNC_LOC_SYNC_DEF),
  DEF_NAME_TYPE_PAIR(SYNC_DEF, SYNC_LOC_SYNC_DEF),
  DEF_NAME_TYPE_PAIR(enddef, SYNC_LOC_ENDDEF),
  DEF_NAME_TYPE_PAIR(ENDDEF, SYNC_LOC_ENDDEF))

DEF_NAME_TYPE_PAIRS(
  yaml_debug_output_grid_keys,
  DEF_NAME_TYPE_PAIR(grid_name, OUTPUT_GRID_GRID_NAME),
  DEF_NAME_TYPE_PAIR(file_name, OUTPUT_GRID_FILE_NAME))

DEF_NAME_TYPE_PAIRS(
  bool_names,
  DEF_NAME_TYPE_PAIR(true,  true),
  DEF_NAME_TYPE_PAIR(TRUE,  true),
  DEF_NAME_TYPE_PAIR(yes,   true),
  DEF_NAME_TYPE_PAIR(YES,   true),
  DEF_NAME_TYPE_PAIR(false, false),
  DEF_NAME_TYPE_PAIR(FALSE, false),
  DEF_NAME_TYPE_PAIR(no,    false),
  DEF_NAME_TYPE_PAIR(NO,    false))

DEF_NAME_TYPE_PAIRS(
  timestep_units,
  DEF_NAME_TYPE_PAIR(millisecond, C_MILLISECOND),
  DEF_NAME_TYPE_PAIR(second,      C_SECOND),
  DEF_NAME_TYPE_PAIR(minute,      C_MINUTE),
  DEF_NAME_TYPE_PAIR(hour,        C_HOUR),
  DEF_NAME_TYPE_PAIR(day,         C_DAY),
  DEF_NAME_TYPE_PAIR(month,       C_MONTH),
  DEF_NAME_TYPE_PAIR(year,        C_YEAR),
  DEF_NAME_TYPE_PAIR(ISO_format,  C_ISO_FORMAT))

DEF_NAME_TYPE_PAIRS(
  time_operations,
  DEF_NAME_TYPE_PAIR(accumulate, TIME_ACCUMULATE),
  DEF_NAME_TYPE_PAIR(average,    TIME_AVERAGE),
  DEF_NAME_TYPE_PAIR(minimum,    TIME_MINIMUM),
  DEF_NAME_TYPE_PAIR(maximum,    TIME_MAXIMUM),
  DEF_NAME_TYPE_PAIR(none,       TIME_NONE))

DEF_NAME_TYPE_PAIRS(
  calendar_types,
  DEF_NAME_TYPE_PAIR(proleptic-gregorian, PROLEPTIC_GREGORIAN),
  DEF_NAME_TYPE_PAIR(360d, YEAR_OF_360_DAYS),
  DEF_NAME_TYPE_PAIR(365d, YEAR_OF_365_DAYS))

DEF_NAME_TYPE_PAIRS(
  mapping_sides,
  DEF_NAME_TYPE_PAIR(source, 1),
  DEF_NAME_TYPE_PAIR(target, 0))

DEF_NAME_TYPE_PAIRS(
  yaml_debug_keys,
  DEF_NAME_TYPE_PAIR(global_config, GLOBAL_CONFIG),
  DEF_NAME_TYPE_PAIR(output_grids, OUTPUT_GRIDS),
  DEF_NAME_TYPE_PAIR(missing_definition_is_fatal, MISSING_DEF),
  DEF_NAME_TYPE_PAIR(apply_coordinate_check, APPLY_COORD_CHECK),
  DEF_NAME_TYPE_PAIR(coordinates_mismatch_is_fatal, COORDS_MISMATCH_FATAL))

DEF_NAME_TYPE_PAIRS(
  config_filetypes,
  DEF_NAME_TYPE_PAIR(yaml, YAC_TEXT_FILETYPE_YAML),
  DEF_NAME_TYPE_PAIR(YAML, YAC_TEXT_FILETYPE_YAML),
  DEF_NAME_TYPE_PAIR(json, YAC_TEXT_FILETYPE_JSON),
  DEF_NAME_TYPE_PAIR(JSON, YAC_TEXT_FILETYPE_JSON))

DEF_NAME_TYPE_PAIRS(
  role_types,
  DEF_NAME_TYPE_PAIR(target, TARGET),
  DEF_NAME_TYPE_PAIR(source, SOURCE),
  DEF_NAME_TYPE_PAIR(nothing, NOTHING))

DEF_NAME_TYPE_PAIRS(
  yaml_comp_grid_names_keys,
  DEF_NAME_TYPE_PAIR(component, COMP_NAME),
  DEF_NAME_TYPE_PAIR(grid,      GRID_NAMES))

DEF_NAME_TYPE_PAIRS(
  yaml_weight_file_data_keys,
  DEF_NAME_TYPE_PAIR(name,        WEIGHT_FILE_DATA_NAME),
  DEF_NAME_TYPE_PAIR(on_existing, WEIGHT_FILE_DATA_ON_EXISTING))

DEF_NAME_TYPE_PAIRS(
  weight_file_on_existing_types,
  DEF_NAME_TYPE_PAIR(error,     YAC_WEIGHT_FILE_ERROR),
  DEF_NAME_TYPE_PAIR(keep,      YAC_WEIGHT_FILE_KEEP),
  DEF_NAME_TYPE_PAIR(overwrite, YAC_WEIGHT_FILE_OVERWRITE))

// definition of some assert macros
#define YAML_ASSERT(CHECK, MSG) \
  YAC_ASSERT_F((CHECK), \
    "ERROR(%s): " MSG " in YAML configuration file \"%s\"", \
    routine_name, yaml_filename)
#define YAML_ASSERT_F(CHECK, MSG, ...) \
  YAC_ASSERT_F((CHECK), \
    "ERROR(%s): " MSG " in YAML configuration file \"%s\"", \
    routine_name, __VA_ARGS__, yaml_filename)
#define YAML_UNREACHABLE_DEFAULT(MSG) \
  YAC_UNREACHABLE_DEFAULT_F( \
    "ERROR(%s): " MSG " in YAML configuration file \"%s\"", \
    routine_name, yaml_filename)
#define YAML_UNREACHABLE_DEFAULT_F(MSG, ...) \
  YAC_UNREACHABLE_DEFAULT_F( \
    "ERROR(%s): " MSG " in YAML configuration file \"%s\"", \
    routine_name, __VA_ARGS__, yaml_filename)

static char const * yaml_parse_string_value(
  fy_node_t value_node, char const * name, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_string_value";

  YAML_ASSERT_F(
    value_node && fy_node_is_scalar(value_node),
    "unsupported node type for \"%s\" (the node is expected to be scalar)",
    name);

  return fy_node_get_scalar0(value_node);
}

static calendarType yaml_parse_calendar_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_calendar_value";

  char const * calendar_name =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  int calendar_type =
    yac_name_type_pair_get_type(
      calendar_types, calendar_types_size, calendar_name);

  YAML_ASSERT_F(
    calendar_type != INT_MAX,
    "\"%s\" is not a valid calendar name", calendar_name);

  return (calendarType)calendar_type;
}

static char const * yaml_parse_timestep_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename,
  enum yac_time_unit_type time_unit) {
  char const * routine_name = "yaml_parse_timestep_value";

  YAML_ASSERT(
    time_unit != TIME_UNIT_UNDEFINED, "time unit is not yet defined");
  YAML_ASSERT_F(
    value_node && fy_node_is_scalar(value_node),
    "unsupported node type for \"%s\" (the node is expected to be scalar)",
    key_name);
  char const * timestep =
    yaml_parse_string_value(value_node, key_name, yaml_filename);
  char const * timestep_iso =
    yac_time_to_ISO(timestep, time_unit);

  YAML_ASSERT_F(
    timestep_iso, "valid to convert timestep \"%s\" to ISO 8601 format",
    timestep);

  return xstrdup(timestep_iso);
}

static enum yac_time_unit_type yaml_parse_timestep_unit_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_timestep_unit_value";

  char const * timestep_unit_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  int timestep_unit =
    yac_name_type_pair_get_type(
      timestep_units, timestep_units_size, timestep_unit_str);

  YAML_ASSERT_F(
    timestep_unit != INT_MAX,
    "\"%s\" is not a valid time step unit", timestep_unit_str);

  return (enum yac_time_unit_type)timestep_unit;
}

static enum yac_reduction_type yaml_parse_time_reduction_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_time_reduction_value";

  char const * time_reduction_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  int time_reduction =
    yac_name_type_pair_get_type(
      time_operations, time_operations_size, time_reduction_str);

  YAML_ASSERT_F(
    time_reduction != INT_MAX,
    "\"%s\" is not a valid time reduction type in", time_reduction_str);

  return (enum yac_reduction_type)time_reduction;
}

static int yaml_parse_integer_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_integer_value";

  char const * integer_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  char * endptr;
  long int long_value = strtol(integer_str, &endptr, 10);

  YAML_ASSERT_F(
    (endptr != integer_str) && (*endptr == '\0') &&
    (long_value >= INT_MIN) && (long_value <= INT_MAX),
    "\"%s\" is not a valid integer value", integer_str);

  return (int)long_value;
}

static size_t yaml_parse_size_t_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_size_t_value";

  char const * size_t_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  errno = 0;
  char *endptr = NULL;
  uintmax_t temp = strtoumax(size_t_str, &endptr, 10);

  YAML_ASSERT_F(
    (errno == 0) && (endptr != size_t_str) && (*endptr == '\0') &&
    (temp <= SIZE_MAX),
    "\"%s\" is not a valid size_t value", size_t_str);

  return (size_t)temp;
}

static double yaml_parse_double_value(
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_double_value";

  char const * double_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  char * endptr;
  double dble_value = strtod(double_str, &endptr);

  YAML_ASSERT_F(
    (endptr != double_str) && (*endptr == '\0'),
    "\"%s\" is not a valid double value for \"%s\"", double_str, key_name);

  return dble_value;
}

static int yaml_parse_enum_value(
  struct yac_name_type_pair const * valid_values, size_t num_valid_values,
  fy_node_t value_node, char const * key_name, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_enum_value";

  char const * value_str =
    yaml_parse_string_value(value_node, key_name, yaml_filename);

  int value =
    yac_name_type_pair_get_type(
      valid_values, num_valid_values, value_str);

  YAML_ASSERT_F(
    value != INT_MAX,
    "\"%s\" is not a valid enum value for \"%s\" ", value_str, key_name);

  return value;
}

/// @brief reads interpolation name and user-provided parameters from YAML node
/// @param[out] interpolation_type_str name of the interpolation
/// @param[out] parameter_node         YAML node containing user-provided
///                                    interpolation method configuration
/// @param[in]  interp_method_node     YAML node containing interpolation
/// @param[in]  yaml_filename          name of the YAML file
///                                    (used for error messages)
/// @remark interp_method_node can be either a scalar not (only interpolation
///         name and no parameters) or a map (interpolation name and parameters)
static void yaml_parse_base_interp_method_node(
  char const ** interpolation_type_str, fy_node_t * parameter_node,
  fy_node_t interp_method_node, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_base_interp_method_node";

  fy_node_t interpolation_name_node;

  // determine type of interpolation node
  switch(fy_node_get_type(interp_method_node)) {
    YAML_UNREACHABLE_DEFAULT(
      "unsupported interpolation method node type "
      "(interpolation methods are expected to be defined as either scalar "
      "or maps)");

    // interpolation node only contains the name and not parameters
    case (FYNT_SCALAR):
      interpolation_name_node = interp_method_node;
      *parameter_node = NULL;
      break;

    // interpolation node contains name and parameters
    case (FYNT_MAPPING):

      YAML_ASSERT(
        fy_node_mapping_item_count(interp_method_node) == 1,
        "base interpolation method node is only allowed to have one pair ");

      fy_node_pair_t base_interp_method_pair =
        fy_node_mapping_get_by_index(interp_method_node, 0);

      interpolation_name_node = fy_node_pair_key(base_interp_method_pair);

      fy_node_t base_interp_method_value_node =
        fy_node_pair_value(base_interp_method_pair);

      YAML_ASSERT_F(
        fy_node_is_mapping(base_interp_method_value_node),
        "unsupported base interpolation method value node type "
        "for interpolation method \"%s\" "
        "(interpolation method parameters are expected to be "
        "defined as maps)",
        yaml_parse_string_value(
          interpolation_name_node, "interpolation method name", yaml_filename));

      *parameter_node = base_interp_method_value_node;
      break;
  }

  *interpolation_type_str =
    yaml_parse_string_value(
      interpolation_name_node, "interpolation method name", yaml_filename);
}

static void yaml_set_interp_method_config_param_from_node(
  struct yac_param * param,
  fy_node_t value_node,
  char const * interpolation_name,
  char const * yaml_filename) {

  char const * routine_name = "yaml_set_interp_method_config_param_from_node";

  char const * param_name = yac_param_get_name(param);
  enum yac_param_type type =
    yac_param_get_type(param);

  // if no node is provided, keep the default value for all param types
  if (fy_node_is_null(value_node)) return;

  switch (type) {
    YAML_UNREACHABLE_DEFAULT_F(
      "unsupported parameter type for parameter \"%s\" of interpolation "
      "method \"%s\"",
      param_name, interpolation_name);
    // case (YAC_PARAM_TYPE_EMPTY):
    //   YAML_ASSERT_F(
    //     fy_node_is_null(value_node),
    //     "invalid null parameter value for parameter \"%s\" of interpolation "
    //     "method \"%s\"",
    //     param_name, interpolation_name);
    //   break;
    case (YAC_PARAM_TYPE_SCALAR): {
      YAML_ASSERT_F(
        fy_node_is_scalar(value_node),
        "invalid scalar parameter value for parameter \"%s\" of interpolation "
        "method \"%s\"",
        param_name, interpolation_name);

      int ierr =
        yac_param_set_scalar(param, fy_node_get_scalar0(value_node));
      YAML_ASSERT_F(
        ierr == 0,
        "failed to set parameter \"%s\" of interpolation method \"%s\": %s",
        param_name, interpolation_name,
        yac_param_get_last_error());
      break;
    }
    case (YAC_PARAM_TYPE_STRUCT): {
      YAML_ASSERT_F(
        fy_node_is_scalar(value_node) || fy_node_is_mapping(value_node),
        "invalid parameter value for parameter \"%s\" of interpolation "
        "method \"%s\" (expected scalar sub-parameter name or map)",
        param_name, interpolation_name);

      if (fy_node_is_scalar(value_node)) {

        // scalar value is the name of a sub-parameter to activate with defaults
        char const * sub_parameter_name =
          yaml_parse_string_value(
            value_node, "interpolation method parameter name", yaml_filename);

        struct yac_param * sub_param = NULL;
        int ierr =
          yac_param_get_sub_by_name(
            param, sub_parameter_name, &sub_param);
        YAML_ASSERT_F(
          ierr == 0,
          "\"%s\" is not a valid sub-parameter of \"%s\" for interpolation "
          "method \"%s\": %s",
          sub_parameter_name, param_name, interpolation_name,
          yac_param_get_last_error());

      } else {

        void * iter = NULL;
        fy_node_pair_t parameter_pair;
        while ((parameter_pair = fy_node_mapping_iterate(value_node, &iter))) {

          char const * sub_parameter_name =
            yaml_parse_string_value(
              fy_node_pair_key(parameter_pair),
              "interpolation method parameter name", yaml_filename);

          struct yac_param * sub_param = NULL;
          int ierr =
            yac_param_get_sub_by_name(
              param, sub_parameter_name, &sub_param);
          YAML_ASSERT_F(
            ierr == 0,
            "\"%s\" is not a valid sub-parameter of \"%s\" for interpolation "
            "method \"%s\": %s",
            sub_parameter_name, param_name, interpolation_name,
            yac_param_get_last_error());

          yaml_set_interp_method_config_param_from_node(
            sub_param, fy_node_pair_value(parameter_pair),
            interpolation_name, yaml_filename);
        }
      }
      break;
    }
    case (YAC_PARAM_TYPE_LIST): {
      YAML_ASSERT_F(
        fy_node_is_scalar(value_node) || fy_node_is_sequence(value_node),
        "invalid parameter value for parameter \"%s\" of "
        "interpolation method \"%s\" (expected scalar or sequence)",
        param_name, interpolation_name);

      size_t count = fy_node_is_scalar(value_node)?1:
        (size_t)fy_node_sequence_item_count(value_node);
      for (size_t i = 0; i < count; ++i) {
        struct yac_param * sub_param = NULL;
        int ierr = yac_param_append(param, &sub_param);
        YAML_ASSERT_F(
          ierr == 0,
          "failed to append to parameter \"%s\" of interpolation method "
          "\"%s\": %s",
          param_name, interpolation_name,
          yac_param_get_last_error());

        yaml_set_interp_method_config_param_from_node(
          sub_param,
          fy_node_is_scalar(value_node)?value_node:
            fy_node_sequence_get_by_index(value_node, (int)i),
          interpolation_name, yaml_filename);
      }
      break;
    }
  }
}

static void yaml_parse_interp_method(
  struct yac_interp_stack_config * interp_stack,
  fy_node_t interp_method_node, char const * yaml_filename) {

  char const * interpolation_type_str;
  fy_node_t parameter_node;

  // get name of interpolations
  yaml_parse_base_interp_method_node(
    &interpolation_type_str, &parameter_node,
    interp_method_node, yaml_filename);

  // generate interpolation method configuration with default values based
  // on the interpolation name
  struct yac_interp_method_config * method_config =
    yac_interp_method_config_default_from_name_new(interpolation_type_str);

  // get the root parameter of the interpolation method configuration and set
  // the user-provided parameter values from the YAML node
  struct yac_param * root_param =
    yac_interp_method_config_get_param(method_config);
  yaml_set_interp_method_config_param_from_node(
    root_param, parameter_node, interpolation_type_str, yaml_filename);

  yac_param_delete(root_param);

  // add the interpolation method configuration to the interpolation stack
  yac_interp_stack_config_add(interp_stack, method_config);
}

static void yaml_parse_interp_stack_value(
  struct yac_interp_stack_config * interp_stack,
  fy_node_t interp_stack_node, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_interp_stack_value";

  YAML_ASSERT(
    fy_node_is_sequence(interp_stack_node),
    "unsupported interpolation stack node type"
    "(interpolation stacks are expected to be defined as a sequence)");

  // parse couplings
  void * iter = NULL;
  fy_node_t interp_stack_item;
  while ((interp_stack_item =
            fy_node_sequence_iterate(interp_stack_node, &iter)))
    yaml_parse_interp_method(
      interp_stack, interp_stack_item, yaml_filename);
}

static struct field_couple_field_names yaml_parse_field_name(
  fy_node_t field_node, const char * yaml_filename) {
  char const * routine_name = "yaml_parse_field_name";

  struct field_couple_field_names field_name;

  switch(fy_node_get_type(field_node)) {

    YAML_UNREACHABLE_DEFAULT(
      "unsupported field name node type "
      "(field name is either scalars or a map)");

    // the node contains one name for both source and target field
    case (FYNT_SCALAR): {

      field_name.src =
        ((field_name.tgt =
            yaml_parse_string_value(field_node, "field name", yaml_filename)));

      break;
    }

    // the node contains different names for the source and target field
    case (FYNT_MAPPING): {

      field_name.src =
        fy_node_mapping_lookup_scalar0_by_simple_key(
          field_node, "src", (size_t)-1);
      field_name.tgt =
        fy_node_mapping_lookup_scalar0_by_simple_key(
          field_node, "tgt", (size_t)-1);

      YAML_ASSERT(
        field_name.src && field_name.tgt &&
        (fy_node_mapping_item_count(field_node) == 2),
        "invalid field name mapping node "
        "(field name mapping node has to contain two maps "
        "with the keys \"src\" and \"tgt\")")

      break;
    }
  }

  return field_name;
}

static void yaml_parse_size_t_sequence(
  size_t ** values, size_t * num_values,
  fy_node_t values_node, char const * sequence_name,
  const char * yaml_filename) {

  char const * routine_name = "yaml_parse_size_t_sequence";

  YAML_ASSERT_F(
    (*values == NULL) && (*num_values == 0),
    "values have already been set for sequence \"%s\"",
    sequence_name);

  // handle sequence node
  if (fy_node_is_sequence(values_node)) {

    *num_values = (size_t)fy_node_sequence_item_count(values_node);
    *values = xmalloc(*num_values * sizeof(**values));

    for (size_t value_idx = 0; value_idx < *num_values; ++value_idx)
      (*values)[value_idx] =
        yaml_parse_size_t_value(
          fy_node_sequence_get_by_index(values_node, value_idx),
          sequence_name, yaml_filename);
  } else {
    // single scalar node
    *num_values = 1;
    *values = xmalloc(sizeof(**values));
    **values=
      yaml_parse_size_t_value(values_node, sequence_name, yaml_filename);
  }
}

static void yaml_parse_collection_selection_sequence(
  struct yac_collection_selection ** collection_selection,
  fy_node_t values_node, char const * sequence_name,
  const char * yaml_filename) {

  char const * routine_name = "yaml_parse_collection_selection_sequence";

  YAML_ASSERT_F(
    *collection_selection == NULL,
    "values have already been set for sequence \"%s\"",
    sequence_name);

  size_t collection_size = 0;
  size_t * indices = NULL;

  yaml_parse_size_t_sequence(
    &indices, &collection_size, values_node, sequence_name, yaml_filename);

  *collection_selection =
    yac_collection_selection_new(collection_size, indices);

  free(indices);
}

static void yaml_parse_string_sequence(
  char const *** values, size_t * num_values,
  fy_node_t values_node, char const * sequence_name,
  const char * yaml_filename) {
  char const * routine_name = "yaml_parse_string_sequence";

  YAML_ASSERT_F(
    (*values == NULL) && (*num_values == 0),
    "values have already been set for sequence \"%s\"",
    sequence_name);

  // if the field node contains multiple fields
  if (fy_node_is_sequence(values_node)) {

    *num_values = (size_t)fy_node_sequence_item_count(values_node);
    *values = xmalloc(*num_values * sizeof(**values));
    for (size_t value_idx = 0; value_idx < *num_values; ++value_idx)
      (*values)[value_idx] =
        yaml_parse_string_value(
          fy_node_sequence_get_by_index(values_node, value_idx),
          sequence_name, yaml_filename);
  } else {
    *num_values = 1;
    *values = xmalloc(sizeof(**values));
    **values =
      yaml_parse_string_value(
        values_node, sequence_name, yaml_filename);
  }
}

static void yaml_parse_field_names(
  struct field_couple_field_names ** field_names,
  size_t * num_field_names, fy_node_t fields_node,
  const char * yaml_filename) {

  // if the field node contains multiple fields
  if (fy_node_is_sequence(fields_node)) {

    size_t start_idx = *num_field_names;
    *num_field_names += (size_t)fy_node_sequence_item_count(fields_node);
    *field_names =
      xrealloc(*field_names, *num_field_names * sizeof(**field_names));
    for (size_t i = start_idx; i < *num_field_names; ++i)
      (*field_names)[i] =
        yaml_parse_field_name(
          fy_node_sequence_get_by_index(fields_node, i), yaml_filename);
  } else {
    ++*num_field_names;
    *field_names =
      xrealloc(*field_names, *num_field_names * sizeof(**field_names));
    (*field_names)[*num_field_names-1] =
      yaml_parse_field_name(fields_node, yaml_filename);
  }
}

static void yaml_parse_comp_grid_names(
  char const ** comp_name, char const *** grid_names, size_t * num_grid_names,
  fy_node_t values_node, char const * type_name, const char * yaml_filename,
  int allow_multiple_grids) {
  char const * routine_name = "yaml_parse_comp_grids_names";

  YAML_ASSERT_F(
    *comp_name == NULL, "%s component name already set", type_name);
  YAML_ASSERT_F(
    (*grid_names == NULL) && (*num_grid_names == 0),
    "%s grid names already set", type_name);

  YAML_ASSERT(
    fy_node_is_mapping(values_node),
    "unsupported component/grid names node type (has to be a map)");

  // parse component/grid names
  void * iter = NULL;
  fy_node_pair_t pair;
  while((pair = fy_node_mapping_iterate(values_node, &iter))) {

    enum yaml_comp_grid_names_key_types comp_grid_names_key_type =
      (enum yaml_comp_grid_names_key_types)
        yaml_parse_enum_value(
            yaml_comp_grid_names_keys, yaml_comp_grid_names_keys_size,
            fy_node_pair_key(pair),
            "component/grid names parameter name", yaml_filename);
    char const * comp_grid_names_key_name =
      yac_name_type_pair_get_name(
        yaml_comp_grid_names_keys, yaml_comp_grid_names_keys_size,
        comp_grid_names_key_type);

    fy_node_t name_node = fy_node_pair_value(pair);

    switch(comp_grid_names_key_type) {
      YAML_UNREACHABLE_DEFAULT("invalid component/grid name key type");
      case(COMP_NAME):
        *comp_name =
          yaml_parse_string_value(
            name_node, comp_grid_names_key_name, yaml_filename);
        break;
      case(GRID_NAMES):
        if (allow_multiple_grids) {
          yaml_parse_string_sequence(
            grid_names, num_grid_names,
            name_node, comp_grid_names_key_name, yaml_filename);
        } else {
          *num_grid_names = 1;
          *grid_names = xmalloc(sizeof(**grid_names));
          **grid_names =
            yaml_parse_string_value(
              name_node, comp_grid_names_key_name, yaml_filename);
        }
        break;
    }
  }
}

static void yaml_parse_weight_file_data(
  char const ** weight_file_name,
  enum yac_weight_file_on_existing * on_existing,
  fy_node_t values_node, char const * type_name, const char * yaml_filename) {
  char const * routine_name = "yaml_parse_weight_file";

  YAML_ASSERT_F(
    *weight_file_name == NULL, "%s weight file name already set", type_name);
  YAML_ASSERT_F(
    *on_existing == YAC_WEIGHT_FILE_UNDEFINED,
    "%s \"on existing\" already set ", type_name);

  YAML_ASSERT(
    fy_node_is_mapping(values_node),
    "unsupported weight file data node type (has to be a map)");

  // parse component/grid names
  void * iter = NULL;
  fy_node_pair_t pair;
  while((pair = fy_node_mapping_iterate(values_node, &iter))) {

    enum yaml_weight_file_data_key_types weight_file_data_key_type =
      (enum yaml_weight_file_data_key_types)
        yaml_parse_enum_value(
            yaml_weight_file_data_keys, yaml_weight_file_data_keys_size,
            fy_node_pair_key(pair),
            "weight file data parameter name", yaml_filename);
    char const * weight_file_data_key_name =
      yac_name_type_pair_get_name(
        yaml_weight_file_data_keys, yaml_weight_file_data_keys_size,
        weight_file_data_key_type);

    fy_node_t weight_file_data_node = fy_node_pair_value(pair);

    switch(weight_file_data_key_type) {
      YAML_UNREACHABLE_DEFAULT("invalid weight file data key type");
      case(WEIGHT_FILE_DATA_NAME):
        *weight_file_name =
          yaml_parse_string_value(
            weight_file_data_node, weight_file_data_key_name, yaml_filename);
        break;
      case(WEIGHT_FILE_DATA_ON_EXISTING):
        *on_existing =
          (enum yac_weight_file_on_existing)
            yaml_parse_enum_value(
                weight_file_on_existing_types,
                weight_file_on_existing_types_size,
                weight_file_data_node, weight_file_data_key_name,
                yaml_filename);
        break;
    }
  }
}

static void yaml_parse_couple_map_pair(
  struct field_couple_buffer * field_buffer,
  fy_node_pair_t couple_pair, const char * yaml_filename,
  enum yac_time_unit_type time_unit) {
  char const * routine_name = "yaml_parse_couple_map_pair";

  enum yaml_couple_key_types couple_key_type =
    (enum yaml_couple_key_types)
      yaml_parse_enum_value(
        yaml_couple_keys, yaml_couple_keys_size,
        fy_node_pair_key(couple_pair),
        "couple configuration parameter name", yaml_filename);
  char const * couple_key_name =
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, couple_key_type);

  fy_node_t value_node = fy_node_pair_value(couple_pair);

  switch (couple_key_type) {
    YAML_UNREACHABLE_DEFAULT("invalid couple key type");
    case (SOURCE_NAME): {
      char const ** src_grid_names = NULL;
      size_t num_src_grid_names = 0;
      int const allow_multiple_grids = 0;
      yaml_parse_comp_grid_names(
        &(field_buffer->src.comp_name),
        &src_grid_names,
        &num_src_grid_names,
        value_node, couple_key_name, yaml_filename, allow_multiple_grids);
      field_buffer->src.grid_name = src_grid_names[0];
      free((void*)src_grid_names);
      break;
    }
    case (SOURCE_COMPONENT):
      field_buffer->src.comp_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (SOURCE_GRID):
      YAML_ASSERT_F(
        field_buffer->src.grid_name == NULL,
        "%s has already been set", couple_key_name);
      field_buffer->src.grid_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_NAMES): {
      int const allow_multiple_grids = 1;
      yaml_parse_comp_grid_names(
        &(field_buffer->tgt.comp_name),
        &(field_buffer->tgt.grid.name),
        &(field_buffer->tgt.grid.count),
        value_node, couple_key_name, yaml_filename, allow_multiple_grids);
      break;
    }
    case (TARGET_COMPONENT):
      field_buffer->tgt.comp_name =
        yaml_parse_string_value(value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_GRID):
      yaml_parse_string_sequence(
        &field_buffer->tgt.grid.name, &field_buffer->tgt.grid.count,
        value_node, couple_key_name, yaml_filename);
      break;
    case (FIELD):
      yaml_parse_field_names(
        &(field_buffer->field_names),
        &(field_buffer->num_field_names),
        value_node, yaml_filename);
      break;
    case (COUPLING_PERIOD):
      field_buffer->coupling_period =
        yaml_parse_timestep_value(
          value_node, couple_key_name, yaml_filename, time_unit);
      break;
    case (TIME_REDUCTION):
      field_buffer->time_reduction =
        yaml_parse_time_reduction_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (SOURCE_LAG):
      field_buffer->src.lag =
        yaml_parse_integer_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_LAG):
      field_buffer->tgt.lag =
        yaml_parse_integer_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (WEIGHT_FILE_NAME):
      field_buffer->weight_file.name =
        yaml_parse_string_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (WEIGHT_FILE_ON_EXISTING):
      field_buffer->weight_file.on_existing =
        (enum yac_weight_file_on_existing)
          yaml_parse_enum_value(
            weight_file_on_existing_types,
            weight_file_on_existing_types_size,
            value_node, couple_key_name, yaml_filename);
      break;
    case (WEIGHT_FILE_DATA):
      yaml_parse_weight_file_data(
        &(field_buffer->weight_file.name),
        &(field_buffer->weight_file.on_existing),
        value_node, couple_key_name, yaml_filename);
      break;
    case (MAPPING_SIDE):
      field_buffer->mapping_on_source =
        yaml_parse_enum_value(
          mapping_sides, mapping_sides_size,
          value_node, couple_key_name, yaml_filename);
      break;
    case (SCALE_FACTOR):
      field_buffer->scale_factor =
        yaml_parse_double_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (SCALE_SUMMAND):
      field_buffer->scale_summand =
        yaml_parse_double_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (INTERPOLATION):
      yaml_parse_interp_stack_value(
        field_buffer->interp_stack, value_node, yaml_filename);
      break;
    case (SOURCE_MASK_NAME):
    case (SOURCE_MASK_NAMES):
      yaml_parse_string_sequence(
        &(field_buffer->src_mask_names),
        &(field_buffer->num_src_mask_names),
        value_node, couple_key_name, yaml_filename);
      break;
    case (TARGET_MASK_NAME):
      field_buffer->tgt_mask_name =
        yaml_parse_string_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (YAXT_EXCHANGER_NAME):
      field_buffer->yaxt_exchanger_name =
        yaml_parse_string_value(
          value_node, couple_key_name, yaml_filename);
      break;
    case (COLLECTION_SELECTION):
      yaml_parse_collection_selection_sequence(
        &field_buffer->collection_selection,
        value_node, couple_key_name, yaml_filename);
      break;
    case (USE_RAW_EXCHANGE):
      field_buffer->use_raw_exchange =
        yaml_parse_enum_value(
          bool_names, bool_names_size,
          value_node, couple_key_name, yaml_filename);
      break;
  }
}

static void yaml_parse_couple(
  struct yac_couple_config * couple_config, fy_node_t couple_node,
  char const * yaml_filename, enum yac_time_unit_type time_unit) {
  char const * routine_name = "yaml_parse_couple";

  YAML_ASSERT(
    fy_node_is_mapping(couple_node),
    "unsupported couple node type "
    "(couples are expected to be defined as a mapping)");

  // initialise field configuration buffer with default values
  struct field_couple_buffer field_buffer = {
    .src.comp_name = NULL,
    .src.grid_name = NULL,
    .tgt.comp_name = NULL,
    .tgt.grid.name = NULL,
    .tgt.grid.count = 0,
    .field_names = NULL,
    .num_field_names = 0,
    .coupling_period = NULL,
    .time_reduction = TIME_NONE,
    .interp_stack = yac_interp_stack_config_new(),
    .src.lag = 0,
    .tgt.lag = 0,
    .weight_file.name = NULL,
    .weight_file.on_existing = YAC_WEIGHT_FILE_UNDEFINED,
    .mapping_on_source = 1,
    .scale_factor = 1.0,
    .scale_summand = 0.0,
    .src_mask_names = NULL,
    .num_src_mask_names = 0,
    .tgt_mask_name = NULL,
    .yaxt_exchanger_name = NULL,
    .collection_selection = NULL,
    .use_raw_exchange = 0};

  // parse couple
  void * iter = NULL;
  fy_node_pair_t pair;
  while ((pair = fy_node_mapping_iterate(couple_node, &iter)))
    yaml_parse_couple_map_pair(
      &field_buffer, pair, yaml_filename, time_unit);

  YAML_ASSERT(
    field_buffer.src.comp_name, "missing source component name");
  YAML_ASSERT_F(
    field_buffer.src.grid_name != NULL,
    "missing source grid name (component \"%s\")",
    field_buffer.src.comp_name);
  YAML_ASSERT_F(
    field_buffer.src.grid_name[0] != '\0',
    "invalid source grid name (component \"%s\")",
    field_buffer.src.comp_name);
  YAML_ASSERT(
    field_buffer.tgt.comp_name,
    "missing target component name");
  YAML_ASSERT_F(
    field_buffer.tgt.grid.count > 0,
    "missing target grid name (component \"%s\")",
    field_buffer.tgt.comp_name);
  for (size_t i = 0; i < field_buffer.tgt.grid.count; ++i)
    YAML_ASSERT_F(
      (field_buffer.tgt.grid.name[i] != NULL) &&
      (field_buffer.tgt.grid.name[i][0] != '\0'),
      "invalid target grid name (component \"%s\" grid idx %zu)",
      field_buffer.tgt.comp_name, i);
  YAML_ASSERT_F(
    field_buffer.num_field_names > 0,
    "missing field names "
    "(source component \"%s\" source grid \"%s\" "
    "target component \"%s\" target grid \"%s\")",
    field_buffer.src.comp_name, field_buffer.src.grid_name,
    field_buffer.tgt.comp_name, field_buffer.tgt.grid.name[0]);
  YAML_ASSERT_F(
    field_buffer.coupling_period,
    "missing coupling period "
    "(source component \"%s\" source grid \"%s\" "
    "target component \"%s\" target grid \"%s\")",
    field_buffer.src.comp_name, field_buffer.src.grid_name,
    field_buffer.tgt.comp_name, field_buffer.tgt.grid.name[0]);

  for (size_t i = 0; i < field_buffer.num_field_names; ++i)
    for (size_t k = 0; k < field_buffer.tgt.grid.count; ++k)
      yac_couple_config_def_couple(
        couple_config,
        field_buffer.src.comp_name,
        field_buffer.src.grid_name,
        field_buffer.field_names[i].src,
        field_buffer.tgt.comp_name,
        field_buffer.tgt.grid.name[k],
        field_buffer.field_names[i].tgt,
        field_buffer.coupling_period,
        field_buffer.time_reduction,
        field_buffer.interp_stack,
        field_buffer.src.lag,
        field_buffer.tgt.lag,
        field_buffer.weight_file.name,
        (field_buffer.weight_file.on_existing == YAC_WEIGHT_FILE_UNDEFINED)?
          YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE:
          field_buffer.weight_file.on_existing,
        field_buffer.mapping_on_source,
        field_buffer.scale_factor,
        field_buffer.scale_summand,
        field_buffer.num_src_mask_names,
        field_buffer.src_mask_names,
        field_buffer.tgt_mask_name,
        field_buffer.yaxt_exchanger_name,
        field_buffer.collection_selection,
        field_buffer.use_raw_exchange);

  // cleanup
  yac_collection_selection_delete(field_buffer.collection_selection);
  free((void*)field_buffer.tgt.grid.name);
  free((void*)field_buffer.field_names);
  free((void*)field_buffer.coupling_period);
  yac_interp_stack_config_delete(field_buffer.interp_stack);
  free((void*)field_buffer.src_mask_names);
}

static void yaml_parse_coupling(
  struct yac_couple_config * couple_config,
  fy_node_t coupling_node, char const * yaml_filename,
  enum yac_time_unit_type time_unit) {
  char const * routine_name = "yaml_parse_coupling";

  // check if the coupling node is empty -> nothing to be read
  if (!coupling_node) return;

  YAML_ASSERT(
    fy_node_is_sequence(coupling_node),
    "unsupported coupling node type "
    "(couplings are expected to be defined as a sequence)");

  // parse couplings
  void * iter = NULL;
  fy_node_t couple_node;
  while ((couple_node = fy_node_sequence_iterate(coupling_node, &iter)))
    yaml_parse_couple(couple_config, couple_node, yaml_filename, time_unit);
}

static struct debug_config_file yaml_parse_config_file_value(
  fy_node_t config_file_node, char const * file_type_name,
  const char * yaml_filename) {
  char const * routine_name = "yaml_parse_config_file_value";

  struct debug_config_file config_file =
    {.name = NULL, .type = YAC_TEXT_FILETYPE_YAML, .include_definitions = 0};

  char * str_buffer = xmalloc(strlen(file_type_name) + 32);

  switch(fy_node_get_type(config_file_node)) {

    YAML_UNREACHABLE_DEFAULT_F(
    "unsupported config file node type "
    "(%s is either scalar or a map)", file_type_name);

    // the node contains only the filename
    case (FYNT_SCALAR): {

      config_file.name =
        yaml_parse_string_value(
          config_file_node,
          strcat(strcpy(str_buffer, file_type_name), " name"),
          yaml_filename);

      break;
    }

    // the node contains the name and the type
    case (FYNT_MAPPING): {

      fy_node_t filename_node =
        fy_node_mapping_lookup_by_string(
          config_file_node, "filename", (size_t)-1);
      fy_node_t filetype_node =
        fy_node_mapping_lookup_by_string(
          config_file_node, "filetype", (size_t)-1);
      fy_node_t include_definitions_node =
        fy_node_mapping_lookup_by_string(
          config_file_node, "include_definitions", (size_t)-1);

      YAML_ASSERT_F(
        filename_node,
        "invalid %s mapping node "
        "(global config file mapping node has to include a map "
        "with the keys \"filename\")", file_type_name)

      config_file.name =
        yaml_parse_string_value(
          filename_node, strcat(strcpy(str_buffer, file_type_name), " name"),
          yaml_filename);
      config_file.type =
        (filetype_node)?
          (enum yac_text_filetype)
            yaml_parse_enum_value(
              config_filetypes, config_filetypes_size,
              filetype_node, strcat(strcpy(str_buffer, file_type_name), " type"),
              yaml_filename):YAC_TEXT_FILETYPE_YAML;
      config_file.include_definitions =
        (include_definitions_node)?
          yaml_parse_enum_value(
            bool_names, bool_names_size,
            include_definitions_node,
            strcat(strcpy(str_buffer, file_type_name), " include definitions"),
            yaml_filename):0;
      break;
    }
  }

  YAML_ASSERT_F(
    config_file.name, "missing filename for %s", file_type_name);

  free(str_buffer);

  return config_file;
}

static void yaml_parse_debug_config_file_map_pair(
  struct debug_config_file_buffer * config_file_buffer,
  fy_node_pair_t config_file_pair, char const * config_file_type_name,
  const char * yaml_filename) {

  enum yaml_debug_sync_loc_key_types
    debug_sync_loc_key_type =
      (enum yaml_debug_sync_loc_key_types)
        yaml_parse_enum_value(
          yaml_debug_sync_loc_keys,
          yaml_debug_sync_loc_keys_size,
          fy_node_pair_key(config_file_pair),
          "config synchronisation location parameter name",
          yaml_filename);
  char const * debug_sync_loc_key_name =
    yac_name_type_pair_get_name(
      yaml_debug_sync_loc_keys, yaml_debug_sync_loc_keys_size,
      debug_sync_loc_key_type);

  fy_node_t value_node = fy_node_pair_value(config_file_pair);

  char config_file_type_name_sync[
    strlen(config_file_type_name) + strlen(debug_sync_loc_key_name) + 8];
  sprintf(
    config_file_type_name_sync, "%s (%s)",
    config_file_type_name, debug_sync_loc_key_name);

  config_file_buffer->config_file[debug_sync_loc_key_type] =
    yaml_parse_config_file_value(
      value_node, config_file_type_name_sync, yaml_filename);
}

static struct debug_config_file_buffer yaml_parse_debug_config_file_buffer(
  fy_node_t config_file_node, char const * config_file_type_name,
  char const * yaml_filename) {
  char const * routine_name = "yaml_parse_debug_config_file_buffer";

  YAML_ASSERT_F(
    fy_node_is_mapping(config_file_node),
    "unsupported %s node type "
    "(%s is expected to be defined as a mapping)",
    config_file_type_name, config_file_type_name);

  struct debug_config_file_buffer config_file_buffer;
  config_file_buffer.sync_loc_ref[SYNC_LOC_DEF_COMP] =
    YAC_INSTANCE_CONFIG_OUTPUT_REF_COMP;
  config_file_buffer.sync_loc_ref[SYNC_LOC_SYNC_DEF] =
    YAC_INSTANCE_CONFIG_OUTPUT_REF_SYNC;
  config_file_buffer.sync_loc_ref[SYNC_LOC_ENDDEF] =
    YAC_INSTANCE_CONFIG_OUTPUT_REF_ENDDEF;
  for (int i = 0; i < SYNC_LOC_COUNT; ++i) {
    config_file_buffer.config_file[i].name = NULL;
    config_file_buffer.config_file[i].type = YAC_TEXT_FILETYPE_YAML;
    config_file_buffer.config_file[i].include_definitions = 0;
    YAML_ASSERT_F(
      config_file_buffer.sync_loc_ref[i] != NULL,
      "invalid unsupported synchronisation location (%d) for %s",
      i, config_file_type_name);
  }

  // parse couplings
  void * iter = NULL;
  fy_node_pair_t pair;
  while ((pair = fy_node_mapping_iterate(config_file_node, &iter)))
    yaml_parse_debug_config_file_map_pair(
      &config_file_buffer, pair, config_file_type_name, yaml_filename);

  return config_file_buffer;
}

static void yaml_parse_debug_global_config(
  struct yac_couple_config * couple_config, fy_node_t global_config_node,
  char const * yaml_filename) {
  char const * routine_name = "yaml_parse_debug_global_config";

  char const * config_file_type_name = "debug global config file";

  YAML_ASSERT_F(
    fy_node_is_mapping(global_config_node),
    "unsupported %s node type "
    "(%s is expected to be defined as a mapping)",
    config_file_type_name, config_file_type_name);

  struct debug_config_file_buffer global_config_buffer =
    yaml_parse_debug_config_file_buffer(
      global_config_node, config_file_type_name, yaml_filename);

  for (int i = 0; i < SYNC_LOC_COUNT; ++i)
    if (global_config_buffer.config_file[i].name != NULL)
      yac_couple_config_set_config_output_filename(
        couple_config, global_config_buffer.config_file[i].name,
        global_config_buffer.config_file[i].type,
        global_config_buffer.sync_loc_ref[i],
        global_config_buffer.config_file[i].include_definitions);
}

static void yaml_parse_output_grid_pair(
  char const ** grid_name, char const ** file_name,
  fy_node_pair_t output_grid_pair, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_output_grid_pair";

  enum yaml_debug_output_grid_key_types output_grid_key_type =
    (enum yaml_debug_output_grid_key_types)
      yaml_parse_enum_value(
        yaml_debug_output_grid_keys, yaml_debug_output_grid_keys_size,
        fy_node_pair_key(output_grid_pair),
        "output grid parameter name", yaml_filename);
  char const * debug_output_key_name =
    yac_name_type_pair_get_name(
      yaml_debug_output_grid_keys, yaml_debug_output_grid_keys_size,
      output_grid_key_type);

  fy_node_t value_node = fy_node_pair_value(output_grid_pair);

  switch(output_grid_key_type) {
    YAML_UNREACHABLE_DEFAULT("invalid output grid key type");
    case(OUTPUT_GRID_GRID_NAME): {
      *grid_name =
        yaml_parse_string_value(value_node, debug_output_key_name, yaml_filename);
      break;
    }
    case(OUTPUT_GRID_FILE_NAME): {
      *file_name =
        yaml_parse_string_value(value_node, debug_output_key_name, yaml_filename);
      break;
    }
  };
}

static void yaml_parse_output_grid(
  struct yac_couple_config * couple_config, fy_node_t output_grid_node,
  char const * yaml_filename) {
  char const * routine_name = "yaml_parse_output_grid";

  YAML_ASSERT(
    fy_node_is_mapping(output_grid_node),
    "unsupported output grid node type "
    "(output grids are expected to be defined as a mapping)");

  char const * grid_name = NULL;
  char const * file_name = NULL;

  // parse output grid
  void * iter = NULL;
  fy_node_pair_t pair;
  while ((pair = fy_node_mapping_iterate(output_grid_node, &iter)))
    yaml_parse_output_grid_pair(&grid_name, &file_name, pair, yaml_filename);

  YAML_ASSERT(grid_name, "missing grid name");
  YAML_ASSERT_F(file_name, "missing file name for grid \"%s\"", grid_name);

  yac_couple_config_add_grid(couple_config, grid_name);
  yac_couple_config_set_grid_output_filename(
    couple_config, grid_name, file_name);
}

static void yaml_parse_debug_output_grids(
  struct yac_couple_config * couple_config, fy_node_t output_grids_node,
  char const * yaml_filename) {
  char const * routine_name = "yaml_parse_debug_output_grids";

  YAML_ASSERT(
    fy_node_is_sequence(output_grids_node),
    "unsupported debug output grids node type "
    "(debug output grids is expected to be defined as a sequence)");

  // parse output grids
  void * iter = NULL;
  fy_node_t output_grid_node;
  while ((output_grid_node =
            fy_node_sequence_iterate(output_grids_node, &iter)))
    yaml_parse_output_grid(
      couple_config, output_grid_node, yaml_filename);
}

static void yaml_parse_debug_map_pair(
  struct yac_couple_config * couple_config, fy_node_pair_t debug_pair,
  const char * yaml_filename) {
  char const * routine_name = "yaml_parse_debug_map_pair";

  enum yaml_debug_key_types debug_key_type =
    (enum yaml_debug_key_types)
      yaml_parse_enum_value(
        yaml_debug_keys, yaml_debug_keys_size,
        fy_node_pair_key(debug_pair),
        "debug configuration parameter name", yaml_filename);

  fy_node_t value_node = fy_node_pair_value(debug_pair);

  switch (debug_key_type) {
    YAML_UNREACHABLE_DEFAULT("invalid debug_key_type");
    case(GLOBAL_CONFIG):
      yaml_parse_debug_global_config(
        couple_config, value_node, yaml_filename);
      break;
    case(OUTPUT_GRIDS):
      yaml_parse_debug_output_grids(
        couple_config, value_node, yaml_filename);
      break;
    case(MISSING_DEF):
      yac_couple_config_set_missing_definition_is_fatal(
        couple_config,
        yaml_parse_enum_value(
          bool_names, bool_names_size, value_node,
          "\"missing definition is fatal\" bool value", yaml_filename));
    break;
    case(APPLY_COORD_CHECK):
      yac_couple_config_set_apply_coordinate_check(
        couple_config,
        yaml_parse_enum_value(
          bool_names, bool_names_size, value_node,
          "\"apply coordinate check\" bool value", yaml_filename));
    break;
    case(COORDS_MISMATCH_FATAL):
      yac_couple_config_set_coordinates_mismatch_is_fatal(
        couple_config,
        yaml_parse_enum_value(
          bool_names, bool_names_size, value_node,
          "\"coordinates mismatch is fatal\" bool value",
          yaml_filename));
    break;
  };
}

static void yaml_parse_debug(
  struct yac_couple_config * couple_config,
  fy_node_t debug_node, char const * yaml_filename) {
  char const * routine_name = "yaml_parse_debug";

  // check if the debug node is empty -> nothing to be read
  if (!debug_node) return;

  YAML_ASSERT(
    fy_node_is_mapping(debug_node),
    "unsupported debug node type "
    "(debug is expected to be defined as a mapping)");

  // parse couplings
  void * iter = NULL;
  fy_node_pair_t pair;
  while ((pair = fy_node_mapping_iterate(debug_node, &iter)))
    yaml_parse_debug_map_pair(couple_config, pair, yaml_filename);
}

static void yaml_parse_base_map_pair(
  struct yac_couple_config * couple_config, fy_node_pair_t base_pair,
  const char * yaml_filename, enum yac_time_unit_type * time_unit,
  char const ** start_datetime, char const ** end_datetime) {
  char const * routine_name = "yaml_parse_base_map_pair";

  fy_node_t key_node = fy_node_pair_key(base_pair);

  YAML_ASSERT(
    fy_node_is_scalar(key_node),
    "unsupported key node type "
    "(key nodes are expected to be scalar nodes)");

  char const * base_key_name = fy_node_get_scalar0(key_node);
  int base_key_type =
    yac_name_type_pair_get_type(
      yaml_base_keys, yaml_base_keys_size, base_key_name);

  fy_node_t value_node = fy_node_pair_value(base_pair);

  switch (base_key_type) {
    case (START_DATE):
      *start_datetime =
        yaml_parse_string_value(
          value_node, base_key_name, yaml_filename);
      break;
    case (END_DATE):
      *end_datetime =
        yaml_parse_string_value(
          value_node, base_key_name, yaml_filename);
      break;
    case (CALENDAR):
      yac_instance_def_calendar(
        (int)yaml_parse_calendar_value(
          value_node, base_key_name, yaml_filename),
        "YAML coupling configuration file");
      break;
    case (TIMESTEP_UNIT): {
      enum yac_time_unit_type time_unit_ =
        yaml_parse_timestep_unit_value(
          value_node, base_key_name, yaml_filename);
      YAML_ASSERT(
        (*time_unit == TIME_UNIT_UNDEFINED) || (*time_unit == time_unit_),
        "inconsistent redefinition of time unit")
      *time_unit = time_unit_;
      break;
    }
    case (COUPLING):
      YAML_ASSERT(
        (*time_unit != TIME_UNIT_UNDEFINED),
        "time unit has to be defined before the couplings")
      yaml_parse_coupling(
        couple_config, value_node, yaml_filename, *time_unit);
      break;
    case (DEBUG):
      yaml_parse_debug(
        couple_config, value_node, yaml_filename);
    default:
      // nothing to be done
      break;
  }
}

static void yaml_parse_document(
  struct yac_couple_config * couple_config, fy_document_t document,
  const char * yaml_filename) {
  char const * routine_name = "yaml_parse_document";

  // get root node of document
  fy_node_t root_node = fy_document_root(document);

  // if the configuration file is empty
  if (!root_node) return;

  YAML_ASSERT(
    fy_node_is_mapping(root_node),
    "unsupported root node type (root node is expected to be a mapping node)");

  char const * start_datetime = NULL;
  char const * end_datetime = NULL;

  // parse base root mappings
  enum yac_time_unit_type time_unit = TIME_UNIT_UNDEFINED;
  void * iter = NULL;
  fy_node_pair_t pair;
  while ((pair = fy_node_mapping_iterate(root_node, &iter)))
    yaml_parse_base_map_pair(
      couple_config, pair, yaml_filename, &time_unit,
      &start_datetime, &end_datetime);

  if ((start_datetime != NULL) || (end_datetime != NULL)) {

    YAC_ASSERT(
      yac_cget_calendar() != YAC_CALENDAR_NOT_SET,
      "ERROR(yaml_parse_document): "
      "cannot set start/end datetime because calendar has not yet been set");

    yac_couple_config_set_datetime(
      couple_config, start_datetime, end_datetime);
  }
}

void yac_yaml_read_coupling(
  struct yac_couple_config * couple_config, const char * yaml_filename,
  int parse_flags) {
  char const * routine_name = "yac_yaml_read_coupling";

  // check whether the yaml configuration file exists
  YAC_ASSERT_F(
    yac_file_exists(yaml_filename),
    "ERROR(%s): YAML configuration file could not be found \"%s\"",
    routine_name, yaml_filename);

  // open yaml configuration file
  FILE * config_file = xfopen(yaml_filename, "r");
  YAC_ASSERT_F(
    config_file,
    "ERROR(%s): could not open YAML configuration file \"%s\"",
    routine_name, yaml_filename);

  // parse yaml configuration file into document
  struct fy_parse_cfg parse_config =
    {.search_path = ".",
     .userdata = NULL,
     .diag = NULL};
  parse_config.flags =
    (enum fy_parse_cfg_flags)parse_flags;

  fy_document_t document =
    fy_document_build_from_fp(&parse_config, config_file);
  YAC_ASSERT_F(
    document,
    "ERROR(%s): could not parse YAML configuration file \"%s\"",
    routine_name, yaml_filename);

  // resolve anchors and merge keys
  YAML_ASSERT(
    !fy_document_resolve(document),
    "could not resolve anchors and merge keys");

  // parse document into couple configuration
  yaml_parse_document(couple_config, document, yaml_filename);

  // cleanup
  fy_document_destroy(document);
  xfclose(config_file);

  return;
}

struct yac_interp_stack_config *
  yac_yaml_parse_interp_stack_config_string(
    char const * str_interp_stack_config, int parse_flags) {
  char const * routine_name =
    "yac_yaml_parse_interp_stack_config_string";
  char const * yaml_filename =
    "user-provided interp stack config string";

  YAML_ASSERT(
    str_interp_stack_config != NULL, "interpolation stack string is NULL");

  // parse string into document
  struct fy_parse_cfg parse_config =
    {.search_path = ".",
     .userdata = NULL,
     .diag = NULL};
  parse_config.flags =
    (enum fy_parse_cfg_flags)parse_flags;

  fy_document_t document =
    fy_document_build_from_string(
      &parse_config, str_interp_stack_config, (size_t)-1);
  YAML_ASSERT(document, "failed parsing");

  // resolve anchors and merge keys
  YAML_ASSERT(
    !fy_document_resolve(document),
    "could not resolve anchors and merge keys");

  fy_node_t interp_stack_config_node = fy_document_root(document);
  YAML_ASSERT(interp_stack_config_node, "invalid root node");

  struct yac_interp_stack_config * interp_stack_config =
    yac_interp_stack_config_new();

  yaml_parse_interp_stack_value(
    interp_stack_config, interp_stack_config_node,
    yaml_filename);

  // cleanup
  fy_document_destroy(document);

  return interp_stack_config;
}

static fy_node_t yac_yaml_create_scalar(
  fy_document_t document, char const * value) {

  // return NULL if value is empty
  if (!value) return (fy_node_t)NULL;

  fy_node_t scalar_node =
    fy_node_create_scalar_copy(document, value, strlen(value));
  YAC_ASSERT(
    scalar_node,
    "ERROR(yac_yaml_create_scalar): failed to create scalar node");

  return scalar_node;
}

static fy_node_t yac_yaml_create_scalar_int(
  fy_document_t document, int value) {

  char str_value[16];
  int value_size = snprintf(str_value, sizeof(str_value), "%d", value);
  YAC_ASSERT_F(
    (value_size >= 0) && ((size_t)value_size < sizeof(str_value)),
    "ERROR(yac_yaml_create_scalar_int): "
    "could not write \"%d\" to string buffer of size %zu",
    value, sizeof(str_value));

  return yac_yaml_create_scalar(document, str_value);
}

static fy_node_t yac_yaml_create_scalar_size_t(
  fy_document_t document, size_t value) {

  char str_value[32];
  int value_size = snprintf(str_value, sizeof(str_value), "%zu", value);
  YAC_ASSERT_F(
    (value_size >= 0) && ((size_t)value_size < sizeof(str_value)),
    "ERROR(yac_yaml_create_scalar_size_t): "
    "could not write \"%zu\" to string buffer of size %zu",
    value, sizeof(str_value));

  return yac_yaml_create_scalar(document, str_value);
}

static fy_node_t yac_yaml_create_scalar_dble(
  fy_document_t document, double value) {

  char str_value[32];
  int value_size = snprintf(str_value, sizeof(str_value), "%g", value);
  YAC_ASSERT_F(
    (value_size >= 0) && ((size_t)value_size < sizeof(str_value)),
    "ERROR(yac_yaml_create_scalar_dble): "
    "could not write \"%g\" to string buffer of size %zu",
    value, sizeof(str_value));

  return yac_yaml_create_scalar(document, str_value);
}

static fy_node_t yac_yaml_create_sequence_scalar(
  fy_document_t document, char const * const * values, size_t num_values) {

  // return NULL if sequence is empty
  if (num_values == 0) return (fy_node_t)NULL;

  YAC_ASSERT(
    values, "ERROR(yac_yaml_create_sequence_scalar): no values provided");

  // create sequence node
  fy_node_t sequence_node = fy_node_create_sequence(document);
  YAC_ASSERT(
    sequence_node, "ERROR(yac_yaml_create_sequence_scalar): "
    "failed to create sequence node");

  for (size_t value_idx = 0; value_idx < num_values; ++value_idx) {
    char const * value = values[value_idx];
    YAC_ASSERT_F(
      value, "ERROR(yac_yaml_create_sequence_scalar): "
      "invalid value at idx %zu", value_idx);
    int appending_failed =
      fy_node_sequence_append(
        sequence_node, yac_yaml_create_scalar(document, value));
    YAC_ASSERT(
      !appending_failed, "ERROR(yac_yaml_create_sequence_scalar): "
      "failed to append interpolation node");
  }

  return sequence_node;
}

static fy_node_t yac_yaml_create_sequence_scalar_size_t(
  fy_document_t document, size_t const * values, size_t num_values) {

  // return NULL if sequence is empty
  if (num_values == 0) return (fy_node_t)NULL;

  YAC_ASSERT(
    values, "ERROR(yac_yaml_create_sequence_scalar_size_t): "
    "no values provided");

  // create sequence node
  fy_node_t sequence_node = fy_node_create_sequence(document);
  YAC_ASSERT(
    sequence_node, "ERROR(yac_yaml_create_sequence_scalar_size_t): "
    "failed to create sequence node");

  char str_value[32]; // enough for any size_t
  for (size_t value_idx = 0; value_idx < num_values; ++value_idx) {
    int value_size =
      snprintf(str_value, sizeof(str_value), "%zu", values[value_idx]);
    YAC_ASSERT_F(
      (value_size >= 0) && ((size_t)value_size < sizeof(str_value)),
      "ERROR(yac_yaml_create_sequence_scalar_size_t): "
      "could not write \"%zu\" to string buffer of size %zu",
      values[value_idx], sizeof(str_value));
    fy_node_t scalar_node = yac_yaml_create_scalar(document, str_value);
    YAC_ASSERT_F(
      scalar_node,
      "ERROR(yac_yaml_create_sequence_scalar_size_t): "
      "failed to create scalar at idx %zu", value_idx);
    int appending_failed = fy_node_sequence_append(sequence_node, scalar_node);
    YAC_ASSERT(
      !appending_failed,
      "ERROR(yac_yaml_create_sequence_scalar_size_t): "
      "failed to append sequence element");
  }

  return sequence_node;
}


static void yac_yaml_map_append(
  fy_node_t map, char const * key, fy_node_t value) {

  // if the value node is empty, return
  if (!value) return;

  YAC_ASSERT(
    key, "ERROR(yac_yaml_map_append): NULL key is not supported");

  fy_document_t document = fy_node_document(map);
  YAC_ASSERT(
    document,
    "ERROR(yac_yaml_map_append): failed to get document from node");

  // set key and value for root node
  int appending_failed =
    fy_node_mapping_append(
      map, yac_yaml_create_scalar(document, key), value);
  YAC_ASSERT(
    !appending_failed,
    "ERROR(yac_yaml_map_append): failed to append mapping node pair");
}

static void yac_yaml_map_append_scalar(
  fy_node_t map, char const * key, char const * value) {

  fy_document_t document = fy_node_document(map);
  YAC_ASSERT(
    document, "ERROR(yac_yaml_map_append_scalar): "
    "failed to get document from node");

  yac_yaml_map_append(map, key, yac_yaml_create_scalar(document, value));
}

static void yac_yaml_map_append_scalar_int(
  fy_node_t map, char const * key, int value) {

  fy_document_t document = fy_node_document(map);
  YAC_ASSERT(
    document, "ERROR(yac_yaml_map_append_scalar_int): "
    "failed to get document from node");

  yac_yaml_map_append(
    map, key, yac_yaml_create_scalar_int(document, value));
}

static void yac_yaml_map_append_scalar_size_t(
  fy_node_t map, char const * key, size_t value) {

  fy_document_t document = fy_node_document(map);
  YAC_ASSERT(
    document, "ERROR(yac_yaml_map_append_scalar_size_t): "
    "failed to get document from node");

  yac_yaml_map_append(
    map, key, yac_yaml_create_scalar_size_t(document, value));
}

static void yac_yaml_map_append_scalar_dble(
  fy_node_t map, char const * key, double value) {

  fy_document_t document = fy_node_document(map);
  YAC_ASSERT(
    document, "ERROR(yac_yaml_map_append_scalar_dble): "
    "failed to get document from node");

  yac_yaml_map_append(
    map, key, yac_yaml_create_scalar_dble(document, value));
}

static fy_node_t yac_yaml_create_field_name_node(
  fy_document_t document, struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  const char * src_field_name;
  const char * tgt_field_name;
  yac_couple_config_get_field_names(
    couple_config, couple_idx, field_couple_idx,
    &src_field_name, &tgt_field_name);

  // if both names are identical
  if (!strcmp(src_field_name, tgt_field_name))
    return yac_yaml_create_scalar(document, src_field_name);

  // create field name node
  fy_node_t field_name_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    field_name_node, "ERROR(yac_yaml_create_field_name_node): "
    "failed to create mapping node");

  // add source field name
  yac_yaml_map_append_scalar(field_name_node, "src", src_field_name);

  // add target field name
  yac_yaml_map_append_scalar(field_name_node, "tgt", tgt_field_name);

  return field_name_node;
}

static fy_node_t yac_yaml_create_non_default_param_node(
  fy_document_t document, struct yac_param * param);

static fy_node_t yac_yaml_create_non_default_scalar_param_node(
  fy_document_t document, struct yac_param const * param) {

  // if the value is default, skip it in YAML output
  if (yac_param_is_default(param)) return NULL;

  size_t buflen = 32;
  char * value_str = xmalloc(buflen);

  while (1) {
    int ierr = yac_param_get_scalar(param, value_str, buflen);
    if (ierr == 0) break;
    YAC_ASSERT_F(
      buflen < (1u << 20),
      "ERROR(yac_yaml_create_non_default_scalar_param_node): %s",
      yac_param_get_last_error());
    buflen *= 2;
    value_str = xrealloc(value_str, buflen);
  }

  fy_node_t scalar_node = yac_yaml_create_scalar(document, value_str);
  free(value_str);

  return scalar_node;
}

static fy_node_t yac_yaml_create_non_default_struct_param_node(
  fy_document_t document, struct yac_param * param) {

  if (yac_param_is_default(param)) return NULL;

  size_t sub_count;
  int ierr = yac_param_get_sub_count(param, &sub_count);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(yac_yaml_create_non_default_struct_param_node): %s",
    yac_param_get_last_error());

  fy_node_t map_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    map_node,
    "ERROR(yac_yaml_create_non_default_struct_param_node): "
    "failed to create mapping node");

  int contains_non_default_values = 0;
  for (size_t i = 0; i < sub_count; ++i) {
    struct yac_param * sub_param = NULL;
    ierr = yac_param_get_sub_by_index(param, i, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(yac_yaml_create_non_default_struct_param_node): %s",
      yac_param_get_last_error());

    fy_node_t sub_node =
      yac_yaml_create_non_default_param_node(document, sub_param);
    if (!sub_node) continue;

    char const * sub_name = yac_param_get_name(sub_param);
    YAC_ASSERT(
      sub_name,
      "ERROR(yac_yaml_create_non_default_struct_param_node): "
      "encountered unnamed sub-parameter");

    yac_yaml_map_append(map_node, sub_name, sub_node);
    contains_non_default_values = 1;
  }

  if (contains_non_default_values) return map_node;

  fy_node_t node = NULL;

  // One-of selection changed while active branch remained at defaults.
  if (sub_count == 1) {
    struct yac_param * active_sub_param = NULL;
    ierr = yac_param_get_sub_by_index(param, 0,
      &active_sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(yac_yaml_create_non_default_struct_param_node): %s",
      yac_param_get_last_error());

    char const * sub_name = yac_param_get_name(active_sub_param);
    YAC_ASSERT(
      sub_name,
      "ERROR(yac_yaml_create_non_default_struct_param_node): "
      "active sub-parameter has no name");

    node = yac_yaml_create_scalar(document, sub_name);
  }

  fy_node_free(map_node);

  return node;
}

static fy_node_t yac_yaml_create_non_default_list_param_node(
  fy_document_t document, struct yac_param * param) {

  if (yac_param_is_default(param)) return NULL;

  size_t sub_count;
  int ierr = yac_param_get_sub_count(param, &sub_count);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(yac_yaml_create_non_default_list_param_node): %s",
    yac_param_get_last_error());

  fy_node_t sequence_node = fy_node_create_sequence(document);
  YAC_ASSERT(
    sequence_node,
    "ERROR(yac_yaml_create_non_default_list_param_node): "
    "failed to create sequence node");

  for (size_t i = 0; i < sub_count; ++i) {
    struct yac_param * sub_param = NULL;
    ierr = yac_param_get_sub_by_index(param, i, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(yac_yaml_create_non_default_list_param_node): %s",
      yac_param_get_last_error());

    fy_node_t sub_node =
      yac_yaml_create_non_default_param_node(document, sub_param);
    int appending_failed = fy_node_sequence_append(sequence_node, sub_node);
    YAC_ASSERT(
      !appending_failed,
      "ERROR(yac_yaml_create_non_default_list_param_node): "
      "failed to append sequence element");
  }

  return sequence_node;
}

static fy_node_t yac_yaml_create_non_default_param_node(
  fy_document_t document, struct yac_param * param) {

  enum yac_param_type type = yac_param_get_type(param);

  fy_node_t node = NULL;

  switch (type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_yaml_create_non_default_param_node): "
      "unsupported parameter type");
    case (YAC_PARAM_TYPE_SCALAR):
      node = yac_yaml_create_non_default_scalar_param_node(document, param);
      break;
    case (YAC_PARAM_TYPE_STRUCT):
      node = yac_yaml_create_non_default_struct_param_node(document, param);
      break;
    case (YAC_PARAM_TYPE_LIST):
      node = yac_yaml_create_non_default_list_param_node(document, param);
      break;
  }

  return node;
}

static fy_node_t yac_yaml_create_interpolation_node(
  fy_document_t document,
  struct yac_interp_method_config const * method_config) {

  struct yac_param * root_param =
    yac_interp_method_config_get_param(method_config);
  char const * interpolation_name =
    yac_param_get_name(root_param);
  YAC_ASSERT(
    interpolation_name,
    "ERROR(yac_yaml_create_interpolation_node): "
    "failed to get interpolation method name");

  fy_node_t parameter_node =
    yac_yaml_create_non_default_param_node(document, root_param);

  fy_node_t interpolation_node;

  // if the interpolation contains non-default parameter values
  if (parameter_node) {

    // create interpolation node
    interpolation_node = fy_node_create_mapping(document);
    YAC_ASSERT(
      interpolation_node, "ERROR(yac_yaml_create_interpolation_node): "
      "failed to create mapping node");

    yac_yaml_map_append(
      interpolation_node, interpolation_name, parameter_node);
  } else {

    interpolation_node =
      yac_yaml_create_scalar(document, interpolation_name);
  }

  yac_param_delete(root_param);

  return interpolation_node;
}

static fy_node_t yac_yaml_create_interpolation_stack_node(
  fy_document_t document, struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  struct yac_interp_stack_config * interp_stack =
    yac_couple_config_get_interp_stack(
      couple_config, couple_idx, field_couple_idx);

  YAC_ASSERT(
    interp_stack, "ERROR(yac_yaml_create_interpolation_stack_node): "
    "invalid interpolation stack");

  // create interpolation stack node
  fy_node_t interp_stack_node = fy_node_create_sequence(document);
  YAC_ASSERT(
    interp_stack_node, "ERROR(yac_yaml_create_interpolation_stack_node): "
    "failed to create sequence node");

  size_t interp_stack_size =
    yac_interp_stack_config_get_size(interp_stack);
  YAC_ASSERT(
    interp_stack_size, "ERROR(yac_yaml_create_interpolation_stack_node): "
    "invalid interpolation stack size");

  for (size_t interp_stack_idx = 0; interp_stack_idx < interp_stack_size;
       ++interp_stack_idx) {
    int appending_failed =
      fy_node_sequence_append(
        interp_stack_node,
        yac_yaml_create_interpolation_node(
          document,
          yac_interp_stack_config_get(interp_stack, interp_stack_idx)));
    YAC_ASSERT(
      !appending_failed,
      "ERROR(yac_yaml_create_interpolation_stack_node): "
      "failed to append interpolation node");
  }

  return interp_stack_node;
}

static void yac_yaml_append_couple_field_nodes(
  fy_node_t coupling_node, struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  fy_document_t document = fy_node_document(coupling_node);
  YAC_ASSERT(
    document, "ERROR(yac_yaml_append_couple_field_nodes): "
    "failed to get document from node");

  // create couple node
  fy_node_t field_couple_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    coupling_node, "ERROR(yac_yaml_append_couple_field_nodes): "
    "failed to create mapping node");

  // get component names
  char const * src_component_name;
  char const * tgt_component_name;
  yac_couple_config_get_field_couple_component_names(
    couple_config, couple_idx, field_couple_idx,
    &src_component_name, &tgt_component_name);

  // add source component name
  yac_yaml_map_append_scalar(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, SOURCE_COMPONENT),
    src_component_name);

  // add target component name
  yac_yaml_map_append_scalar(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, TARGET_COMPONENT),
    tgt_component_name);

  // get grid names
  char const * src_grid_name;
  char const * tgt_grid_name;
  yac_couple_config_get_field_grid_names(
    couple_config, couple_idx, field_couple_idx,
    &src_grid_name, &tgt_grid_name);

  // add source grid name
  yac_yaml_map_append_scalar(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, SOURCE_GRID),
    src_grid_name);

  // add target grid name
  yac_yaml_map_append_scalar(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, TARGET_GRID),
    tgt_grid_name);

  // add field names
  yac_yaml_map_append(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, FIELD),
    yac_yaml_create_field_name_node(
      document, couple_config, couple_idx, field_couple_idx));

  // add coupling period
  yac_yaml_map_append_scalar(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, COUPLING_PERIOD),
    yac_couple_config_get_coupling_period(
      couple_config, couple_idx, field_couple_idx));

  // add time reduction
  yac_yaml_map_append_scalar(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, TIME_REDUCTION),
    yac_name_type_pair_get_name(
      time_operations, time_operations_size,
       yac_couple_config_get_coupling_period_operation(
         couple_config, couple_idx, field_couple_idx)));

  // add source lag
  yac_yaml_map_append_scalar_int(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, SOURCE_LAG),
    yac_couple_config_get_source_lag(
      couple_config, couple_idx, field_couple_idx));

  // add target lag
  yac_yaml_map_append_scalar_int(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, TARGET_LAG),
    yac_couple_config_get_target_lag(
      couple_config, couple_idx, field_couple_idx));

  // add weight file name
  if (yac_couple_config_get_enforce_write_weight_file(
        couple_config, couple_idx, field_couple_idx)) {
    yac_yaml_map_append_scalar(
      field_couple_node,
      yac_name_type_pair_get_name(
        yaml_couple_keys, yaml_couple_keys_size, WEIGHT_FILE_NAME),
      yac_couple_config_get_weight_file_name(
        couple_config, couple_idx, field_couple_idx));
    yac_yaml_map_append_scalar(
      field_couple_node,
      yac_name_type_pair_get_name(
        yaml_couple_keys, yaml_couple_keys_size, WEIGHT_FILE_ON_EXISTING),
      yac_name_type_pair_get_name(
        weight_file_on_existing_types, weight_file_on_existing_types_size,
        yac_couple_config_get_weight_file_on_existing(
          couple_config, couple_idx, field_couple_idx)));
  }

  // add mapping side
  yac_yaml_map_append_scalar(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, MAPPING_SIDE),
    yac_name_type_pair_get_name(
      mapping_sides, mapping_sides_size,
       yac_couple_config_get_mapping_on_source(
         couple_config, couple_idx, field_couple_idx)));

  // add scale factor
  yac_yaml_map_append_scalar_dble(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, SCALE_FACTOR),
    yac_couple_config_get_scale_factor(
      couple_config, couple_idx, field_couple_idx));

  // add scale summand
  yac_yaml_map_append_scalar_dble(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, SCALE_SUMMAND),
    yac_couple_config_get_scale_summand(
      couple_config, couple_idx, field_couple_idx));

  // add interpolation
  yac_yaml_map_append(
    field_couple_node,
    yac_name_type_pair_get_name(
      yaml_couple_keys, yaml_couple_keys_size, INTERPOLATION),
    yac_yaml_create_interpolation_stack_node(
      document, couple_config, couple_idx, field_couple_idx));

  // add source mask names
  char const * const * src_mask_names;
  size_t num_src_mask_names;
  yac_couple_config_get_src_mask_names(
    couple_config, couple_idx, field_couple_idx,
    &src_mask_names, &num_src_mask_names);
  if (num_src_mask_names == 1)
    yac_yaml_map_append_scalar(
      field_couple_node,
      yac_name_type_pair_get_name(
        yaml_couple_keys, yaml_couple_keys_size, SOURCE_MASK_NAME),
        src_mask_names[0]);
    else if (num_src_mask_names > 1)
      yac_yaml_map_append(
        field_couple_node,
        yac_name_type_pair_get_name(
          yaml_couple_keys, yaml_couple_keys_size, SOURCE_MASK_NAMES),
          yac_yaml_create_sequence_scalar(
            document, src_mask_names, num_src_mask_names));

  // add target mask name
  char const * tgt_mask_name =
    yac_couple_config_get_tgt_mask_name(
      couple_config, couple_idx, field_couple_idx);
  if (tgt_mask_name)
    yac_yaml_map_append_scalar(
      field_couple_node,
      yac_name_type_pair_get_name(
        yaml_couple_keys, yaml_couple_keys_size, TARGET_MASK_NAME),
      tgt_mask_name);

  // add yaxt exchanger name
  char const * yaxt_exchanger_name =
    yac_couple_config_get_yaxt_exchanger_name(
      couple_config, couple_idx, field_couple_idx);
  if (yaxt_exchanger_name)
    yac_yaml_map_append_scalar(
      field_couple_node,
      yac_name_type_pair_get_name(
        yaml_couple_keys, yaml_couple_keys_size, YAXT_EXCHANGER_NAME),
      yaxt_exchanger_name);

  // add collection selection
  struct yac_collection_selection const * collection_selection =
    yac_couple_config_get_collection_selection(
      couple_config, couple_idx, field_couple_idx);
  if (collection_selection) {
    size_t collection_size =
      yac_collection_selection_get_collection_size(collection_selection);
    size_t const * indices =
      yac_collection_selection_get_indices(collection_selection);
    size_t * continous_indices = NULL;
    if (indices == NULL) {
      continous_indices =
        xmalloc(collection_size * sizeof(*continous_indices));
      for (size_t i = 0; i < collection_size; ++i) continous_indices[i] = i;
      indices = continous_indices;
    }
    if (collection_size == 1) {
      yac_yaml_map_append_scalar_size_t(
        field_couple_node,
        yac_name_type_pair_get_name(
          yaml_couple_keys, yaml_couple_keys_size, COLLECTION_SELECTION),
          indices[0]);
    } else if (collection_size > 1) {
      yac_yaml_map_append(
        field_couple_node,
        yac_name_type_pair_get_name(
          yaml_couple_keys, yaml_couple_keys_size, COLLECTION_SELECTION),
          yac_yaml_create_sequence_scalar_size_t(
            document, indices, collection_size));
    }
    free(continous_indices);
  }

  // add use raw exchange
  yac_yaml_map_append_scalar(
    field_couple_node,
      yac_name_type_pair_get_name(
        yaml_couple_keys, yaml_couple_keys_size, USE_RAW_EXCHANGE),
    yac_name_type_pair_get_name(
      bool_names, bool_names_size,
       yac_couple_config_get_use_raw_exchange(
         couple_config, couple_idx, field_couple_idx)));

  int appending_failed =
    fy_node_sequence_append(coupling_node, field_couple_node);
  YAC_ASSERT(
    !appending_failed,
    "ERROR(yac_yaml_append_couple_field_nodes): "
    "failed to append field couple node");
}

static void yac_yaml_append_couple_nodes(
  fy_node_t coupling_node, struct yac_couple_config * couple_config,
  size_t couple_idx) {

  size_t num_couple_fields =
    yac_couple_config_get_num_couple_fields(couple_config, couple_idx);

  for (size_t field_couple_idx = 0;
       field_couple_idx < num_couple_fields; ++field_couple_idx)
    yac_yaml_append_couple_field_nodes(
      coupling_node, couple_config, couple_idx, field_couple_idx);
}

static fy_node_t yac_yaml_create_output_grid_node(
  fy_document_t document, char const * grid_name, char const * file_name) {

  fy_node_t output_grid_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    output_grid_node, "ERROR(yac_yaml_create_output_grid_node): "
    "failed to create mapping node");

  yac_yaml_map_append_scalar(
    output_grid_node,
    yac_name_type_pair_get_name(
      yaml_debug_output_grid_keys, yaml_debug_output_grid_keys_size,
      OUTPUT_GRID_GRID_NAME),
    grid_name);
  yac_yaml_map_append_scalar(
    output_grid_node,
    yac_name_type_pair_get_name(
      yaml_debug_output_grid_keys, yaml_debug_output_grid_keys_size,
      OUTPUT_GRID_FILE_NAME),
    file_name);

  return output_grid_node;
}

static fy_node_t yac_yaml_create_output_grids_node(
  fy_document_t document, struct yac_couple_config * couple_config) {

  // count the number of output grids
  size_t num_output_grids = 0;
  size_t num_grids =
    yac_couple_config_get_num_grids(couple_config);
  for (size_t grid_idx = 0; grid_idx < num_grids; ++grid_idx)
    if (yac_couple_config_get_grid_output_filename(
          couple_config,
          yac_couple_config_get_grid_name(couple_config, grid_idx)) != NULL)
      ++num_output_grids;

  fy_node_t output_grids_node = NULL;

  if (num_output_grids > 0) {

    // create output grids node
    output_grids_node = fy_node_create_sequence(document);
    YAC_ASSERT(
      output_grids_node, "ERROR(yac_yaml_create_output_grids_node): "
      "failed to create sequence node");

    // for all output grids
    for (size_t grid_idx = 0; grid_idx < num_grids; ++grid_idx) {

      char const * grid_name =
        yac_couple_config_get_grid_name(couple_config, grid_idx);
      char const * file_name =
        yac_couple_config_get_grid_output_filename(couple_config, grid_name);

      if (file_name != NULL) {
        int appending_failed =
          fy_node_sequence_append(
            output_grids_node,
            yac_yaml_create_output_grid_node(document, grid_name, file_name));
        YAC_ASSERT(
          !appending_failed, "ERROR(yac_yaml_create_output_grids_node): "
          "failed to append output grid node");
      }
    }
  }

  return output_grids_node;
}

static fy_node_t yac_yaml_create_debug_node(
  fy_document_t document, struct yac_couple_config * couple_config) {

  // create debug node
  fy_node_t debug_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    debug_node, "ERROR(yac_yaml_create_debug_node): "
    "failed to create mapping node");

  // add output grids node
  yac_yaml_map_append(
    debug_node,
    yac_name_type_pair_get_name(
      yaml_debug_keys, yaml_debug_keys_size, OUTPUT_GRIDS),
    yac_yaml_create_output_grids_node(document, couple_config));

  // add "missing_definition_is_fatal" node
  yac_yaml_map_append_scalar(
    debug_node,
    yac_name_type_pair_get_name(
      yaml_debug_keys, yaml_debug_keys_size, MISSING_DEF),
    yac_name_type_pair_get_name(
      bool_names, bool_names_size,
      yac_couple_config_get_missing_definition_is_fatal(couple_config)));

  // add "apply_coordinate_checks" node
  yac_yaml_map_append_scalar(
    debug_node,
    yac_name_type_pair_get_name(
      yaml_debug_keys, yaml_debug_keys_size, APPLY_COORD_CHECK),
    yac_name_type_pair_get_name(
      bool_names, bool_names_size,
      yac_couple_config_get_apply_coordinate_check(couple_config)));

  // add "coordinates_mismatch_is_fatal" node
  yac_yaml_map_append_scalar(
    debug_node,
    yac_name_type_pair_get_name(
      yaml_debug_keys, yaml_debug_keys_size, COORDS_MISMATCH_FATAL),
    yac_name_type_pair_get_name(
      bool_names, bool_names_size,
      yac_couple_config_get_coordinates_mismatch_is_fatal(couple_config)));

  return debug_node;
}

static fy_node_t yac_yaml_create_coupling_node(
  fy_document_t document, struct yac_couple_config * couple_config) {

  size_t num_couples =
    yac_couple_config_get_num_couples(couple_config);

  if (!num_couples) return NULL;

  // create coupling node
  fy_node_t coupling_node = fy_node_create_sequence(document);
  YAC_ASSERT(
    coupling_node, "ERROR(yac_yaml_create_coupling_node): "
    "failed to create sequence node");

  // for all couples
  for (size_t couple_idx = 0; couple_idx < num_couples; ++couple_idx)
    yac_yaml_append_couple_nodes(
      coupling_node, couple_config, couple_idx);

  return coupling_node;
}

static fy_node_t yac_yaml_create_field_node(
  fy_document_t document, struct yac_couple_config * couple_config,
  size_t component_idx, size_t field_idx) {

  fy_node_t field_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    field_node, "ERROR(yac_yaml_create_field_node): "
    "failed to create mapping node");

  // get field parameters
  char const * component_name =
    yac_couple_config_get_component_name(
      couple_config, component_idx);
  char const * field_name =
    yac_couple_config_get_field_name(
      couple_config, component_idx, field_idx);
  char const * grid_name =
    yac_couple_config_get_field_grid_name(
      couple_config, component_idx, field_idx);
  char const * metadata =
    yac_couple_config_get_field_metadata(
      couple_config, component_name, grid_name, field_name);
  size_t collection_size =
    yac_couple_config_get_field_collection_size(
      couple_config, component_name, grid_name, field_name);
  char const * timestep =
    yac_couple_config_get_field_timestep(
      couple_config, component_name, grid_name, field_name);
  int role =
    yac_couple_config_get_field_role(
      couple_config, component_name, grid_name, field_name);
  double frac_mask_fallback_value =
    yac_couple_config_get_frac_mask_fallback_value(
      couple_config, component_name, grid_name, field_name);

  // add field name
  yac_yaml_map_append_scalar(field_node, "name", field_name);

  // add grid name
  yac_yaml_map_append_scalar(field_node, "grid_name", grid_name);

  // add metadata
  if (metadata)
    yac_yaml_map_append_scalar(field_node, "metadata", metadata);

  // add collection_size
  if (collection_size != SIZE_MAX)
    yac_yaml_map_append_scalar_int(
      field_node, "collection_size", (int)collection_size);

  // add timestep
  if (timestep)
    yac_yaml_map_append_scalar(field_node, "timestep", timestep);

  // add role
  yac_yaml_map_append_scalar(
    field_node, "role",
    yac_name_type_pair_get_name(
      role_types, role_types_size, (enum yac_field_exchange_type)role));

  // add fractional fallback value
  if (YAC_FRAC_MASK_VALUE_IS_VALID(frac_mask_fallback_value))
    yac_yaml_map_append_scalar_dble(
      field_node, "frac_mask_fallback_value", frac_mask_fallback_value);

  return field_node;
}

static fy_node_t yac_yaml_create_fields_node(
  fy_document_t document, struct yac_couple_config * couple_config,
  size_t component_idx) {

  size_t num_fields =
    yac_couple_config_get_num_fields(couple_config, component_idx);

  if (num_fields == 0) return (fy_node_t)NULL;

  fy_node_t fields_node = fy_node_create_sequence(document);
  YAC_ASSERT(
    fields_node, "ERROR(yac_yaml_create_fields_node): "
    "failed to create sequence node");

  for (size_t field_idx = 0; field_idx < num_fields; ++field_idx) {

    int appending_failed =
      fy_node_sequence_append(
        fields_node,
        yac_yaml_create_field_node(
          document, couple_config, component_idx, field_idx));
    YAC_ASSERT(
      !appending_failed, "ERROR(yac_yaml_create_fields_node): "
      "failed to append field node");
  }

  return fields_node;
}

static fy_node_t yac_yaml_create_component_node(
  fy_document_t document, struct yac_couple_config * couple_config,
  size_t component_idx) {

  fy_node_t component_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    component_node, "ERROR(yac_yaml_create_component_node): "
    "failed to create mapping node");

  // get component name, component metadata, and fields
  char const * component_name =
    yac_couple_config_get_component_name(couple_config, component_idx);
  char const * metadata =
    yac_couple_config_get_component_metadata(couple_config, component_name);
  fy_node_t fields_node =
    yac_yaml_create_fields_node(
      document, couple_config, component_idx);

  // add component name
  yac_yaml_map_append_scalar(component_node, "name", component_name);

  // add metadata
  if (metadata)
    yac_yaml_map_append_scalar(component_node, "metadata", metadata);

  // add fields
  yac_yaml_map_append(component_node, "fields", fields_node);

  return component_node;
}

static fy_node_t yac_yaml_create_components_node(
  fy_document_t document, struct yac_couple_config * couple_config) {

  // get number of components in coupling configuration
  size_t num_components = yac_couple_config_get_num_components(couple_config);

  if (num_components == 0) return (fy_node_t)NULL;

  // create sequence node
  fy_node_t components_node = fy_node_create_sequence(document);
  YAC_ASSERT(
    components_node, "ERROR(yac_yaml_create_components_node): "
    "failed to create sequence node");

  for (size_t component_idx = 0; component_idx < num_components;
      ++component_idx) {

    int appending_failed =
      fy_node_sequence_append(
        components_node,
        yac_yaml_create_component_node(document, couple_config, component_idx));
    YAC_ASSERT(
      !appending_failed, "ERROR(yac_yaml_create_components_node): "
      "failed to append component node");
  }

  return components_node;
}

static fy_node_t yac_yaml_create_grid_node(
  fy_document_t document, struct yac_couple_config * couple_config,
  size_t grid_idx) {

  fy_node_t grid_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    grid_node, "ERROR(yac_yaml_create_grid_node): "
    "failed to create mapping node");

  // get grid name and metadata
  char const * grid_name =
    yac_couple_config_get_grid_name(couple_config, grid_idx);
  char const * metadata =
    yac_couple_config_get_grid_metadata(couple_config, grid_name);

  // add grid name
  yac_yaml_map_append_scalar(grid_node, "name", grid_name);

  // add metadata
  if (metadata)
    yac_yaml_map_append_scalar(grid_node, "metadata", metadata);

  return grid_node;
}

static fy_node_t yac_yaml_create_grids_node(
  fy_document_t document, struct yac_couple_config * couple_config) {

  // get number of grids in coupling configuration
  size_t num_grids = yac_couple_config_get_num_grids(couple_config);

  if (num_grids == 0) return (fy_node_t)NULL;

  // create sequence node
  fy_node_t grids_node = fy_node_create_sequence(document);
  YAC_ASSERT(
    grids_node, "ERROR(yac_yaml_create_grids_node): "
    "failed to create sequence node");

  for (size_t grids_idx = 0; grids_idx < num_grids; ++grids_idx) {

    int appending_failed =
      fy_node_sequence_append(
        grids_node,
        yac_yaml_create_grid_node(document, couple_config, grids_idx));
    YAC_ASSERT(
      !appending_failed, "ERROR(yac_yaml_create_grids_node): "
      "failed to append grid node");
  }

  return grids_node;
}

static fy_node_t yac_yaml_create_definitions_node(
  fy_document_t document, struct yac_couple_config * couple_config) {

  // create definition
  fy_node_t definition_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    definition_node,
    "ERROR(yac_yaml_create_definitions_node): "
    "failed to create mapping node");

  // add components
  yac_yaml_map_append(
    definition_node,
    "components", yac_yaml_create_components_node(document, couple_config));

  // add grids
  yac_yaml_map_append(
    definition_node, "grids", yac_yaml_create_grids_node(document, couple_config));

  return definition_node;
}

static fy_node_t yac_yaml_create_couple_config_nodes(
  fy_document_t document, struct yac_couple_config * couple_config,
  int include_definitions) {

  // create root node
  fy_node_t root_node = fy_node_create_mapping(document);
  YAC_ASSERT(
    root_node,
    "ERROR(yac_yaml_create_couple_config_nodes): "
    "failed to create mapping node");

  // add debug
  yac_yaml_map_append(
    root_node,
    yac_name_type_pair_get_name(
      yaml_base_keys, yaml_base_keys_size, DEBUG),
    yac_yaml_create_debug_node(document, couple_config));

  // add debug definitions (components, grids, and fields)
  if (include_definitions)
    yac_yaml_map_append(
      root_node, "debug_definitions",
      yac_yaml_create_definitions_node(document, couple_config));

  // add start datetime
  char * start_datetime = yac_couple_config_get_start_datetime(couple_config);
  yac_yaml_map_append_scalar(
    root_node,
    yac_name_type_pair_get_name(
      yaml_base_keys, yaml_base_keys_size, START_DATE), start_datetime);
  free(start_datetime);

  // add end datetime
  char * end_datetime = yac_couple_config_get_end_datetime(couple_config);
  yac_yaml_map_append_scalar(
    root_node,
    yac_name_type_pair_get_name(
      yaml_base_keys, yaml_base_keys_size, END_DATE), end_datetime);
  free(end_datetime);

  // add calendar
  yac_yaml_map_append_scalar(
    root_node,
    yac_name_type_pair_get_name(
      yaml_base_keys, yaml_base_keys_size, CALENDAR),
    yac_name_type_pair_get_name(
      calendar_types, calendar_types_size, getCalendarType()));

  // add timestep unit
  yac_yaml_map_append_scalar(
    root_node,
    yac_name_type_pair_get_name(
      yaml_base_keys, yaml_base_keys_size, TIMESTEP_UNIT),
    yac_name_type_pair_get_name(
      timestep_units, timestep_units_size, C_ISO_FORMAT));

  // add couplings
  yac_yaml_map_append(
    root_node,
    yac_name_type_pair_get_name(
      yaml_base_keys, yaml_base_keys_size, COUPLING),
    yac_yaml_create_coupling_node(document, couple_config));

  return root_node;
}

char * yac_yaml_emit_coupling(
  struct yac_couple_config * couple_config, int emit_flags,
  int include_definitions) {

  // create an empty document
  fy_document_t document = fy_document_create(NULL);
  YAC_ASSERT(
    document, "ERROR(yac_yaml_emit): failed to create document");

  // create nodes from coupling configuration
  fy_node_t root_node =
    yac_yaml_create_couple_config_nodes(
      document, couple_config, include_definitions);

  // set root node of the document
  int setting_root_failed =
    fy_document_set_root(document, root_node);
  YAC_ASSERT(
    !setting_root_failed,
    "ERROR(yac_yaml_emit): failed to add root node to document");

  // emit document to string
  char * str_document =
    fy_emit_document_to_string(
      document, (enum fy_emitter_cfg_flags)emit_flags);

  YAC_ASSERT(
    str_document, "ERROR(yac_yaml_emit): failed to emit document to string");

  // destroy document
  fy_document_destroy(document);

  return str_document;
}
