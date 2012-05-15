#define DEBUG

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "utils.h"
#include "search.h"
#include "config_xml.h"
#include "create_task_list.h"

int start_search ( int nbr_comps,
                   int * comp_ids,
                   int nbr_fields,
                   int * field_ids ) {

  unsigned int i;

  int nbr_of_all_transient_couples;
  int action;

  /* Extract and store data from the XML tree in transient_couple */
#ifdef DEBUG
  printf (".. start_search: get transient configuration\n");
#endif

  get_transient_configuration( &nbr_of_all_transient_couples );

#ifdef DEBUG
  printf (".. start_search: XML file contains %i transient couples.\n", nbr_of_all_transient_couples);
#endif

  /* Find the domain on which the coupling field/transient is defined
     and add intormation to transient_couple. */

#ifdef DEBUG
  printf (".. start_search: get_transient_domain\n");
#endif
  for ( i = 0 ; i < nbr_of_all_transient_couples; i++ ) {
    get_transient_domain ( &transient_couple[i], nbr_comps, comp_ids, nbr_fields, field_ids );
  }

  /* Determine the role of the local process, whether it serves as a
     target or a source and add intormation to transient_couple. */

#ifdef DEBUG
  printf (".. start_search: get_role\n");
#endif
  for ( i = 0 ; i < nbr_of_all_transient_couples; i++ ) {
    transient_couple[i].role = get_role ( transient_couple[i].source_comp_id,
                                          transient_couple[i].target_comp_id,
                                          nbr_comps, comp_ids );
#ifdef DEBUG
    printf (".. start_search: transient_couple[%i].role = %i\n", i, transient_couple[i].role);
#endif
  }

#ifdef DEBUG
  printf (".. start_search: calling create_task_list\n");
#endif

  action = create_task_list ( nbr_of_all_transient_couples, nbr_comps, comp_ids );

#ifdef DEBUG
  printf (".. start_search: create_task_list returned %i\n", action);
#endif

  if ( action == 0 ) abort_message ( "ERROR: We could not detect any coupling in the XML config file.", __FILE__, __LINE__ );

  /* End of reading in XML configuration

  Is it save to do it here or do we have to keep this open until
  the end of the run? */

  destroy_config_xml ();
  
  /* First do the basic search be using the cells only */

  int nbr_basic_searches = get_number_of_basic_searches ();

  for ( i = 0; i < nbr_basic_searches; i++ ) {
#ifdef DEBUG
    printf ( ".. start_search basic: %i : %i %i %i %i\n", i,
             basic_search[i].source_comp_id,
             basic_search[i].source_domain_id,
             basic_search[i].target_comp_id,
             basic_search[i].target_domain_id );
#endif
  }
  printf ( " ------------ \n");

  /* Next, perform the final search */

  int nbr_final_searches = get_number_of_final_searches ();

  for ( i = 0; i < nbr_final_searches; i++ ) {
#ifdef DEBUG
    printf ( ".. start_search final: %i : %i %i %i %i %i\n", i,
             final_search[i].source_comp_id,
             final_search[i].source_domain_id,
             final_search[i].target_comp_id,
             final_search[i].target_domain_id,
             final_search[i].interpolation);
#endif
  }
  return 0;
}

