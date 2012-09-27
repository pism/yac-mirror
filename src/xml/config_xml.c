#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "utils.h"
#include "config_xml.h"
#include "interpolation_enum.h"

/* macros and constants representing xml elements and attributes **************/

// first <transient> is element of index 3 in <couple>
#define FIRSTTRANSIENT 2

// names of xml elements and attributes
static const char UTF8[] = "UTF-8";
static const char COMPONENTS[] = "components";
static const char COMPONENT[] = "component";
static const char TRANSIENTS[] = "transients";
static const char TRANSIENT[] = "transient";
static const char COUPLES[] = "couples";
static const char COUPLE[] = "couple";
static const char ID[] = "id";
static const char ID_REF[] = "id_ref";
static const char NAME[] = "name";
static const char MODEL[] = "model";
static const char SIMULATED[] = "simulated";
static const char TIMESTEP[] = "timestep";
static const char GRIDS[] = "grids";
static const char GRID[] = "grid";
static const char COMPONENT1[] = "component1";
static const char COMPONENT2[] = "component2";
static const char COMPONENT_ID[] = "component_id";
static const char COMPONENT_REF[] = "component_ref";
static const char MIN_PERIOD[] = "minimal_period";
static const char UNIT[] = "unit";
static const char TRANSIENT_COUPLE[] = "transient_couple";
//static const char FROM[]                        = "from";
//static const char TO[]                          = "to";
static const char SOURCE[] = "source";
static const char TARGET[] = "target";
static const char TRANSIENT_ID[] = "transient_id";
static const char USES_GRID[] = "uses_grid";
static const char TRANSIENT_STANDARD_NAME[] = "transient_standard_name";
static const char ALIAS_NAME[] = "alias_name";
static const char PERIOD_MULTIPLE[] = "period_multiple";
static const char COUPLING_PERIOD[] = "coupling_period";
static const char OPERATION[] = "operation";
static const char LAG[] = "lag";
static const char INTERPOLATION_REQUIREMENTS[] = "interpolation_requirements";
static const char INTERPOLATION_DONE_BY[] = "interpolation_done_by";
static const char INTERPOLATION[] = "interpolation";
static const char MASK_VALUE[] = "mask_value";
static const char DEBUG_MODE[] = "debug_mode";
static const char OUTPUT_DONE_BY[] = "output_done_by";
static const char BEFORE_INTERPOLATION[] = "before_interpolation";
static const char ENFORCE_WRITE_RESTART[] = "enforce_write_restart";
static const char TRUE[] = "true";
//static const char FALSE[] = "false";

static const char ACCUMULATE_STR[] = "accumulate";
static const char AVERAGE_STR[] = "average";
static const char NONE_STR[] = "none";

//! Holds the document tree.
xmlDocPtr document;

//! Holds the root element.
xmlNodePtr coupling;

int no_of_components = -1;
int no_of_transients = -1;
int no_of_grids = -1;
int no_of_couples = -1;
int *no_of_transient_couples = NULL;

//* help function declarations ************************************************/

int file_exists(const char* filename);

int is_valid(const xmlDocPtr doc, const char* schema_filename);

void check_init(const int line);

void check_string(const char* string, const int line);

void check_component_parameter(const int component_index, const int line);

void check_transient_parameter(const int transient_index, const int line);

void check_grid_parameter(const int grid_index, const int line);

void check_couple_parameter(const int couple_index, const int line);

void check_couple_parameters(const int couple_index,
      const int transient_couple_index, const int line);

void check_component_id(xmlNodePtr component_node, const int id, const int line);

void check_transient_id(const int transient_id, const int line);

void check_grid_id(const int grid_id, const int line);

void check_numeric_value(const char* value, const int line);

int get_number_of_component_elements(const xmlNodePtr coupling_node);

int get_number_of_transient_elements(const xmlNodePtr coupling);

int get_number_of_grid_elements(const xmlNodePtr coupling);

int get_number_of_couple_elements(const xmlNodePtr coupling_node);

xmlNodePtr get_child_element_by_id_attribute(const xmlNodePtr parent_node,
      const int id_value);

xmlNodePtr get_child_element_by_attribute(const xmlNodePtr node,
      const char* attribute_name, const char* attribute_value);

int get_transient_couple_attribute_value(const int couple_index,
      const int transient_couple_index, const char* attribute_name);

xmlNodePtr get_component_node(const int component_index);

xmlNodePtr get_couple_node(const int couple_index);

xmlNodePtr get_transient_couple_node(const int couple_index,
      const int transient_couple_index);

xmlNodePtr nth_node(xmlNodePtr parent_node, int n);

xmlNodePtr get_node_by_name(xmlNodePtr parent_node, const char* name);

int get_number_of_elements_of_name(xmlNodePtr parent_node, const char* name);

int get_element_child_count(xmlNodePtr parent_node);

