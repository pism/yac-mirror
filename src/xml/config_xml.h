#ifndef CONFIG_XML_H
#define CONFIG_XML_H

#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xmlschemas.h>
#include "interpolation_enum.h"


/** @file config_xml.h
 *
 * Interface for retrieving values given in coupling configuration XML file.
 * Parses XML file and provides interface function for accessing all values and
 * attributes.
 *
 * XML file must validate against schema coupling.xsd.
 */



//* typedefs ******************************************************************/


/// type for component, transient, and grid
typedef struct element_info {
  char* name;
  int global_id;
} component, transient, grid;



//* init and destroy **********************************************************/


/**
 * Parses the given xml file and initializes the document tree.
 *
 * @param filename with path
 */
void init_config_xml(const char* xml_filename, const char* schema_filename);

/**
 * Frees the document tree and sets the pointers of document and coupling to \c
 * NULL.
 */
void destroy_config_xml();



//* interface functions for <components> **************************************/


/**
 * @returns number of <component> elements
 */
int get_number_of_components();

/**
 * Checks if <component> element with given <name> value exists in coupling xml.
 *
 * @param name of component as specified in element <component><name>
 * @returns 1 if true, 0 if false
 */
// TODO test
int component_name_exists_in_xml(const char* component_name);

/**
 * Checks if <component> element with given ID exists in coupling xml.
 *
 * @param ID specifying a <component> element
 * @returns 1 if true, 0 if false
 */
// TODO test
int component_id_exists_in_xml(const int component_id);

/**
 * Gets ID of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @returns value of id attribute of <component>
 */
int get_component_id(const int component_index);

/**
 * Gets ID of component with given name.
 *
 * @throws error if component_name is NULL or ""
 * @param name of component as specified in element <component><name>
 * @returns value of id attribute of <component>
 * @returns -1 if there is no such <component> with given name
 */
int get_component_id_by_component_name(const char* component_name);

/**
 * Gets ID and name of given component.
 * Sets attributes of given component type.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @param component to set attributes
 */
void get_component(const int component_index, component* component);

/**
 * Gets ID and name of component with given ID.
 * Sets attributes of given component type.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param ID specifying a <component> element
 * @param component to set attributes
 */
void get_component_by_component_id(const int component_id,
      component* component);

/**
 * Gets ID of component with given name.
 * Sets attributes of given component type.
 *
 * @throws error if component_name is NULL or ""
 * @throws error if there is no such <component> with given name
 * @param name of component as specified in element <component><name>
 * @param component to set attributes
 */
void get_component_by_component_name(const char* component_name,
      component* component);

/**
 * Gets name of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @returns content of <name> element in <component>
 */
char* get_component_name(const int component_index);

/**
 * Gets name of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param ID specifying a <component> element
 * @returns content of <name> element in <component>
 */
char* get_component_name_by_component_id(const int component_id);

/**
 * Gets model name of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @returns content of <model> element in <component>
 */
char* get_component_model(const int component_index);

/**
 * Gets model name of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param ID specifying a <component> element
 * @returns content of <model> element in <component>
 */
char* get_component_model_by_component_id(const int component_id);

/**
 * Gets information of what is simulated in given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @returns content of <simulated> element in <component>
 */
char* get_component_simulated(const int component_index);

/**
 * Gets information of what is simulated in component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param ID specifying a <component> element
 * @returns content of <simulated> element in <component>
 */
char* get_component_simulated_by_component_id(const int component_id);

/**
 * Gets number of transients of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @returns number of <transient> elements in <component><transients>
 */
int get_number_of_transients(const int component_index);

/**
 * Gets number of transients of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param ID specifying a <component> element
 * @returns number of <transient> elements in <component><transients>
 */
int get_number_of_transients_by_component_id(const int component_id);

/**
 * Checks if <transient> element with given ID exists in coupling xml.
 *
 * @param ID specifying a <transient> element
 * @returns 1 if true, 0 if false
 */
// TODO test
int transient_id_exists_in_xml(const int transient_id);

/**
 * Gets IDs and names of all transients of given component.
 * Sets attributes of given transient types.
 *
 * Make sure to allocate memory for as many transient types as given by
 * @ref get_number_of_transients or
 * @ref get_number_of_transients_by_component_id.<br>
 * Example: \code transient* transients = malloc(number_of_transients * sizeof(transient)); \endcode
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @param transient[] to set attributes
 */
void get_transients(const int component_index,
      transient transient[]);

/**
 * Gets IDs and names of all transients of component with given ID.
 * Sets attributes of given transient types.
 *
 * Make sure to allocate memory for as many transient types as given by
 * @ref get_number_of_transients or
 * @ref get_number_of_transients_by_component_id.<br>
 * Example: \code transient* transients = malloc(number_of_transients * sizeof(transient)); \endcode
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param ID specifying a <component> element
 * @param transient[] to set attributes
 */
void get_transients_by_component_id(const int component_id,
      transient transient[]);

/**
 * Gets ID and name of transient with given ID.
 * Sets attributes of given transient type.
 *
 * Value of transient_id can be retrieved by e.g. \ref get_transients.
 *
 * @param ID specifying a <transient> element
 * @param transient to set attributes
 */
