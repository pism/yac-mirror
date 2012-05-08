#include <stdlib.h>
#include <stdio.h>

#include "component.h"
#include "fields.h"
#include "utils.h"
#include "create_task_list.h"

int create_task_list ( int nbr_transient_couples ) {

  int action;

  /* returned action: 0 if no search has to be performed
                      1 if some search has to be performed. */
  int i,j;

  /* Initialisation */

  action = 0;

  int nbr_final_searches = 0;
  int nbr_basic_searches = 0;

  /* check whether local components are included in the xml list
     action == 0 means that no search tasks are requested for the
     local process. */
 
  for ( i = 0; i < nbr_transient_couples; i++ ) {
    if ( transient_couple[0].role != NONE ) {
      action = 1;
      break;
    }
  }

  if ( action == 0 ) return action;

  /* as there is at least one search required we continue ... */

  nbr_final_searches = 1;
  nbr_basic_searches = 1;

  /* First, we establish the complete list for the final seach. Out of this
     a possibly reduced list is generated for the initial search, a search
     which does not consider any interpolation but just performs a cell search
     for all couples. Note that a cell search is the starting point for all
     subsequent search steps including a point search.
   */

  final_search = malloc ( nbr_final_searches * sizeof(final_search[0]) );

  final_search[0].source_comp   = transient_couple[0].source_comp;
  final_search[0].target_comp   = transient_couple[0].target_comp;
  final_search[0].source_domain = transient_couple[0].source_domain;
  final_search[0].target_domain = transient_couple[0].target_domain;
  final_search[0].interpolation = transient_couple[0].interpolation;
  final_search[0].nbr_relations = 1;

  transient_couple[0].final_search_idx = 0;

  /* Loop over all exchanges defined in the xml file */

  for ( j = 1; j < nbr_transient_couples; j++ ) {

    for ( i = 0; i < nbr_final_searches; i++ ) {

      if ( (transient_couple[j].source_comp   == final_search[i].source_comp)   &&
           (transient_couple[j].target_comp   == final_search[i].target_comp)   &&
           (transient_couple[j].source_domain == final_search[i].source_domain) &&
           (transient_couple[j].target_domain == final_search[i].target_domain) &&
           (transient_couple[j].interpolation == final_search[i].interpolation) ) {

	transient_couple[j].final_search_idx = i;
	final_search[i].nbr_relations++;

	break;
      }
    }

    if ( i == nbr_final_searches ) {

      /* as we do not have any such request in our existing list
         we add another task to the final search */

      nbr_final_searches++;
      final_search = realloc ( final_search, nbr_final_searches * sizeof(final_search[0]) );

      final_search[nbr_final_searches-1].nbr_relations = 1;

      final_search[nbr_final_searches-1].source_comp   = transient_couple[j].source_comp;
      final_search[nbr_final_searches-1].target_comp   = transient_couple[j].target_comp;
      final_search[nbr_final_searches-1].source_domain = transient_couple[j].source_domain;
      final_search[nbr_final_searches-1].target_domain = transient_couple[j].target_domain;
      final_search[nbr_final_searches-1].interpolation = transient_couple[j].interpolation;

      /* remember the position where we can find the task descripton for a given transient couple */

      transient_couple[j].final_search_idx = nbr_final_searches-1;
    }
  }

  for ( i = 0; i < nbr_final_searches; i++ ) {
    printf ( "%i : %i %i %i %i %i \n", i, final_search[i].source_comp,
	     final_search[i].source_domain,
	     final_search[i].target_comp,
	     final_search[i].target_domain,
	     final_search[i].interpolation);
  }

  printf ( " ------------ \n");

  /* Now, we establish a task list for the basic search. By ignoring the
     requested interpolation we build a possibly reduced list based on
     components and grids only. */

  basic_search = malloc ( nbr_basic_searches * sizeof(basic_search[0]) );

  /* Initialise struct for first search round (without considering the interpolation */

  basic_search[0].source_comp   = final_search[0].source_comp;
  basic_search[0].target_comp   = final_search[0].target_comp;
  basic_search[0].source_domain = final_search[0].source_domain;
  basic_search[0].target_domain = final_search[0].target_domain;
  basic_search[0].nbr_relations = 1;

  final_search[0].basic_search_idx = 0;

  /* Loop over final search steps and find identical grid configurations.
     Note that the interpolation is ignored here.. */

  for ( j = 1; j < nbr_final_searches ; j++ ) {

    for ( i = 0; i < nbr_basic_searches ; i++ ) {

      if ( (final_search[j].source_comp   == basic_search[i].source_comp)   &&
           (final_search[j].target_comp   == basic_search[i].target_comp)   &&
           (final_search[j].source_domain == basic_search[i].source_domain) &&
           (final_search[j].target_domain == basic_search[i].target_domain) ) {

        /* store relation to final search */

	final_search[j].basic_search_idx = i;
	basic_search[i].nbr_relations++;

	break;
      }
    }

    if ( i == nbr_basic_searches ) {

      /* as we do not have any such request in our existing list
         we add another task to the basic search */

      nbr_basic_searches++;
      basic_search = realloc ( basic_search, nbr_basic_searches * sizeof(basic_search[0]) );

      basic_search[nbr_basic_searches-1].source_comp   = final_search[j].source_comp;
      basic_search[nbr_basic_searches-1].target_comp   = final_search[j].target_comp;
      basic_search[nbr_basic_searches-1].source_domain = final_search[j].source_domain;
      basic_search[nbr_basic_searches-1].target_domain = final_search[j].target_domain;
      basic_search[nbr_basic_searches-1].nbr_relations = 1;

      /* store relation to final search */

      final_search[j].basic_search_idx = nbr_basic_searches - 1;
    }
  }

  for ( i = 0; i < nbr_basic_searches; i++ ) {
    printf ( "%i : %i %i %i %i\n", i, final_search[i].source_comp,
	     basic_search[i].source_domain,
	     basic_search[i].target_comp,
	     basic_search[i].target_domain );
  }

  printf ( " ============= \n");

  nbr_of_final_searches = nbr_final_searches;
  nbr_of_basic_searches = nbr_basic_searches;

  return action;
}


/* ---------------------------------------- */

void get_transient_role ( struct transient_couple * transient,
                          int nbr_comps,
                          int * comp_ids,
                          int nbr_fields,
                          int * field_ids ) {

  unsigned int i;

  struct component * component;

  for ( i = 0; i < nbr_comps; i++ ) {

    component = unique_id_to_pointer(comp_ids[i]);

    if ( component->global_comp_id == transient->source_comp ) {
      transient->role    = SENDER;
      transient->comp_id = comp_ids[i];
      printf ( " transient role is source\n");
    }
    else if ( component->global_comp_id == transient->target_comp ) {
      transient->role = RECEIVER;
      transient->comp_id = comp_ids[i];
      printf ( " transient role is target\n");
    }
    else {
      transient->role = NONE;
      transient->comp_id = -1;
      printf ( " transient role is NULL\n");
    }
  }

  /** \todo We should link the list of transients with the grids or the domain here 

  for ( j = 0; j < component->numOfGrids; j++ ) {
      transient->domain_id = component->grids[j] ... ;
  }

  */

}

void set_number_of_all_transient_couples ( int value ) {
  nbr_of_all_transient_couples = value;
}

/* ---------------------------------------- */

int get_number_of_all_transient_couples () {
  return nbr_of_all_transient_couples;
}

/* ---------------------------------------- */

int get_number_of_basic_searches () {
  return nbr_of_basic_searches;
}

/* ---------------------------------------- */

int get_number_of_final_searches () {
  return nbr_of_final_searches;
}