enum operation operation_enum_from_string(const char* operation_str);

int is_numeric(const char* s);

//* init and destroy **********************************************************/

void init_config_xml(const char* xml_filename, const char* schema_filename) {
   document = NULL;
   coupling = NULL;

   // error if file does not exist
   if (!file_exists(xml_filename)) {
      char message[100];
      snprintf(message, sizeof(message), "File %s could not be found.",
            xml_filename);
      abort_message(message, __FILE__, __LINE__);
   }

   // parse the XML file
   document = xmlReadFile(xml_filename, UTF8, 0);
   // error if parsing was not successful
   if (document == NULL) {
      char message[100];
      snprintf(message, sizeof(message), "Could not parse file %s",
            xml_filename);
      abort_message(message, __FILE__, __LINE__);
   }

   // validate XML against schema
   if (!is_valid(document, schema_filename))
      abort_message("XML does not validate against schema.", __FILE__,
            __LINE__);
#ifdef VERBOSE_XML
   else
   fprintf(stdout, "XML %s validates against schema.\n", xml_filename);
#endif

   // initialize types
   coupling = xmlDocGetRootElement(document);
   // error if file was empty
   if (coupling == NULL) {
      char message[100];
      snprintf(message, sizeof(message), "File %s is empty.", xml_filename);
      abort_message(message, __FILE__, __LINE__);
   }

   // init values
   no_of_components = get_number_of_component_elements(coupling);
   no_of_transients = get_number_of_transient_elements(coupling);
   no_of_grids = get_number_of_grid_elements(coupling);
   no_of_couples = get_number_of_couple_elements(coupling);
   no_of_transient_couples = (int*) calloc(no_of_couples, sizeof(int));
#ifdef VERBOSE_XML
   fprintf(stdout, "XML parsed, contains %d components and %d couples. \n",
         no_of_components, no_of_couples);
#endif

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
   no_of_transients = -1;
   no_of_couples = -1;
   no_of_transient_couples = NULL;
   fprintf(stdout, "Successfully freed document tree.\n");
}

//* interface functions for <components> **************************************/

int get_number_of_components() {
   check_init(__LINE__);
   return no_of_components;
}

int component_name_exists_in_xml(const char* component_name) {
   check_init(__LINE__);

   // input string well-formed?
   if (component_name == NULL) {
      return 0;
   }
   if (strcmp(component_name, "") == 0) {
      return 0;
   }

   // get xml element with given component name
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr children = components_node->children;
   while (children) {
      if (!xmlStrcmp(children->name, (const xmlChar*) COMPONENT)) {
         xmlNodePtr name_node = get_node_by_name(children, NAME);
         if (!xmlStrcmp(name_node->children->content,
               (const xmlChar*) component_name)) {

            // found
            return 1;
         }
      }
      children = children->next;
   }

   // not found
   return 0;
}

int component_id_exists_in_xml(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   if (component_node != NULL) {
      return 1;
   }
   return 0;
}

int get_component_id(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   char* id_value = (char*) xmlGetProp(component_node, (const xmlChar*) ID);
   check_numeric_value(id_value, __LINE__);
   return atoi(id_value);
}

int get_component_id_by_component_name(const char* component_name) {
   check_string(component_name, __LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr children = components_node->children;
   char* id_value = NULL;
   while (children) {
      if (!xmlStrcmp(children->name, (const xmlChar*) COMPONENT)) {
         xmlNodePtr name_node = get_node_by_name(children, NAME);
         if (!xmlStrcmp(name_node->children->content,
               (const xmlChar*) component_name)) {
            id_value = (char*) xmlGetProp(children, (const xmlChar*) ID);
            break;
         }
      }
      children = children->next;
   }
   if (id_value == NULL) {
      return -1;
   }
   check_numeric_value(id_value, __LINE__);
   return atoi(id_value);
}

void get_component(const int component_index, component* component) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   char* id_value = (char*) xmlGetProp(component_node, (const xmlChar*) ID);
   check_numeric_value(id_value, __LINE__);
   component->name = (char*) name_node->children->content;
   component->global_id = atoi(id_value);
}

void get_component_by_component_id(const int component_id, component* component) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   char* id_value = (char*) xmlGetProp(component_node, (const xmlChar*) ID);
   check_numeric_value(id_value, __LINE__);
   component->name = (char*) name_node->children->content;
   component->global_id = atoi(id_value);
}

void get_component_by_component_name(const char* component_name,
      component* component) {
   check_string(component_name, __LINE__);
   int id = get_component_id_by_component_name(component_name);
   get_component_by_component_id(id, component);
}

char* get_component_name(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr name_node = get_node_by_name(component_node, NAME);
   return (char*) name_node->children->content;
}

char* get_component_name_by_component_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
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

