#include <string.h>
#include <stdio.h>
#include "utils.h"
#include "config_xml.h"
#include "interpolation_enum.h"

#define COMPONENT1     0
#define COMPONENT2     1
#define MINPERIOD      2
#define FIRSTTRANSIENT 3
#define SOURCE 0
#define TARGET 1

static const char UTF8[] = "UTF-8";
static const char COMPONENTS[] = "components";
static const char COMPONENT[] = "component";
static const char COUPLES[] = "couples";
static const char ID[] = "id";
static const char NAME[] = "name";
static const char MODEL[] = "model";
static const char SIMULATED[] = "simulated";
static const char TRANSIENTS[] = "transients";
static const char GRIDS[] = "grids";
static const char COMPONENT_1[] = "component1";
static const char COMPONENT_2[] = "component2";
static const char COMPONENT_ID[] = "component_id";
static const char MIN_PERIOD[] = "minimal_period";
static const char UNIT[] = "unit";
static const char TRANSIENT_COUPLE[] = "transient_couple";
static const char FROM[] = "from";
static const char TO[] = "to";
static const char SOURCE_NAME[] = "source";
static const char TARGET_NAME[] = "target";
static const char TRANSIENT_ID[] = "transient_id";
static const char USES_GRID[] = "uses_grid";
static const char TRANSIENT_STANDARD_NAME[] = "transient_standard_name";
static const char PERIOD_MULTIPLE[] = "period_multiple";
static const char INTERPOLATION_REQUIREMENTS[] = "interpolation_requirements";
static const char INTERPOLATION_DONE_BY[] = "interpolation_done_by";
static const char INTERPOLATION[] = "interpolation";

//! Holds the whole document tree.
xmlDocPtr document;
//! Holds the root element.
xmlNodePtr coupling;

int no_of_components = -1;
int no_of_couples = -1;
int *no_of_transient_couples = NULL;

//* help function declarations ************************************************/

int file_exists(const char* filename);
int is_valid(const xmlDocPtr doc, const char* schema_filename);
void check_init(const int line);
void check_component_parameter(const int component_index, const int line);
void check_couple_parameter(const int couple_index, const int line);
void check_couple_parameters(const int couple_index, const int transient_couple,
      const int line);
void check_component_id(xmlNodePtr component_node, const int id,
      const int line);
int get_number_of_component_elements(const xmlNodePtr coupling);
int get_number_of_couple_elements(const xmlNodePtr coupling);
xmlNodePtr get_child_element_by_id_attribute(const xmlNodePtr, const int id_value);
int get_transient_couple_component_id(const int couple_index,
      const int transient_couple_index, const char* attribute_name);
char* get_transient_standard_name(const int couple, const int transient_couple,
      const int source_or_target);
xmlNodePtr get_component_node(const int component_index);
xmlNodePtr get_couple_node(const int couple_index);
xmlNodePtr get_transient_couple_node(const int couple,
      const int transient_couple);
xmlNodePtr nth_node(xmlNodePtr node, int n);
xmlNodePtr get_node_by_name(xmlNodePtr node, const char* name);
int get_number_of_elements_of_name(xmlNodePtr parent_node, const char* name);
int get_element_child_count(xmlNodePtr parent_node);

//* interface functions *******************************************************/

//* init and destroy ***

void init_config_xml(const char *filename) {
   document = NULL;
   coupling = NULL;

   // error if file does not exist
   if (!file_exists(filename)) {
      char message[100];
      snprintf(message, sizeof(message), "File %s could not be found.",
            filename);
      abort_message(message, __FILE__, __LINE__);
   }

   // parse the XML file
   document = xmlReadFile(filename, UTF8, 0);
   // error if parsing was not successful
   if (document == NULL) {
      char message[100];
      snprintf(message, sizeof(message), "Could not parse file %s", filename);
      abort_message(message, __FILE__, __LINE__);
   }

   // validate XML against schema
   if (is_valid(document, "./src/coupling.xsd")) {
      fprintf(stdout, "XML %s validates against schema.\n", filename);
   } else {
      abort_message("XML does not validate against schema.", __FILE__,
            __LINE__);
   }

   // initialize types
   coupling = xmlDocGetRootElement(document);
   // error if file was empty
   if (coupling == NULL) {
      char message[100];
      snprintf(message, sizeof(message), "File %s is empty.", filename);
      abort_message(message, __FILE__, __LINE__);
   }

   // init values
   no_of_components = get_number_of_component_elements(coupling);
   no_of_couples = get_number_of_couple_elements(coupling);
   no_of_transient_couples = (int*) calloc(no_of_couples, sizeof(int));
   fprintf(stdout, "XML parsed, contains %d components and %d couples. \n",
            no_of_components, no_of_couples);

   // destroy parser
   xmlCleanupParser();
}

