/**
 * @file config_xml.h
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 *         Teresa Holfeld <teresa.holfeld@zmaw.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 *             Teresa Holfeld <teresa.holfeld@zmaw.de>
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#ifndef CONFIG_XML_H
#define CONFIG_XML_H

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef USE_XML2
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xmlschemas.h>
#endif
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



//* typedefs, enums ***********************************************************/


/// type for component, transient, and grid
typedef struct element_info {
   char * name;
   int global_id;
} component, transient, grid;

/// enum for time operation in coupling period
typedef enum time_operation {
   T_ACCUMULATE, T_AVERAGE, T_NONE
} operation;



//* init and destroy **********************************************************/


/**
 * Parses the given xml file and initializes the document tree.
 *
 * @throws error if xml or schema file does not exist
 * @throws error if xml file could not be parsed, or parsing failed
 * @throws error if xml file does not validate against schema
 * @param xml_filename     filename of xml instance with relative path
 * @param schema_filename  filename of xml schema with relative path
 */
void init_config_xml(const char * xml_filename, const char * schema_filename);

/**
 * Frees corresponding xmlChar in xml tree.
 *
 * @param string  pointer to char in xml tree
 */
void free_xml_string(const char * string);

/**
 * Frees corresponding xmlChar in xml tree.
 *
 * @param component  containing pointer to char in xml tree
 */
void free_xml_component(component * component);

/**
 * Frees corresponding xmlChar in xml tree.
 *
 * @param components  containing pointers to char in xml tree
 */
void free_xml_components(component * components);

/**
 * Frees corresponding xmlChar in xml tree.
 *
 * @param transient  containing pointer to char in xml tree
 */
void free_xml_transient(transient * transient);

/**
 * Frees corresponding xmlChar in xml tree.
 *
 * @param transients  array of transients containing pointers to char in xml tree
 * @param n           size of array
 */
void free_xml_transients(transient * transients, const int n);

/**
 * Frees corresponding xmlChar in xml tree.
 *
 * @param grid  containing pointer to char in xml tree
 */
void free_xml_grid(grid * grid);

/**
 * Frees corresponding xmlChar in xml tree.
 *
 * @param grids  array of grids containing pointers to char in xml tree
 * @param n      size of array
 */
void free_xml_grids(grid * grids, const int n);

/**
 * Frees the document tree and sets the pointers of document and coupling to \c
 * NULL.
 */
void destroy_config_xml();



//* interface functions for \<components\> ************************************/


/**
 * @returns number of \<component\> elements
 */
int get_number_of_components();

/**
 * Checks if \<component\> element with given \<name\> value exists in
 * coupling xml.
 *
 * @param component_name   name of component as specified in element \<component\>\<name\>
 * @returns 1 if true, 0 if false
 */
int component_name_exists_in_xml(const char * component_name);

/**
 * Checks if \<component\> element with given ID exists in coupling xml.
 *
 * @param component_id  ID specifying a \<component\> element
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
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @returns value of id attribute of \<component\>
 */
int get_component_id(const int component_index);

/**
 * Gets ID of component with given name.
 *
 * @throws error if component_name is NULL or ""
 * @param component_name   name of component as specified in element \<component\>\<name\>
 * @returns value of id attribute of \<component\>
 * @returns -1 if there is no such \<component\> with given name
 */
int get_component_id_by_component_name(const char * component_name);

/**
 * Gets ID and name of given component.
 * Sets attributes of given component type.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * After using it, \ref free_xml_component has to be called on component.
 *
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @param component        component to set attributes
 */
void get_component(const int component_index, component * component);

/**
 * Gets ID and name of component with given ID.
 * Sets attributes of given component type.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * After using it, \ref free_xml_component has to be called on component.
 *
 * @param component_id  ID specifying a \<component\> element
 * @param component     component to set attributes
 */
void get_component_by_component_id(const int component_id,
      component * component);

/**
 * Gets ID of component with given name.
 * Sets attributes of given component type.
 *
 * After using it, \ref free_xml_component has to be called on component.
 *
 * @throws error if component_name is NULL or ""
 * @throws error if there is no such \<component\> with given name
 * @param component_name   name of component as specified in element \<component\>\<name\>
 * @param component        component to set attributes
 */
void get_component_by_component_name(const char * component_name,
      component * component);

/**
 * Gets name of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @returns content of \<name\> element in \<component\>
 */
const char * get_component_name(const int component_index);

/**
 * Gets name of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a \<component\> element
 * @returns content of \<name\> element in \<component\>
 */
const char * get_component_name_by_component_id(const int component_id);

