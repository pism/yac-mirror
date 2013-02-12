/**
 * @file create_task_list.h
 * @brief Generate a list of search tasks out of the XML config input
 *
 * The xml input is evaluated and a list of tasks is generated
 * to trigger the search.
 *
 * @copyright Copyright  (C)  2013 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Rene Redler <rene.redler@mpimet.mpg.de>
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

#ifndef CREATE_TASK_LIST_H
#define CREATE_TASK_LIST_H

#include "event.h"

enum role {
   SENDER   =  0,        //!< source component in search
   RECEIVER =  1,        //!< target component in search
   HYBRID   =  2,        //!< source and target component in search
   INACTIVE = -1         //!< neither source nor target
};

struct transient_couple {
  int role;              //!< SOURCE / TARGET / NONE
  int couple;            //!< pointer to XML couple info
  int index;             //!< pointer to XML transient couple info
  int global_field_id;   //!< global ID for this transient field
  int domain_id;         //!< domain ID pointing to local data structure
  int source_comp_id;    //!< global source component ID
  int source_domain_id;  //!< global source domain ID
  int target_comp_id;    //!< global target component ID
  int target_domain_id;  //!< global target domain ID
  int no_interpolations; //!< number of interpolations requested
  int * interpolation;   //!< list of interpolation types
  int final_search_idx;  //!< link to final search  
  int time_step;         //!< component time step
  int coupling_period;   //!< coupling period for field
  int lag;               //!< coupling time lag for field
  enum reduction_type time_operation; //!< time reduction AVERAGE|ACCUMULATE|INSTANT
};

struct final_search {
  int role;              //!< SOURCE / TARGET / NONE
  int couple;            //!< pointer to XML couple info
  int index;             //!< pointer to XML transient couple info
  int domain_id;         //!< domain ID pointing to local data structure
  int source_comp_id;    //!< global source component ID
  int source_domain_id;  //!< global source domain ID
  int target_comp_id;    //!< global target component ID
  int target_domain_id;  //!< global target domain ID
  int no_interpolations; //!< number of interpolations requested
  int * interpolation;   //!< interpolation type
  int basic_search_idx;  //!< link to basic search
  int nbr_relations;     //!< number of basic searches covered
};

struct basic_search {
  int role;              //!< SOURCE / TARGET / HYBRID / NONE
  int couple;            //!< pointer to XML couple info
  int index;             //!< pointer to XML transient couple info
  int domain_id;         //!< domain ID pointing to local data structure
  int source_comp_id;    //!< global source component ID
  int source_domain_id;  //!< global source domain ID
  int target_comp_id;    //!< global target component ID
  int target_domain_id;  //!< global target domain ID
  int nbr_relations;     //!< number of connections covered
  struct communicator * global_comm; //!< (MPI) communicator for the search
};

struct basic_search * basic_search;  //!< list of cell (or basic) search tasks
struct final_search * final_search;  //!< list of final search tasks

int nbr_of_transient_couples;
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
 * @param[in] transient_couple      relevant information extracted from the xml file
 * @param[in] nbr_components        number of components defined on the process
 * @param[in] component_ids         list of defined component ids
 *
 */
int create_task_list ( int nbr_transient_couples, struct transient_couple * transient_couple, int nbr_components, int * component_ids );

/**
 *  The search lists are destroyed.
 *
 */
void delete_task_list ();

/**
 * Determine the role of a particular search task for a component on
 * the local process. It can act as source, target, both.
 *
 * \return SENDER   if some search has to be performed as a source
 * \return RECEIVER if some search has to be performed as a target
 * \return HYBRID   if some search has to be performed as source and target
 *
 * @param[in] source_comp_id  global source component ID
 * @param[in] target_comp_id  global target component ID
 * @param[in] nbr_components  number of components defined by def_comp on the process
 * @param[in] component_ids   list of (the nbr_comp) component ids
 *
 */
int get_role ( int source_comp_id, int target_comp_id,
               int nbr_components,
               int * component_ids );

/**
 * Determine the domain (the local source or target grid)
 * on which the transient couple is defined.
 *
 * @param[in] transient  number of pairs of coupling fields
 * @param[in] nbr_fields number of fields defined by def_field on the process
 * @param[in] field_ids  list of (the nbr_fields) field ids
 *
 */
void get_transient_domain ( struct transient_couple * transient,
                            int nbr_fields,
                            int * field_ids );

/**
 * Insert time event information from xml file in coupling field struct.
 *
 * @param[in] transient  number of pairs of coupling fields
 * @param[in] nbr_fields number of fields defined by def_field on the process
 * @param[in] field_ids  list of (the nbr_fields) field ids
 *
 */
void set_cpl_field_events ( struct transient_couple * transient,
                            int nbr_fields,
                            int * field_ids );

/**
 * Transfer all relevant data for the search from the XML tree
 *
 * @param[in]  nbr_transient_couples  number of pairs of coupling fields
 * @param[out] transient_couple       relevant information extracted from the xml file
 *
 * \remark nbr_fields and nbr_comps need to encompass the
 *         total number of fields and components defined on the local process
 */
void get_transient_configuration ( int * nbr_transient_couples, struct transient_couple **transient_couple  );


/**
 * Constructs a global communicator for each pair of domains
 * on which data have to be exchanged.
 * 
 * @param[in] nbr_transient_couples number of pairs of coupling fields
 * @param[in] transient_couple      relevant information extracted from the xml file
 */
void create_global_comm ( int nbr_transient_couples,
                          struct transient_couple * transient_couple );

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



struct final_search * final_search_realloc ( int nbr_previous,
                                             struct final_search * final_search );

struct transient_couple * transient_realloc ( int nbr_previous_transient_couples,
                                              int nbr_transient_couples,
                                              struct transient_couple * transient_couple );

#endif // CREATE_TASK_LIST_H