void destroy_config_xml() {
   if (document != NULL) {
      xmlFreeDoc(document);
   }
   coupling = NULL;
   document = NULL;
   no_of_components = -1;
   no_of_couples = -1;
   no_of_transient_couples = NULL;
   fprintf(stdout, "Successfully freed document tree.\n");
}

int get_number_of_components() {
   check_init(__LINE__);
   return no_of_components;
}

//* <components> ***

int get_number_of_couples() {
   check_init(__LINE__);
   return no_of_couples;
}

int get_component_id(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   char* id_value = (char*) xmlGetProp(component_node, (const xmlChar*) ID);
   return atoi(id_value);
}

void get_component(const int component_index, component* component) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   xmlChar* id_value = xmlGetProp(component_node, (const xmlChar*) ID);
   component->name = (char*) name_node->children->content;
   component->global_id = atoi((char*) id_value);
}

void get_component_by_id(const int component_id, component* component) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   xmlChar* id_value = xmlGetProp(component_node, (const xmlChar*) ID);
   component->name = (char*) name_node->children->content;
   component->global_id = atoi((char*) id_value);
}

char* get_component_name(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   return (char*) name_node->children->content;
}

char* get_component_name_by_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(components_node,
         component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   return (char*) name_node->children->content;
}

char* get_component_model(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr model_node = get_node_by_name(component_node, MODEL);
   return (char*) model_node->children->content;
}

char* get_component_model_by_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr name_node = get_node_by_name(component_node, MODEL);
   return (char*) name_node->children->content;
}

char* get_component_simulated(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr simulated_node = get_node_by_name(component_node, SIMULATED);
   return (char*) simulated_node->children->content;
}

char* get_component_simulated_by_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr simulated_node = get_node_by_name(component_node, SIMULATED);
   return (char*) simulated_node->children->content;
}

int get_number_of_transients(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr transients_node = get_node_by_name(component_node, TRANSIENTS);
   return get_element_child_count(transients_node);
}

int get_number_of_transients_by_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr transients_node = get_node_by_name(component_node, TRANSIENTS);
   return get_element_child_count(transients_node);
}

void get_component_transients(const int component_index,
      transient transients[]) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr transients_node = get_node_by_name(component_node, TRANSIENTS);
   xmlNodePtr child = transients_node->children;
   int i = 0;
   while (child) {
      if (child->type != XML_ELEMENT_NODE) {
         child = child->next;
         continue;
      }
      transients[i].name = (char*) xmlGetProp(child,
            (const xmlChar*) TRANSIENT_STANDARD_NAME);
      transients[i].global_id = atoi((char*) xmlGetProp(child,
            (const xmlChar*) ID));
      child = child->next;
      ++i;
   }
}

void get_component_transients_by_id(const int component_id,
      transient transients[]) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr transients_node = get_node_by_name(component_node, TRANSIENTS);
   xmlNodePtr child = transients_node->children;
   int i = 0;
   while (child) {
      if (child->type != XML_ELEMENT_NODE) {
         child = child->next;
         continue;
      }
      transients[i].name = (char*) xmlGetProp(child,
            (const xmlChar*) TRANSIENT_STANDARD_NAME);
      transients[i].global_id = atoi((char*) xmlGetProp(child,
            (const xmlChar*) ID));
      child = child->next;
      ++i;
   }
}

