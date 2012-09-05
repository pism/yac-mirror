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
 *
 * For some examples on how to use the routines listed hear see:
 * \ref config_xml_example_doc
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
 * @param xml_filename     filename of xml instance with relative path
 * @param schema_filename  filename of xml schema with relative path
 */
void init_config_xml(const char* xml_filename, const char* schema_filename);

/**
 * Frees the document tree and sets the pointers of document and coupling to \c
 * NULL.
 */
void destroy_config_xml();



//* interface functions for &lt;components&gt; ********************************/


/**
 * @returns number of &lt;component&gt; elements
 */
int get_number_of_components();

/**
 * Checks if &lt;component&gt; element with given &lt;name&gt; value exists in
 * coupling xml.
 *
 * @param component_name   name of component as specified in element &lt;component&gt;&lt;name&gt;
 * @returns 1 if true, 0 if false
 */
int component_name_exists_in_xml(const char* component_name);

/**
 * Checks if &lt;component&gt; element with given ID exists in coupling xml.
 *
 * @param component_id  ID specifying a &lt;component&gt; element
 * @returns 1 if true, 0 if false
 */
int component_id_exists_in_xml(const int component_id);

/**
 * Gets ID of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a &lt;component&gt; element, [0,n)
 * @returns value of id attribute of &lt;component&gt;
 */
int get_component_id(const int component_index);

/**
 * Gets ID of component with given name.
 *
 * @throws error if component_name is NULL or ""
 * @param component_name   name of component as specified in element &lt;component&gt;&lt;name&gt;
 * @returns value of id attribute of &lt;component&gt;
 * @returns -1 if there is no such &lt;component&gt; with given name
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
 * @param component_index  index specifying a &lt;component&gt; element, [0,n)
 * @param component        component to set attributes
 */
void get_component(const int component_index, component* component);

/**
 * Gets ID and name of component with given ID.
 * Sets attributes of given component type.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a &lt;component&gt; element
 * @param component     component to set attributes
 */
void get_component_by_component_id(const int component_id,
      component* component);

/**
 * Gets ID of component with given name.
 * Sets attributes of given component type.
 *
 * @throws error if component_name is NULL or ""
 * @throws error if there is no such &lt;component&gt; with given name
 * @param component_name   name of component as specified in element &lt;component&gt;&lt;name&gt;
 * @param component        component to set attributes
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
 * @param component_index  index specifying a &lt;component&gt; element, [0,n)
 * @returns content of &lt;name&gt; element in &lt;component&gt;
 */
char* get_component_name(const int component_index);

/**
 * Gets name of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a &lt;component&gt; element
 * @returns content of &lt;name&gt; element in &lt;component&gt;
 */
char* get_component_name_by_component_id(const int component_id);

/**
 * Gets model name of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a &lt;component&gt; element, [0,n)
 * @returns content of &lt;model&gt; element in &lt;component&gt;
 */
char* get_component_model(const int component_index);

/**
 * Gets model name of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a &lt;component&gt; element
 * @returns content of &lt;model&gt; element in &lt;component&gt;
 */
char* get_component_model_by_component_id(const int component_id);

/**
 * Gets information of what is simulated in given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a &lt;component&gt; element, [0,n)
 * @returns content of &lt;simulated&gt; element in &lt;component&gt;
 */
char* get_component_simulated(const int component_index);

/**
 * Gets information of what is simulated in component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a &lt;component&gt; element
 * @returns content of &lt;simulated&gt; element in &lt;component&gt;
 */
char* get_component_simulated_by_component_id(const int component_id);

/**
 * Gets number of transient elements in given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @returns number of \<transient\> child elements of \<component\>
 */
int get_number_of_transients_in_component(const int component_index);

/**
 * Gets number of transient elements in component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a &lt;component&gt; element
 * @returns number of \<transient\> child elements of \<component\>
 */
int get_number_of_transients_in_component_by_component_id(
      const int component_id);

/**
 * Gets IDs and names of all transients of given component.
 * Sets attributes of given transient types.
 *
 * Make sure to allocate memory for as many transient types as given by
 * @ref get_number_of_transients_in_component or
 * @ref get_number_of_transients_in_component_by_component_id.<br>
 * Example: \code transient* transients = malloc(number_of_transients * sizeof(transient)); \endcode
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a &lt;component&gt; element, [0,n)
 * @param transient[]      transient[] to set attributes
 */
void get_transients_in_component(const int component_index, transient transient[]);

/**
 * Gets IDs and names of all transients of component with given ID.
 * Sets attributes of given transient types.
 *
 * Make sure to allocate memory for as many transient types as given by
 * @ref get_number_of_transients_in_component or
 * @ref get_number_of_transients_in_component_by_component_id.<br>
 * Example: \code transient* transients = malloc(number_of_transients * sizeof(transient)); \endcode
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a &lt;component&gt; element
 * @param transient[]   transient[] to set attributes
 */
void get_transients_in_component_by_component_id(const int component_id,
      transient transient[]);

/**
 * Gets number of grids of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a &lt;component&gt; element, [0,n)
 * @returns number of &lt;grid&gt; elements in &lt;component&gt;&lt;grids&gt;
 */
int get_number_of_grids(const int component_index);

/**
 * Gets number of grids of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a &lt;component&gt; element
 * @returns number of &lt;grid&gt; elements in &lt;component&gt;&lt;grids&gt;
 */
int get_number_of_grids_by_component_id(const int component_id);

/**
 * Checks if &lt;grid&gt; element with given ID exists in coupling xml.
 *
 * @param grid_id ID specifying a &lt;grid&gt; element
 * @returns 1 if true, 0 if false
 */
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
 * @param component_index  index specifying a &lt;component&gt; element, [0,n)
 * @param grids[]          grid[] to set attributes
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
 * @param component_id  ID specifying a &lt;component&gt; element
 * @param grids[]       grid[] to set attributes
 */