char* get_component_model_by_component_id(const int component_id) {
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

char* get_component_simulated_by_component_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr simulated_node = get_node_by_name(component_node, SIMULATED);
   return (char*) simulated_node->children->content;
}

int get_component_timestep(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr timestep_node = get_node_by_name(component_node, TIMESTEP);
   char* timestep_value = (char*) timestep_node->children->content;
   check_numeric_value(timestep_value, __LINE__);
   return atoi(timestep_value);
}

int get_component_timestep_by_component_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr timestep_node = get_node_by_name(component_node, TIMESTEP);
   char* timestep_value = (char*) timestep_node->children->content;
   check_numeric_value(timestep_value, __LINE__);
   return atoi(timestep_value);
}

char* get_component_timestep_unit(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr timestep_node = get_node_by_name(component_node, TIMESTEP);
   return (char*) xmlGetProp(timestep_node, (const xmlChar*) UNIT);
}

char* get_component_timestep_unit_by_component_id(const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr timestep_node = get_node_by_name(component_node, TIMESTEP);
   return (char*) xmlGetProp(timestep_node, (const xmlChar*) UNIT);
}

int get_number_of_transients_in_component(const int component_index) {
   check_component_parameter(component_index, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr transients_node = get_node_by_name(component_node, TRANSIENTS);
   return get_number_of_elements_of_name(transients_node, TRANSIENT);
}

int get_number_of_transients_in_component_by_component_id(
      const int component_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr transients_node = get_node_by_name(component_node, TRANSIENTS);
   return get_number_of_elements_of_name(transients_node, TRANSIENT);
}

void get_transients_in_component(const int component_index,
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
      char* id_value = (char*) child->children->content;
      check_numeric_value(id_value, __LINE__);
      int id = atoi(id_value);
      get_transient_by_id(id, &transients[i]);
      child = child->next;
      ++i;
   }
}

void get_transients_in_component_by_component_id(const int component_id,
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
      char* id_value = (char*) child->children->content;
      check_numeric_value(id_value, __LINE__);
      int id = atoi(id_value);
      get_transient_by_id(id, &transients[i]);
      child = child->next;
      ++i;
   }
}

int get_grid_id_by_transient_id_in_component(const int component_index,
      const int transient_id) {
   check_component_parameter(component_index, __LINE__);
   check_transient_id(transient_id, __LINE__);
   xmlNodePtr component_node = get_component_node(component_index);
   xmlNodePtr transients_node = get_node_by_name(component_node, TRANSIENTS);
   xmlNodePtr child = transients_node->children;
   while (child) {
      if (child->type != XML_ELEMENT_NODE) {
         child = child->next;
         continue;
      }
      char* id_value = (char*) xmlGetProp(child, (const xmlChar*) ID_REF);
      check_numeric_value(id_value, __LINE__);
      int id = atoi(id_value);
      if (id != transient_id) {
         child = child->next;
         continue;
      }
      char* grid_id_value = (char*) xmlGetProp(child,
            (const xmlChar*) USES_GRID);
      check_numeric_value(grid_id_value, __LINE__);
      return atoi(grid_id_value);
   }
   char message[100];
   snprintf(message, sizeof(message),
         "No transient with ID %d found in component %d.", transient_id,
         component_index);
   abort_message(message, __FILE__, __LINE__);
   return -1;
}