void get_transient_by_id(const int transient_id, transient* transient) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr children = components_node->children;
   while (children) {
      if (!xmlStrcmp(children->name, (const xmlChar*) COMPONENT)) {
         xmlNodePtr transients_node = get_node_by_name(children, TRANSIENTS);
         xmlNodePtr transient_node = get_child_element_by_id_attribute(
               transients_node, transient_id);
         if (transient_node != NULL) {
            transient->name = (char*) xmlGetProp(transient_node,
                  (const xmlChar*) TRANSIENT_STANDARD_NAME);
            transient->global_id = transient_id;
            return;
         }
      }
      children = children->next;
   }
   char message[100];
   snprintf(message, sizeof(message), "No transient with ID %d found.", transient_id);
   abort_message(message, __FILE__, __LINE__);
}

int get_number_of_grids(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
   return get_element_child_count(grids_node);
}

int get_number_of_grids_by_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
   return get_element_child_count(grids_node);
}

void get_component_grids(const int component_index, grid grids[]) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
   xmlNodePtr children = grids_node->children;
   int i = 0;
   while (children) {
      if (children->type != XML_ELEMENT_NODE) {
         children = children->next;
         continue;
      }
      grids[i].name = (char*) children->children->content;
      grids[i].global_id = atoi(
            (char*) xmlGetProp(children, (const xmlChar*) ID));
      children = children->next;
      ++i;
   }
}

void get_component_grids_by_id(const int component_id, grid grids[]) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
   xmlNodePtr children = grids_node->children;
   int i = 0;
   while (children) {
      if (children->type != XML_ELEMENT_NODE) {
         children = children->next;
         continue;
      }
      grids[i].name = (char*) children->children->content;
      grids[i].global_id = atoi(
            (char*) xmlGetProp(children, (const xmlChar*) ID));
      children = children->next;
      ++i;
   }
}

void get_grid_by_id(const int grid_id, grid* grid) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr children = components_node->children;
   while (children) {
      if (!xmlStrcmp(children->name, (const xmlChar*) COMPONENT)) {
         xmlNodePtr grids_node = get_node_by_name(children, GRIDS);
         xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
               grid_id);
         if (grid_node != NULL) {
            grid->name = (char*) grid_node->children->content;
            grid->global_id = grid_id;
            return;
         }
      }
      children = children->next;
   }
   char message[100];
   snprintf(message, sizeof(message), "No grid with ID %d found.", grid_id);
   abort_message(message, __FILE__, __LINE__);
}

//* <couples> ***

int get_first_component_id(const int couple_index) {
   check_couple_parameter(couple_index, __LINE__);
   xmlNodePtr couple_node = get_couple_node(couple_index);
   xmlNodePtr component1_node = get_node_by_name(couple_node, COMPONENT_1);
   char* attribute_value = (char*) xmlGetProp(component1_node,
         (const xmlChar*) COMPONENT_ID);
   // TODO error if attr_value != int
   return atoi(attribute_value);
}

int get_second_component_id(const int couple_index) {
   check_couple_parameter(couple_index, __LINE__);
   xmlNodePtr couple_node = get_couple_node(couple_index);
   xmlNodePtr component2_node = get_node_by_name(couple_node, COMPONENT_2);
   char* attribute_value = (char*) xmlGetProp(component2_node,
         (const xmlChar*) COMPONENT_ID);
   // TODO error if attr_value != int
   return atoi(attribute_value);
}

int get_minimal_period(const int couple_index) {
   check_couple_parameter(couple_index, __LINE__);
   xmlNodePtr couple_node = get_couple_node(couple_index);
   xmlNodePtr min_per_node = get_node_by_name(couple_node, MIN_PERIOD);
   char* content = (char*) min_per_node->children->content;
   // TODO error if attr_value != int
   return atoi(content);
}

char* get_minimal_period_unit(const int couple_index) {
   check_couple_parameter(couple_index, __LINE__);
   xmlNodePtr couple_node = get_couple_node(couple_index);
   xmlNodePtr min_per_node = get_node_by_name(couple_node, MIN_PERIOD);
   xmlChar* attribute_value = xmlGetProp(min_per_node, (const xmlChar*) UNIT);
   return (char*) attribute_value;
}

