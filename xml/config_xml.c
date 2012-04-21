#include <string.h>
#include "utils.h"
#include "config_xml.h"

#define COMPONENT1     0
#define COMPONENT2     1
#define MINPERIOD      2
#define FIRSTTRANSIENT 3
#define SOURCE 0
#define TARGET 1

static const char UTF8[] = "UTF-8";
static const char LOCAL_ID[] = "local_id";
static const char LOCAL_NAME[] = "local_name";
static const char MODEL[] = "model";
static const char SIMULATED[] = "simulated";
static const char UNIT[] = "unit";
static const char TRANSIENT_COUPLE[] = "transient_couple";
static const char FROM[] = "from";
static const char TO[] = "to";
static const char SOURCE_NAME[] = "source";
static const char TARGET_NAME[] = "target";
static const char TRANSIENT_STANDARD_NAME[] = "transient_standard_name";
static const char NUMERICS[] = "numerics";
static const char DATATYPE[] = "datatype";
static const char PERIOD_MULTIPLE[] = "period_multiple";
static const char INTERPOLATION_REQUIREMENTS[] = "interpolation_requirements";
static const char INTERPOLATION_DONE_BY[] = "interpolation_done_by";

enum component_attribute {
   ATTR_LOCAL_ID = 0, ATTR_LOCAL_NAME = 1, ATTR_MODEL = 2, ATTR_SIMULATED = 3
};

// help functions declarations

int is_valid(const xmlDocPtr doc, const char* schema_filename);
char* get_component_attribute_value(const int couple, const int component_index,
      const enum component_attribute attribute);
int get_transient_couple_component_id(const int couple,
      const int transient_couple, const char* attribute_name);
char* get_transient_standard_name(const int couple, const int transient_couple,
      const int source_or_target);
xmlNodePtr get_transient_couple_node(const int couple,
      const int transient_couple);
xmlNodePtr nth_node(xmlNodePtr node, int n);
xmlNodePtr get_node_by_name(xmlNodePtr node, const char* name);

// interface functions

// TODO check if input is correct
// TODO optimize

void init_config_xml(const char *filename) {
   document = NULL;
   coupling = NULL;
   document = xmlReadFile(filename, UTF8, 0);
   if (document == NULL) {
      char* message = strcat("Could not parse file ", filename);
      abort_message(message, __FILE__, __LINE__);
   }
   coupling = xmlDocGetRootElement(document);
   if (coupling == NULL) {
      char* message = strcat(strcat("File ", filename), " is empty");
      abort_message(message, __FILE__, __LINE__);
   }
   if (is_valid(document, "./src/coupling.xsd")) {
      fprintf(stdout, "XML %s validates against schema.\n", filename);
   } else {
      abort_message("XML does not validate against schema.", __FILE__, __LINE__);
   }
   fprintf(stdout, "Initialized %s with root <%s>.\n", filename,
         coupling->name);
   xmlCleanupParser();
}

void destroy_config_xml() {
   if (document != NULL) {
      xmlFreeDoc(document);
   }
   coupling = NULL;
   document = NULL;
   fprintf(stdout, "Successfully freed document tree.\n");
}

int get_number_of_couples() {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return xmlChildElementCount(coupling);
}

int get_first_component_id(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   char* attribute_value = get_component_attribute_value(couple, COMPONENT1,
         ATTR_LOCAL_ID);
   // TODO error if attr_value != int
   return atoi(attribute_value);
}

int get_second_component_id(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   char* attribute_value = get_component_attribute_value(couple, COMPONENT2,
         ATTR_LOCAL_ID);
   // TODO error if attr_value != int
   return atoi(attribute_value);
}

char* get_first_component_local_name(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_component_attribute_value(couple, COMPONENT1, ATTR_LOCAL_NAME);
}

char* get_second_component_local_name(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_component_attribute_value(couple, COMPONENT2, ATTR_LOCAL_NAME);
}

char* get_first_component_model_name(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_component_attribute_value(couple, COMPONENT1, ATTR_MODEL);
}

char* get_second_component_model_name(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_component_attribute_value(couple, COMPONENT2, ATTR_MODEL);
}

char* get_first_component_simulated(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_component_attribute_value(couple, COMPONENT1, ATTR_SIMULATED);
}

char* get_second_component_simulated(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_component_attribute_value(couple, COMPONENT2, ATTR_SIMULATED);
}

int get_minimal_period(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   xmlNodePtr couple_node = nth_node(coupling->children, couple);
   xmlNodePtr minimal_period_node = nth_node(couple_node->children, MINPERIOD);
   xmlChar* content = minimal_period_node->children->content;
   // TODO error if attr_value != int
   return atoi((char*) content);
}