/**
 * Gets model name of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @returns content of \<model\> element in \<component\>
 */
const char * get_component_model(const int component_index);

/**
 * Gets model name of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a \<component\> element
 * @returns content of \<model\> element in \<component\>
 */
const char * get_component_model_by_component_id(const int component_id);

/**
 * Gets information of what is simulated in given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @returns content of \<simulated\> element in \<component\>
 */
const char * get_component_simulated(const int component_index);

/**
 * Gets information of what is simulated in component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a \<component\> element
 * @returns content of \<simulated\> element in \<component\>
 */
const char * get_component_simulated_by_component_id(const int component_id);

/*
 * Gets timestep of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @returns content of \<timestep\> element in \<component\>
 */
//int get_component_timestep(const int component_index);

/*
 * Gets timestep of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a \<component\> element
 * @returns content of \<timestep\> element in \<component\>
 */
//int get_component_timestep_by_component_id(const int component_id);

/*
 * Gets timestep unit of given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * After using it, \ref free_xml_string has to be called on returned char *.
 *
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @returns content of "unit" attribute of \<timestep\> element in
 * \<component\>
 */
//const char * get_component_timestep_unit(const int component_index);

/*
 * Gets timestep unit of component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * After using it, \ref free_xml_string has to be called on returned char *.
 *
 * @param component_id  ID specifying a \<component\> element
 * @returns content of "unit" attribute of \<timestep\> element in
 * \<component\>
 */
//const char * get_component_timestep_unit_by_component_id(
//      const int component_id);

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
// TODO rename
int get_number_of_transients_in_component(const int component_index);

/**
 * Gets number of transient elements in component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * @param component_id  ID specifying a \<component\> element
 * @returns number of \<transient\> child elements of \<component\>
 */
// TODO rename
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
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @param transient[]      transient[] to set attributes
 */
// TODO rename
void get_transients_in_component(const int component_index,
      transient transient[]);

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
 * @param component_id  ID specifying a \<component\> element
 * @param transient[]   transient[] to set attributes
 */
// TODO rename
void get_transients_in_component_by_component_id(const int component_id,
      transient transient[]);

/**
 * Gets grid ID of transient with given ID in given component.
 *
 * Make sure that component_index is in range of [0,n) where n is the number of
 * components, e.g. retrieved by \ref get_number_of_components. If the value
 * exceeds this range, an error will be thrown.
 *
 * Make sure that transient_id is a valid ID of an existing transient. If the ID
 * value does not refer to an existing transient, or is not contained in the
 * given component, an error will be thrown.
 *
 * @param component_index  index specifying a \<component\> element, [0,n)
 * @param transient_id     ID specifying a \<transient\> element
 */
// TODO rename
int get_grid_id_by_transient_id_in_component(const int component_index,
      const int transient_id);

/**
 * Gets grid ID of transient with given ID in component with given ID.
 *
 * Value of component_id can be retrieved by e.g. \ref get_component_id.
 *
 * Make sure that transient_id is a valid ID of an existing transient. If the ID
 * value does not refer to an existing transient, or is not contained in the
 * given component, an error will be thrown.
 *
 * @param component_id  ID specifying a \<component\> element
 * @param transient_id  ID specifying a \<transient\> element
 */
// TODO rename
int get_grid_id_by_transient_id_by_component_id(const int component_id,
      const int transient_id);



//* interface functions for \<transients\> ************************************/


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
      const char * transient_standard_name);

/**
 * Checks if \<transient\> element with given ID exists in coupling xml.
 *
 * @param transient_id  ID specifying a \<transient\> element
 * @returns 1 if true, 0 if false
 */
int transient_id_exists_in_xml(const int transient_id);

/**
 * Gets transient standard name of transient with given ID.
 *
 * After using it, \ref free_xml_string has to be called on returned char *.
 *
 * @param transient_id  ID specifying a \<transient\> element
 * @returns value of attribute "transient_standard_name" of element
 * \<transient\>
 */
const char * get_transient_standard_name_by_transient_id(
      const int transient_id);

/**
 * Checks if \<transient\> element with given transient standard name exists in
 * coupling xml.
 *
 * @param transient_standard_name   as specified in attribute
 * transient_standard_name of \<transient\> element
 * @returns 1 if true, 0 if false
 */
int transient_standard_name_exists_in_xml(const char * transient_standard_name);