int get_grid_id_by_transient_id_by_component_id(const int component_id,
      const int transient_id) {
   check_init(__LINE__);
   check_transient_id(transient_id, __LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr component_node = get_child_element_by_id_attribute(
         components_node, component_id);
   check_component_id(component_node, component_id, __LINE__);
   xmlNodePtr transients_node = get_node_by_name(component_node, TRANSIENTS);
   xmlNodePtr child = transients_node->children;
   while (child) {
      if (child->type != XML_ELEMENT_NODE) {
         child = child->next;
         continue;
      }
      char* id_value = (char*) xmlGetProp(child, (const xmlChar*) ID_REF);
      check_numeric_value(id_value, __LINE__);
      int id = atoi(id_value);
      if (id != transient_id) {
         child = child->next;
         continue;
      }
      char* grid_id_value = (char*) xmlGetProp(child,
            (const xmlChar*) USES_GRID);
      check_numeric_value(grid_id_value, __LINE__);
      return atoi(grid_id_value);
   }
   char message[100];
   snprintf(message, sizeof(message),
         "No transient with ID %d found in component with ID %d.", transient_id,
         component_id);
   abort_message(message, __FILE__, __LINE__);
   return -1;
}

// TODO remove
//int get_number_of_grids(const int component_index) {
//   check_component_parameter(component_index, __LINE__);
//   xmlNodePtr component_node = get_component_node(component_index);
//   xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
//   return get_number_of_elements_of_name(grids_node, GRID);
//}

// TODO remove
//int get_number_of_grids_by_component_id(const int component_id) {
//   check_init(__LINE__);
//   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
//   xmlNodePtr component_node = get_child_element_by_id_attribute(
//         components_node, component_id);
//   check_component_id(component_node, component_id, __LINE__);
//   xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
//   return get_number_of_elements_of_name(grids_node, GRID);
//}

// TODO remove
//int grid_id_exists_in_xml(const int grid_id) {
//   check_init(__LINE__);
//   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
//   xmlNodePtr component_node = components_node->children;
//   while (component_node) {
//      if (!xmlStrcmp(component_node->name, (const xmlChar*) COMPONENT)) {
//         xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
//         xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
//               grid_id);
//         if (grid_node != NULL) {
//            // found
//            return 1;
//         }
//      }
//      component_node = component_node->next;
//   }
//
//   // not found
//   return 0;
//}

// TODO remove
//void get_grids(const int component_index, grid grids[]) {
//   check_component_parameter(component_index, __LINE__);
//   xmlNodePtr component_node = get_component_node(component_index);
//   xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
//   xmlNodePtr children = grids_node->children;
//   int i = 0;
//   while (children) {
//      if (children->type != XML_ELEMENT_NODE) {
//         children = children->next;
//         continue;
//      }
//      grids[i].name = (char*) children->children->content;
//      char* id_value = (char*) xmlGetProp(children, (const xmlChar*) ID);
//      check_numeric_value(id_value, __LINE__);
//      grids[i].global_id = atoi(id_value);
//      children = children->next;
//      ++i;
//   }
//}

// TODO remove
//void get_grids_by_component_id(const int component_id, grid grids[]) {
//   check_init(__LINE__);
//   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
//   xmlNodePtr component_node = get_child_element_by_id_attribute(
//         components_node, component_id);
//   check_component_id(component_node, component_id, __LINE__);
//   xmlNodePtr grids_node = get_node_by_name(component_node, GRIDS);
//   xmlNodePtr children = grids_node->children;
//   int i = 0;
//   while (children) {
//      if (children->type != XML_ELEMENT_NODE) {
//         children = children->next;
//         continue;
//      }
//      grids[i].name = (char*) children->children->content;
//      char* id_value = (char*) xmlGetProp(children, (const xmlChar*) ID);
//      check_numeric_value(id_value, __LINE__);
//      grids[i].global_id = atoi(id_value);
//      children = children->next;
//      ++i;
//   }
//}

//void get_grid_by_id(const int grid_id, grid* grid) {
//   check_init(__LINE__);
//   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
//   xmlNodePtr children = components_node->children;
//   while (children) {
//      if (!xmlStrcmp(children->name, (const xmlChar*) COMPONENT)) {
//         xmlNodePtr grids_node = get_node_by_name(children, GRIDS);
//         xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
//               grid_id);
//         if (grid_node != NULL) {
//            grid->name = (char*) grid_node->children->content;
//            grid->global_id = grid_id;
//            return;
//         }
//      }
//      children = children->next;
//   }
//   char message[100];
//   snprintf(message, sizeof(message), "No grid with ID %d found.", grid_id);
//   abort_message(message, __FILE__, __LINE__);
//}

char* get_gridname_by_id(const int grid_id) {
   check_init(__LINE__);
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   xmlNodePtr children = components_node->children;
   while (children) {
      if (!xmlStrcmp(children->name, (const xmlChar*) COMPONENT)) {
         xmlNodePtr grids_node = get_node_by_name(children, GRIDS);
         xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
               grid_id);
         if (grid_node != NULL) {
            return (char*) grid_node->children->content;
         }
      }
      children = children->next;
   }
   char message[100];
   snprintf(message, sizeof(message), "No grid with ID %d found.", grid_id);
   abort_message(message, __FILE__, __LINE__);
   return NULL;
}

//* interface functions for <transients> **************************************/

int get_number_of_transients() {
   check_init(__LINE__);
   return no_of_transients;
}

int get_transient_id_by_transient_standard_name(
      const char* transient_standard_name) {
   check_init(__LINE__);
   xmlNodePtr transients_node = get_node_by_name(coupling, TRANSIENTS);
   xmlNodePtr transient_node = get_child_element_by_attribute(transients_node,
         TRANSIENT_STANDARD_NAME, transient_standard_name);
   if (transient_node == NULL) {
      return -1;
   }
   char* id_value = (char*) xmlGetProp(transient_node, (const xmlChar*) ID);
   check_numeric_value(id_value, __LINE__);
   return atoi(id_value);
}

int transient_id_exists_in_xml(const int transient_id) {
   check_init(__LINE__);
   xmlNodePtr transients_node = get_node_by_name(coupling, TRANSIENTS);
   xmlNodePtr transient_node = get_child_element_by_id_attribute(
         transients_node, transient_id);
   if (transient_node != NULL) {
      return 1; // found
   }
   return 0; // not found
}

