#ifndef CREATE_TASK_LIST_H
#define CREATE_TASK_LIST_H

/** \file create_task_list.h
 *  \brief Generate a list of search tasks out of the XML config input
 *
 *  The xml input is evaluated and a list of tasks is generated
 *  to trigger the search.
 **/

enum role {
   SENDER   =  0, //!< source component in search
   RECEIVER =  1, //!< target component in search
   HYBRID   =  2, //!< source and target component in search
   NONE     = -1  //!< neither source nor target
};

struct transient_couple {
  int role;              //!< SOURCE / TARGET / NONE
  int global_field_id;   //!< global ID for this transient field
  int domain_id;         //!< local domain ID to ease memory access
  int source_comp;       //!< global source component ID
  int source_domain;     //!< global source grid ID
  int target_comp;       //!< global target component ID
  int target_domain;     //!< global target grid ID
  int interpolation;     //!< identifier for the interpolation
  int final_search_idx;  //!< link to final search  
};

struct final_search {
  int source_comp;       //!< global source component ID
  int source_domain;     //!< global source grid ID
  int target_comp;       //!< global target component ID
  int target_domain;     //!< global target component ID
  int interpolation;     //!< interpolation type
  int basic_search_idx;  //!< link to basic search
  int nbr_relations;     //!< number of basic searches covered
};

struct basic_search {
  int role;              //!< SOURCE / TARGET / HYBRID / NONE
  int source_comp;       //!< global source component ID
  int source_domain;     //!< global source grid ID
  int target_comp;       //!< global target component ID
  int target_domain;     //!< global target grid ID
  int nbr_relations;     //!< number of connections covered
};

struct transient_couple * transient_couple;
struct basic_search * basic_search;
struct final_search * final_search;

int nbr_of_all_transient_couples;
int nbr_of_final_searches;
int nbr_of_basic_searches;

/**
 *  The search is split into two phases. The initial search is based
 *  on the grid (cells) only and ignores any interpolation which is
 *  requested by the user. The final search takes the outcome of the
 *  basic cell search and continues on points (e.g. for any linear
 *  interpolation) or cells (for conservative remapping).
 *
 *  This routine works locally.
 *
 * \return 0 if no search has to be performed
 * \return 1 if some search has to be performed
 *
 * @param[in] nbr_transient_couples number of pairs of coupling fields
 * @param[in] nbr_components        number of components defined on the process
 * @param[in] component_ids         list of defined component ids
 *
 */
int create_task_list ( int nbr_transient_couples, int nbr_components, int * component_ids );

/**
 * Determine the role of a particular search task for a component on
 * the local process. It can act as source, target, both.
 *
 * \return SENDER   if some search has to be performed as a source
 * \return RECEIVER if some search has to be performed as a target
 * \return HYBRID   if some search has to be performed as source and target
 *
 * @param[in] source_comp     global source componet ID
 * @param[in] target_comp     global target componet ID
 * @param[in] nbr_components  number of components defined by def_comp on the process
 * @param[in] component_ids   list of (the nbr_comp) component ids
 *
 */
int get_role ( int source_comp, int target_comp,
               int nbr_components,
               int * component_ids );

/**
 * Determine the role of a particular component on the local process for
 * the exchange of a transient. It can act as source or target or will
 * be flagged as NONE if it does not participate in the exchange.
 *
 * @param[in] transient  number of pairs of coupling fields
 * @param[in] nbr_comps  number of components defined by def_comp on the process
 * @param[in] comp_ids   list of (the nbr_comp) component ids
 * @param[in] nbr_fields number of fields defined by def_field on the process
 * @param[in] comp_ids   list of (the nbr_fields) field ids
 *
 */
void get_transient_role ( struct transient_couple * transient,
                          int nbr_comps,
                          int * comp_ids,
                          int nbr_fields,
                          int * field_ids );

/**
 * Transfer all relevant data for the search from the XML tree
 *
 * @param[in] nbr_transient_couples  number of pairs of coupling fields
 *
 * \remark nbr_fields and nbr_comps need to encompass the
 *         total number of fields and components defined on the local process
 */

void get_xml_configuration ( int * nbr_transient_couples );


/**
 *  Set the number of pairs of coupling fields that was found in the xml file
 *
 * @param[out] value  number of pairs of coupling fields
 *
 */
void set_number_of_all_transient_couples ( int value );

/**
 *  \return total number of pairs of coupling fields that was found in the xml file
 *
 */
int get_number_of_all_transient_couples ();

/**
 *  \return total number of basic searches with participation of the local process
 *
 */
int get_number_of_basic_searches ();

/**
 *  \return total number of final searches with participation of the local process
 *
 */
int get_number_of_final_searches ();

#endif // CREATE_TASK_LIST_H
