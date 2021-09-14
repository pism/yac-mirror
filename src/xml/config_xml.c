/**
 * @file config_xml.c
 *
 * @copyright Copyright  (C)  2013 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 *         Teresa Holfeld <teresa.holfeld@zmaw.de>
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
#include "utils.h"
#include "config_xml.h"
#include "interpolation_enum.h"
#include "interp_method_avg.h"
#include "interp_method_conserv.h"
#include "interp_method_creep.h"
#include "interp_method_spmap.h"

//* macros and constants representing xml elements and attributes *************/


// first \<transient_couple\> is element of index 3 in \<couple\>
#define FIRSTTRANSIENTCOUPLE 2

// names of xml elements and attributes
static const char UTF8[] = "UTF-8";
static const char REDIRECT[] = "redirect";
static const char REDIRECT_STDOUT[] = "redirect_stdout";
static const char REDIRECT_OF_ROOT[] = "redirect_of_root";
static const char COMPONENTS[] = "components";
static const char COMPONENT[] = "component";
static const char TRANSIENTS[] = "transients";
static const char TRANSIENT[] = "transient";
static const char TRANSIENT_GRID_REFS[] = "transient_grid_refs";
static const char TRANSIENT_GRID_REF[] = "transient_grid_ref";
static const char TRANSIENT_REF[] = "transient_ref";
static const char COLLECTION_SIZE[] = "collection_size";
static const char GRID_REF[] = "grid_ref";
static const char COUPLES[] = "couples";
static const char COUPLE[] = "couple";
static const char DATES[] = "dates";
static const char START_DATE[] = "start_date";
static const char END_DATE[] = "end_date";
static const char CALENDAR[] = "calendar";
static const char TIMESTEP_UNIT[] = "timestep_unit";
static const char TIMESTEP[] = "timestep";
static const char ID[] = "id";
static const char NAME[] = "name";
static const char MODEL[] = "model";
static const char SIMULATED[] = "simulated";
static const char GRIDS[] = "grids";
static const char GRID[] = "grid";
static const char COMPONENT1[] = "component1";
static const char COMPONENT2[] = "component2";
static const char COMPONENT_ID[] = "component_id";
static const char COMPONENT_REF[] = "component_ref";
static const char TRANSIENT_COUPLE[] = "transient_couple";
static const char SOURCE[] = "source";
static const char TARGET[] = "target";
static const char TRANSIENT_ID[] = "transient_id";
static const char TRANSIENT_STANDARD_NAME[] = "transient_standard_name";
static const char ALIAS_NAME[] = "alias_name";
static const char COUPLING_PERIOD[] = "coupling_period";
static const char OPERATION[] = "operation";
static const char SOURCE_TIMELAG[] = "source_timelag";
static const char TARGET_TIMELAG[] = "target_timelag";
static const char INTERPOLATION_REQUIREMENTS[] = "interpolation_requirements";
static const char INTERPOLATION[] = "interpolation";
static const char METHOD[] = "method";
static const char MAPPING_ON_SOURCE[] = "mapping_on_source";
static const char ENFORCE_WRITE_WEIGHT_FILE[] = "enforce_write_weight_file";
static const char TRUE_STR[] = "true";
static const char FALSE_STR[] = "false";
static const char ACCUMULATE_STR[] = "accumulate";
static const char AVERAGE_STR[] = "average";
static const char NONE_STR[] = "none";
static const char MILLISECOND_STR[] = "millisecond";
static const char SECOND_STR[] = "second";
static const char MINUTE_STR[] = "minute";
static const char HOUR_STR[] = "hour";
static const char DAY_STR[] = "day";
static const char MONTH_STR[] = "month";
static const char YEAR_STR[] = "year";
static const char ISO_FORMAT_STR[] = "ISO_format";
static const char PROLEPTIC_GREGORIAN_STR[] = "proleptic-gregorian";
static const char REGULAR_360D_STR[] = "360d";
static const char REGULAR_365D_STR[] = "365d";

/// type for component, transient, and yac_xml_grid
typedef struct Yac_xml_element_info {
   char * name;
   int global_id;
} yac_xml_component, yac_xml_transient, yac_xml_grid;

/// enum for calendar
typedef enum Yac_xml_calendar {
	C_PROLEPTIC_GREGORIAN, C_REGULAR_360D, C_REGULAR_365D
} yac_xml_calendar;

// strings for error messages
static const char FILE_NOT_FOUND[] = "File %s could not be found.";
static const char FILE_NOT_PARSED[] = "Could not parse file %s";
static const char FILE_EMPTY[] = "File %s is empty.";
static const char XML_NOT_VALIDATING[] = "XML does not validate against schema.";
static const char SCHEMA_MALFORMED[] =
      "Schema cannot be loaded or is not well-formed";
static const char SCHEMA_NO_PARSER[] =
      "Unable to create parser context for schema";
static const char SCHEMA_INVALID[] = "Schema is not valid";
static const char SCHEMA_NO_VALIDATION[] =
      "Unable to create validation context for schema";
static const char STRING_NULL[] = "Passed string is NULL.";
static const char STRING_EMPTY[] = "Passed string is empty.";
static const char NULL_POINTER_COMPONENT[] = "Passed component pointer is NULL.";
static const char NULL_POINTER_TRANSIENT[] = "Passed transient pointer is NULL.";
static const char NULL_POINTER_GRID[] = "Passed grid pointer is NULL.";
static const char PARAMETER_NOT_CONTAINED[] =
      "Interpolation parameter no. %d is not contained in XML tree. \n";
static const char ATTRIBUTE_INDEX_OUT_OF_BOUNDS[] =
      "Invalid parameter: attribute index out of bounds.";
static const char ATTRIBUTE_NOT_FOUND[] = "Attribute called '%s' not found.";
static const char COMPONENT_NOT_CONTAINED[] =
      "Component no. %d is not contained in XML tree. \n";
static const char COMPONENT_INDEX_OUT_OF_BOUNDS[] =
      "Invalid parameter: component index out of bounds.";
static const char TRANSIENT_GRID_REF_NOT_CONTAINED[] =
      "transient_grid_ref no. %d is not contained in component no. %d. \n";
static const char TRANSIENT_GRID_REF_NOT_CONTAINED_IN_COMPONENT_WITH_ID[] =
      "transient_grid_ref no. %d is not contained in component with ID %d. \n";
static const char TRANSIENT_GRID_REF_INDEX_OUT_OF_BOUNDS[] =
      "Invalid parameter: transient_grid_ref index out of bounds.";
static const char TRANSIENT_NOT_CONTAINED[] =
      "Transient no. %d is not contained in XML tree. \n";
static const char TRANSIENT_INDEX_OUT_OF_BOUNDS[] =
      "Invalid parameter: transient index out of bounds.";
static const char GRID_NOT_CONTAINED[] =
      "Grid no. %d is not contained in XML tree. \n";
static const char GRID_INDEX_OUT_OF_BOUNDS[] =
      "Invalid parameter: grid index out of bounds.";
static const char COUPLE_NOT_CONTAINED[] =
      "Couple no. %d is not contained in XML tree. \n";
static const char COUPLE_INDEX_OUT_OF_BOUNDS[] =
      "Invalid parameter: couple index out of bounds.";
static const char TRANSIENT_COUPLE_NOT_CONTAINED[] =
      "Transient couple no. %d is not contained in couple no. %d in XML tree. \n";
static const char TRANSIENT_COUPLE_INDEX_OUT_OF_BOUNDS[] =
      "Invalid parameter: transient couple index out of bounds.";
static const char INTERPOLATION_NOT_CONTAINED[] =
      "Interpolation no. %d is not contained in XML tree. \n";
static const char INTERPOLATION_OUT_OF_BOUNDS[] =
      "Invalid parameter: interpolation index out of bound.";
static const char COMPONENT_ID_NOT_FOUND[] = "No component with ID %d found.";
static const char TRANSIENT_ID_NOT_FOUND[] = "No transient with ID %d found.";
static const char TRANSIENT_GRID_REF_ID_NOT_FOUND[] =
      "No transient_grid_ref element found with ID %d.";
static const char GRID_ID_NOT_FOUND[] = "No grid with ID %d found.";
static const char NUMERIC_VALUE_INVALID[] = "Value '%s' is not a numeric value.";

//* help function declarations ************************************************/

struct config_xml;

static int file_exists(const char * filename);

static int is_valid(const xmlDocPtr doc, const char * schema_filename);

static void check_string(const char * string, const int line);

static void check_component_pointer(const yac_xml_component * ptr, const int line);

static void check_transient_pointer(const yac_xml_transient * ptr, const int line);

static void check_grid_pointer(const yac_xml_grid * ptr, const int line);

static void check_component_parameter(
      struct config_xml * config, const int component_index, const int line);

static void check_component_parameters(
      struct config_xml * config, const int component_index,
      const int transient_grid_ref_index, const int line);

static void check_transient_grid_ref_index(
      struct config_xml * config, const int component_id,
      const int transient_grid_ref_index, const int line);

static void check_transient_grid_ref_id(xmlNodePtr transient_grid_ref_node,
      const int id, const int line);

static void check_transient_parameter(
      struct config_xml * config, size_t transient_index, const int line);

static void check_grid_parameter(
      struct config_xml * config, size_t grid_index, const int line);

static void check_couple_parameter(
      struct config_xml * config, size_t couple_index, const int line);

static void check_couple_parameters(
      struct config_xml * config, size_t couple_index,
      size_t transient_couple_index, const int line);

static void check_component_id(xmlNodePtr component_node, const int id,
      const int line);

static void check_transient_id(
      struct config_xml * config, const int transient_id, const int line);

static void check_grid_id(
      struct config_xml * config, const int grid_id, const int line);

static void check_numeric_value(const char * value, const int line);

static void error_message_invalid_component_reference_value(const int line);

static size_t get_number_of_transient_elements(const xmlNodePtr coupling);

static size_t get_number_of_grid_elements(const xmlNodePtr coupling);

static xmlNodePtr get_child_element_by_id_attribute(
      const xmlNodePtr parent_node, const int id_value);

static xmlNodePtr get_child_element_by_attribute(const xmlNodePtr node,
      const char * attribute_name, const char * attribute_value);

static int get_transient_couple_attribute_value(
      struct config_xml * config, const int couple_index,
      const int transient_couple_index, const char * attribute_name);

static xmlNodePtr get_component_node(
      struct config_xml * config, const int component_index);

static xmlNodePtr get_couple_node(
      struct config_xml * config, const int couple_index);

static xmlNodePtr get_transient_couple_node(
      struct config_xml * config, const int couple_index,
      const int transient_couple_index);

static xmlNodePtr get_interpolation_node(
      struct config_xml * config, size_t couple_index,
      size_t transient_couple_index, size_t interpolation_index);

static xmlNodePtr nth_node(xmlNodePtr parent_node, int n);

static xmlAttrPtr nth_attribute(xmlNodePtr parent_node, int n);

static xmlNodePtr get_node_by_name(xmlNodePtr parent_node, const char * name);

static enum Yac_xml_calendar calendar_enum_from_string(
    const char * calendar_str);

static int is_numeric(const char * s);

/******************************************************************************/

static void delete_xml(struct yac_couple_config * couple_config);
static size_t get_num_couples_xml(struct yac_couple_config * couple_config);
static size_t get_num_couple_transients_xml(
  struct yac_couple_config * couple_config, size_t couple_idx);