char* get_transient_standard_name_by_transient_id(const int transient_id) {
   check_init(__LINE__);
   check_transient_id(transient_id, __LINE__);
   xmlNodePtr transients_node = get_node_by_name(coupling, TRANSIENTS);
   xmlNodePtr transient_node = get_child_element_by_id_attribute(
         transients_node, transient_id);
   return (char*) xmlGetProp(transient_node,
         (const xmlChar*) TRANSIENT_STANDARD_NAME);
}

int transient_standard_name_exists_in_xml(const char* transient_standard_name) {
   check_init(__LINE__);
   xmlNodePtr transients_node = get_node_by_name(coupling, TRANSIENTS);
   xmlNodePtr transient_node = get_child_element_by_attribute(transients_node,
         TRANSIENT_STANDARD_NAME, transient_standard_name);
   if (transient_node != NULL) {
      return 1; // found
   }
   return 0; // not found
}

void get_transient(const int transient_index, transient* transient) {
   check_transient_parameter(transient_index, __LINE__);
   xmlNodePtr transients_node = get_node_by_name(coupling, TRANSIENTS);
   xmlNodePtr transient_node = nth_node(transients_node, transient_index);
   transient->name = (char*) xmlGetProp(transient_node,
         (const xmlChar*) TRANSIENT_STANDARD_NAME);
   char* id_value = (char*) xmlGetProp(transient_node, (const xmlChar*) ID);
   check_numeric_value(id_value, __LINE__);
   transient->global_id = atoi(id_value);
}

void get_transient_by_id(const int transient_id, transient* transient) {
   check_init(__LINE__);
   xmlNodePtr transients_node = get_node_by_name(coupling, TRANSIENTS);
   xmlNodePtr transient_node = get_child_element_by_id_attribute(
         transients_node, transient_id);
   if (transient_node != NULL) {
      transient->name = (char*) xmlGetProp(transient_node,
            (const xmlChar*) TRANSIENT_STANDARD_NAME);
      transient->global_id = transient_id;
      return;
   }
   char message[100];
   snprintf(message, sizeof(message), "No transient with ID %d found.",
         transient_id);
   abort_message(message, __FILE__, __LINE__);
}

void get_all_transients(transient transients[]) {
   check_init(__LINE__);
   xmlNodePtr transients_node = get_node_by_name(coupling, TRANSIENTS);
   xmlNodePtr child = transients_node->children;
   int i = 0;
   while (child) {
      if (child->type != XML_ELEMENT_NODE
            || xmlStrcmp(child->name, (const xmlChar*) TRANSIENT)) {
         child = child->next;
         continue;
      }
      transients[i].name = (char*) xmlGetProp(child,
            (const xmlChar*) TRANSIENT_STANDARD_NAME);
      char* id_value = (char*) xmlGetProp(child, (const xmlChar*) ID);
      check_numeric_value(id_value, __LINE__);
      transients[i].global_id = atoi(id_value);
      child = child->next;
      i++;
   }
}

//* interface functions for <grids> *******************************************/

int get_number_of_grids() {
   check_init(__LINE__);
   return no_of_grids;
}

int grid_id_exists_in_xml(const int grid_id) {
   check_init(__LINE__);
   xmlNodePtr grids_node = get_node_by_name(coupling, GRIDS);
   xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
         grid_id);
   if (grid_node != NULL) {
      return 1; // found
   }
   return 0; // not found
}

char* get_grid_alias_name_by_grid_id(const int grid_id) {
   check_grid_id(grid_id, __LINE__);
   xmlNodePtr grids_node = get_node_by_name(coupling, GRIDS);
   xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
         grid_id);
   return (char*) xmlGetProp(grid_node, (const xmlChar*) ALIAS_NAME);
}

void get_grid(const int grid_index, grid* grid) {
   check_grid_parameter(grid_index, __LINE__);
   xmlNodePtr grids_node = get_node_by_name(coupling, GRIDS);
   xmlNodePtr grid_node = nth_node(grids_node, grid_index);
   grid->name = (char*) xmlGetProp(grid_node, (const xmlChar*) ALIAS_NAME);
   char* id_value = (char*) xmlGetProp(grid_node, (const xmlChar*) ID);
   check_numeric_value(id_value, __LINE__);
   grid->global_id = atoi(id_value);
}

void get_grid_by_id(const int grid_id, grid* grid) {
   check_grid_id(grid_id, __LINE__);
   xmlNodePtr grids_node = get_node_by_name(coupling, GRIDS);
   xmlNodePtr grid_node = get_child_element_by_id_attribute(grids_node,
         grid_id);
   grid->name = (char*) xmlGetProp(grid_node, (const xmlChar*) ALIAS_NAME);
   grid->global_id = grid_id;
}

