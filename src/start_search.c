#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "utils.h"
#include "search.h"
#include "create_task_list.h"

int start_search (  int nbr_comps,
		    int * comp_ids,
		    int nbr_fields,
		    int * field_ids ) {

  unsigned int i;

  int nbr_of_all_transient_couples;
  int action;

  /* Extract and store data from the XML tree in transient_couple */

  printf (".. start_search: calling get_xml_configuration\n");

  get_xml_configuration( &nbr_of_all_transient_couples );

  printf (".. start_search: The XML file contains %i transient couples.\n", nbr_of_all_transient_couples);

  printf (".. start_search: calling get_roleand get_transient_domain \n");

  for ( i = 0 ; i < nbr_of_all_transient_couples; i++ ) {

    /* Determine the role of the local process, whether it serves as a
       target or a source and add intormation to transient_couple. */

    transient_couple[i].role = get_role (transient_couple[i].source_comp_id,
                                         transient_couple[i].target_comp_id,
                                         nbr_comps, comp_ids );

    /* Find the domain on which the coupling field/transient is defined. */

    get_transient_domain ( &transient_couple[i], nbr_comps, comp_ids, nbr_fields, field_ids );

    printf (".. start_search: transient_couple[%i].role = %i\n", i, transient_couple[i].role);
  }

  printf (".. start_search: calling create_task_list\n");

  action = create_task_list ( nbr_of_all_transient_couples, nbr_comps, comp_ids );

  printf (".. start_search: create_task_list returned %i\n", action);

  if ( action == 0 ) abort_message ( "ERROR: We could not detect any coupling in the XML config file.", __FILE__, __LINE__ );

  /* End of reading in XML configuration

     Is it save to do it here or do we have to keep this open until
     the end of the run? */

  destroy_config_xml ();

  /* Now, we should have everything together in order to start the search. */


  /* First do the basic search be using the cells only * /

  int nbr_basic_searches = get_number_of_basic_searches ();

  for ( i = 0; i < nbr_basic_searches; i++ ) {
  }

  /* Next, perform the final search */

  int nbr_final_searches = get_number_of_final_searches ();

  for ( i = 0; i < nbr_final_searches; i++ ) {
  }


  return 0;
}