static void get_couple_component_ids_xml(
  struct yac_couple_config * couple_config, size_t couple_idx,
  int couple_component_ids[2]);
static int component_name_is_valid_xml(
  struct yac_couple_config * couple_config, char const * component_name);
static size_t get_num_components_xml(struct yac_couple_config * couple_config);
static int get_component_id_xml(
    struct yac_couple_config * couple_config, size_t component_index);
static const char * get_component_name_xml(
   struct yac_couple_config * couple_config, size_t component_index);
static const char * get_component_name_by_id_xml(
   struct yac_couple_config * couple_config, int component_id);
static int get_component_id_by_name_xml(
    struct yac_couple_config * couple_config, char const * component_name);
static struct yac_interp_stack_config get_interp_stack_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
static void get_transient_grid_names_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx,
  char const ** src_grid_name, char const ** tgt_grid_name);
static size_t get_transient_collection_size_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
static void get_transient_component_ids_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx,
  int * src_component_id, int * tgt_component_id);
static char const * get_transient_name_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
static int mapping_on_source_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
static enum yac_time_unit_type get_timestep_unit_xml(
  struct yac_couple_config * couple_conig);
static char const * get_coupling_period_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
static void get_source_timestep_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag);
static void get_target_timestep_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag);
static enum yac_reduction_type get_coupling_period_operation_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
static void set_datetime_xml(
  struct yac_couple_config * couple_config,
  char const * start, char const * end);
static char const * get_start_datetime_xml(
  struct yac_couple_config * couple_config);
static char const * get_end_datetime_xml(
  struct yac_couple_config * couple_config);
static int get_grid_id_by_name_xml(
  struct yac_couple_config * couple_config, char const * grid_name);
static int enforce_write_weight_file_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
static char const * get_weight_file_name_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
static int redirect_stdout_xml(struct yac_couple_config * couple_config);
static int contains_grid_name_xml(
  struct yac_couple_config * couple_config, char const * grid_name);
static int get_transient_id_by_transient_name_xml(
  struct yac_couple_config * couple_config, char const * transient_name);
static int transient_config_is_valid_xml(
  struct yac_couple_config * couple_config,
  int component_id, int grid_id, int transient_id);

static struct yac_couple_config_vtable
  couple_config_xml_vtable = {
    .delete = delete_xml,
    .get_num_couples = get_num_couples_xml,
    .get_num_couple_transients = get_num_couple_transients_xml,
    .get_couple_component_ids = get_couple_component_ids_xml,
    .component_name_is_valid = component_name_is_valid_xml,
    .get_num_components = get_num_components_xml,
    .get_component_id = get_component_id_xml,
    .get_component_name = get_component_name_xml,
    .get_component_name_by_id = get_component_name_by_id_xml,
    .get_component_id_by_name = get_component_id_by_name_xml,
    .get_interp_stack = get_interp_stack_xml,
    .get_transient_grid_names = get_transient_grid_names_xml,
    .get_transient_collection_size = get_transient_collection_size_xml,
    .get_transient_component_ids = get_transient_component_ids_xml,
    .get_transient_name = get_transient_name_xml,
    .mapping_on_source = mapping_on_source_xml,
    .get_timestep_unit = get_timestep_unit_xml,
    .get_coupling_period = get_coupling_period_xml,
    .get_source_timestep = get_source_timestep_xml,
    .get_target_timestep = get_target_timestep_xml,
    .get_coupling_period_operation = get_coupling_period_operation_xml,
    .set_datetime = set_datetime_xml,
    .get_start_datetime = get_start_datetime_xml,
    .get_end_datetime = get_end_datetime_xml,
    .get_grid_id_by_name = get_grid_id_by_name_xml,
    .enforce_write_weight_file = enforce_write_weight_file_xml,
    .get_weight_file_name = get_weight_file_name_xml,
    .redirect_stdout = redirect_stdout_xml,
    .contains_grid_name = contains_grid_name_xml,
    .get_transient_id_by_transient_name =
      get_transient_id_by_transient_name_xml,
    .transient_config_is_valid = transient_config_is_valid_xml
  };

struct config_xml {

  struct yac_couple_config_vtable * vtable;

  //! holds the document tree
  xmlDocPtr document;

  //! holds the root element
  xmlNodePtr coupling;

  size_t no_of_components;
  size_t no_of_transients;
  size_t no_of_grids;
  size_t no_of_couples;
  size_t * no_of_transient_couples;

  char job_start_datetime[MAX_CALENDAR_STR_LEN];
  char job_end_datetime[MAX_CALENDAR_STR_LEN];
};

static size_t get_number_of_elements_of_name(
  xmlNodePtr parent_node, const char * name) {
   xmlNodePtr child = parent_node->children;
   int n = 0;
   while (child) {
      if (!xmlStrcmp(child->name, (const xmlChar *) name)) {
         ++n;
      }
      child = child->next;
   }
   return (size_t)n;
}

//* init and destroy **********************************************************/

static const char * get_start_date(struct config_xml * config) {
  xmlNodePtr dates_node = get_node_by_name(config->coupling, DATES);
  xmlNodePtr start_date_node = get_node_by_name(dates_node, START_DATE);
  char * start_date = (char *) start_date_node->children->content;
  return start_date;
}

static const char * get_end_date(struct config_xml * config) {
  xmlNodePtr dates_node = get_node_by_name(config->coupling, DATES);
  xmlNodePtr end_date_node = get_node_by_name(dates_node, END_DATE);
  char * end_date = (char *) end_date_node->children->content;
  return end_date;
}

struct yac_couple_config * yac_couple_config_xml_new(
  const char * xml_filename, const char * schema_filename) {

  struct config_xml * config = xmalloc(1 * sizeof(*config));

  config->vtable = &couple_config_xml_vtable;

  // error if file does not exist
  if (!file_exists(xml_filename)) {
    char message[100];
    snprintf(message, sizeof(message), FILE_NOT_FOUND, xml_filename);
    yac_internal_abort_message(message, __FILE__, __LINE__);
  }

  // parse the XML file
  config->document = xmlReadFile(xml_filename, UTF8, 0);

  // error if parsing was not successful
  if (config->document == NULL) {
    char message[100];
    snprintf(message, sizeof(message), FILE_NOT_PARSED, xml_filename);
    yac_internal_abort_message(message, __FILE__, __LINE__);
  }

  // validate XML against schema
  if (!is_valid(config->document, schema_filename)) {
    char message[100];
    snprintf(message, sizeof(message), XML_NOT_VALIDATING);
    yac_internal_abort_message(message, __FILE__, __LINE__);
  }
#ifdef YAC_VERBOSE_XML
  else
  fprintf(stdout, "XML %s validates against schema.\n", xml_filename);
#endif

  // initialize types
  config->coupling = xmlDocGetRootElement(config->document);

  // error if file was empty
  if (config->coupling == NULL) {
    char message[100];
    snprintf(message, sizeof(message), FILE_EMPTY, xml_filename);
    yac_internal_abort_message(message, __FILE__, __LINE__);
  }

  // init values
  config->no_of_components =
    get_number_of_elements_of_name(
      get_node_by_name(config->coupling, COMPONENTS), COMPONENT);
  config->no_of_transients =
    get_number_of_transient_elements(config->coupling);
  config->no_of_grids =
    get_number_of_grid_elements(config->coupling);
  config->no_of_couples =
    get_number_of_elements_of_name(
      get_node_by_name(config->coupling, COUPLES), COUPLE);
  config->no_of_transient_couples =
    xmalloc(
      config->no_of_couples * sizeof(*(config->no_of_transient_couples)));
  for (size_t i = 0; i < config->no_of_couples; ++i)
    config->no_of_transient_couples[i] =
      get_number_of_elements_of_name(
        get_couple_node(config, i), TRANSIENT_COUPLE);

#ifdef YAC_VERBOSE_XML
  fprintf(stdout, "XML parsed, contains %d components and %d couples. \n",
         (int)(config->no_of_components), (int)(config->no_of_couples));
#endif



  /* initialise start- and end dates with setting from xml.
  * This can be overwritten by calls to yac_cdef_datetime.
  */

  strcpy(config->job_start_datetime, get_start_date(config));
  strcpy(config->job_end_datetime, get_end_date(config));

  // destroy parser
  xmlCleanupParser();

  return (struct yac_couple_config *)config;
}

void yac_xml_free_xml_component(yac_xml_component * component) {
   free(component);
}

void yac_xml_free_xml_transient(yac_xml_transient * transient) {
   xmlFree((void *) transient->name);
   free(transient);
}

void yac_xml_free_xml_transients(yac_xml_transient * transients, const int n) {
   for (int i = 0; i < n; i++) xmlFree((void *) transients[i].name);
   free(transients);
}

void yac_xml_free_xml_grid(yac_xml_grid * grid) {
   xmlFree((void *) grid->name);
   free(grid);
}

void yac_xml_free_xml_grids(yac_xml_grid * grids, const int n) {
   for (int i = 0; i < n; i++) xmlFree((void *) grids[i].name);
   free(grids);
}

static void delete_xml(struct yac_couple_config * couple_config) {

  struct config_xml * config = (struct config_xml *)couple_config;

   if (config == NULL)
      yac_internal_abort_message(
         "ERROR(delete_xml): invalid config", __FILE__, __LINE__);

   if (config->document != NULL) xmlFreeDoc(config->document);
   free(config->no_of_transient_couples);
   free(config);

#ifdef YAC_VERBOSE_XML
   fprintf(stdout, "Successfully freed document tree.\n");
#endif
}

/******************************************************************************/


static size_t get_num_couples_xml(struct yac_couple_config * couple_config) {

  struct config_xml * config = (struct config_xml *)couple_config;

  return config->no_of_couples;
}


static size_t get_num_couple_transients_xml(
  struct yac_couple_config * couple_config, size_t couple_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameter(config, couple_idx, __LINE__);

  return config->no_of_transient_couples[couple_idx];
}

static int get_node_attribute_int(
  xmlNodePtr node, xmlChar const * attribute_name, int line) {

  char const * attribute_value =
    (char const *)xmlGetProp(node, attribute_name);

  check_numeric_value(attribute_value, __LINE__);
  int attribute_value_int = atoi(attribute_value);
  xmlFree((void*)attribute_value);
  return attribute_value_int;
}

static void get_couple_component_ids(
  struct config_xml * config, size_t couple_idx,
  int * first_component_id, int * second_component_id) {

  xmlNodePtr couple_node = get_couple_node(config, couple_idx);

  *first_component_id =
    get_node_attribute_int(
      get_node_by_name(couple_node, COMPONENT1),
      (const xmlChar *)COMPONENT_ID, __LINE__);
  *second_component_id =
    get_node_attribute_int(
      get_node_by_name(couple_node, COMPONENT2),
      (const xmlChar *)COMPONENT_ID, __LINE__);
}

static void get_couple_component_ids_xml(
  struct yac_couple_config * couple_config, size_t couple_idx,
  int couple_component_ids[2]) {

  struct config_xml * config = (struct config_xml *)couple_config;

  get_couple_component_ids(
    config, couple_idx, &(couple_component_ids[0]), &(couple_component_ids[1]));
}