/**
 * Gets ID and transient standard name of given transient.
 * Sets attributes of given transient type.
 *
 * Make sure that transient_index is in range of [0,n) where n is the number of
 * transients, e.g. retrieved by \ref get_number_of_transients. If the value
 * exceeds this range, an error will be thrown.
 *
 * After using it, \ref free_xml_transient has to be called on transient.
 *
 * @param transient_index  index specifying a \<transient\> element, [0,n)
 * @param transient        transient to set attributes
 */
void get_transient(const int transient_index, transient * transient);

/**
 * Gets ID and name of transient with given ID.
 * Sets attributes of given transient type.
 *
 * Value of transient_id can be retrieved by e.g.
 * \ref get_transient_id_by_transient_standard_name.
 *
 * After using it, \ref free_xml_transient has to be called on transient.
 *
 * @param transient_id  ID specifying a \<transient\> element
 * @param transient     transient to set attributes
 */
void get_transient_by_id(const int transient_id, transient * transient);

/**
 * Gets IDs and transient standard names of all given transients in coupling
 * xml.
 * Sets attributes of array given transient type.
 *
 * Make sure to allocate memory for as many transient types as given by
 * @ref get_number_of_transients<br>
 * Example: \code transient* transients = malloc(number_of_transients * sizeof(transient)); \endcode
 *
 * After using it, \ref free_xml_transients has to be called on transients[].
 *
 * @param transients[]     transient[] to set attributes
 */
void get_all_transients(transient transients[]);



//* interface functions for \<grids\> *****************************************/


/**
 * @returns number of \<grid\> elements
 */
int get_number_of_grids();

/**
 * Checks if \<grid\> element with given ID exists in coupling xml.
 *
 * @param grid_id  ID specifying a \<grid\> element
 * @returns 1 if true, 0 if false
 */
int grid_id_exists_in_xml(const int grid_id);

/**
 * Gets alias name of grid with given ID.
 *
 * Value of grid_id can be retrieved by e.g. \ref get_grid.
 *
 * After using it, \ref free_xml_string has to be called on returned char *.
 *
 * @param grid_id ID specifying a \<grid\> element
 */
const char * get_grid_alias_name_by_grid_id(const int grid_id);

/**
 * Gets ID and alias name of given grid.
 * Sets attributes of given grid type.
 *
 * Make sure that grid_index is in range of [0,n) where n is the number of
 * grids, e.g. retrieved by \ref get_number_of_grids.
 * If the value exceeds this range, an error will be thrown.
 *
 * After using it, \ref free_xml_grid has to be called on grid.
 *
 * @param grid_index  index specifying a \<grid\> element, [0,n)
 * @param grid        grid to set attributes
 */
void get_grid(const int grid_index, grid * grid);

/**
 * Gets ID and alias name of grid with given ID.
 * Sets attributes of given grid type.
 *
 * After using it, \ref free_xml_grid has to be called on grid.
 *
 * @param grid_id ID specifying a \<grid\> element
 * @param grid    grid to set attributes
 */
void get_grid_by_id(const int grid_id, grid * grid);

/**
 * Gets IDs and alias names of all given grids in coupling xml.
 * Sets attributes of array given grid type.
 *
 * Make sure to allocate memory for as many transient types as given by
 * @ref get_number_of_grids<br>
 * Example: \code grid* grids = malloc(number_of_grids * sizeof(grid)); \endcode
 *
 * After using it, \ref free_xml_grids has to be called on grid.
 *
 * @param grids[]     grid[] to set attributes
 */
void get_all_grids(grid grids[]);



//* interface functions for \<dates\> and \<timestep_unit\> *******************/


/**
 * @returns value of \<start_date\> element in \<dates\>
 */
const char * get_start_date();

/**
 * @returns value of \<end_date\> element in \<dates\>
 */
const char * get_end_date();

/**
 * @returns value of \<timestep_unit\> element
 */
// TODO enum
const char * get_timestep_unit();



//* interface functions for \<couples\> ***************************************/


/**
 * @returns number of \<couple\> elements
 */
int get_number_of_couples();

/**
 * Gets global ID of first component of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param couple_index  index specifying a \<couple\> element, [0,n)
 * @returns ID of referenced \<component\> element
 */
int get_first_component_id(const int couple_index);

/**
 * Gets global ID of second component of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param couple_index  index specifying a \<couple\> element, [0,n)
 * @returns ID of referenced \<component\> element
 */
int get_second_component_id(const int couple_index);