void get_transient_by_id(const int transient_id, transient* transient);

/**
 * Gets number of grids of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @returns number of <grid> elements in <component><grids>
 */
int get_number_of_grids(const int component_index);

/**
 * Gets number of grids of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param ID specifying a <component> element
 * @returns number of <grid> elements in <component><grids>
 */
int get_number_of_grids_by_component_id(const int component_id);

/**
 * Checks if <grid> element with given ID exists in coupling xml.
 *
 * @param ID specifying a <grid> element
 * @returns 1 if true, 0 if false
 */
// TODO test
int grid_id_exists_in_xml(const int grid_id);

/**
 * Gets IDs and names of all grids of given component.
 * Sets attributes of given grid types.
 *
 * Make sure to allocate memory for as many grid types as given by
 * @ref get_number_of_grids or
 * @ref get_number_of_grids_by_component_id.<br>
 * Example: \code grid* grids = malloc(number_of_grids * sizeof(grid)); \endcode
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param index specifying a <component> element, [0,n)
 * @param grid[] to set attributes
 */
void get_grids(const int component_index, grid grids[]);

/**
 * Gets IDs and names of all grids of component with given ID.
 * Sets attributes of given grid types.
 *
 * Make sure to allocate memory for as many grid types as given by
 * @ref get_number_of_grids or
 * @ref get_number_of_grids_by_component_id.<br>
 * Example: \code grid* grids = malloc(number_of_grids * sizeof(grid)); \endcode
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param ID specifying a <component> element
 * @param grid[] to set attributes
 */
void get_grids_by_component_id(const int component_id, grid grids[]);

/**
 * Gets ID and name of grid with given ID.
 * Sets attributes of given grid type.
 *
 * Value of grid_id can be retrieved by e.g. \ref get_grids.
 *
 * @param ID specifying a <grid> element
 * @param grid to set attributes
 */
void get_grid_by_id(const int grid_id, grid* grid);



//* interface functions for <couples> *****************************************/


/**
 * @returns number of <component> elements
 */
int get_number_of_couples();

/**
 * Gets global ID of first component of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @returns ID of referenced <component> element
 */
int get_first_component_id(const int couple_index);

/**
 * Gets global ID of second component of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @returns ID of referenced <component> element
 */
int get_second_component_id(const int couple_index);

/**
 * Gets minimal time period of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @returns content of <minimal_period> element
 */
int get_minimal_period(const int couple_index);

/**
 * Gets unit of minimal time period of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @returns value of unit attribute of <minimal_period> element
 */
char* get_minimal_period_unit(const int couple_index);

/**
 * Gets number of transient couples of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @returns number of <transient_couple> elements in <couple>
 */
int get_number_of_transient_couples(const int couple_index);

/**
 * Gets global ID of source component of given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns ID of referenced <component> element listed as source
 */
int get_source_component_id(const int couple_index,
      const int transient_couple_index);

/**
 * Gets global ID of target component of given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns ID of referenced <component> element listed as target
 */
int get_target_component_id(const int couple_index,
      const int transient_couple_index);

/**
 * Gets global ID of source transient of given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns ID of referenced <transient> element listed as source
 */
int get_source_transient_id(const int couple_index,
      const int transient_couple_index);

/**
 * Gets global ID of target transient of given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns ID of referenced <transient> element listed as target
 */
int get_target_transient_id(const int couple_index,
      const int transient_couple_index);

/**
 * Gets global ID of source grid of given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns ID of referenced <grid> element listed as source
 */
int get_source_grid_id(const int couple_index,
      const int transient_couple_index);

/**
 * Gets global ID of target grid of given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns ID of referenced <grid> element listed as target
 */
int get_target_grid_id(const int couple_index,
      const int transient_couple_index);

/**
 * Gets multiple of time period of given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns content of <period_multiple> element
 */
int get_period_multiple(const int couple_index,
      const int transient_couple_index);

/**
 * Gets global ID of component that does the interpolation.
 * Refers to either source or target component in given transient couple in
 * given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns ID of <component> element referenced by 'interpolation_done_by'
 * attribute in <interpolation_requirements> element
 */
int get_component_id_of_interpolation_done_by(const int couple_index,
      const int transient_couple_index);

/**
 * Gets number of interpolation of given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @returns number of <interpolation> elements in
 * <couple><transient_couple><interpolation_requirements>
 */
int get_number_of_interpolations(const int couple_index,
      const int transient_couple_index);

/**
 * Gets given interpolation in given transient couple in given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * Make sure that transient_couple_index is in range of [0,m) where m is the
 * number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * Make sure that interpolation_index is in range of [0,k) where k is the
 * number of interpolations, e.g. retrieved by
 * \ref get_number_of_interpolations. If the value exceeds this range, an error
 * will be thrown.
 *
 * @param index specifying a <couple> element, [0,n)
 * @param index specifying a <transient_couple> element, [0,m)
 * @param index specifying a <interpolation> element [0,k]
 * @returns enum value of <interpolation> element (\ref interpolation)
 */
enum interpolation_list get_interpolation(const int couple_index,
      const int transient_couple_index, const int interpolation_index);

#endif /* CONFIG_XML_H */