static int component_name_is_valid_xml(
  struct yac_couple_config * couple_config, char const * component_name) {

  struct config_xml * config = (struct config_xml *)couple_config;

   // input string well-formed?
   if (component_name == NULL) {
      return 0;
   }
   if (strcmp(component_name, "") == 0) {
      return 0;
   }

   // get xml element with given component name
   xmlNodePtr components_node =
     get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr children = components_node->children;
   while (children) {
      if (!xmlStrcmp(children->name, (const xmlChar *) COMPONENT)) {
         xmlNodePtr name_node = get_node_by_name(children, NAME);
         if (!xmlStrcmp(name_node->children->content,
               (const xmlChar *) component_name)) {

            // found
            return 1;
         }
      }
      children = children->next;
   }

   // not found
   return 0;
}


static size_t get_num_components_xml(struct yac_couple_config * couple_config) {

  struct config_xml * config = (struct config_xml *)couple_config;

  return config->no_of_components;
}

static int get_component_id_xml(
  struct yac_couple_config * couple_config, size_t component_index) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_component_parameter(config, component_index, __LINE__);

  return
    get_node_attribute_int(
      get_component_node(config, component_index),
      (xmlChar const *)ID, __LINE__);
}

static const char * get_component_name_xml(
   struct yac_couple_config * couple_config, size_t component_index) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_component_parameter(config, component_index, __LINE__);

  xmlNodePtr component_node = get_component_node(config, component_index);
  xmlNodePtr name_node = get_node_by_name(component_node, NAME);
  return (const char *) name_node->children->content;
}

static const char * get_component_name_by_id_xml(
   struct yac_couple_config * couple_config, int component_id) {

  struct config_xml * config = (struct config_xml *)couple_config;

  xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
  xmlNodePtr component_node =
    get_child_element_by_id_attribute(components_node, component_id);
  check_component_id(component_node, component_id, __LINE__);
  xmlNodePtr name_node = get_node_by_name(component_node, NAME);
  return (const char *) name_node->children->content;
}

static int get_component_id_by_name_xml(
  struct yac_couple_config * couple_config, char const * component_name) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_string(component_name, __LINE__);

  xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
  xmlNodePtr children = components_node->children;
  char * id_value = NULL;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *) COMPONENT)) {
      xmlNodePtr name_node = get_node_by_name(children, NAME);
      if (!xmlStrcmp(name_node->children->content,
            (const xmlChar *) component_name)) {
        id_value = (char *) xmlGetProp(children, (const xmlChar *) ID);
        break;
      }
    }
    children = children->next;
  }
  if (id_value == NULL) return -1;

  check_numeric_value(id_value, __LINE__);
  int ret = atoi(id_value);
  xmlFree(id_value);
  return ret;
}

static size_t get_number_of_interpolations(
   struct config_xml * config, size_t couple_index,
   size_t transient_couple_index) {
   check_couple_parameters(
      config, couple_index, transient_couple_index, __LINE__);

   xmlNodePtr transient_couple_node =
      get_transient_couple_node(
         config, couple_index, transient_couple_index);
   xmlNodePtr interpolation_requirements_node =
      get_node_by_name( transient_couple_node, INTERPOLATION_REQUIREMENTS);
   return
     get_number_of_elements_of_name(
       interpolation_requirements_node, INTERPOLATION);
}

static enum yac_interpolation_list get_interpolation_method(
   struct config_xml * config, size_t couple_index,
   size_t transient_couple_index, size_t interpolation_index) {
   check_couple_parameters(
      config, couple_index, transient_couple_index, __LINE__);

   xmlNodePtr interpolation_node =
      get_interpolation_node(
         config, couple_index, transient_couple_index, interpolation_index);
   char * method_value = (char *) xmlGetProp(interpolation_node,
         (const xmlChar *) METHOD);
   char * interpolation_method = yac_verified_interpolation(method_value);
   xmlFree(method_value);
   return yac_interpolation_enum_from_string(interpolation_method);
}

static int interpolation_has_parameter(
   struct config_xml * config, size_t couple_index,
   size_t transient_couple_index, size_t interpolation_index,
   const char * parameter) {
   check_couple_parameters(
      config, couple_index, transient_couple_index, __LINE__);

   xmlNodePtr interpolation_node =
      get_interpolation_node(
         config, couple_index, transient_couple_index, interpolation_index);
   xmlChar * attr = xmlGetProp(interpolation_node, (const xmlChar *) parameter);
   if (attr != NULL) {
      xmlFree(attr);
      return 1; // has parameter
   }
   return 0; // does not have parameter
}

static const char * get_interpolation_parameter_value_string(
   struct config_xml * config, size_t couple_index,
   size_t transient_couple_index, size_t interpolation_index,
   const char * parameter) {
   check_couple_parameters(
      config, couple_index, transient_couple_index, __LINE__);

   xmlNodePtr interpolation_node =
      get_interpolation_node(
         config, couple_index, transient_couple_index, interpolation_index);
   xmlChar * attr = xmlGetProp(interpolation_node, (const xmlChar *) parameter);
   if (attr == NULL) {
      char message[100];
      snprintf(message, sizeof(message), ATTRIBUTE_NOT_FOUND, parameter);
      yac_internal_abort_message(message, __FILE__, __LINE__);
   }

   return (const char *) attr;
}

static int get_interpolation_parameter_value_int(
   struct config_xml * config, size_t couple_index,
   size_t transient_couple_index, size_t interpolation_index,
   const char * parameter) {
   const char * value =
      get_interpolation_parameter_value_string(
         config, couple_index, transient_couple_index,
         interpolation_index, parameter);
   check_numeric_value(value, __LINE__);
   int result = atoi(value);
   xmlFree((void*)value);
   return result;
}

static double get_interpolation_parameter_value_double(
   struct config_xml * config, size_t couple_index,
   size_t transient_couple_index, size_t interpolation_index,
   const char * parameter) {
   const char * value =
      get_interpolation_parameter_value_string(
         config, couple_index, transient_couple_index,
         interpolation_index, parameter);
   check_numeric_value(value, __LINE__);
   double result = atof(value);
   xmlFree((void*)value);
   return result;
}

static int bool_str_2_int(const char * bool_str) {

  int ret;

  if (!strcmp(bool_str, "true") ||
      !strcmp(bool_str, "True") ||
      !strcmp(bool_str, "TRUE")) {

    ret = 1;
  } else {
    ret = 0;
    if (!(!strcmp(bool_str, "false") ||
          !strcmp(bool_str, "False") ||
          !strcmp(bool_str, "FALSE")))
      yac_internal_abort_message(
        "ERROR(bool_str_2_int): invalid value boolean string",
        __FILE__, __LINE__);
  }
  return ret;
}