int get_number_of_transient_couples(const int couple_index) {
   check_couple_parameter(couple_index, __LINE__);
   xmlNodePtr couple_node = get_couple_node(couple_index);
   int transient_couples = get_number_of_elements_of_name(couple_node,
         TRANSIENT_COUPLE);
   no_of_transient_couples[couple_index] = transient_couples;
   return transient_couples;
}

int get_transient_couple_source_component_id(const int couple,
      const int transient_couple) {
   check_couple_parameters(couple, transient_couple, __LINE__);
   int from_local_id = get_transient_couple_component_id(couple,
         transient_couple, FROM);
   int global_component_id;
   switch (from_local_id) {
   case (1):
      global_component_id = get_first_component_id(couple);
      break;
   case (2):
      global_component_id = get_second_component_id(couple);
      break;
   default:
      global_component_id = -1;
      break;
   }
   return global_component_id;
}

int get_transient_couple_target_component_id(const int couple,
      const int transient_couple) {
   check_couple_parameters(couple, transient_couple, __LINE__);
   int to_local_id = get_transient_couple_component_id(couple, transient_couple, TO);
   int global_component_id;
   switch (to_local_id) {
      case (1):
         global_component_id = get_first_component_id(couple);
         break;
      case (2):
         global_component_id = get_second_component_id(couple);
         break;
      default:
         global_component_id = -1;
         break;
      }
      return global_component_id;
}

int get_transient_couple_source_transient_id(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
            transient_couple_index);
   xmlNodePtr source_node = get_node_by_name(transient_couple_node, SOURCE_NAME);
   char* transient_id = (char*) xmlGetProp(source_node, (xmlChar*) TRANSIENT_ID);
   // TODO error if attr_value != int
   return atoi(transient_id);
}

int get_transient_couple_target_transient_id(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
               transient_couple_index);
   xmlNodePtr target_node = get_node_by_name(transient_couple_node, TARGET_NAME);
   char* transient_id = (char*) xmlGetProp(target_node, (xmlChar*) TRANSIENT_ID);
   // TODO error if attr_value != int
   return atoi(transient_id);
}

int get_transient_couple_source_grid_id(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
               transient_couple_index);
   xmlNodePtr source_node = get_node_by_name(transient_couple_node, SOURCE_NAME);
   char* grid_id = (char*) xmlGetProp(source_node, (xmlChar*) USES_GRID);
   // TODO error if attr_value != int
   return atoi(grid_id);
}

int get_transient_couple_target_grid_id(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
                  transient_couple_index);
   xmlNodePtr target_node = get_node_by_name(transient_couple_node, TARGET_NAME);
   char* grid_id = (char*) xmlGetProp(target_node, (xmlChar*) USES_GRID);
   // TODO error if attr_value != int
   return atoi(grid_id);
}

int get_period_multiple(const int couple, const int transient_couple) {
   check_couple_parameters(couple, transient_couple, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple,
         transient_couple);
   xmlNodePtr period_multiple_node = get_node_by_name(
         transient_couple_node, PERIOD_MULTIPLE);
   char* multiple = (char*) period_multiple_node->children->content;
   // TODO error if attr_value != int
   return atoi(multiple);
}

int get_interpolation_done_by_component_id(const int couple,
      const int transient_couple) {
   check_couple_parameters(couple, transient_couple, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple,
         transient_couple);
   xmlNodePtr interpolation_requirements_node = get_node_by_name(
         transient_couple_node, INTERPOLATION_REQUIREMENTS);
   char* value = (char*) xmlGetProp(interpolation_requirements_node,
         (const xmlChar*) INTERPOLATION_DONE_BY);
   // TODO error if attr_value != int
   int local_id = atoi(value);
   int global_component_id;
   switch (local_id) {
   case (1):
      global_component_id = get_first_component_id(couple);
      break;
   case (2):
      global_component_id = get_second_component_id(couple);
      break;
   default:
      global_component_id = -1;
      break;
   }
   return global_component_id;
}

