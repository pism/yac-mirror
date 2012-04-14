#ifndef CONFIG_XML_H
#define CONFIG_XML_H

#include <libxml/parser.h>
#include <libxml/tree.h>

xmlDoc *document;
xmlNode *coupling;

void init(const char *filename);

void destroy();

int get_number_of_couples();

int get_first_component_id(const int couple);

int get_second_component_id(const int couple);

char* get_first_component_local_name(const int couple);

char* get_second_component_local_name(const int couple);

char* get_first_component_model_name(const int couple);

char* get_second_component_model_name(const int couple);

char* get_first_component_simulated(const int couple);

char* get_second_component_simulated(const int couple);

int get_minimal_period(const int couple);

char* get_minimal_period_unit(const int couple);

int get_number_of_transient_couples(const int couple);

int get_transient_couple_source_component_id(const int couple, const int transient_couple);

int get_transient_couple_target_component_id(const int couple, const int transient_couple);

char* get_transient_couple_source(const int couple, const int transient_couple);

char* get_transient_couple_target(const int couple, const int transient_couple);

// TODO implement
char* get_physical_unit(const int couple, const int transient_couple);  // TODO specify

char* get_numerics_datatype(const int couple, const int transient_couple);

int get_period_multiple(const int couple, const int transient_couple);

int get_interpolation_done_by_component_id(const int couple, const int transient_couple);

// TODO implement
char* get_interpolation_specifications(const int couple, const int transient_couple);  // TODO specify

#endif /* CONFIG_XML_H */