static struct yac_interp_stack_config get_interp_stack_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  struct yac_interp_stack_config interp_stack;

  interp_stack.size =
    get_number_of_interpolations(config, couple_idx, transient_idx);
  interp_stack.config =
    xcalloc(interp_stack.size, sizeof(*(interp_stack.config)));

  for (size_t i = 0; i < interp_stack.size; ++i) {

    interp_stack.config[i].general.type =
      get_interpolation_method(config, couple_idx, transient_idx, i);

    if (interp_stack.config[i].general.type == UNDEFINED)
      yac_internal_abort_message(
        "ERROR(get_interp_stack_xml): unsupported or "
        "undefined interpolation in xml file!", __FILE__, __LINE__ );

    switch ((int)(interp_stack.config[i].general.type)) {

      case (AVERAGE): {

        int partial_cov = 0;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "partial_coverage")) {

          const char * partial_cov_str =
            get_interpolation_parameter_value_string(
              config, couple_idx, transient_idx, i, "partial_coverage");
          partial_cov = bool_str_2_int(partial_cov_str);
          xmlFree((void*)partial_cov_str);
        }

        enum yac_interp_avg_weight_type reduction_type = AVG;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "weighted")) {

            const char * weighted_str =
              get_interpolation_parameter_value_string(
                config, couple_idx, transient_idx, i, "weighted");

            if (!strcmp(weighted_str, "distance_weighted") ||
                !strcmp(weighted_str, "DISTANCE_WEIGHTED")) {

                reduction_type = DIST;

            } else if (!strcmp(weighted_str, "arithmetic_average") ||
                       !strcmp(weighted_str, "ARITHMETIC_AVERAGE")) {

                reduction_type = AVG;

            } else if (!strcmp(weighted_str, "barycentric_coordinate") ||
                       !strcmp(weighted_str, "BARYCENTRIC_COORDINATE")) {

                reduction_type = BARY;
            } else {

              yac_internal_abort_message(
                "ERROR(get_interp_stack_xml): "
                "invalid \"weighted\" value for n-nearest_neighbor",
                __FILE__, __LINE__);
            }

            xmlFree((void*)weighted_str);
        }

        interp_stack.config[i].average.partial_coverage = partial_cov;
        interp_stack.config[i].average.reduction_type = reduction_type;
        break;
      }
      case (N_NEAREST_NEIGHBOR): {

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "n") == 0)
          yac_internal_abort_message(
            "ERROR(get_interp_stack_xml):  N_NEAREST_NEIGHBOR requires n!",
            __FILE__, __LINE__ );

        int nn =
          get_interpolation_parameter_value_int(
            config, couple_idx, transient_idx, i, "n" );

        enum yac_interp_nnn_weight_type reduction_type = NNN_AVG;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "weighted")) {

            const char * weighted_str =
              get_interpolation_parameter_value_string(
                config, couple_idx, transient_idx, i, "weighted");

            if (!strcmp(weighted_str, "distance_weighted") ||
                !strcmp(weighted_str, "DISTANCE_WEIGHTED")) {

                reduction_type = NNN_DIST;

            } else if (!strcmp(weighted_str, "gauss_weighted") ||
                       !strcmp(weighted_str, "GAUSS_WEIGHTED")) {

                reduction_type = NNN_GAUSS;

            } else if (!strcmp(weighted_str, "arithmetic_average") ||
                       !strcmp(weighted_str, "ARITHMETIC_AVERAGE")) {

                reduction_type = NNN_AVG;
            } else {

              yac_internal_abort_message(
                "ERROR(get_interp_stack_xml): "
                "invalid \"weighted\" value for n-nearest_neighbor",
                __FILE__, __LINE__);
            }

            xmlFree((void*)weighted_str);
        }

        double gauss_scale = -1;

        if (reduction_type == NNN_GAUSS) {
          if (interpolation_has_parameter(
                config, couple_idx, transient_idx, i, "gauss_scale")) {


          gauss_scale =
            get_interpolation_parameter_value_double(
              config, couple_idx, transient_idx, i, "gauss_scale");
          } else {
            gauss_scale = YAC_DEFAULT_GAUSS_SCALE;
          }
        }

        interp_stack.config[i].
          n_nearest_neighbor.config.data.gauss_scale = gauss_scale;
        interp_stack.config[i].
          n_nearest_neighbor.config.n = (size_t)nn;
        interp_stack.config[i].
          n_nearest_neighbor.config.type = reduction_type;
        break;
      }
      case (CONSERVATIVE): {
        int order = 1;
        int enforced_conserv = 0;
        int partial_coverage = 0;
        enum yac_interp_method_conserv_normalisation
          normalisation = CONSERV_DESTAREA;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "order" ) == 1)
           order =
             get_interpolation_parameter_value_int(
               config, couple_idx, transient_idx, i, "order");

        if ((order != 1) && (order != 2))
          yac_internal_abort_message(
            "ERROR(get_interp_stack_xml): invalid value for conservative "
            "remapping XML parameter order", __FILE__, __LINE__);

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "enforced_conservation")) {
          const char * enforced_conserv_str =
            get_interpolation_parameter_value_string(
              config, couple_idx, transient_idx, i, "enforced_conservation");
          if (!strcmp(enforced_conserv_str, "true") ||
              !strcmp(enforced_conserv_str, "True") ||
              !strcmp(enforced_conserv_str, "TRUE")) {

            enforced_conserv = 1;
          } else if (!(!strcmp(enforced_conserv_str, "false") ||
                       !strcmp(enforced_conserv_str, "False") ||
                       !strcmp(enforced_conserv_str, "FALSE"))) {

            yac_internal_abort_message(
              "ERROR(get_interp_stack_xml): invalid value for conservative "
              "remapping XML parameter enforced_conservation",
              __FILE__, __LINE__);
          }

          xmlFree((void*)enforced_conserv_str);
        }

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "partial_coverage")) {

          const char * partial_cov_str =
            get_interpolation_parameter_value_string(
              config, couple_idx, transient_idx, i, "partial_coverage");

          if (!strcmp(partial_cov_str, "true") ||
              !strcmp(partial_cov_str, "True") ||
              !strcmp(partial_cov_str, "TRUE")) {

            partial_coverage = 1;
          } else if (!(!strcmp(partial_cov_str, "false") ||
                       !strcmp(partial_cov_str, "False") ||
                       !strcmp(partial_cov_str, "FALSE"))) {

            yac_internal_abort_message(
              "ERROR(get_interp_stack_xml): invalid value for conservative "
              "remapping XML parameter partial_coverage", __FILE__, __LINE__);
          }

          xmlFree((void*)partial_cov_str);
        }

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "normalisation")) {

          const char * normalisation_str =
            get_interpolation_parameter_value_string(
              config, couple_idx, transient_idx, i, "normalisation");

          if (!strcmp(normalisation_str, "fracarea") ||
              !strcmp(normalisation_str, "FRACAREA")) {

            normalisation = CONSERV_FRACAREA;

          } else if (!(!strcmp(normalisation_str, "destarea") ||
                       !strcmp(normalisation_str, "DESTAREA"))) {

            normalisation = CONSERV_DESTAREA;

          }

          xmlFree((void*)normalisation_str);
        }

        interp_stack.config[i]
          .conservative.order = order;
        interp_stack.config[i]
          .conservative.enforced_conserv = enforced_conserv;
        interp_stack.config[i]
          .conservative.partial_coverage = partial_coverage;
        interp_stack.config[i]
          .conservative.normalisation = normalisation;
        break;
      }
      case (SOURCE_TO_TARGET_MAP):
      {

        double spread_distance;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "spread_distance")) {

            spread_distance =
              get_interpolation_parameter_value_double(
                config, couple_idx, transient_idx, i, "spread_distance");

            if ((spread_distance < 0.0) || (spread_distance > 90.0))
              yac_internal_abort_message(
                "ERROR(get_interp_stack_xml): invalid spread_distance "
                "(has to be >= 0 and <= 90", __FILE__, __LINE__);

            spread_distance *= YAC_RAD;

        } else {
            spread_distance = YAC_DEFAULT_SPREAD_DISTANCE;
        }

        enum yac_interp_spmap_weight_type weight_type = SPMAP_AVG;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "weighted")) {

            const char * weighted_str =
              get_interpolation_parameter_value_string(
                config, couple_idx, transient_idx, i, "weighted");

            if (!strcmp(weighted_str, "distance_weighted") ||
                !strcmp(weighted_str, "DISTANCE_WEIGHTED")) {

                weight_type = SPMAP_DIST;

            } else if (!strcmp(weighted_str, "arithmetic_average") ||
                       !strcmp(weighted_str, "ARITHMETIC_AVERAGE")) {

                weight_type = SPMAP_AVG;
            } else {

              yac_internal_abort_message(
                "ERROR(get_interp_stack_xml): "
                "invalid \"weighted\" value for Soure-Point-Mapping",
                __FILE__, __LINE__);
            }

            xmlFree((void*)weighted_str);
        }

        interp_stack.config[i]
          .spmap.spread_distance = spread_distance;
        interp_stack.config[i]
          .spmap.weight_type = weight_type;
        break;
      }
      case (FIXED_VALUE):
      {
        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "user_value" ) == 0)
          yac_internal_abort_message(
            "ERROR(get_interp_stack_xml): start_search: FIXED_VALUE "
            "requires a value defined by the user!", __FILE__, __LINE__);

        interp_stack.config[i].fixed.value =
          get_interpolation_parameter_value_double(
            config, couple_idx, transient_idx, i, "user_value" );
        break;
      }
      case (USER_FILE):
      {

        // get the filename containing the weights

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "filename" ) == 0)
          yac_internal_abort_message(
            "ERROR(get_interp_stack_xml): "
            "USER_FILE requires a filename containing "
            "weights defined by the user!", __FILE__, __LINE__);

        char const * filename =
          get_interpolation_parameter_value_string(
            config, couple_idx, transient_idx, i, "filename" );

        if (strlen(filename) + 1 > MAX_FILE_NAME_LENGTH)
          yac_internal_abort_message(
            "ERROR(get_interp_stack_xml): USER_FILE filename is too long!",
            __FILE__, __LINE__);
        strcpy(interp_stack.config[i].user_file.filename, filename);

        xmlFree((void*)filename);

        interp_stack.config[i].user_file.io_proc_step = -1;

        char const * src_grid_name, * tgt_grid_name;
        get_transient_grid_names_xml(
          couple_config, couple_idx, transient_idx,
          &src_grid_name, &tgt_grid_name);
        strcpy(interp_stack.config[i].user_file.src_grid_name, src_grid_name);
        strcpy(interp_stack.config[i].user_file.tgt_grid_name, tgt_grid_name);
        xmlFree((void*)src_grid_name);
        xmlFree((void*)tgt_grid_name);

        break;
      }
      case (CHECK):
      {
        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "constructor_key") != 0) {

          char const * constructor_key =
            get_interpolation_parameter_value_string(
              config, couple_idx, transient_idx, i, "constructor_key");

          if (strlen(constructor_key) + 1 > MAX_ROUTINE_NAME_LENGTH)
            yac_internal_abort_message(
              "ERROR(get_interp_stack_xml): CHECK constructor_key is too long!",
              __FILE__, __LINE__);
          strcpy(interp_stack.config[i].
                   check.constructor_key, constructor_key);

          xmlFree((void*)constructor_key);
        }

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "do_search_key") != 0) {

          char const * do_search_key =
            get_interpolation_parameter_value_string(
              config, couple_idx, transient_idx, i, "do_search_key");

          if (strlen(do_search_key) + 1 > MAX_ROUTINE_NAME_LENGTH)
            yac_internal_abort_message(
              "ERROR(get_interp_stack_xml): CHECK do_search_key is too long!",
              __FILE__, __LINE__);
          strcpy(interp_stack.config[i].
                   check.do_search_key, do_search_key);

          xmlFree((void*)do_search_key);
        }

        break;
      }
      case (BERNSTEIN_BEZIER):
      {
        break;
      }
      case (RADIAL_BASIS_FUNCTION):
      {

        int nn;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "n")) {
          nn =
            get_interpolation_parameter_value_int(
              config, couple_idx, transient_idx, i, "n" );
        } else {
          nn = 9;
        }

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "rbf_kernel")) {

            const char * weighted_str =
              get_interpolation_parameter_value_string(
                config, couple_idx, transient_idx, i, "rbf_kernel");

            if (!strcmp(weighted_str, "gauss_kernel") &&
                !strcmp(weighted_str, "GAUSS_KERNEL")) {

              yac_internal_abort_message(
                "ERROR(get_interp_stack_xml): invalid value for RBF XML "
                "parameter rbf_kernel", __FILE__, __LINE__);
            }

            xmlFree((void*)weighted_str);
        }

        double rbf_scale;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "rbf_scale")) {

            rbf_scale =
              get_interpolation_parameter_value_double(
                config, couple_idx, transient_idx, i, "rbf_scale");
        } else {
            rbf_scale = YAC_DEFAULT_RBF_SCALE;
        }

        interp_stack.config[i].
          radial_basis_function.config.data.rbf_scale = rbf_scale;
        interp_stack.config[i].
          radial_basis_function.config.n = (size_t)nn;
        interp_stack.config[i].
          n_nearest_neighbor.config.type = NNN_RBF;
        break;
      }
      case (CREEP):
      {

        int creep_distance;

        if (interpolation_has_parameter(
              config, couple_idx, transient_idx, i, "creep_distance" )) {
           creep_distance =
             get_interpolation_parameter_value_int(
               config, couple_idx, transient_idx, i, "creep_distance" );

        } else {
            creep_distance = YAC_DEFAULT_CREEP_DISTANCE;
        }

        interp_stack.config[i].creep.creep_distance = creep_distance;
        break;
      }
      default:
        yac_internal_abort_message(
          "ERROR(get_interp_stack_xml): start_search: unknown interpolation!",
          __FILE__, __LINE__ );
    };
  }

  return interp_stack;
}

static char const * get_grid_name_by_grid_id(
   struct config_xml * config, int grid_id) {
   check_grid_id(config, grid_id, __LINE__);

   xmlNodePtr grids_node = get_node_by_name(config->coupling, GRIDS);
   xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
         grid_id);
   return (const char *) xmlGetProp(grid_node, (const xmlChar *) ALIAS_NAME);
}

static int yac_xml_get_grid_id_by_transient_grid_ref_id_by_component_id(
  struct config_xml * config, const int component_id,
  const int transient_grid_ref_id) {

   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);

   xmlNodePtr transient_grid_refs_node =
      get_node_by_name(component_node, TRANSIENT_GRID_REFS);
   xmlNodePtr transient_grid_ref_node = get_child_element_by_id_attribute(
         transient_grid_refs_node, transient_grid_ref_id);
   check_transient_grid_ref_id(transient_grid_ref_node, transient_grid_ref_id,
         __LINE__);

   char * id_value = (char *) xmlGetProp(transient_grid_ref_node,
         (const xmlChar *) GRID_REF);
   check_numeric_value(id_value, __LINE__);
   int id = atoi(id_value);
   xmlFree(id_value);
   return id;
}

static char const * get_grid_name_by_transient_grid_ref_id_by_component_id(
  struct config_xml * config, int component_id, int transient_grid_ref) {

  char const * grid_name =
    get_grid_name_by_grid_id(
      config,
      yac_xml_get_grid_id_by_transient_grid_ref_id_by_component_id(
        config, component_id, transient_grid_ref));
  if (strlen(grid_name) + 1 > MAX_FILE_NAME_LENGTH)
    yac_internal_abort_message(
      "ERROR(get_grid_name_by_transient_grid_ref_id_by_component_id): "
      "grid name is too long!", __FILE__, __LINE__);
  return grid_name;
}