char* get_minimal_period_unit(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   xmlNodePtr couple_node = nth_node(coupling->children, couple);
   xmlNodePtr minimal_period_node = nth_node(couple_node->children, MINPERIOD);
   xmlChar* attribute_value = xmlGetProp(minimal_period_node,
         (const xmlChar*) UNIT);
   return (char*) attribute_value;
}

int get_number_of_transient_couples(const int couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   xmlNodePtr couple_node = nth_node(coupling->children, couple);
   xmlNodePtr couple_node_children = couple_node->children;
   int i = 0;
   while (couple_node_children) {
      if (!xmlStrcmp(couple_node_children->name,
            (const xmlChar*) TRANSIENT_COUPLE)) {
         ++i;
      }
      couple_node_children = couple_node_children->next;
   }
   // TODO test if i == 0
   return i;
}

int get_transient_couple_source_component_id(const int couple,
      const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_transient_couple_component_id(couple, transient_couple, FROM);
}

int get_transient_couple_target_component_id(const int couple,
      const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_transient_couple_component_id(couple, transient_couple, TO);
}

char* get_transient_couple_source(const int couple, const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_transient_standard_name(couple, transient_couple, SOURCE);
}

char* get_transient_couple_target(const int couple, const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   return get_transient_standard_name(couple, transient_couple, TARGET);
}

char* get_physical_unit(const int couple, const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   // TODO implement
   return NULL;
}

char* get_numerics_datatype(const int couple, const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple,
         transient_couple);
   xmlNodePtr numerics_node = get_node_by_name(transient_couple_node->children,
         NUMERICS);
   xmlChar* datatype = xmlGetProp(numerics_node, (const xmlChar*) DATATYPE);
   return (char*) datatype;
}

int get_period_multiple(const int couple, const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple,
         transient_couple);
   xmlNodePtr period_multiple_node = get_node_by_name(
         transient_couple_node->children, PERIOD_MULTIPLE);
   xmlChar* content = period_multiple_node->children->content;
   printf("content: %s\n", content);
   // TODO error if attr_value != int
   return atoi((char*) content);
}

int get_interpolation_done_by_component_id(const int couple,
      const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple,
         transient_couple);
   xmlNodePtr interpolation_requirements_node = get_node_by_name(
         transient_couple_node->children, INTERPOLATION_REQUIREMENTS);
   xmlChar* done_by = xmlGetProp(interpolation_requirements_node,
         (const xmlChar*) INTERPOLATION_DONE_BY);
   // TODO error if attr_value != int
   return atoi((char*) done_by);
}

char* get_interpolation_specifications(const int couple,
      const int transient_couple) {
   if (document == NULL || coupling == NULL) {
      abort_message("XML tree not initialized", __FILE__, __LINE__);
   }
   // TODO implement
   return NULL;
}

// help functions implementations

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

char* get_component_attribute_value(const int couple, const int component_index,
      const enum component_attribute attribute) {
   xmlNodePtr couple_node = nth_node(coupling->children, couple);
   xmlNodePtr component_node = nth_node(couple_node->children, component_index);
   xmlChar* attribute_value = NULL;
   switch (attribute) {
   case ATTR_LOCAL_ID:
      attribute_value = xmlGetProp(component_node, (const xmlChar*) LOCAL_ID);
      break;
   case ATTR_LOCAL_NAME:
      attribute_value = xmlGetProp(component_node, (const xmlChar*) LOCAL_NAME);
      break;
   case ATTR_MODEL:
      attribute_value = xmlGetProp(component_node, (const xmlChar*) MODEL);
      break;
   case ATTR_SIMULATED:
      attribute_value = xmlGetProp(component_node, (const xmlChar*) SIMULATED);
      break;
   }
   if (attribute_value == NULL) {
      printf("Error: could not determine attribute from enum.\n");
      return NULL;
   }
   char* local_name_copy = (char*) attribute_value;
   return local_name_copy;
}

int get_transient_couple_component_id(const int couple,
      const int transient_couple, const char* attribute_name) {
   xmlNodePtr transient_couple_node = get_transient_couple_node(couple,
         transient_couple);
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

xmlNodePtr get_transient_couple_node(const int couple,
      const int transient_couple) {
   xmlNodePtr couple_node = nth_node(coupling->children, couple);
   return nth_node(couple_node->children, FIRSTTRANSIENT + transient_couple);
}

xmlNodePtr nth_node(xmlNodePtr node, int n) {
   while (node) {
      if (node->type != XML_ELEMENT_NODE)
         node = node->next;
      else if (n == 0)
         return node;
      else {
         --n;
         node = node->next;
      }
   }
   return NULL;
}

xmlNodePtr get_node_by_name(xmlNodePtr node, const char* name) {
   while (node) {
      if (!xmlStrcmp(node->name, (const xmlChar*) name)) {
         return node;
      }
      node = node->next;
   }
   return NULL;
}