void get_grids_by_component_id(const int component_id, grid grids[]);

/**
 * Gets ID and name of grid with given ID.
 * Sets attributes of given grid type.
 *
 * Value of grid_id can be retrieved by e.g. \ref get_grids.
 *
 * @param grid_id ID specifying a &lt;grid&gt; element
 * @param grid    grid to set attributes
 */
void get_grid_by_id(const int grid_id, grid* grid);


/**
 * Gets name of grid with given ID.
 *
 * Value of grid_id can be retrieved by e.g. \ref get_grids.
 *
 * @param grid_id ID specifying a &lt;grid&gt; element
 */
char* get_gridname_by_id(const int grid_id);


//* interface functions for <transients> **************************************/


/**
 * @returns number of \<transient\> elements
 */
int get_number_of_transients();

/**
 * Gets ID of transient with given transient standard name.
 *
 * @param transient_standard_name   as specified in attribute transient_standard_name of \<transient\> element
 * @returns ID specifying \<transient\> element, or -1 if element does not exist
 */
int get_transient_id_by_transient_standard_name(
      const char* transient_standard_name);

/**
 * Checks if &lt;transient&gt; element with given ID exists in coupling xml.
 *
 * @param transient_id  ID specifying a &lt;transient&gt; element
 * @returns 1 if true, 0 if false
 */
int transient_id_exists_in_xml(const int transient_id);

/**
 * Gets ID and transient standard name of given transient.
 * Sets attributes of given transient type.
 *
 * Make sure that transient_index is in range of [0,n) where n is the number of
 * transients, e.g. retrieved by \ref get_number_of_transients. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param transient_index  index specifying a &lt;transient&gt; element, [0,n)
 * @param transient        transient to set attributes
 */
void get_transient(const int transient_index, transient* transient);

/**
 * Gets ID and name of transient with given ID.
 * Sets attributes of given transient type.
 *
 * Value of transient_id can be retrieved by e.g. \ref get_transients.
 *
 * @param transient_id  ID specifying a &lt;transient&gt; element
 * @param transient     transient to set attributes
 */
void get_transient_by_id(const int transient_id, transient* transient);

/**
 * Gets IDs and transient standard names of all given transients in coupling xml.
 * Sets attributes of array given transient type.
 *
 * Make sure to allocate memory for as many transient types as given by
 * @ref get_number_of_transients<br>
 * Example: \code transient* transients = malloc(number_of_transients * sizeof(transient)); \endcode
 *
 * @param transients[]     transient[] to set attributes
 */
void get_all_transients(transient transients[]);



//* interface functions for &lt;couples&gt; ***********************************/


/**
 * @returns number of &lt;component&gt; elements
 */
int get_number_of_couples();

/**
 * Gets global ID of first component of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param couple_index  index specifying a &lt;couple&gt; element, [0,n)
 * @returns ID of referenced &lt;component&gt; element
 */
int get_first_component_id(const int couple_index);

/**
 * Gets global ID of second component of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param couple_index  index specifying a &lt;couple&gt; element, [0,n)
 * @returns ID of referenced &lt;component&gt; element
 */
int get_second_component_id(const int couple_index);

/**
 * Gets minimal time period of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param couple_index  index specifying a &lt;couple&gt; element, [0,n)
 * @returns content of &lt;minimal_period&gt; element
 */
int get_minimal_period(const int couple_index);

/**
 * Gets unit of minimal time period of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param couple_index  index specifying a &lt;couple&gt; element, [0,n)
 * @returns value of unit attribute of &lt;minimal_period&gt; element
 */
char* get_minimal_period_unit(const int couple_index);

/**
 * Gets number of transient couples of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param couple_index  index specifying a &lt;couple&gt; element, [0,n)
 * @returns number of &lt;transient_couple&gt; elements in &lt;couple&gt;
 */
int get_number_of_transient_couples(const int couple_index);

/**
 * Gets ID of transient of given transient couple.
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @returns ID of referenced &lt;transient&gt; element
 */
int get_transient_couple_transient_id(const int couple_index,
      const int transient_couple_index);

/**
 * Gets ID and transient standard name of transient of given transient couple.
 * Sets attributes of given transient type.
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @param transient     transient to set attributes
 * @returns ID of referenced &lt;transient&gt; element
 */
void get_transient_couple_transient(const int couple_index,
      const int transient_couple_index, transient* transient);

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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @returns ID of referenced &lt;component&gt; element listed as source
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @returns ID of referenced &lt;component&gt; element listed as target
 */
int get_target_component_id(const int couple_index,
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @returns ID of referenced &lt;grid&gt; element listed as source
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @returns ID of referenced &lt;grid&gt; element listed as target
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @returns content of &lt;period_multiple&gt; element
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @returns ID of &lt;component&gt; element referenced by 'interpolation_done_by'
 * attribute in &lt;interpolation_requirements&gt; element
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @returns number of &lt;interpolation&gt; elements in
 * &lt;couple&gt;&lt;transient_couple&gt;&lt;interpolation_requirements&gt;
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
 * @param couple_index           index specifying a &lt;couple&gt; element, [0,n)
 * @param transient_couple_index index specifying a &lt;transient_couple&gt; element, [0,m)
 * @param interpolation_index    index specifying a &lt;interpolation&gt; element [0,k]
 * @returns enum value of &lt;interpolation&gt; element (\ref interpolation)
 */
enum interpolation_list get_interpolation(const int couple_index,
      const int transient_couple_index, const int interpolation_index);

#endif /* CONFIG_XML_H */