static void get_transient_grid_ref_ids(
   struct config_xml * config, size_t couple_idx, size_t transient_idx,
   int * src_transient_grid_ref, int * tgt_transient_grid_ref) {
   check_couple_parameters(
      config, couple_idx, transient_idx, __LINE__);

   xmlNodePtr transient_couple_node =
      get_transient_couple_node(config, couple_idx, transient_idx);
  *src_transient_grid_ref =
    get_node_attribute_int(
      get_node_by_name(transient_couple_node, SOURCE),
      (xmlChar const *)TRANSIENT_GRID_REF, __LINE__);
  *tgt_transient_grid_ref =
    get_node_attribute_int(
      get_node_by_name(transient_couple_node, TARGET),
      (xmlChar const *)TRANSIENT_GRID_REF, __LINE__);
}

static void get_transient_grid_names_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx,
  char const ** src_grid_name, char const ** tgt_grid_name) {

  struct config_xml * config = (struct config_xml *)couple_config;

  int src_transient_grid_ref, tgt_transient_grid_ref;
  get_transient_grid_ref_ids(
    config, couple_idx, transient_idx,
    &src_transient_grid_ref, &tgt_transient_grid_ref);
  int src_comp_id, tgt_comp_id;
  get_transient_component_ids_xml(
    couple_config, couple_idx, transient_idx, &src_comp_id, &tgt_comp_id);

  *src_grid_name =
    get_grid_name_by_transient_grid_ref_id_by_component_id(
      config, src_comp_id, src_transient_grid_ref);

  *tgt_grid_name =
    get_grid_name_by_transient_grid_ref_id_by_component_id(
      config, tgt_comp_id, tgt_transient_grid_ref);
}

static size_t get_transient_collection_size(
  struct config_xml * config, int component_id, int transient_grid_ref_id) {

  xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
  xmlNodePtr component_node = get_child_element_by_id_attribute(
      components_node, component_id);
  check_component_id(component_node, component_id, __LINE__);

  xmlNodePtr transient_grid_refs_node =
     get_node_by_name(component_node, TRANSIENT_GRID_REFS);
  xmlNodePtr transient_grid_ref_node = get_child_element_by_id_attribute(
      transient_grid_refs_node, transient_grid_ref_id);
  check_transient_grid_ref_id(transient_grid_ref_node, transient_grid_ref_id,
      __LINE__);

  return
    (size_t)get_node_attribute_int(
      transient_grid_ref_node, (xmlChar const *)COLLECTION_SIZE, __LINE__);
}

static size_t get_transient_collection_size_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  int src_transient_grid_ref, tgt_transient_grid_ref;
  get_transient_grid_ref_ids(
    config, couple_idx, transient_idx,
    &src_transient_grid_ref, &tgt_transient_grid_ref);
  int src_comp_id, tgt_comp_id;
  get_transient_component_ids_xml(
    couple_config, couple_idx, transient_idx, &src_comp_id, &tgt_comp_id);

  size_t src_collection_size =
    get_transient_collection_size(
      config, src_comp_id, src_transient_grid_ref);
  size_t tgt_collection_size =
    get_transient_collection_size(
      config, tgt_comp_id, tgt_transient_grid_ref);
  if (src_collection_size != tgt_collection_size)
    yac_internal_abort_message(
      "ERROR(get_transient_collection_size_xml): collection sizes missmatch "
      "between source and target component", __FILE__, __LINE__);
  return src_collection_size;
}

static void get_transient_component_ids_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx,
  int * src_component_id, int * tgt_component_id) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameters(config, couple_idx, transient_idx, __LINE__);

  int source_local_id =
    get_node_attribute_int(
      get_node_by_name(
        get_transient_couple_node(config, couple_idx, transient_idx), SOURCE),
      (const xmlChar *)COMPONENT_REF, __LINE__);

  int global_component_id;
  switch (source_local_id) {
  case (1):
      get_couple_component_ids(
        config, couple_idx, src_component_id, tgt_component_id);
      break;
  case (2):
      get_couple_component_ids(
        config, couple_idx, tgt_component_id, src_component_id);
      break;
  default:
      error_message_invalid_component_reference_value(__LINE__);
      *src_component_id = -1;
      *tgt_component_id = -1;
      break;
  }
}

static char const * get_transient_name_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameters(config, couple_idx, transient_idx, __LINE__);

  int transient_id =
    get_transient_couple_attribute_value(
      config, couple_idx, transient_idx, TRANSIENT_ID);

  xmlNodePtr transients_node = get_node_by_name(config->coupling, TRANSIENTS);
  xmlNodePtr transient_node =
    get_child_element_by_id_attribute(transients_node, transient_id);
  char const * temp_transient_name =
    (const char *)xmlGetProp(
      transient_node, (const xmlChar *) TRANSIENT_STANDARD_NAME);
  size_t len = strlen(temp_transient_name) + 1;
  char * transient_name = xmalloc(len);
  strncpy(transient_name, temp_transient_name, len);
  xmlFree((void*)temp_transient_name);
  return transient_name;
}

static int mapping_on_source_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameters(config, couple_idx, transient_idx, __LINE__);

  xmlNodePtr mapping_on_source_node =
    get_node_by_name(
      get_transient_couple_node(
        config, couple_idx, transient_idx), MAPPING_ON_SOURCE);

  return
    ((mapping_on_source_node == NULL) ||
     !xmlStrcmp(
       mapping_on_source_node->children->content, (const xmlChar *) TRUE_STR));
}

static enum yac_time_unit_type get_timestep_unit_xml(
  struct yac_couple_config * couple_config) {

  struct config_xml * config = (struct config_xml *)couple_config;

  xmlNodePtr timestep_unit_node =
    get_node_by_name(config->coupling, TIMESTEP_UNIT);
  char * timestep_unit_str = (char *) timestep_unit_node->children->content;

   if      (!strcmp(timestep_unit_str, MILLISECOND_STR)) return C_MILLISECOND;
   else if (!strcmp(timestep_unit_str, SECOND_STR))      return C_SECOND;
   else if (!strcmp(timestep_unit_str, MINUTE_STR))      return C_MINUTE;
   else if (!strcmp(timestep_unit_str, HOUR_STR))        return C_HOUR;
   else if (!strcmp(timestep_unit_str, DAY_STR))         return C_DAY;
   else if (!strcmp(timestep_unit_str, MONTH_STR))       return C_MONTH;
   else if (!strcmp(timestep_unit_str, YEAR_STR))        return C_YEAR;
   else if (!strcmp(timestep_unit_str, ISO_FORMAT_STR))  return C_ISO_FORMAT;

  char message[128];
  snprintf(
    message, sizeof(message), "Unsupported time unit '%s'.",
    timestep_unit_str);
  yac_internal_abort_message(message, __FILE__, __LINE__);
  return 0;
}

static char const * get_coupling_period_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameters(config, couple_idx, transient_idx, __LINE__);

  xmlNodePtr coupling_period_node =
    get_node_by_name(
      get_node_by_name(
        get_transient_couple_node(config, couple_idx, transient_idx),
        TIMESTEP),
      COUPLING_PERIOD);
  char const * value = (char const *)coupling_period_node->children->content;

  if (value == NULL)
    yac_internal_abort_message(
      "ERROR(get_coupling_period_xml): no coupling period", __FILE__, __LINE__);
  return value;
}

static void get_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag,
  char const * WHOSE, char const * WHOSE_TIMELAG) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameters(config, couple_idx, transient_idx, __LINE__);

  xmlNodePtr transient_couple_node =
    get_transient_couple_node(config, couple_idx, transient_idx);
  xmlNodePtr timestep_node =
    get_node_by_name(transient_couple_node, TIMESTEP);
  xmlNodePtr whose_node = get_node_by_name(timestep_node, WHOSE);
  *timestep = (char *)whose_node->children->content;

  xmlNodePtr lag_node = get_node_by_name(timestep_node, WHOSE_TIMELAG);
  char * lag_value = (char *) lag_node->children->content;
  check_numeric_value(lag_value, __LINE__);
  *lag = atoi(lag_value);
}

static void get_source_timestep_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag) {

  get_timestep(
    couple_config, couple_idx, transient_idx, timestep, lag,
    SOURCE, SOURCE_TIMELAG);
}

static void get_target_timestep_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag) {

  get_timestep(
    couple_config, couple_idx, transient_idx, timestep, lag,
    TARGET, TARGET_TIMELAG);
}

static enum yac_reduction_type get_coupling_period_operation_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameters(config, couple_idx, transient_idx, __LINE__);

  xmlNodePtr transient_couple_node =
    get_transient_couple_node(config, couple_idx, transient_idx);
  xmlNodePtr timestep_node =
    get_node_by_name(transient_couple_node, TIMESTEP);
  xmlNodePtr coupling_period_node =
    get_node_by_name(timestep_node, COUPLING_PERIOD);
  char * operation_str =
    (char *)xmlGetProp(coupling_period_node, (const xmlChar *) OPERATION);
  enum yac_reduction_type reduction_type;

  if      (!strcmp(operation_str, ACCUMULATE_STR)) reduction_type = ACCUMULATE;
  else if (!strcmp(operation_str, AVERAGE_STR))    reduction_type = TIME_AVERAGE;
  else                                             reduction_type = INSTANT;
  xmlFree((void*)operation_str);
  return reduction_type;
}

static void set_datetime_xml(
  struct yac_couple_config * couple_config,
  char const * start, char const * end) {

  struct config_xml * config = (struct config_xml *)couple_config;

  if ( start == NULL || strlen(start) == 0 )
      strcpy (config->job_start_datetime, get_start_date(config));
  else strcpy (config->job_start_datetime, start);

  if ( end == NULL || strlen(end) == 0 )
       strcpy (config->job_end_datetime, get_end_date(config));
  else strcpy (config->job_end_datetime, end );
}

static char const * get_start_datetime_xml(
  struct yac_couple_config * couple_config) {

  struct config_xml * config = (struct config_xml *)couple_config;

  return config->job_start_datetime;
}

static char const * get_end_datetime_xml(
  struct yac_couple_config * couple_config) {

  struct config_xml * config = (struct config_xml *)couple_config;

  return config->job_end_datetime;
}

static int get_grid_id_by_name_xml(
  struct yac_couple_config * couple_config, char const * grid_name) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_string(grid_name, __LINE__);

  xmlNodePtr grids_node = get_node_by_name(config->coupling, GRIDS);
  xmlNodePtr children = grids_node->children;
  char * id_value = NULL;
  while (children) {
    if (!xmlStrcmp(children->name, (const xmlChar *) GRID)) {
      char * child_grid_name =
        (char *) xmlGetProp(children, (const xmlChar *) ALIAS_NAME);
      if (!xmlStrcmp((const xmlChar *)child_grid_name,
                     (const xmlChar *) grid_name)) {
        id_value = (char *) xmlGetProp(children, (const xmlChar *) ID);
        xmlFree(child_grid_name);
        break;
      }
      xmlFree(child_grid_name);
    }
    children = children->next;
  }
  if (id_value == NULL) {
    yac_internal_abort_message(
      "ERROR(get_grid_id_by_name_xml): invalid grid name", __FILE__, __LINE__);
    return -1;
  }

  check_numeric_value(id_value, __LINE__);
  int ret = atoi(id_value);
  xmlFree(id_value);
  return ret;
}

