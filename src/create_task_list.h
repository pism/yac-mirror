#ifndef CREATE_TASK_LIST_H
#define CREATE_TASK_LIST_H

/** \file create_task_list.h
 *  \brief Generate a list of search tasks out of the XML config input
 *
 *  The xml input is evaluated and a list of tasks is generated
 *  to trigger the search.
 **/

/**
 *  The search is split into two phases. The initial search is based
 *  on the grid (cells) only and ignores any interpolation which is
 *  requested by the user. The final search takes the outcome of the
 *  basic cell search and continues on points (e.g. for any linear
 *  interpolation) or cells (for conservative remapping).
 *
 *  This routine works locally.
 *
 * @param[in] nbr_transient_couples  number of pairs of coupling fields
 *
 */
int create_task_list ( int nbr_transient_couples );

/**
 *  Set the number of pairs of coupling fields that was found in the xml file
 *
 * @param[in] value  number of pairs of coupling fields
 *
 */
void set_number_of_all_transient_couples ( int value );

/**
 *  Returns the total number of pairs of coupling fields that was found in the xml file
 *
 */
int get_number_of_all_transient_couples ();

/**
 *  Returns the total number of basic searches with participation of the local process
 *
 */
int get_number_of_basic_searches ();

/**
 *  Returns the total number of final searches with participation of the local process
 *
 */
int get_number_of_final_searches ();

enum role {
   TARGET =  0, //!< source component in search
   SOURCE =  1, //!< target component in search
   NONE   = -1  //!< neither source nor target
};

struct transient_couple {
  int role;              //!< SOURCE / TARGET / NONE
  int source_comp;       //!< global source component ID
  int source_grid;       //!< global source grid ID
  int target_comp;       //!< global target component ID
  int target_grid;       //!< global target grid ID
  int interpolation;     //!< identifier for the interpolation
  int final_search_idx;  //!< link to final search  
};

struct final_search {
  int source_comp;       //!< global source component ID
  int source_grid;       //!< global source grid ID
  int target_comp;       //!< global target component ID
  int target_grid;       //!< global target component ID
  int interpolation;     //!< interpolation type
  int basic_search_idx;  //!< link to basic search
  int nbr_relations;     //!< number of basic searches covered
};

struct basic_search {
  int source_comp;       //!< global source component ID
  int source_grid;       //!< global source grid ID
  int target_comp;       //!< global target component ID
  int target_grid;       //!< global target grid ID
  int nbr_relations;     //!< number of connections covered
};

struct transient_couple * transient_couple;
struct basic_search * basic_search;
struct final_search * final_search;

int nbr_of_all_transient_couples;
int nbr_of_final_searches;
int nbr_of_basic_searches;

#endif // CREATE_TASK_LIST_H