int get_number_of_interpolations(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr interpolation_requirements_node = get_node_by_name(
         transient_couple_node, INTERPOLATION_REQUIREMENTS);
   int no = get_number_of_elements_of_name(interpolation_requirements_node,
         INTERPOLATION);
   return no;
}

char* get_interpolation(const int couple_index,
      const int transient_couple_index, const int interpolation_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr interpolation_requirements_node = get_node_by_name(
         transient_couple_node, INTERPOLATION_REQUIREMENTS);
   int no = get_number_of_elements_of_name(interpolation_requirements_node,
         INTERPOLATION);
   if (interpolation_index >= no) {
      fprintf(stderr, "Interpolation no. %d is not contained in XML tree. \n",
            interpolation_index);
      abort_message("Invalid parameter: interpolation index out of bound.",
            __FILE__, __LINE__);
   }
   xmlNodePtr interpolation = nth_node(interpolation_requirements_node,
         interpolation_index);
   char* interpolation_name = verified_interpolation(
         (char*) interpolation->children->content);
   return interpolation_name;
}

//* help function implementations *********************************************/

int file_exists(const char* filename) {
   FILE* file;
   if ((file = fopen(filename, "r")) != NULL) {
      fclose(file);
      return 1;
   }
   return 0;
}

int is_valid(const xmlDocPtr doc, const char *schema_filename) {
   xmlDocPtr schema_doc = xmlReadFile(schema_filename, NULL, XML_PARSE_NONET);
   if (schema_doc == NULL) {
      abort_message("Schema cannot be loaded or is not well-formed", __FILE__,
            __LINE__);
   }
   xmlSchemaParserCtxtPtr parser_ctxt = xmlSchemaNewDocParserCtxt(schema_doc);
   if (parser_ctxt == NULL) {
      xmlFreeDoc(schema_doc);
      abort_message("Unable to create parser context for schema", __FILE__,
            __LINE__);
   }
   xmlSchemaPtr schema = xmlSchemaParse(parser_ctxt);
   if (schema == NULL) {
      xmlSchemaFreeParserCtxt(parser_ctxt);
      xmlFreeDoc(schema_doc);
      abort_message("Schema is not valid", __FILE__, __LINE__);
   }
   xmlSchemaValidCtxtPtr valid_ctxt = xmlSchemaNewValidCtxt(schema);
   if (valid_ctxt == NULL) {
      xmlSchemaFree(schema);
      xmlSchemaFreeParserCtxt(parser_ctxt);
      xmlFreeDoc(schema_doc);
      abort_message("Unable to create validation context for schema", __FILE__,
            __LINE__);
   }
   int is_valid = (xmlSchemaValidateDoc(valid_ctxt, doc) == 0);
   xmlSchemaFreeValidCtxt(valid_ctxt);
   xmlSchemaFree(schema);
   xmlSchemaFreeParserCtxt(parser_ctxt);
   xmlFreeDoc(schema_doc);
   return is_valid ? 1 : 0;
}

void check_init(const int line) {
   if (document == NULL || coupling == NULL || no_of_components == -1 ||
         no_of_couples == -1 || no_of_transient_couples == NULL) {
      abort_message("XML tree not initialized.", __FILE__, line);
   }
}

void check_component_parameter(const int component_index, const int line) {
   check_init(line);
   if (component_index >= no_of_components) {
      fprintf(stderr, "Component no. %d is not contained in XML tree. \n",
            component_index);
      abort_message("Invalid parameter: component index out of bounds.",
            __FILE__, line);
   }
}

void check_couple_parameter(const int couple_index, const int line) {
   check_init(line);
   if (couple_index >= no_of_couples) {
      fprintf(stderr, "Couple no. %d is not contained in XML tree. \n",
            couple_index);
      abort_message("Invalid parameter: couple index out of bounds.", __FILE__,
            line);
   }
}

void check_couple_parameters(const int couple, const int transient_couple,
      const int line) {
   check_couple_parameter(couple, line);
   if (no_of_transient_couples[couple] == 0) {
      no_of_transient_couples[couple] = get_number_of_transient_couples(couple);
   }
   if (transient_couple >= no_of_transient_couples[couple]) {
      fprintf(stderr,
            "Transient couple no. %d is not contained in couple no. %d in XML tree. \n",
            transient_couple, couple);
      abort_message(
            "Invalid parameter: transient couple index out of bounds.",
            __FILE__, line);
   }
}