static int enforce_write_weight_file_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameters(config, couple_idx, transient_idx, __LINE__);

  xmlNodePtr transient_couple_node =
    get_transient_couple_node(config, couple_idx, transient_idx);
  xmlNodePtr enforce_write_weight_file_node =
    get_node_by_name(transient_couple_node, ENFORCE_WRITE_WEIGHT_FILE);

  return
    !xmlStrcmp(
       enforce_write_weight_file_node->children->content,
       (const xmlChar *)TRUE_STR);
}

static char const * get_weight_file_name_xml(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_couple_parameters(config, couple_idx, transient_idx, __LINE__);

  xmlNodePtr transient_couple_node =
    get_transient_couple_node(config, couple_idx, transient_idx);
  xmlNodePtr enforce_write_weight_file_node =
    get_node_by_name(transient_couple_node, ENFORCE_WRITE_WEIGHT_FILE);
  xmlChar * attr =
    xmlGetProp(enforce_write_weight_file_node, (const xmlChar *) "filename");
  if (attr == NULL) {
    char message[100];
    snprintf(message, sizeof(message), ATTRIBUTE_NOT_FOUND, "filename");
    yac_internal_abort_message(message, __FILE__, __LINE__);
  }

  return (const char *) attr;
}

static int redirect_stdout_xml(struct yac_couple_config * couple_config) {

  struct config_xml * config = (struct config_xml *)couple_config;

  xmlNodePtr redirect_node = get_node_by_name(config->coupling, REDIRECT);

  if (redirect_node == NULL) return 0;

  char * value =
    (char *) xmlGetProp(redirect_node, (const xmlChar *)REDIRECT_STDOUT);

  int redirect = !xmlStrcmp((const xmlChar *)value, (const xmlChar *)TRUE_STR);

  if (redirect) {

    xmlFree(value);

    value =
      (char *) xmlGetProp(redirect_node, (const xmlChar *)REDIRECT_OF_ROOT);

    // increment only if redirect of all processes is requested
    redirect += !xmlStrcmp((const xmlChar *)value, (const xmlChar *)FALSE_STR);
  }

  xmlFree(value);

  return redirect;
}

static int contains_grid_name_xml(
  struct yac_couple_config * couple_config, char const * grid_name) {

  struct config_xml * config = (struct config_xml *)couple_config;

  // input string well-formed?
  if ((grid_name == NULL) || (strcmp(grid_name, "") == 0)) return 0;

  // get xml element with given grid name
  xmlNodePtr grids_node = get_node_by_name(config->coupling, GRIDS);
  xmlNodePtr grid_node =
    get_child_element_by_attribute(grids_node, ALIAS_NAME, grid_name);

  return (grid_node != NULL);
}

static int get_transient_id_by_transient_name_xml(
  struct yac_couple_config * couple_config, char const * transient_name) {

  struct config_xml * config = (struct config_xml *)couple_config;

  check_string(transient_name, __LINE__);

  xmlNodePtr transients_node = get_node_by_name(config->coupling, TRANSIENTS);
  xmlNodePtr transient_node =
    get_child_element_by_attribute(
      transients_node, TRANSIENT_STANDARD_NAME, transient_name);

  if (transient_node == NULL) return -1;

  return get_node_attribute_int(transient_node, (const xmlChar *) ID, __LINE__);
}

static int transient_config_is_valid_xml(
  struct yac_couple_config * couple_config,
  int component_id, int grid_id, int transient_id) {

  struct config_xml * config = (struct config_xml *)couple_config;

  char grid_id_str[64];
  char transient_id_str[64];
  snprintf(grid_id_str, sizeof(grid_id_str), "%d", grid_id);
  snprintf(transient_id_str, sizeof(transient_id_str), "%d", transient_id);

  xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
  xmlNodePtr component_node =
    get_child_element_by_id_attribute(components_node, component_id);
  check_component_id(component_node, component_id, __LINE__);
  xmlNodePtr transient_grid_refs_node =
    get_node_by_name(component_node, TRANSIENT_GRID_REFS);
  xmlNodePtr transient_grid_ref_node = transient_grid_refs_node->children;

  int found = 0;
  while (!found && transient_grid_ref_node) {
    if (transient_grid_ref_node->type != XML_ELEMENT_NODE) {
       transient_grid_ref_node = transient_grid_ref_node->next;
       continue;
    }
    char * curr_grid_id_str =
      (char *)xmlGetProp(
        transient_grid_ref_node, (const xmlChar *) GRID_REF);
    char * curr_transient_id_str =
      (char *)xmlGetProp(
        transient_grid_ref_node, (const xmlChar *) TRANSIENT_REF);

    found =
      (curr_grid_id_str != NULL) && (curr_transient_id_str != NULL) &&
      (!strcmp(grid_id_str, curr_grid_id_str)) &&
      (!strcmp(transient_id_str, curr_transient_id_str));

    xmlFree(curr_transient_id_str);
    xmlFree(curr_grid_id_str);

    transient_grid_ref_node = transient_grid_ref_node->next;
  }
  return found;
}

//* interface functions for \<components\> ************************************/

int yac_xml_component_id_exists_in_xml(
   struct config_xml * config, const int component_id) {

   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   if (component_node != NULL) {
      return 1;
   }
   return 0;
}

void yac_xml_get_component(
   struct config_xml * config, const int component_index,
   yac_xml_component * component) {
   check_component_parameter(config, component_index, __LINE__);
   check_component_pointer(component, __LINE__);

   xmlNodePtr component_node = get_component_node(config, component_index);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   char * id_value = (char *) xmlGetProp(component_node, (const xmlChar *) ID);

   check_numeric_value(id_value, __LINE__);
   component->name = (char *) name_node->children->content;
   component->global_id = atoi(id_value);

   xmlFree(id_value);
}

void yac_xml_get_component_by_component_id(
   struct config_xml * config, const int component_id,
   yac_xml_component * component) {
   check_component_pointer(component, __LINE__);

   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   char * id_value = (char *) xmlGetProp(component_node, (const xmlChar *) ID);

   check_numeric_value(id_value, __LINE__);
   component->name = (char *) name_node->children->content;
   component->global_id = atoi(id_value);

   xmlFree(id_value);
}

void yac_xml_get_component_by_component_name(
   struct config_xml * config, const char * component_name,
   yac_xml_component * component) {
   check_string(component_name, __LINE__);
   check_component_pointer(component, __LINE__);

   int id =
    get_component_id_by_name_xml(
      (struct yac_couple_config*)config, component_name);
   yac_xml_get_component_by_component_id(config, id, component);
}

const char * yac_xml_get_component_model(
   struct config_xml * config, const int component_index) {
   check_component_parameter(config, component_index, __LINE__);

   xmlNodePtr component_node = get_component_node(config, component_index);
   xmlNodePtr model_node = get_node_by_name(component_node, MODEL);
   return (const char *) model_node->children->content;
}

const char * yac_xml_get_component_model_by_component_id(
      struct config_xml * config, const int component_id) {

   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr name_node = get_node_by_name(component_node, MODEL);
   return (const char *) name_node->children->content;
}

const char * yac_xml_get_component_simulated(
      struct config_xml * config, const int component_index) {
   check_component_parameter(config, component_index, __LINE__);

   xmlNodePtr component_node = get_component_node(config, component_index);
   xmlNodePtr simulated_node = get_node_by_name(component_node, SIMULATED);
   return (const char *) simulated_node->children->content;
}

const char * yac_xml_get_component_simulated_by_component_id(
      struct config_xml * config, const int component_id) {

   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr simulated_node = get_node_by_name(component_node, SIMULATED);
   return (const char *) simulated_node->children->content;
}

int yac_xml_get_number_of_transient_grid_refs(
   struct config_xml * config, const int component_index) {
   check_component_parameter(config, component_index, __LINE__);

   xmlNodePtr component_node = get_component_node(config, component_index);
   xmlNodePtr transient_grid_refs_node =
      get_node_by_name(component_node, TRANSIENT_GRID_REFS);
   return
      get_number_of_elements_of_name(
         transient_grid_refs_node, TRANSIENT_GRID_REF);
}

int yac_xml_get_number_of_transient_grid_refs_by_component_id(
      struct config_xml * config, const int component_id) {

   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);

   xmlNodePtr transient_grid_refs_node =
      get_node_by_name(component_node, TRANSIENT_GRID_REFS);
   return
      get_number_of_elements_of_name(
         transient_grid_refs_node, TRANSIENT_GRID_REF);
}

int yac_xml_get_transient_grid_ref_id(
   struct config_xml * config, const int component_index,
   const int transient_grid_ref_index) {
   check_component_parameters(
      config, component_index, transient_grid_ref_index, __LINE__);

   xmlNodePtr component_node = get_component_node(config, component_index);
   xmlNodePtr transient_grid_refs_node =
      get_node_by_name(component_node, TRANSIENT_GRID_REFS);
   xmlNodePtr transient_grid_ref_node = nth_node(transient_grid_refs_node,
         transient_grid_ref_index);
   char * id_value = (char *) xmlGetProp(transient_grid_ref_node,
         (const xmlChar *) ID);
   check_numeric_value(id_value, __LINE__);
   int id = atoi(id_value);
   xmlFree(id_value);
   return id;
}

int yac_xml_get_transient_grid_ref_id_by_component_id(
   struct config_xml * config, const int component_id,
   const int transient_grid_ref_index) {

   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   check_transient_grid_ref_index(
      config, component_id, transient_grid_ref_index, __LINE__);

   xmlNodePtr transient_grid_refs_node =
      get_node_by_name(component_node, TRANSIENT_GRID_REFS);
   xmlNodePtr transient_grid_ref_node = nth_node(transient_grid_refs_node,
         transient_grid_ref_index);
   char * id_value = (char *) xmlGetProp(transient_grid_ref_node,
         (const xmlChar *) ID);
   check_numeric_value(id_value, __LINE__);
   int id = atoi(id_value);
   xmlFree(id_value);
   return id;
}

int yac_xml_get_transient_id_by_transient_grid_ref_id(
   struct config_xml * config, const int component_index,
   const int transient_grid_ref_id) {
   check_component_parameter(config, component_index, __LINE__);

   xmlNodePtr component_node = get_component_node(config, component_index);
   xmlNodePtr transient_grid_refs_node =
      get_node_by_name(component_node, TRANSIENT_GRID_REFS);
   xmlNodePtr transient_grid_ref_node =
         get_child_element_by_id_attribute(transient_grid_refs_node,
               transient_grid_ref_id);
   check_transient_grid_ref_id(transient_grid_ref_node, transient_grid_ref_id,
         __LINE__);

   char * id_value = (char *) xmlGetProp(transient_grid_ref_node,
         (const xmlChar *) TRANSIENT_REF);
   check_numeric_value(id_value, __LINE__);
   int id = atoi(id_value);
   xmlFree(id_value);
   return id;
}

int yac_xml_get_transient_id_by_transient_grid_ref_id_by_component_id(
      struct config_xml * config, const int component_id,
      const int transient_grid_ref_id) {

   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);

   xmlNodePtr transient_grid_refs_node =
      get_node_by_name(component_node, TRANSIENT_GRID_REFS);
   xmlNodePtr transient_grid_ref_node = get_child_element_by_id_attribute(
         transient_grid_refs_node, transient_grid_ref_id);
   check_transient_grid_ref_id(transient_grid_ref_node, transient_grid_ref_id,
         __LINE__);

   char * id_value = (char *) xmlGetProp(transient_grid_ref_node,
         (const xmlChar *) TRANSIENT_REF);
   check_numeric_value(id_value, __LINE__);
   int id = atoi(id_value);
   xmlFree(id_value);
   return id;
}

