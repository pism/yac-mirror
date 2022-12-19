/**
 * @file config_xml.c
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

#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xmlschemas.h>

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <float.h>
#include <math.h>

#include "utils.h"
#include "config_xml.h"
#include "interp_method_avg.h"
#include "interp_method_conserv.h"
#include "interp_method_creep.h"
#include "interp_method_spmap.h"
#include "yac_interface.h"
#include "event.h"

struct name_type_pair {
  const char * name;
  int type;
};

static const struct name_type_pair interpolation_methods[] =
  {{.name = "average",               .type = AVERAGE},
   {.name = "n-nearest_neighbor",    .type = N_NEAREST_NEIGHBOR},
   {.name = "conservative",          .type = CONSERVATIVE},
   {.name = "source_to_target_map",  .type = SOURCE_TO_TARGET_MAP},
   {.name = "fixed_value",           .type = FIXED_VALUE},
   {.name = "user_file",             .type = USER_FILE},
   {.name = "check",                 .type = CHECK},
   {.name = "bernstein_bezier",      .type = BERNSTEIN_BEZIER},
   {.name = "radial_basis_function", .type = RADIAL_BASIS_FUNCTION},
   {.name = "creep",                 .type = CREEP},
   {.name = "user_callback",         .type = USER_CALLBACK}};
static const int num_interpolation_methods =
  sizeof(interpolation_methods)/sizeof(interpolation_methods[0]);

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

static int get_node_attribute_int(
  xmlNodePtr node, char const * attribute_name, int line) {

  char const * attribute_value =
    (char const *)xmlGetProp(node, (xmlChar const *)attribute_name);

  check_is_numeric(attribute_value, "get_node_attribute_int");
  int attribute_value_int = atoi(attribute_value);
  xmlFree((void*)attribute_value);
  return attribute_value_int;
}

static char const * get_node_attribute_str(
  xmlNodePtr node, char const * attribute_name, int line) {

  char const * attribute_value =
    (char const *)xmlGetProp(node, (xmlChar const *)attribute_name);

  YAC_ASSERT_F(
    attribute_value != NULL,
    "ERROR attribute \"%s\" not found\n", attribute_name)

  char const * result = strdup((char const *)attribute_value);
  xmlFree((void*)attribute_value);
  return result;
}

static xmlNodePtr get_node_by_name(
  xmlNodePtr parent_node, const char * node_name, int child_is_optional) {

  YAC_ASSERT(parent_node != NULL, "ERROR xml parent node is NULL");

  xmlNodePtr node = parent_node->children;
  while (node) {
    if (!xmlStrcmp(node->name, (const xmlChar *) node_name)) break;
    node = node->next;
  }

  YAC_ASSERT_F(
    (node != NULL) || child_is_optional,
    "ERROR xml node \"%s\" is not available", node_name);

  return node;
}

static const char * get_date(xmlNodePtr dates_node, char const * node_name) {

  xmlNodePtr date_node = get_node_by_name(dates_node, node_name, 0);
  char const * date_node_content_str =
    (char const*)date_node->children->content;

  if (date_node_content_str == NULL) return NULL;

  YAC_ASSERT_F(
    strlen(date_node_content_str) < MAX_CALENDAR_STR_LEN,
    "ERROR \"%s\" string is too long", date_node_content_str)

  return date_node_content_str;
}

static int is_valid(const xmlDocPtr doc, const char * schema_filename) {

  xmlDocPtr schema_doc = xmlReadFile(schema_filename, NULL, XML_PARSE_NONET);
  YAC_ASSERT(
    schema_doc != NULL, "Schema cannot be loaded or is not well-formed")

  xmlSchemaParserCtxtPtr parser_ctxt = xmlSchemaNewDocParserCtxt(schema_doc);
  YAC_ASSERT(
    parser_ctxt != NULL, "Unable to create parser context for schema")

  xmlSchemaPtr schema = xmlSchemaParse(parser_ctxt);
  YAC_ASSERT(schema != NULL, "Schema is not valid")

  xmlSchemaValidCtxtPtr valid_ctxt = xmlSchemaNewValidCtxt(schema);
  YAC_ASSERT(
    valid_ctxt != NULL, "Unable to create validation context for schema")

  int is_valid = xmlSchemaValidateDoc(valid_ctxt, doc) == 0;

  xmlSchemaFreeValidCtxt(valid_ctxt);
  xmlSchemaFree(schema);
  xmlSchemaFreeParserCtxt(parser_ctxt);
  xmlFreeDoc(schema_doc);

  return is_valid;
}

static enum yac_time_unit_type get_timestep_unit(xmlNodePtr coupling) {

  xmlNodePtr timestep_unit_node = get_node_by_name(coupling, "timestep_unit", 0);
  char * timestep_unit_str = (char *) timestep_unit_node->children->content;

  int timestep_unit =
    name_type_pair_get_type(
      timestep_units, num_timestep_units, timestep_unit_str);

  YAC_ASSERT_F(
    timestep_unit != INT_MAX, "Unsupported time unit '%s'.", timestep_unit_str)

  return (enum yac_time_unit_type)timestep_unit;
}

static void get_grids(
  struct yac_couple_config * couple_config, xmlNodePtr grids_node,
  struct name_type_pair ** grids, int * num_grids) {

  *grids = NULL;
  *num_grids = 0;

  xmlNodePtr children = grids_node->children;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *)"grid")) {

      xmlNodePtr grid_node = children;
      char const * name =
        get_node_attribute_str(grid_node, "alias_name", __LINE__);
      YAC_ASSERT_F(
        strlen(name) < YAC_MAX_CHARLEN,
        "ERROR grid name \"%s\" is too long "
        "(maximum is YAC_MAX_CHARLEN)", name);
      yac_couple_config_add_grid(couple_config, name);
      *grids = xrealloc(*grids, (*num_grids + 1) * sizeof(**grids));
      (*grids)[*num_grids].name = strdup(name);
      (*grids)[*num_grids].type =
        get_node_attribute_int(grid_node, "id", __LINE__);
      ++*num_grids;
      free((void*)name);
    }
    children = children->next;
  }
}

static void get_transients(
  struct yac_couple_config * couple_config, const xmlNodePtr transients_node,
  struct name_type_pair ** transients, int * num_transients) {

  *transients = NULL;
  *num_transients = 0;

  xmlNodePtr children = transients_node->children;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *)"transient")) {

      xmlNodePtr transient_node = children;
      char const * name =
        get_node_attribute_str(
          transient_node, "transient_standard_name", __LINE__);
      size_t collection_size = SIZE_MAX;
      YAC_ASSERT_F(
        strlen(name) < YAC_MAX_CHARLEN,
        "ERROR transient name \"%s\" is too long "
        "(maximum is YAC_MAX_CHARLEN)", name);
      yac_couple_config_add_transient(
        couple_config, name, collection_size);
      *transients =
        xrealloc(*transients, (*num_transients + 1) * sizeof(**transients));
      (*transients)[*num_transients].name = strdup(name);
      (*transients)[*num_transients].type =
        get_node_attribute_int(transient_node, "id", __LINE__);;
      ++*num_transients;
      free((void*)name);
    }
    children = children->next;
  }
}

static void get_component_transients(
  struct yac_couple_config * couple_config,
  xmlNodePtr transient_grid_refs_node, char const * component_name,
  int ** transient_grid_ref_ids, size_t * num_component_transients,
  struct name_type_pair * grids, int num_grids,
  struct name_type_pair * transients, int num_transients) {

  *num_component_transients = 0;
  *transient_grid_ref_ids = NULL;
  if (!transient_grid_refs_node) return;

  xmlNodePtr children = transient_grid_refs_node->children;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *)"transient_grid_ref")) {

      xmlNodePtr transient_grid_ref_node = children;
      int id =
        get_node_attribute_int(
          transient_grid_ref_node, "id", __LINE__);
      char const * grid_name =
        name_type_pair_get_name(
          grids, num_grids,
          get_node_attribute_int(
            transient_grid_ref_node, "grid_ref", __LINE__));
      char const * transient_name =
        name_type_pair_get_name(
          transients, num_transients,
          get_node_attribute_int(
            transient_grid_ref_node, "transient_ref", __LINE__));
      size_t collection_size =
        (size_t)get_node_attribute_int(
          transient_grid_ref_node, "collection_size", __LINE__);

      yac_couple_config_component_add_transient_by_name(
        couple_config, component_name, grid_name, transient_name, NULL);
      yac_couple_config_set_transient_collection_size(
        couple_config, transient_name, collection_size);

      *transient_grid_ref_ids =
        xrealloc(
          *transient_grid_ref_ids,
          (*num_component_transients + 1) * sizeof(**transient_grid_ref_ids));
      (*transient_grid_ref_ids)[*num_component_transients] = id;
      ++*num_component_transients;
    }
    children = children->next;
  }
}

static void get_components(
  struct yac_couple_config * couple_config, xmlNodePtr components_node,
  int *** transient_grid_ref_ids, size_t ** num_component_transients,
  struct name_type_pair * grids, int num_grids,
  struct name_type_pair * transients, int num_transients,
  struct name_type_pair ** components, int * num_components) {

  *transient_grid_ref_ids = NULL;
  *num_component_transients = NULL;
  *components = NULL;
  *num_components = 0;

  xmlNodePtr children = components_node->children;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *)"component")) {

      xmlNodePtr component_node = children;
      xmlNodePtr component_name_node = get_node_by_name(component_node, "name", 0);
      char const * name =
        (char const*)component_name_node->children->content;
      YAC_ASSERT_F(
        strlen(name) < YAC_MAX_CHARLEN,
        "ERROR component name \"%s\" is too long "
        "(maximum is YAC_MAX_CHARLEN)", name);
      yac_couple_config_add_component(couple_config, name);
      *components =
        xrealloc(*components, (*num_components + 1) * sizeof(**components));
      (*components)[*num_components].name = strdup(name);
      (*components)[*num_components].type =
        get_node_attribute_int(component_node, "id", __LINE__);

      *transient_grid_ref_ids =
        xrealloc(*transient_grid_ref_ids,
                 (*num_components + 1) * sizeof(**transient_grid_ref_ids));
      *num_component_transients =
        xrealloc(*num_component_transients,
                 (*num_components + 1) * sizeof(**num_component_transients));
      get_component_transients(
        couple_config,
        get_node_by_name(component_node, "transient_grid_refs", 1), name,
        &(*transient_grid_ref_ids)[*num_components],
        &(*num_component_transients)[*num_components], grids, num_grids,
        transients, num_transients);
      ++*num_components;
    }
    children = children->next;
  }
}

static enum yac_reduction_type get_reduction_type(
  xmlNodePtr coupling_period_node) {

  char * operation_str =
    (char *)xmlGetProp(coupling_period_node, (const xmlChar *)"operation");
  YAC_ASSERT(
    operation_str != NULL,
    "ERROR(get_reduction_type): no \"operation\"-string provided")

  int reduction_type =
    name_type_pair_get_type(
      time_operations, num_time_operations, operation_str);

  YAC_ASSERT_F(
    reduction_type != INT_MAX,
    "ERROR(get_reduction_type): '%s' is not a valid time reduction operation",
    operation_str)
  xmlFree((void*)operation_str);

  return (enum yac_reduction_type)reduction_type;
}

static enum yac_interpolation_list get_interpolation_method(
  xmlNodePtr interpolation_node) {

  char const * method_name =
    (char const *)xmlGetProp(interpolation_node, (const xmlChar *)"method");

  YAC_ASSERT(
    method_name != NULL,
    "ERROR(get_interpolation_method): no \"method\"-string provided")

  int interpolation_method =
    name_type_pair_get_type(
      interpolation_methods, num_interpolation_methods, method_name);
  YAC_ASSERT_F(
    interpolation_method != INT_MAX,
    "Unsupported interpolation method '%s'", method_name)
  xmlFree((void*)method_name);

  return (enum yac_interpolation_list)interpolation_method;
}

static int get_interpolation_parameter_value_int(
  xmlNodePtr interpolation_node, const char * parameter, int default_value) {

  const char * value =
    (const char *)xmlGetProp(interpolation_node, (const xmlChar *)parameter);

  if (value == NULL) return default_value;

  check_is_numeric(value, "get_interpolation_parameter_value_int");
  int result = atoi(value);
  xmlFree((void*)value);
  return result;
}

static double get_interpolation_parameter_value_double(
  xmlNodePtr interpolation_node, const char * parameter, double default_value) {

  const char * value =
    (const char *)xmlGetProp(interpolation_node, (const xmlChar *)parameter);

  if (value == NULL) return default_value;

  check_is_numeric(value, "get_interpolation_parameter_value_double");
  double result = atof(value);
  xmlFree((void*)value);
  return result;
}

static int get_interpolation_parameter_value_type(
  xmlNodePtr interpolation_node, const char * parameter, int default_value,
  struct name_type_pair * pairs, size_t pair_count,
  const char * routine, enum yac_interpolation_list method) {

  char * value =
    (char *)xmlGetProp(interpolation_node, (const xmlChar *)parameter);

  if (value == NULL) return default_value;

  // convert to lower case
  for(int i = 0; value[i]; i++) value[i] = tolower(value[i]);

  int type = name_type_pair_get_type(pairs, pair_count, value);
  YAC_ASSERT_F(
    type != INT_MAX,
    "ERROR(%s): '%s' is not a invalid \"%s\" value for %s",
    routine, value, parameter,
    name_type_pair_get_name(
      interpolation_methods, num_interpolation_methods, (int)method))

  xmlFree((void*)value);
  return type;
}

static int bool_str_2_int(const char * bool_str) {

  int ret =
    name_type_pair_get_type(
      (struct name_type_pair[])
        {{.name = "true",  .type = 1},
         {.name = "false", .type = 0}}, 2, bool_str);
  YAC_ASSERT_F(
    ret != INT_MAX,
    "ERROR(bool_str_2_int): '%s' is not a invalid boolean string", bool_str)

  return ret;
}

static int get_interpolation_parameter_value_bool(
  xmlNodePtr interpolation_node, const char * parameter, int default_value) {

  const char * value =
    (const char *)xmlGetProp(interpolation_node, (const xmlChar *)parameter);

  if (value == NULL) return default_value;

  int result = bool_str_2_int(value);
  xmlFree((void*)value);
  return result;
}

static struct yac_interp_stack_config * get_interp_stack(
  xmlNodePtr interpolation_requirements_node,
  char const * src_grid_name, char const * tgt_grid_name) {

  struct yac_interp_stack_config * interp_stack =
    yac_interp_stack_config_new();

  xmlNodePtr children = interpolation_requirements_node->children;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *)"interpolation")) {

      xmlNodePtr interpolation_node = children;

      switch (get_interpolation_method(interpolation_node)) {

        default:
        case (AVERAGE): {

          yac_interp_stack_config_add_average(
            interp_stack,
            (enum yac_interp_avg_weight_type)
              get_interpolation_parameter_value_type(
                interpolation_node, "weighted", AVG,
                (struct name_type_pair[])
                  {{.name = "distance_weighted", .type = DIST},
                   {.name = "arithmetic_average", .type = AVG},
                   {.name = "barycentric_coordinate", .type = BARY}},
                3, "get_interp_stack", AVERAGE),
              get_interpolation_parameter_value_bool(
                interpolation_node, "partial_coverage", 0));
          break;
        }
        case (N_NEAREST_NEIGHBOR): {

          int nn =
            get_interpolation_parameter_value_int(
              interpolation_node, "n", -1);

          YAC_ASSERT(
            nn != -1,
            "ERROR(get_interp_stack): N_NEAREST_NEIGHBOR requires valid n!")

          enum yac_interp_nnn_weight_type reduction_type =
            (enum yac_interp_nnn_weight_type)
              get_interpolation_parameter_value_type(
                interpolation_node, "weighted", NNN_AVG,
                (struct name_type_pair[])
                  {{.name = "distance_weighted", .type = NNN_DIST},
                   {.name = "gauss_weighted", .type = NNN_GAUSS},
                   {.name = "arithmetic_average", .type = NNN_AVG}},
                3, "get_interp_stack", N_NEAREST_NEIGHBOR);

          double gauss_scale = -1;

          if (reduction_type == NNN_GAUSS)
            gauss_scale =
              get_interpolation_parameter_value_double(
                interpolation_node, "gauss_scale", YAC_DEFAULT_GAUSS_SCALE);

          yac_interp_stack_config_add_nnn(
            interp_stack, reduction_type, (size_t)nn, gauss_scale);
          break;
        }
        case (CONSERVATIVE): {

          int order =
            get_interpolation_parameter_value_int(
              interpolation_node, "order", 1);

          YAC_ASSERT(
            (order == 1) || (order == 2),
            "ERROR(get_interp_stack): invalid value for conservative "
            "remapping XML parameter order")

          yac_interp_stack_config_add_conservative(
            interp_stack, order,
            get_interpolation_parameter_value_bool(
              interpolation_node, "enforced_conservation", 0),
            get_interpolation_parameter_value_bool(
              interpolation_node, "partial_coverage", 0),
            (enum yac_interp_method_conserv_normalisation)
              get_interpolation_parameter_value_type(
                interpolation_node, "normalisation", CONSERV_DESTAREA,
                (struct name_type_pair[])
                  {{.name = "fracarea", .type = CONSERV_FRACAREA},
                   {.name = "destarea", .type = CONSERV_DESTAREA}},
                2, "get_interp_stack", CONSERVATIVE));
          break;
        }
        case (SOURCE_TO_TARGET_MAP):
        {

          double spread_distance =
            get_interpolation_parameter_value_double(
              interpolation_node, "spread_distance",
              YAC_DEFAULT_SPREAD_DISTANCE);

          YAC_ASSERT(
            (spread_distance >= 0.0) && (spread_distance < 90.0),
            "ERROR(get_interp_stack): invalid spread_distance "
            "(has to be >= 0 and < 90)")

          double max_search_distance =
            get_interpolation_parameter_value_double(
              interpolation_node, "max_search_distance",
              YAC_DEFAULT_MAX_SEARCH_DISTANCE);

          YAC_ASSERT(
            (max_search_distance >= 0.0) && (max_search_distance < 180.0),
            "ERROR(get_interp_stack): invalid max_search_distance "
            "(has to be >= 0 and < 180)")

          yac_interp_stack_config_add_spmap(
            interp_stack, spread_distance * YAC_RAD,
            max_search_distance * YAC_RAD,
            (enum yac_interp_spmap_weight_type)
              get_interpolation_parameter_value_type(
                interpolation_node, "weighted", SPMAP_AVG,
                (struct name_type_pair[])
                  {{.name = "distance_weighted", .type = SPMAP_DIST},
                   {.name = "arithmetic_average", .type = SPMAP_AVG}},
                2, "get_interp_stack", SOURCE_TO_TARGET_MAP));
          break;
        }
        case (FIXED_VALUE):
        {
          double fixed_value =
            get_interpolation_parameter_value_double(
              interpolation_node, "user_value", DBL_MAX);

          YAC_ASSERT(
            fixed_value != DBL_MAX,
            "ERROR(get_interp_stack): start_search: FIXED_VALUE "
            "requires a value defined by the user!")

          yac_interp_stack_config_add_fixed(interp_stack, fixed_value);
          break;
        }
        case (USER_FILE):
        {

          // get the filename containing the weights

          char const * filename =
            (const char *)xmlGetProp(
              interpolation_node, (const xmlChar *)"filename");
          YAC_ASSERT(
            filename != NULL,
            "ERROR(get_interp_stack): "
            "USER_FILE requires a filename containing "
            "weights defined by the user!")

          YAC_ASSERT(
            strlen(filename) < MAX_FILE_NAME_LENGTH,
            "ERROR(get_interp_stack): USER_FILE filename is too long!")

          yac_interp_stack_config_add_user_file(
            interp_stack, filename, src_grid_name, tgt_grid_name, -1);

          xmlFree((void*)filename);
          break;
        }
        case (CHECK):
        {
          char const * constructor_key =
            (const char *)xmlGetProp(
              interpolation_node, (const xmlChar *)"constructor_key");
          char const * do_search_key =
            (const char *)xmlGetProp(
              interpolation_node, (const xmlChar *)"do_search_key");

          YAC_ASSERT(
            !constructor_key ||
            strlen(constructor_key) < MAX_ROUTINE_NAME_LENGTH,
            "ERROR(get_interp_stack): CHECK constructor_key is too long!")
          YAC_ASSERT(
            !do_search_key ||
            strlen(do_search_key) < MAX_ROUTINE_NAME_LENGTH,
            "ERROR(get_interp_stack): CHECK do_search_key is too long!")

          yac_interp_stack_config_add_check(
            interp_stack, constructor_key, do_search_key);

          xmlFree((void*)constructor_key);
          xmlFree((void*)do_search_key);
          break;
        }
        case (BERNSTEIN_BEZIER):
        {
          yac_interp_stack_config_add_hcsbb(interp_stack);
          break;
        }
        case (RADIAL_BASIS_FUNCTION):
        {
          int rbf_kernel_type =
            get_interpolation_parameter_value_type(
              interpolation_node, "rbf_kernel", 0,
              (struct name_type_pair[])
                {{.name = "gauss_kernel", .type = 0}},
              1, "get_interp_stack", RADIAL_BASIS_FUNCTION);
          UNUSED(rbf_kernel_type);

          yac_interp_stack_config_add_nnn(
            interp_stack, NNN_RBF,
            get_interpolation_parameter_value_int(interpolation_node, "n", 9),
            get_interpolation_parameter_value_double(
              interpolation_node, "rbf_scale", YAC_DEFAULT_RBF_SCALE));
          break;
        }
        case (CREEP):
        {
          yac_interp_stack_config_add_creep(
            interp_stack,
            get_interpolation_parameter_value_int(
              interpolation_node, "creep_distance",
              YAC_DEFAULT_CREEP_DISTANCE));
          break;
        }
        case (USER_CALLBACK):
        {
          char const * func_compute_weights_key =
            (const char *)xmlGetProp(
              interpolation_node, (const xmlChar *)"func_compute_weights");

          YAC_ASSERT(
            func_compute_weights_key != NULL,
            "ERROR: USER_CALLBACK func_compute_weights not provided");
          YAC_ASSERT(
            strlen(func_compute_weights_key) < MAX_ROUTINE_NAME_LENGTH,
            "ERROR: USER_CALLBACK func_compute_weights is too long!")

          yac_interp_stack_config_add_user_callback(
            interp_stack, func_compute_weights_key);

          xmlFree((void*)func_compute_weights_key);
          break;
        }
      }
    }
    children = children->next;
  }

  return interp_stack;
}

static size_t get_component_transient_idx(
  struct yac_couple_config * couple_config, xmlNodePtr node,
  size_t component_idx, int ** transient_grid_ref_ids,
  size_t * num_component_transients) {

  size_t component_transient_idx = SIZE_MAX;

  int transient_grid_ref =
    get_node_attribute_int(node, "transient_grid_ref", __LINE__);
  for (size_t i = 0;
       (component_transient_idx == SIZE_MAX) &&
       (i < num_component_transients[component_idx]);
        ++i)
    if (transient_grid_ref_ids[component_idx][i] == transient_grid_ref)
      component_transient_idx = i;
  YAC_ASSERT_F(
    component_transient_idx != SIZE_MAX,
    "ERROR(get_component_transient_idx): "
    "could not find transient_grid_ref %d in list of "
    "transient_grid_refs of component \"%s\"",
    transient_grid_ref,
    yac_couple_config_get_component_name(couple_config, component_idx));

  return component_transient_idx;
}

static void get_transient_couples(
  struct yac_couple_config * couple_config, xmlNodePtr couple_node,
  char const * component_names[2], int ** transient_grid_ref_ids,
  size_t * num_component_transients, enum yac_time_unit_type time_unit) {

  size_t component_indices[2] =
    {yac_couple_config_get_component_idx(couple_config, component_names[0]),
     yac_couple_config_get_component_idx(couple_config, component_names[1])};

  xmlNodePtr children = couple_node->children;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *)"transient_couple")) {

      xmlNodePtr transient_couple_node = children;

      char const * source_component_name;
      char const * target_component_name;
      size_t source_component_idx, target_component_idx;
      size_t source_component_transient_idx, target_component_transient_idx;
      {
        xmlNodePtr source_node =
          get_node_by_name(transient_couple_node, "source", 0);
        {
          int source_component_ref =
            get_node_attribute_int(source_node, "component_ref", __LINE__);
          YAC_ASSERT(
            (source_component_ref == 1) || (source_component_ref == 2),
            "ERROR invalid component_ref in transient_couple "
            "(has to be either 1 or 2)")
          source_component_name = component_names[source_component_ref-1];
          target_component_name = component_names[(source_component_ref-1)^1];
          source_component_idx = component_indices[source_component_ref-1];
          target_component_idx = component_indices[(source_component_ref-1)^1];
        }

        source_component_transient_idx =
          get_component_transient_idx(
            couple_config, source_node, source_component_idx,
            transient_grid_ref_ids, num_component_transients);
      }

      {
        xmlNodePtr target_node =
          get_node_by_name(transient_couple_node, "target", 0);
        target_component_transient_idx =
          get_component_transient_idx(
            couple_config, target_node, target_component_idx,
            transient_grid_ref_ids, num_component_transients);
      }

      char coupling_period[MAX_TIMEDELTA_STR_LEN];
      enum yac_reduction_type coupling_period_operation;
      char source_timestep[MAX_TIMEDELTA_STR_LEN];
      char target_timestep[MAX_TIMEDELTA_STR_LEN];
      int source_lag, target_lag;
      {
        xmlNodePtr timestep_node =
          get_node_by_name(transient_couple_node, "timestep", 0);
        xmlNodePtr coupling_period_node =
          get_node_by_name(timestep_node, "coupling_period", 0);
        strncpy(
          coupling_period,
          yac_time_to_ISO(
            (char const*)coupling_period_node->children->content, time_unit),
          MAX_TIMEDELTA_STR_LEN - 1);
        coupling_period_operation = get_reduction_type(coupling_period_node);

        xmlNodePtr source_timestep_node =
          get_node_by_name(timestep_node, "source", 0);
        strncpy(
          source_timestep,
          yac_time_to_ISO(
            (char const*)source_timestep_node->children->content, time_unit),
          MAX_TIMEDELTA_STR_LEN - 1);
        xmlNodePtr source_timelag_node =
          get_node_by_name(timestep_node, "source_timelag", 0);
        check_is_numeric(
          (char*)source_timelag_node->children->content,
          "get_transient_couples");
        source_lag = atoi((char*)source_timelag_node->children->content);

        xmlNodePtr target_timestep_node =
          get_node_by_name(timestep_node, "target", 0);
        strncpy(
          target_timestep,
          yac_time_to_ISO(
            (char const*)target_timestep_node->children->content, time_unit),
          MAX_TIMEDELTA_STR_LEN - 1);
        xmlNodePtr target_timelag_node =
          get_node_by_name(timestep_node, "target_timelag", 0);
        check_is_numeric(
          (char*)target_timelag_node->children->content,
          "get_transient_couples");
        target_lag = atoi((char*)target_timelag_node->children->content);
      }

      char const * source_grid_name =
        yac_couple_config_get_component_transient_grid_name(
          couple_config, source_component_idx, source_component_transient_idx);
      char const * target_grid_name =
        yac_couple_config_get_component_transient_grid_name(
          couple_config, target_component_idx, target_component_transient_idx);

      xmlNodePtr interpolation_requirements_node =
        get_node_by_name(
          transient_couple_node, "interpolation_requirements", 0);
      struct yac_interp_stack_config * interp_stack =
        get_interp_stack(
          interpolation_requirements_node, source_grid_name, target_grid_name);

      int mapping_on_source;
      {
        xmlNodePtr mapping_on_source_node =
          get_node_by_name(transient_couple_node, "mapping_on_source", 1);
        mapping_on_source =
          (mapping_on_source_node == NULL) ||
          bool_str_2_int(
            (char const *)(mapping_on_source_node->children->content));
      }

      char const * weight_file_name = NULL;
      {
        xmlNodePtr enforce_write_weight_file_node =
          get_node_by_name(
            transient_couple_node, "enforce_write_weight_file", 1);
        if (enforce_write_weight_file_node &&
            bool_str_2_int(
              (char const *)(
                enforce_write_weight_file_node->children->content))) {
          weight_file_name =
            (char *)xmlGetProp(
              enforce_write_weight_file_node, (const xmlChar *)"filename");
          YAC_ASSERT(
            weight_file_name, "Attribute \"filename\" not found.");
        }
      }

      yac_couple_config_component_transient_set_timestep(
        couple_config, source_component_idx, source_component_transient_idx,
        source_timestep);
      yac_couple_config_component_transient_set_timestep(
        couple_config, target_component_idx, target_component_transient_idx,
        target_timestep);

      yac_couple_config_def_couple(
        couple_config,
        source_component_name, source_grid_name,
        yac_couple_config_get_component_transient_transient_name(
          couple_config, source_component_idx, source_component_transient_idx),
        target_component_name, target_grid_name,
        yac_couple_config_get_component_transient_transient_name(
          couple_config, source_component_idx, source_component_transient_idx),
        coupling_period, coupling_period_operation, interp_stack,
        source_lag, target_lag, weight_file_name, mapping_on_source);
      yac_interp_stack_config_delete(interp_stack);
      xmlFree((void*)weight_file_name);
    }
    children = children->next;
  }
}

static void get_couples(
  struct yac_couple_config * couple_config, xmlNodePtr couples_node,
  int ** transient_grid_ref_ids, size_t * num_component_transients,
  struct name_type_pair * components, int num_components,
  enum yac_time_unit_type time_unit) {

  xmlNodePtr children = couples_node->children;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *)"couple")) {

      xmlNodePtr couple_node = children;

      char const * component_names[2] =
        {name_type_pair_get_name(
           components, num_components,
           get_node_attribute_int(
             get_node_by_name(couple_node, "component1", 0),
             "component_id", __LINE__)),
         name_type_pair_get_name(
           components, num_components,
           get_node_attribute_int(
             get_node_by_name(couple_node, "component2", 0),
             "component_id", __LINE__))};

      get_transient_couples(
        couple_config, couple_node, component_names,
        transient_grid_ref_ids, num_component_transients,
        time_unit);
    }
    children = children->next;
  };
}

static int redirect_stdout(xmlNodePtr coupling) {

  xmlNodePtr redirect_node = get_node_by_name(coupling, "redirect", 1);

  if (redirect_node == NULL) return 0;

  char * value =
    (char *) xmlGetProp(redirect_node, (const xmlChar *)"redirect_stdout");

  int redirect = bool_str_2_int(value);
  xmlFree(value);

  if (redirect) {

    value =
      (char *) xmlGetProp(redirect_node, (const xmlChar *)"redirect_of_root");

    // increment only if redirect of all processes is requested
    redirect += !bool_str_2_int(value);
    xmlFree(value);
  }

  return redirect;
}

static calendarType get_calendar(xmlNodePtr dates_node) {

  xmlNodePtr calendar_node = get_node_by_name(dates_node, "calendar", 0);
  char * calendar_str = (char *) calendar_node->children->content;

  int calendar_type =
    name_type_pair_get_type(calendar_types, num_calendar_types, calendar_str);

  return
    (calendarType)
      ((calendar_type != INT_MAX)?(calendar_type):(CALENDAR_NOT_SET));
}

struct yac_couple_config * yac_couple_config_xml_new(
  const char * xml_filename, const char * schema_filename) {

  // error if file does not exist
  YAC_ASSERT_F(
    yac_file_exists(xml_filename), "File %s could not be found.", xml_filename)

  // parse the XML file
  xmlDocPtr document = xmlReadFile(xml_filename, "UTF-8", 0);

  // error if parsing was not successful
  YAC_ASSERT_F(
    document != NULL, "Could not parse file %s", xml_filename)

  // validate XML against schema
  YAC_ASSERT(
    is_valid(document, schema_filename),
    "XML does not validate against schema.")

  // get root element
  xmlNodePtr coupling_node = xmlDocGetRootElement(document);

  // error if file was empty
  YAC_ASSERT_F(
    coupling_node != NULL, "File %s is empty.", xml_filename)

  struct yac_couple_config * couple_config = yac_couple_config_new();

  xmlNodePtr dates_node = get_node_by_name(coupling_node, "dates", 0);
  yac_couple_config_set_datetime(
    couple_config,
    get_date(dates_node, "start_date"), get_date(dates_node, "end_date"));
  yac_cdef_calendar((int)get_calendar(dates_node));
  enum yac_time_unit_type time_unit = get_timestep_unit(coupling_node);

  struct name_type_pair * grids;
  int num_grids;
  get_grids(
    couple_config, get_node_by_name(coupling_node, "grids", 0),
    &grids, &num_grids);

  struct name_type_pair * transients;
  int num_transients;
  get_transients(
    couple_config, get_node_by_name(coupling_node, "transients", 0),
    &transients, &num_transients);

  int ** transient_grid_ref_ids;
  size_t * num_component_transients;
  struct name_type_pair * components;
  int num_components;
  get_components(
    couple_config, get_node_by_name(coupling_node, "components", 0),
    &transient_grid_ref_ids, &num_component_transients,
    grids, num_grids, transients, num_transients,
    &components, &num_components);

  get_couples(
    couple_config, get_node_by_name(coupling_node, "couples", 0),
    transient_grid_ref_ids, num_component_transients,
    components, num_components, time_unit);

  free(num_component_transients);
  for (int i = 0; i < num_components; ++i) free(transient_grid_ref_ids[i]);
  free(transient_grid_ref_ids);

  yac_couple_config_set_redirect_stdout(
    couple_config, redirect_stdout(coupling_node));

  for (int i = 0; i < num_components; ++i)
    free((void*)components[i].name);
  free(components);
  for (int i = 0; i < num_transients; ++i)
    free((void*)transients[i].name);
  free(transients);
  for (int i = 0; i < num_grids; ++i)
    free((void*)grids[i].name);
  free(grids);

  // destroy parser
  xmlCleanupParser();
  xmlFreeDoc(document);

  return couple_config;
}
