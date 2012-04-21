#ifndef CONFIG_XML_H
#define CONFIG_XML_H

#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xmlschemas.h>

/** Holds the whole document tree. */
xmlDoc *document;
/** Holds the root element. */
xmlNode *coupling;

/**
 * Parses the given xml file and initializes the document tree.
 */
void init_config_xml(const char *filename);

/**
 * Frees the document tree and sets the pointers of document and coupling to
 * NULL.
 */
void destroy_config_xml();

/**
 * How many &lt;couple&gt; elements are in the XML?
 *
 * A couple represents two components coupled together.
 */
int get_number_of_couples();

/**
 * Returns the local ID of the first component of the given couple.
 *
 * "Local" means that this ID is unique only over the given XML document.
 *
 * @param couple no. of the couple [0,*]
 */
int get_first_component_id(const int couple);

/**
 * Gets the local ID of the second component of the given couple.
 *
 * "Local" means that this ID is unique only over the given XML document.
 *
 * @param couple no. of the couple [0,*]
 * @returns
 */
int get_second_component_id(const int couple);

/**
 * Returns the local name of the first component of the given couple.
 *
 * "Local" means that this name was locally given in this document and does not
 * belong to any standard.
 *
 * @param couple no. of the couple [0,*]
 */
char* get_first_component_local_name(const int couple);

/**
 * Returns the local name of the second component of the given couple.
 *
 * "Local" means that this name was locally given in this document and does not
 * belong to any standard.
 *
 * @param couple no. of the couple [0,*]
 */
char* get_second_component_local_name(const int couple);

/**
 * Returns the model name of the first component of the given couple.
 *
 * @param couple no. of the couple [0,*]
 */
char* get_first_component_model_name(const int couple);

/**
 * Returns the model name of the second component of the given couple.
 *
 * @param couple no. of the couple [0,*]
 */
char* get_second_component_model_name(const int couple);

/**
 * Returns what is been simulated in the first component of the given couple,
 * e.g. "ocean" or "atmosphere".
 *
 * @param couple no. of the couple [0,*]
 */
char* get_first_component_simulated(const int couple);

/**
 * Returns what is been simulated in the second component of the given couple,
 * e.g. "ocean" or "atmosphere".
 *
 * @param couple no. of the couple [0,*]
 */
char* get_second_component_simulated(const int couple);

/**
 * Returns the minimal time period of the given couple.
 *
 * @param couple no. of the couple [0,*]
 */
int get_minimal_period(const int couple);

/**
 * Returns the unit of the minimal time period of the given couple.
 *
 * @param couple no. of the couple [0,*]
 */
char* get_minimal_period_unit(const int couple);

/**
 * Returns the number of &lt;transient_couple&gt; elements in the given couple.
 *
 * A transient couple represents two transients coupled together.
 *
 * @param couple no. of the couple [0,*]
 */
int get_number_of_transient_couples(const int couple);

/**
 * Returns the local ID of the source component of the given couple, in the
 * given transient couple.
 *
 * A transient couple represents two transients coupled together.
 *
 * @param couple no. of the couple [0,*]
 * @param transient_couple no. of transient couple [0,*]
 */
int get_transient_couple_source_component_id(const int couple,
      const int transient_couple);

/**
 * Returns the local ID of the target component of the given couple, in the
 * given transient couple.
 *
 * A transient couple represents two transients coupled together.
 *
 * @param couple no. of the couple [0,*]
 * @param transient_couple no. of transient couple [0,*]
 */
int get_transient_couple_target_component_id(const int couple,
      const int transient_couple);

/**
 * Returns the transient standard name of the source transient of the given
 * transient couple, in the given couple.
 *
 * A transient couple represents two transients coupled together.
 *
 * @param couple no. of the couple [0,*]
 * @param transient_couple no. of transient couple [0,*]
 */
char* get_transient_couple_source(const int couple, const int transient_couple);

/**
 * Returns the transient standard name of the target transient of the given
 * transient couple, in the given couple.
 *
 * A transient couple represents two transients coupled together.
 *
 * @param couple no. of the couple [0,*]
 * @param transient_couple no. of transient couple [0,*]
 */
char* get_transient_couple_target(const int couple, const int transient_couple);

// TODO implement
// TODO specify
char* get_physical_unit(const int couple, const int transient_couple);

/**
 * Returns the numerics datatype of the given transient couple, in the given
 * couple.
 *
 * A transient couple represents two transients coupled together.
 *
 * @param couple no. of the couple [0,*]
 * @param transient_couple no. of transient couple [0,*]
 */
char* get_numerics_datatype(const int couple, const int transient_couple);

/**
 * Returns the multiple of the time period for the given transient couple, in
 * the given couple.
 *
 * A transient couple represents two transients coupled together.
 *
 * @param couple no. of the couple [0,*]
 * @param transient_couple no. of transient couple [0,*]
 */
int get_period_multiple(const int couple, const int transient_couple);

/**
 * Returns the local component ID of the very component that does the
 * interpolation; in the given transient couple, in the given couple.
 *
 * A transient couple represents two transients coupled together.
 *
 * @param couple no. of the couple [0,*]
 * @param transient_couple no. of transient couple [0,*]
 */
int get_interpolation_done_by_component_id(const int couple,
      const int transient_couple);

// TODO implement
// TODO specify
char* get_interpolation_specifications(const int couple,
      const int transient_couple);

#endif /* CONFIG_XML_H */