/**
 * Gets number of transient couples of given couple.
 *
 * Make sure that couple_index is in range of [0,n) where n is the number of
 * couples, e.g. retrieved by \ref get_number_of_couples. If the value exceeds
 * this range, an error will be thrown.
 *
 * @param couple_index  index specifying a \<couple\> element, [0,n)
 * @returns number of \<transient_couple\> elements in \<couple\>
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns ID of referenced \<transient\> element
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
 * After using it, \ref free_xml_transient has to be called on transient.
 *
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param transient     transient to set attributes
 * @returns ID of referenced \<transient\> element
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns ID of referenced \<component\> element listed as source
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns ID of referenced \<component\> element listed as target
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns ID of \<grid\> element referenced by source transient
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns ID of \<grid\> element referenced by target transient
 */
int get_target_grid_id(const int couple_index,
      const int transient_couple_index);

/**
 * Gets the source timestep of given transient couple in given couple.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns value of \<source\> element in \<timestep\> element
 */
int get_source_timestep(const int couple_index,
      const int transient_couple_index);

/**
 * Gets the target timestep of given transient couple in given couple.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns value of \<target\> element in \<timestep\> element
 */
int get_target_timestep(const int couple_index,
      const int transient_couple_index);

/**
 * Gets coupling period of given transient couple in given couple.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns content of \<coupling_period\> element in <\timestep\> element
 */
int get_coupling_period(const int couple_index,
      const int transient_couple_index);

/**
 * Gets unit of coupling period of given transient couple in given couple.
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
 * After using it, \ref free_xml_string has to be called on returned char *.
 *
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns content of operation attribute of \<coupling_period\> element in <\timestep\> element
 */
operation get_coupling_period_operation(const int couple_index,
      const int transient_couple_index);

/**
 * Gets coupling lag of given transient couple in given couple.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns content of \<lag\> element in <\timestep\> element
 */
int get_coupling_lag(const int couple_index, const int transient_couple_index);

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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns ID of \<component\> element referenced by 'interpolation_done_by'
 * attribute in \<interpolation_requirements\> element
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns number of \<interpolation\> elements in
 * \<couple\>\<transient_couple\>\<interpolation_requirements\>
 */
int get_number_of_interpolations(const int couple_index,
      const int transient_couple_index);

/**
 * Compares child elements of 2 \<interpolation_requirement\> elements.
 *
 * If the lists specify the same sequence of interpolation methods, the method
 * will return 1. This will be the case even if the parameters of same methods
 * specify different values.
 *
 * Make sure that couple_index_1 and couple_index_2 are in range of [0,n) where
 * n is the number of couples, e.g. retrieved by \ref get_number_of_couples.
 * If the value exceeds this range, an error will be thrown. couple_index_1 and
 * couple_index_2 can have the same value, ergo specifying the same couple
 * element.
 *
 * Make sure that transient_couple_index_1 and transient_couple_index_2 are in
 * range of [0,m) where m is the number of transient_couples, e.g. retrieved by
 * \ref get_number_of_transient_couples. If the value exceeds this range, an
 * error will be thrown.
 *
 * @param couple_index_1            index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index_1  index specifying a \<transient_couple\> element, [0,m)
 * @param couple_index_2            index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index_2  index specifying a \<transient_couple\> element, [0,m)
 * @returns 1 if interpolation lists are equal, 0 otherwise
 */
int compare_interpolation_lists(const int couple_index_1,
      const int transient_couple_index_1, const int couple_index_2,
      const int transient_couple_index_2);

/**
 * Gets interpolation method of given interpolation in given transient couple
 * in given couple.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param interpolation_index    index specifying a \<interpolation\> element [0,k]
 * @returns enum value of method attribute of \<interpolation\> element
 */
enum interpolation_list get_interpolation_method(const int couple_index,
      const int transient_couple_index, const int interpolation_index);

/**
 * Checks if given interpolation in given transient couple in given couple has
 * parameter specified.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param interpolation_index    index specifying a \<interpolation\> element [0,k]
 * @returns 1 if parameter was specified, 0 otherwise
 */
int interpolation_has_parameters(const int couple_index,
      const int transient_couple_index, const int interpolation_index);

/**
 * Checks if given interpolation in given transient couple in given couple has
 * a given parameter specified.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param interpolation_index    index specifying a \<interpolation\> element [0,k]
 * @param parameter              name of attribute specifying the parameter
 * @returns 1 if parameter was specified, 0 otherwise
 */
int interpolation_has_parameter(const int couple_index,
      const int transient_couple_index, const int interpolation_index,
      const char * parameter);

/**
 * Gets the number of parameters of given interpolation in given transient
 * couple in given couple.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param interpolation_index    index specifying a \<interpolation\> element [0,k]
 * @returns number of parameters
 */
int get_interpolation_number_of_parameters(const int couple_index,
      const int transient_couple_index, const int interpolation_index);