void check_component_id(xmlNodePtr component_node, const int id,
      const int line) {
   if (component_node == NULL) {
      char message[100];
      snprintf(message, sizeof(message), "No component with ID %d found.", id);
      abort_message(message, __FILE__, line);
   }
}

int get_number_of_component_elements(const xmlNodePtr coupling) {
   xmlNodePtr components = get_node_by_name(coupling, COMPONENTS);
   return get_element_child_count(components);
}

int get_number_of_couple_elements(const xmlNodePtr coupling) {
   xmlNodePtr couples = get_node_by_name(coupling, COUPLES);
   return get_element_child_count(couples);
}

xmlNodePtr get_child_element_by_id_attribute(const xmlNodePtr node,
      const int id_value) {
   xmlNodePtr child = node->children;
   char buffer[50];
   snprintf(buffer, sizeof(buffer), "%d", id_value);
   char* id = buffer;
   int found = 0;
   while (child) {
      if (!xmlStrcmp(xmlGetProp(child, (const xmlChar*) ID),
            (const xmlChar*) id)) {
         found = 1;
         break;
      }
      child = child->next;
   }
   if (found) {
      return child;
   } else {
      return NULL;
   }
}

int get_transient_couple_component_id(const int couple_index,
      const int transient_couple_index, const char* attribute_name) {
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlChar* attribute_value = xmlGetProp(transient_couple_node,
         (const xmlChar*) attribute_name);
   // TODO error if attr_value != int
   return atoi((char*) attribute_value);
}

char* get_transient_standard_name(const int couple, const int transient_couple,
      const int source_or_target) {
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple,
         transient_couple);
   xmlNodePtr transient_node = NULL;
   switch (source_or_target) {
   case SOURCE:
      transient_node = get_node_by_name(transient_couple_node->children,
            SOURCE_NAME);
      break;
   case TARGET:
      transient_node = get_node_by_name(transient_couple_node->children,
            TARGET_NAME);
      break;
   }
   if (transient_node == NULL) {
      printf(
            "Error: could not determine transient node name from parameter.\n");
      return NULL;
   }
   return (char*) xmlGetProp(transient_node,
         (const xmlChar*) TRANSIENT_STANDARD_NAME);
}

xmlNodePtr get_component_node(const int component_index) {
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   return nth_node(components_node, component_index);
}

xmlNodePtr get_couple_node(const int couple_index) {
   xmlNodePtr couples_node = get_node_by_name(coupling, COUPLES);
   return nth_node(couples_node, couple_index);
}

xmlNodePtr get_transient_couple_node(const int couple,
      const int transient_couple) {
   xmlNodePtr couple_node = get_couple_node(couple);
   return nth_node(couple_node, FIRSTTRANSIENT + transient_couple);
}

xmlNodePtr nth_node(xmlNodePtr parents_node, int n) {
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

xmlNodePtr get_node_by_name(xmlNodePtr parent_node, const char* name) {
   xmlNodePtr node = parent_node->children;
   while (node) {
      if (!xmlStrcmp(node->name, (const xmlChar*) name)) {
         return node;
      }
      node = node->next;
   }
   return NULL;
}

int get_number_of_elements_of_name(xmlNodePtr parent_node, const char* name) {
   xmlNodePtr child = parent_node->children;
   int n = 0;
   while (child) {
      if (!xmlStrcmp(child->name, (const xmlChar*) name)) {
         ++n;
      }
      child = child->next;
   }
   return n;
}

/**
 * Replaces xmlChildElementCount() of libxml2, since only available from
 * version 2.6.32.
 */
int get_element_child_count(xmlNodePtr parent_node) {
   xmlNodePtr child = parent_node->children;
   int n = 0;
   while (child) {
      if (child->type == XML_ELEMENT_NODE) {
         ++n;
      }
      child = child->next;
   }
   return n;
}