void get_all_grids(grid grids[]) {
   check_init(__LINE__);
   xmlNodePtr grids_node = get_node_by_name(coupling, GRIDS);
   xmlNodePtr child = grids_node->children;
   int i = 0;
   while (child) {
      if (child->type != XML_ELEMENT_NODE
            || xmlStrcmp(child->name, (const xmlChar*) GRID)) {
         child = child->next;
         continue;
      }
      grids[i].name = (char*) xmlGetProp(child, (const xmlChar*) ALIAS_NAME);
      char* id_value = (char*) xmlGetProp(child, (const xmlChar*) ID);
      check_numeric_value(id_value, __LINE__);
      grids[i].global_id = atoi(id_value);
      child = child->next;
      i++;
   }
}

//* interface functions for <couples> *****************************************/

int get_number_of_couples() {
   check_init(__LINE__);
   return no_of_couples;
}

int get_first_component_id(const int couple_index) {
   check_couple_parameter(couple_index, __LINE__);
   xmlNodePtr couple_node = get_couple_node(couple_index);
   xmlNodePtr component1_node = get_node_by_name(couple_node, COMPONENT1);
   char* attribute_value = (char*) xmlGetProp(component1_node,
         (const xmlChar*) COMPONENT_ID);
   check_numeric_value(attribute_value, __LINE__);
   return atoi(attribute_value);
}

int get_second_component_id(const int couple_index) {
   check_couple_parameter(couple_index, __LINE__);
   xmlNodePtr couple_node = get_couple_node(couple_index);
   xmlNodePtr component2_node = get_node_by_name(couple_node, COMPONENT2);
   char* attribute_value = (char*) xmlGetProp(component2_node,
         (const xmlChar*) COMPONENT_ID);
   check_numeric_value(attribute_value, __LINE__);
   return atoi(attribute_value);
}

int get_minimal_period(const int couple_index) {
   check_couple_parameter(couple_index, __LINE__);
   xmlNodePtr couple_node = get_couple_node(couple_index);
   xmlNodePtr min_per_node = get_node_by_name(couple_node, MIN_PERIOD);
   char* content = (char*) min_per_node->children->content;
   check_numeric_value(content, __LINE__);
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

int get_transient_couple_transient_id(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   return get_transient_couple_attribute_value(couple_index,
         transient_couple_index, TRANSIENT_ID);
}

void get_transient_couple_transient(const int couple_index,
      const int transient_couple_index, transient* transient) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   int transient_id = get_transient_couple_attribute_value(couple_index,
         transient_couple_index, TRANSIENT_ID);
   get_transient_by_id(transient_id, transient);
}

int get_source_component_id(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr source_node = get_node_by_name(transient_couple_node, SOURCE);
   char* attribute_value = (char*) xmlGetProp(source_node,
         (const xmlChar*) COMPONENT_REF);
   check_numeric_value(attribute_value, __LINE__);
   int source_local_id = atoi(attribute_value);
   int global_component_id;
   switch (source_local_id) {
   case (1):
      global_component_id = get_first_component_id(couple_index);
      break;
   case (2):
      global_component_id = get_second_component_id(couple_index);
      break;
   default:
      global_component_id = -1;
      break;
   }
   return global_component_id;
}

int get_target_component_id(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr target_node = get_node_by_name(transient_couple_node, TARGET);
   char* attribute_value = (char*) xmlGetProp(target_node,
         (const xmlChar*) COMPONENT_REF);
   check_numeric_value(attribute_value, __LINE__);
   int target_local_id = atoi(attribute_value);
   int global_component_id;
   switch (target_local_id) {
   case (1):
      global_component_id = get_first_component_id(couple_index);
      break;
   case (2):
      global_component_id = get_second_component_id(couple_index);
      break;
   default:
      global_component_id = -1;
      break;
   }
   return global_component_id;
}

// TODO remove
//int get_source_grid_id(const int couple_index,
//      const int transient_couple_index) {
//   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
//   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
//               transient_couple_index);
//   xmlNodePtr source_node = get_node_by_name(transient_couple_node, SOURCE);
//   char* grid_id = (char*) xmlGetProp(source_node, (xmlChar*) USES_GRID);
//   check_numeric_value(grid_id, __LINE__);
//   return atoi(grid_id);
//}
//
//int get_target_grid_id(const int couple_index,
//      const int transient_couple_index) {
//   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
//   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
//                  transient_couple_index);
//   xmlNodePtr target_node = get_node_by_name(transient_couple_node, TARGET);
//   char* grid_id = (char*) xmlGetProp(target_node, (xmlChar*) USES_GRID);
//   check_numeric_value(grid_id, __LINE__);
//   return atoi(grid_id);
//}

int get_period_multiple(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr period_multiple_node = get_node_by_name(transient_couple_node,
         PERIOD_MULTIPLE);
   char* multiple = (char*) period_multiple_node->children->content;
   check_numeric_value(multiple, __LINE__);
   return atoi(multiple);
}