/**
 * Gets the name of the given parameter in given interpolation in given
 * transient couple in given couple.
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
 * Make sure that parameter_index is in range of [0,l) where l is the number of
 * parameters, e.g. retrieved by \ref get_interpolation_number_of_parameters.
 * If the value exceeds this range, an
 * error will be thrown.
 *
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param interpolation_index    index specifying a \<interpolation\> element, [0,k]
 * @param parameter_index        index specifying the parameter, [0,l)
 * @returns name of attribute specified by parameter in \<interpolation\> element
 */
const char * get_interpolation_parameter_name(const int couple_index,
      const int transient_couple_index, const int interpolation_index,
      const int parameter_index);

/**
 * Gets the value of the given parameter in given interpolation in given
 * transient couple in given couple.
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
 * Make sure specified parameter exists in interpolation, otherwise an error
 * will be thrown. Can be checked by \ref interpolation_has_parameter.
 *
 * After using it, \ref free_xml_string has to be called on returned char *.
 *
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param interpolation_index    index specifying a \<interpolation\> element [0,k]
 * @param parameter              name of attribute specifying the parameter
 * @returns value of attribute specified by parameter in \<interpolation\> element
 */
const char * get_interpolation_parameter_value_string(const int couple_index,
      const int transient_couple_index, const int interpolation_index,
      const char * parameter);

/**
 * Gets the integer value of the given parameter in given interpolation in given
 * transient couple in given couple.
 *
 * Only use this function if the expected type of the given parameter is of type
 * int. If it is not, an error will be thrown.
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
 * Make sure specified parameter exists in interpolation, otherwise an error
 * will be thrown. Can be checked by \ref interpolation_has_parameter
 *
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param interpolation_index    index specifying a \<interpolation\> element [0,k]
 * @param parameter              name of attribute specifying the parameter
 * @returns int value of attribute specified by parameter in \<interpolation\> element
 */
const int get_interpolation_parameter_value_int(const int couple_index,
      const int transient_couple_index, const int interpolation_index,
      const char * parameter);

/**
 * Gets the double value of the given parameter in given interpolation in given
 * transient couple in given couple.
 *
 * Only use this function if the expected type of the given parameter is of type
 * double. If it is not, an error will be thrown.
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
 * Make sure specified parameter exists in interpolation, otherwise an error
 * will be thrown. Can be checked by \ref interpolation_has_parameter
 *
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @param interpolation_index    index specifying a \<interpolation\> element [0,k]
 * @param parameter              name of attribute specifying the parameter
 * @returns double value of attribute specified by parameter in \<interpolation\> element
 */
const double get_interpolation_parameter_value_double(const int couple_index,
      const int transient_couple_index, const int interpolation_index,
      const char * parameter);

/**
 * Checks if given transient couple in given couple has a mask value.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns 1 if \<mask_value\> element exists, 0 otherwise
 */
int has_mask_value(const int couple_index, const int transient_couple_index);

/**
 * Gets mask value of given transient couple in given couple.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns content of \<mask_value\> element
 */
double get_mask_value(const int couple_index, const int transient_couple_index);

/**
 * Checks by what part (source or target) the debug is done, in given
 * transient couple in given couple.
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
 * After using it, \ref free_xml_string has to be called on returned char *.
 *
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns value of output_done_by attribute of \<debug_mode\> element,
 * i.e. "source" or "target"
 */
const char * get_debug_mode_output_done_by(const int couple_index,
      const int transient_couple_index);

/**
 * Checks if there is a before_interpolation value in \<debug_mode\> element, in
 * given transient couple in given couple.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns 1 if before_interpolation attribute exists, 0 otherwise
 */
int has_debug_mode_before_interpolation_value(const int couple_index,
      const int transient_couple_index);

/**
 * Checks if debug should be done before interpolation, in given transient
 * couple in given couple.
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
 * before_interpolation attribute has to exist, otherwise an error will be
 * thrown. This can be checked with \ref has_debug_mode_before_interpolation_value
 *
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns 1 if before_interpolation attribute value is true, 0 otherwise
 */
int get_debug_mode_before_interpolation(const int couple_index,
      const int transient_couple_index);

/**
 * Checks if transient couple enforces write restart.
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
 * @param couple_index           index specifying a \<couple\> element, [0,n)
 * @param transient_couple_index index specifying a \<transient_couple\> element, [0,m)
 * @returns 1 if content \<enforce_write_restart\> is "true", 0 otherwise
 */
int enforces_write_restart(const int couple_index,
      const int transient_couple_index);

#endif /* CONFIG_XML_H */