int yac_xml_get_grid_id_by_transient_grid_ref_id(
   struct config_xml * config, const int component_index,
   const int transient_grid_ref_id) {
   check_component_parameter(config, component_index, __LINE__);

   xmlNodePtr component_node = get_component_node(config, component_index);
   xmlNodePtr transient_grid_refs_node =
      get_node_by_name(component_node, TRANSIENT_GRID_REFS);
   xmlNodePtr transient_grid_ref_node = get_child_element_by_id_attribute(
         transient_grid_refs_node, transient_grid_ref_id);
   check_transient_grid_ref_id(transient_grid_ref_node, transient_grid_ref_id,
         __LINE__);

   char * id_value = (char *) xmlGetProp(transient_grid_ref_node,
         (const xmlChar *) GRID_REF);
   check_numeric_value(id_value, __LINE__);
   int id = atoi(id_value);
   xmlFree(id_value);
   return id;
}

//* interface functions for \<transients\> ************************************/

int yac_xml_get_number_of_transients(struct config_xml * config) {

   return config->no_of_transients;
}

int yac_xml_transient_id_exists_in_xml(
   struct config_xml * config, const int transient_id) {

   xmlNodePtr transients_node = get_node_by_name(config->coupling, TRANSIENTS);
   xmlNodePtr transient_node = get_child_element_by_id_attribute(
         transients_node, transient_id);

   if (transient_node != NULL) {
      return 1; // found
   }
   return 0; // not found
}

int yac_xml_transient_standard_name_exists_in_xml(
      struct config_xml * config, const char * transient_standard_name) {

   xmlNodePtr transients_node = get_node_by_name(config->coupling, TRANSIENTS);
   xmlNodePtr transient_node = get_child_element_by_attribute(transients_node,
         TRANSIENT_STANDARD_NAME, transient_standard_name);

   return (transient_node != NULL);
}

void yac_xml_get_transient(
   struct config_xml * config, const int transient_index,
   yac_xml_transient * transient) {
   check_transient_parameter(config, transient_index, __LINE__);
   check_transient_pointer(transient, __LINE__);

   xmlNodePtr transients_node = get_node_by_name(config->coupling, TRANSIENTS);
   xmlNodePtr transient_node = nth_node(transients_node, transient_index);
   transient->name = (char *) xmlGetProp(transient_node,
         (const xmlChar *) TRANSIENT_STANDARD_NAME);
   char * id_value = (char *) xmlGetProp(transient_node, (const xmlChar *) ID);

   check_numeric_value(id_value, __LINE__);
   transient->global_id = atoi(id_value);
   xmlFree(id_value);
}

void yac_xml_get_transient_by_id(
   struct config_xml * config, const int transient_id,
   yac_xml_transient * transient) {
   check_transient_pointer(transient, __LINE__);

   xmlNodePtr transients_node = get_node_by_name(config->coupling, TRANSIENTS);
   xmlNodePtr transient_node = get_child_element_by_id_attribute(
         transients_node, transient_id);
   if (transient_node != NULL) {
      transient->name = (char *) xmlGetProp(transient_node,
            (const xmlChar *) TRANSIENT_STANDARD_NAME);
      transient->global_id = transient_id;
      return;
   }

   char message[100];
   snprintf(message, sizeof(message), TRANSIENT_ID_NOT_FOUND, transient_id);
   yac_internal_abort_message(message, __FILE__, __LINE__);
}

void yac_xml_get_all_transients(
   struct config_xml * config, yac_xml_transient transients[]) {
   check_transient_pointer(transients, __LINE__);

   xmlNodePtr transients_node = get_node_by_name(config->coupling, TRANSIENTS);
   xmlNodePtr child = transients_node->children;

   int i = 0;
   while (child) {
      if (child->type != XML_ELEMENT_NODE
            || xmlStrcmp(child->name, (const xmlChar *) TRANSIENT)) {
         child = child->next;
         continue;
      }
      transients[i].name = (char *) xmlGetProp(child,
            (const xmlChar *) TRANSIENT_STANDARD_NAME);
      char * id_value = (char *) xmlGetProp(child, (const xmlChar *) ID);

      check_numeric_value(id_value, __LINE__);
      transients[i].global_id = atoi(id_value);
      xmlFree(id_value);

      child = child->next;
      i++;
   }
}

//* interface functions for \<grids\> *****************************************/

int yac_xml_get_number_of_grids(struct config_xml * config) {
   return config->no_of_grids;
}

int yac_xml_grid_id_exists_in_xml(
   struct config_xml * config, const int grid_id) {

   xmlNodePtr grids_node = get_node_by_name(config->coupling, GRIDS);
   xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
         grid_id);

   if (grid_node != NULL) {
      return 1; // found
   }
   return 0; // not found
}

void yac_xml_get_grid(
   struct config_xml * config, const int grid_index, yac_xml_grid * grid) {
   check_grid_parameter(config, grid_index, __LINE__);
   check_grid_pointer(grid, __LINE__);

   xmlNodePtr grids_node = get_node_by_name(config->coupling, GRIDS);
   xmlNodePtr grid_node = nth_node(grids_node, grid_index);
   grid->name = (char *) xmlGetProp(grid_node, (const xmlChar *) ALIAS_NAME);
   char * id_value = (char *) xmlGetProp(grid_node, (const xmlChar *) ID);
   check_numeric_value(id_value, __LINE__);
   grid->global_id = atoi(id_value);
   xmlFree(id_value);
}

void yac_xml_get_grid_by_id(
   struct config_xml * config, const int grid_id, yac_xml_grid * grid) {
   check_grid_id(config, grid_id, __LINE__);
   check_grid_pointer(grid, __LINE__);

   xmlNodePtr grids_node = get_node_by_name(config->coupling, GRIDS);
   xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
         grid_id);
   grid->name = (char *) xmlGetProp(grid_node, (const xmlChar *) ALIAS_NAME);
   grid->global_id = grid_id;
}

void yac_xml_get_all_grids(
   struct config_xml * config, yac_xml_grid grids[]) {
   check_grid_pointer(grids, __LINE__);

   xmlNodePtr grids_node = get_node_by_name(config->coupling, GRIDS);
   xmlNodePtr child = grids_node->children;
   int i = 0;
   while (child) {
      if (child->type != XML_ELEMENT_NODE
            || xmlStrcmp(child->name, (const xmlChar *) GRID)) {
         child = child->next;
         continue;
      }

      grids[i].name = (char *) xmlGetProp(child, (const xmlChar *) ALIAS_NAME);
      char * id_value = (char *) xmlGetProp(child, (const xmlChar *) ID);
      check_numeric_value(id_value, __LINE__);
      grids[i].global_id = atoi(id_value);
      xmlFree(id_value);

      child = child->next;
      i++;
   }
}

//* interface functions for \<dates\> *****************************************/

yac_xml_calendar yac_xml_get_calendar(struct config_xml * config) {
  xmlNodePtr dates_node = get_node_by_name(config->coupling, DATES);
  xmlNodePtr calendar_node = get_node_by_name(dates_node, CALENDAR);
  char * calendar_str = (char *) calendar_node->children->content;
  yac_xml_calendar calendar_value = calendar_enum_from_string(calendar_str);
  return calendar_value;
}

//* interface functions for \<couples\> ***************************************/

void yac_xml_get_transient_couple_transient(
   struct config_xml * config, const int couple_index,
   const int transient_couple_index, yac_xml_transient * transient) {
   check_couple_parameters(
      config, couple_index, transient_couple_index, __LINE__);

   int transient_id =
      get_transient_couple_attribute_value(
        config, couple_index, transient_couple_index, TRANSIENT_ID);
   yac_xml_get_transient_by_id(config, transient_id, transient);
}

int yac_xml_get_interpolation_number_of_parameters(
   struct config_xml * config, const int couple_index,
   const int transient_couple_index, const int interpolation_index) {
   check_couple_parameters(
      config, couple_index, transient_couple_index, __LINE__);

   xmlNodePtr interpolation_node =
      get_interpolation_node(
         config, couple_index, transient_couple_index, interpolation_index);
   xmlAttrPtr attr;
   int number = 0;
   for (attr = interpolation_node->properties; attr != NULL; attr =
         attr->next) {
      // if attribute different from "method"
      if (xmlStrcmp(attr->name, (const xmlChar *) METHOD)) {
         number = number + 1;
      }
   }

   return number;
}

const char * yac_xml_get_interpolation_parameter_name(
   struct config_xml * config, const int couple_index,
   const int transient_couple_index, const int interpolation_index,
   const int parameter_index) {
   check_couple_parameters(
      config, couple_index, transient_couple_index, __LINE__);

   xmlNodePtr interpolation_node =
      get_interpolation_node(
         config, couple_index, transient_couple_index, interpolation_index);
   // parameter_index + 1, because we don't want to count attribute 'method'
   xmlAttrPtr attr = nth_attribute(interpolation_node, parameter_index + 1);
   if (attr == NULL) {
      char message[100];
      snprintf(message, sizeof(message), PARAMETER_NOT_CONTAINED,
            parameter_index);
      strcat(message, ATTRIBUTE_INDEX_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, __LINE__);
   }

   const xmlChar * attr_name = attr->name;
   return (const char *) attr_name;
}

//* help function implementations *********************************************/

static int file_exists(const char * filename) {
   FILE * file;
   if ((file = fopen(filename, "r")) != NULL) {
      fclose(file);
      return 1;
   }
   return 0;
}

static int is_valid(const xmlDocPtr doc, const char * schema_filename) {
   xmlDocPtr schema_doc = xmlReadFile(schema_filename, NULL, XML_PARSE_NONET);
   if (schema_doc == NULL) {
      yac_internal_abort_message((char *) SCHEMA_MALFORMED, __FILE__, __LINE__);
   }
   xmlSchemaParserCtxtPtr parser_ctxt = xmlSchemaNewDocParserCtxt(schema_doc);
   if (parser_ctxt == NULL) {
      xmlFreeDoc(schema_doc);
      yac_internal_abort_message((char *) SCHEMA_NO_PARSER, __FILE__, __LINE__);
   }
   xmlSchemaPtr schema = xmlSchemaParse(parser_ctxt);
   if (schema == NULL) {
      xmlSchemaFreeParserCtxt(parser_ctxt);
      xmlFreeDoc(schema_doc);
      yac_internal_abort_message((char *) SCHEMA_INVALID, __FILE__, __LINE__);
   }
   xmlSchemaValidCtxtPtr valid_ctxt = xmlSchemaNewValidCtxt(schema);
   if (valid_ctxt == NULL) {
      xmlSchemaFree(schema);
      xmlSchemaFreeParserCtxt(parser_ctxt);
      xmlFreeDoc(schema_doc);
      yac_internal_abort_message((char *) SCHEMA_NO_VALIDATION, __FILE__, __LINE__);
   }
   int is_valid = (xmlSchemaValidateDoc(valid_ctxt, doc) == 0);
   xmlSchemaFreeValidCtxt(valid_ctxt);
   xmlSchemaFree(schema);
   xmlSchemaFreeParserCtxt(parser_ctxt);
   xmlFreeDoc(schema_doc);
   return is_valid ? 1 : 0;
}