int get_coupling_period(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr coupling_period_node = get_node_by_name(transient_couple_node,
         COUPLING_PERIOD);
   char* value = (char*) coupling_period_node->children->content;
   check_numeric_value(value, __LINE__);
   return atoi(value);
}

char* get_coupling_period_unit(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr coupling_period_node = get_node_by_name(transient_couple_node,
         COUPLING_PERIOD);
   return (char*) xmlGetProp(coupling_period_node, (const xmlChar*) UNIT);
}

operation get_coupling_period_operation(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr coupling_period_node = get_node_by_name(transient_couple_node,
         COUPLING_PERIOD);
   char* value = (char*) xmlGetProp(coupling_period_node,
         (const xmlChar*) OPERATION);
   return operation_enum_from_string(value);
}

int get_coupling_lag(const int couple_index, const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr lag_node = get_node_by_name(transient_couple_node, LAG);
   char* value = (char*) lag_node->children->content;
   check_numeric_value(value, __LINE__);
   return atoi(value);
}

char* get_coupling_lag_unit(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr lag_node = get_node_by_name(transient_couple_node, LAG);
   return (char*) xmlGetProp(lag_node, (const xmlChar*) UNIT);
}

int get_component_id_of_interpolation_done_by(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr interpolation_requirements_node = get_node_by_name(
         transient_couple_node, INTERPOLATION_REQUIREMENTS);
   char* value = (char*) xmlGetProp(interpolation_requirements_node,
         (const xmlChar*) INTERPOLATION_DONE_BY);
   check_numeric_value(value, __LINE__);
   int local_id = atoi(value);
   int global_component_id;
   switch (local_id) {
   case (1):
      global_component_id = get_first_component_id(couple_index);
      break;
   case (2):
      global_component_id = get_second_component_id(couple_index);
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

enum interpolation_list get_interpolation(const int couple_index,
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
   return interpolation_enum_from_string(interpolation_name);
}

int has_mask_value(const int couple_index, const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr mask_value_node = get_node_by_name(transient_couple_node,
         MASK_VALUE);
   if (mask_value_node != NULL) {
      return 1; // exists
   }
   return 0; // does not exist
}

double get_mask_value(const int couple_index, const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr mask_value_node = get_node_by_name(transient_couple_node,
         MASK_VALUE);
   char* value = (char*) mask_value_node->children->content;
   check_numeric_value(value, __LINE__);
   return atof(value);
}

char* get_debug_mode_output_done_by(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr debug_mode_node = get_node_by_name(transient_couple_node,
         DEBUG_MODE);
   return (char*) xmlGetProp(debug_mode_node, (const xmlChar*) OUTPUT_DONE_BY);
}

int has_debug_mode_before_interpolation_value(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr debug_mode_node = get_node_by_name(transient_couple_node,
         DEBUG_MODE);
   char* value = (char*) xmlGetProp(debug_mode_node,
         (const xmlChar*) BEFORE_INTERPOLATION);
   if (value != NULL) {
      return 1;   // has attribute
   }
   return 0;      // does not have attribute
}

int get_debug_mode_before_interpolation(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   if (!has_debug_mode_before_interpolation_value(couple_index,
         transient_couple_index)) {
      char message[100];
      snprintf(message, sizeof(message),
            "No before_interpolation attribute at couple %d, transient couple %d.",
            couple_index, transient_couple_index);
      abort_message(message, __FILE__, __LINE__);
   }
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr debug_mode_node = get_node_by_name(transient_couple_node,
         DEBUG_MODE);
   if (!xmlStrcmp(
         xmlGetProp(debug_mode_node, (const xmlChar*) BEFORE_INTERPOLATION),
         (const xmlChar*) TRUE)) {
      return 1;   // true
   }
   return 0;      // false
}

int enforces_write_restart(const int couple_index,
      const int transient_couple_index) {
   check_couple_parameters(couple_index, transient_couple_index, __LINE__);
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   xmlNodePtr enforce_write_restard_node = get_node_by_name(
         transient_couple_node, ENFORCE_WRITE_RESTART);
   if (!xmlStrcmp(enforce_write_restard_node->children->content,
         (const xmlChar*) TRUE)) {
      return 1;   // true
   }
   return 0;      // false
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
   if (document == NULL || coupling == NULL
         || no_of_transients == -1|| no_of_components == -1
         || no_of_couples == -1 || no_of_transient_couples == NULL) {abort_message ("XML tree not initialized.",
      __FILE__, line);
   }
}

void check_string(const char* string, const int line) {
   check_init(line);
   if (string == NULL) {
      abort_message("Passed string is NULL.", __FILE__, line);
   }
   if (strcmp(string, "") == 0) {
      abort_message("Passed string is empty.", __FILE__, line);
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

void check_transient_parameter(const int transient_index, const int line) {
   check_init(line);
   if (transient_index >= no_of_transients) {
      fprintf(stderr, "Transient no. %d is not contained in XML tree. \n",
            transient_index);
      abort_message("Invalid parameter: transient index out of bounds.",
            __FILE__, line);
   }
}

void check_grid_parameter(const int grid_index, const int line) {
   check_init(line);
   if (grid_index >= no_of_grids) {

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

void check_couple_parameters(const int couple_index,
      const int transient_couple_index, const int line) {
   check_couple_parameter(couple_index, line);
   if (no_of_transient_couples[couple_index] == 0) {
      no_of_transient_couples[couple_index] = get_number_of_transient_couples(
            couple_index);
   }
   if (transient_couple_index >= no_of_transient_couples[couple_index]) {
      fprintf(stderr,
            "Transient couple no. %d is not contained in couple no. %d in XML tree. \n",
            transient_couple_index, couple_index);
      abort_message("Invalid parameter: transient couple index out of bounds.",
            __FILE__, line);
   }
}

void check_component_id(xmlNodePtr component_node, const int id, const int line) {
   if (component_node == NULL) {
      char message[100];
      snprintf(message, sizeof(message), "No component with ID %d found.", id);
      abort_message(message, __FILE__, line);
   }
}

void check_transient_id(const int transient_id, const int line) {
   if (!transient_id_exists_in_xml(transient_id)) {
      char message[100];
      snprintf(message, sizeof(message), "No transient with ID %d found.",
            transient_id);
      abort_message(message, __FILE__, line);
   }
}

void check_grid_id(const int grid_id, const int line) {
   check_init(line);
   if (!grid_id_exists_in_xml(grid_id)) {
      char message[100];
      snprintf(message, sizeof(message), "No grid with ID %d found.", grid_id);
      abort_message(message, __FILE__, line);
   }
}

void check_numeric_value(const char* value, const int line) {
   if (!is_numeric(value)) {
      fprintf(stderr, "Value '%s' is not a numeric value. At line %d", value,
            line);
   }
}

int get_number_of_component_elements(const xmlNodePtr coupling) {
   xmlNodePtr components = get_node_by_name(coupling, COMPONENTS);
   return get_number_of_elements_of_name(components, COMPONENT);
}

int get_number_of_transient_elements(const xmlNodePtr coupling) {
   xmlNodePtr transients = get_node_by_name(coupling, TRANSIENTS);
   return get_number_of_elements_of_name(transients, TRANSIENT);
}

int get_number_of_grid_elements(const xmlNodePtr coupling) {
   xmlNodePtr grids = get_node_by_name(coupling, GRIDS);
   return get_number_of_elements_of_name(grids, GRID);
}

int get_number_of_couple_elements(const xmlNodePtr coupling) {
   xmlNodePtr couples = get_node_by_name(coupling, COUPLES);
   return get_number_of_elements_of_name(couples, COUPLE);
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

xmlNodePtr get_child_element_by_attribute(const xmlNodePtr node,
      const char* attribute_name, const char* attribute_value) {
   xmlNodePtr child = node->children;
   int found = 0;
   while (child) {
      if (!xmlStrcmp(xmlGetProp(child, (const xmlChar*) attribute_name),
            (const xmlChar*) attribute_value)) {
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

int get_transient_couple_attribute_value(const int couple_index,
      const int transient_couple_index, const char* attribute_name) {
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple_index,
         transient_couple_index);
   char* attribute_value = (char*) xmlGetProp(transient_couple_node,
         (const xmlChar*) attribute_name);
   check_numeric_value(attribute_value, __LINE__);
   return atoi(attribute_value);
}

xmlNodePtr get_component_node(const int component_index) {
   xmlNodePtr components_node = get_node_by_name(coupling, COMPONENTS);
   return nth_node(components_node, component_index);
}

xmlNodePtr get_couple_node(const int couple_index) {
   xmlNodePtr couples_node = get_node_by_name(coupling, COUPLES);
   return nth_node(couples_node, couple_index);
}

xmlNodePtr get_transient_couple_node(const int couple_index,
      const int transient_couple) {
   xmlNodePtr couple_node = get_couple_node(couple_index);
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

enum operation operation_enum_from_string(const char* operation_str) {
   if (strcmp(operation_str, ACCUMULATE_STR) == 0) {
      return ACCUMULATE;
   } else if (strcmp(operation_str, AVERAGE_STR) == 0) {
      return AVERAGE;
   } else if (strcmp(operation_str, NONE_STR) == 0) {
      return NONE;
   } else {
      return NONE;
   }
}

int is_numeric(const char* s) {
   if (s == NULL || *s == '\0' || isspace(*s))
      return 0;
   char* p;
   strtod(s, &p); //! \todo check if this can be omitted
   return (*p == '\0');
}