static void check_string(const char * string, const int line) {
   if (string == NULL) {
      yac_internal_abort_message((char *) STRING_NULL, __FILE__, line);
   }
   if (strcmp(string, "") == 0) {
      yac_internal_abort_message((char *) STRING_EMPTY, __FILE__, line);
   }
}

static void check_component_pointer(const yac_xml_component * ptr,
      const int line) {
   if (ptr == NULL) {
      yac_internal_abort_message((char *) NULL_POINTER_COMPONENT, __FILE__, line);
   }
}

static void check_transient_pointer(
   const yac_xml_transient * ptr, const int line) {
   if (ptr == NULL)
      yac_internal_abort_message(
         (char *) NULL_POINTER_TRANSIENT, __FILE__, line);
}

static void check_grid_pointer(const yac_xml_grid * ptr, const int line) {
   if (ptr == NULL)
      yac_internal_abort_message((char *) NULL_POINTER_GRID, __FILE__, line);
}

static void check_component_parameter(
      struct config_xml * config, const int component_index,
      const int line) {
   if (component_index >= config->no_of_components) {
      char message[256];
      snprintf(message, sizeof(message), COMPONENT_NOT_CONTAINED,
            component_index);
      strcat(message, COMPONENT_INDEX_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_component_parameters(
   struct config_xml * config, const int component_index,
   const int transient_grid_ref_index, const int line) {
   check_component_parameter(config, component_index, line);
   int no_of_transient_grid_refs =
      yac_xml_get_number_of_transient_grid_refs(
         config, component_index);
   if (transient_grid_ref_index >= no_of_transient_grid_refs) {
      char message[256];
      snprintf(message, sizeof(message), TRANSIENT_GRID_REF_NOT_CONTAINED,
            transient_grid_ref_index, component_index);
      strcat(message, TRANSIENT_GRID_REF_INDEX_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_transient_grid_ref_index(
   struct config_xml * config, const int component_id,
   const int transient_grid_ref_index, const int line) {
   int no_of_transient_grid_refs =
      yac_xml_get_number_of_transient_grid_refs_by_component_id(
         config, component_id);
   if (transient_grid_ref_index >= no_of_transient_grid_refs) {
      char message[256];
      snprintf(message, sizeof(message),
         TRANSIENT_GRID_REF_NOT_CONTAINED_IN_COMPONENT_WITH_ID,
         transient_grid_ref_index, component_id);
      strcat(message, TRANSIENT_GRID_REF_INDEX_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_transient_parameter(
      struct config_xml * config, size_t transient_index, const int line) {
   if (transient_index >= config->no_of_transients) {
      char message[256];
      snprintf(message, sizeof(message), TRANSIENT_NOT_CONTAINED,
            (int)transient_index);
      strcat(message, TRANSIENT_INDEX_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_grid_parameter(
   struct config_xml * config, size_t grid_index, const int line) {
   if (grid_index >= config->no_of_grids) {
      char message[256];
      snprintf(message, sizeof(message), GRID_NOT_CONTAINED, grid_index);
      strcat(message, GRID_INDEX_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_couple_parameter(
   struct config_xml * config, size_t couple_index, const int line) {
   if (couple_index >= config->no_of_couples) {
      char message[256];
      snprintf(message, sizeof(message), COUPLE_NOT_CONTAINED, couple_index);
      strcat(message, COUPLE_INDEX_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_couple_parameters(
   struct config_xml * config, size_t couple_index,
   size_t transient_couple_index, const int line) {
   check_couple_parameter(config, couple_index, line);
   if (transient_couple_index >=
       config->no_of_transient_couples[couple_index]) {
      char message[256];
      snprintf(message, sizeof(message), TRANSIENT_COUPLE_NOT_CONTAINED,
            (int)transient_couple_index, (int)couple_index);
      strcat(message, TRANSIENT_COUPLE_INDEX_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_component_id(xmlNodePtr component_node, const int id,
      const int line) {
   if (component_node == NULL) {
      char message[100];
      snprintf(message, sizeof(message), COMPONENT_ID_NOT_FOUND, id);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_transient_grid_ref_id(xmlNodePtr transient_grid_ref_node,
      const int id, const int line) {
   if (transient_grid_ref_node == NULL) {
      char message[100];
      snprintf(message, sizeof(message), TRANSIENT_GRID_REF_ID_NOT_FOUND, id);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_transient_id(
   struct config_xml * config, const int transient_id, const int line) {
   if (!yac_xml_transient_id_exists_in_xml(config, transient_id)) {
      char message[100];
      snprintf(message, sizeof(message), TRANSIENT_ID_NOT_FOUND, transient_id);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_grid_id(
   struct config_xml * config, const int grid_id, const int line) {
   if (!yac_xml_grid_id_exists_in_xml(config, grid_id)) {
      char message[100];
      snprintf(message, sizeof(message), GRID_ID_NOT_FOUND, grid_id);
      yac_internal_abort_message(message, __FILE__, line);
   }
}

static void check_numeric_value(const char * value, const int line) {
   if (!is_numeric(value)) {
      char message[100];
      snprintf(message, sizeof(message), NUMERIC_VALUE_INVALID, value);
      yac_internal_abort_message(message, __FILE__, line);
//! \todo{Program will terminate here with an error. Is this really wanted?}
//      fprintf(stderr, "Value '%s' is not a numeric value. At line %d", value,
//            line);
   }
}

static void error_message_invalid_component_reference_value(const int line) {
   char message[256];
   snprintf(message, sizeof(message), "Invalid reference to component. ");
   strcat(message, "Reference has to be in [1,2].");
   yac_internal_abort_message(message, __FILE__, line);
}
static size_t get_number_of_transient_elements(const xmlNodePtr coupling_node) {
   xmlNodePtr transients = get_node_by_name(coupling_node, TRANSIENTS);
   return get_number_of_elements_of_name(transients, TRANSIENT);
}

static size_t get_number_of_grid_elements(const xmlNodePtr coupling_node) {
   xmlNodePtr grids = get_node_by_name(coupling_node, GRIDS);
   return get_number_of_elements_of_name(grids, GRID);
}

static xmlNodePtr get_child_element_by_id_attribute(
   const xmlNodePtr node, const int id_value) {
   xmlNodePtr child = node->children;
   char buffer[50];
   snprintf(buffer, sizeof(buffer), "%d", id_value);
   char * id = buffer;
   int found = 0;
   while (child) {
      xmlChar * id_value_ = xmlGetProp(child, (const xmlChar *) ID);
      if (!xmlStrcmp(id_value_, (const xmlChar *) id)) {
         xmlFree(id_value_);
         found = 1;
         break;
      }
      xmlFree(id_value_);
      child = child->next;
   }
   if (found) {
      return child;
   } else {
      return NULL;
   }
}

static xmlNodePtr get_child_element_by_attribute(
   const xmlNodePtr node, const char * attribute_name,
   const char * attribute_value) {
   xmlNodePtr child = node->children;
   int found = 0;
   while (child) {
      xmlChar * attr_value = xmlGetProp(child,
            (const xmlChar *) attribute_name);
      if (!xmlStrcmp(attr_value, (const xmlChar *) attribute_value)) {
         xmlFree(attr_value);
         found = 1;
         break;
      }
      xmlFree(attr_value);
      child = child->next;
   }
   if (found) {
      return child;
   } else {
      return NULL;
   }
}

static int get_transient_couple_attribute_value(
   struct config_xml * config, const int couple_index,
   const int transient_couple_index, const char * attribute_name) {
   xmlNodePtr transient_couple_node =
      get_transient_couple_node(
         config, couple_index, transient_couple_index);
   char * attribute_value = (char *) xmlGetProp(transient_couple_node,
         (const xmlChar *) attribute_name);
   check_numeric_value(attribute_value, __LINE__);
   int ret = atoi(attribute_value);
   xmlFree(attribute_value);
   return ret;
}

static xmlNodePtr get_component_node(
   struct config_xml * config, const int component_index) {
   xmlNodePtr components_node = get_node_by_name(config->coupling, COMPONENTS);
   return nth_node(components_node, component_index);
}

static xmlNodePtr get_couple_node(
   struct config_xml * config, const int couple_index) {
   xmlNodePtr couples_node = get_node_by_name(config->coupling, COUPLES);
   return nth_node(couples_node, couple_index);
}

static xmlNodePtr get_transient_couple_node(
      struct config_xml * config, const int couple_index,
      const int transient_couple) {
   xmlNodePtr couple_node = get_couple_node(config, couple_index);
   return nth_node(couple_node, FIRSTTRANSIENTCOUPLE + transient_couple);
}

static xmlNodePtr get_interpolation_node(
   struct config_xml * config, size_t couple_index,
   size_t transient_couple_index, size_t interpolation_index) {
   xmlNodePtr transient_couple_node =
      get_transient_couple_node(
         config, couple_index, transient_couple_index);
   xmlNodePtr interpolation_requirements_node =
      get_node_by_name(
         transient_couple_node, INTERPOLATION_REQUIREMENTS);
   size_t no = get_number_of_elements_of_name(interpolation_requirements_node,
         INTERPOLATION);
   if (interpolation_index >= no) {
      char message[150];
      snprintf(message, sizeof(message), INTERPOLATION_NOT_CONTAINED,
            interpolation_index);
      strcat(message, INTERPOLATION_OUT_OF_BOUNDS);
      yac_internal_abort_message(message, __FILE__, __LINE__);
   }
   return nth_node(interpolation_requirements_node, interpolation_index);
}

/**
 * @returns node at index n (starting with 0)
 */
static xmlNodePtr nth_node(xmlNodePtr parents_node, int n) {
   xmlNodePtr child = parents_node->children;
   while (child) {
      if (child->type != XML_ELEMENT_NODE)
         child = child->next;
      else if (n == 0)
         return child;
      else {
         --n;
         child = child->next;
      }
   }
   return NULL;
}

static xmlAttrPtr nth_attribute(xmlNodePtr parent_node, int n) {
   xmlAttrPtr attr;
   int i = 0;
   for (attr = parent_node->properties; attr != NULL; attr = attr->next) {
      if (i == n) {
         return attr;
      }
      ++i;
   }
   return NULL;
}

static xmlNodePtr get_node_by_name(
   xmlNodePtr parent_node, const char * name) {
   xmlNodePtr node = parent_node->children;
   while (node) {
      if (!xmlStrcmp(node->name, (const xmlChar *) name)) {
         return node;
      }
      node = node->next;
   }
   return NULL;
}

static enum Yac_xml_calendar calendar_enum_from_string(
    const char * calendar_str) {
  if (strcmp(calendar_str, PROLEPTIC_GREGORIAN_STR) == 0) {
    return C_PROLEPTIC_GREGORIAN;
  } else if (strcmp(calendar_str, REGULAR_360D_STR) == 0) {
    return C_REGULAR_360D;
  } else if (strcmp(calendar_str, REGULAR_365D_STR) == 0) {
    return C_REGULAR_365D;
  } else {
    return C_PROLEPTIC_GREGORIAN;
  }
}

static int is_numeric(const char * s) {
   if (s == NULL || *s == '\0' || isspace(*s))
      return 0;
   char * p;
   strtod(s, &p);
   return (*p == '\0');
}

