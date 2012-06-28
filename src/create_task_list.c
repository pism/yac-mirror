#define VERBOSE
#include <stdlib.h>
#include <stdio.h>

#include "component.h"
#include "fields.h"
#include "utils.h"
#include "config_xml.h"
#include "create_task_list.h"

int create_task_list ( int nbr_transient_couples, struct transient_couple * transient_couple, int nbr_components, int * component_ids ) {

  int action;

  /* returned action: 0 if no search has to be performed
                      1 if some search has to be performed. */
  int i,j,n;

  /* Initialisation */

  action = 0;

  int nbr_final_searches = 0;
  int nbr_basic_searches = 0;

  /* check whether local components are included in the xml list
     action == 0 means that no search tasks are requested for the
     local process. */

  for ( i = 0; i < nbr_transient_couples; i++ ) {
#ifdef VERBOSE
    printf ("... create_task_list: transient_couple[%i].role = %i\n", i, transient_couple[i].role);
#endif
    if ( transient_couple[i].role != NONE ) {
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

  final_search = malloc ( nbr_final_searches * sizeof(*final_search) );

  final_search[0].role              = transient_couple[0].role;
  final_search[0].source_comp_id    = transient_couple[0].source_comp_id;
  final_search[0].target_comp_id    = transient_couple[0].target_comp_id;
  final_search[0].source_domain_id  = transient_couple[0].source_domain_id;
  final_search[0].target_domain_id  = transient_couple[0].target_domain_id;
  final_search[0].nbr_relations     = 1;
  final_search[0].no_interpolations = transient_couple[0].no_interpolations;

  final_search[0].interpolation = malloc ( final_search[0].no_interpolations * sizeof(final_search[0].interpolation[0]) );

  for ( j = 0; j < final_search[0].no_interpolations; j++ ) {
    final_search[0].interpolation[j] = transient_couple[0].interpolation[j];
  }

  transient_couple[0].final_search_idx = 0;

  /* Loop over all exchanges defined in the xml file */

  for ( j = 1; j < nbr_transient_couples; j++ ) {

    for ( i = 0; i < nbr_final_searches; i++ ) {

      if ( (transient_couple[j].source_comp_id    == final_search[i].source_comp_id)   &&
           (transient_couple[j].target_comp_id    == final_search[i].target_comp_id)   &&
           (transient_couple[j].source_domain_id  == final_search[i].source_domain_id) &&
           (transient_couple[j].target_domain_id  == final_search[i].target_domain_id) &&
           (transient_couple[j].no_interpolations == final_search[i].no_interpolations) ) {

        for ( n = 0; n < final_search[i].no_interpolations; n++ )
	  if ( transient_couple[j].interpolation[n] != final_search[i].interpolation[n] ) break;

        if ( n == final_search[i].no_interpolations ) {
	  transient_couple[j].final_search_idx = i;
	  final_search[i].nbr_relations++;

	  break;
	}
      }
    }

    if ( i == nbr_final_searches ) {

      /* as we do not have any such request in our existing list
         we add another task to the final search */

      final_search = final_search_realloc ( nbr_final_searches, final_search );

      nbr_final_searches++;

      final_search[nbr_final_searches-1].nbr_relations     = 1;
      final_search[nbr_final_searches-1].source_comp_id    = transient_couple[j].source_comp_id;
      final_search[nbr_final_searches-1].target_comp_id    = transient_couple[j].target_comp_id;
      final_search[nbr_final_searches-1].source_domain_id  = transient_couple[j].source_domain_id;
      final_search[nbr_final_searches-1].target_domain_id  = transient_couple[j].target_domain_id;
      final_search[nbr_final_searches-1].no_interpolations = transient_couple[j].no_interpolations;

      for ( i = 0; i < transient_couple[j].no_interpolations; i++ ) {
	final_search[nbr_final_searches-1].interpolation[i] = transient_couple[j].interpolation[i];
      }
      /* remember the position where we can find the task descripton for a given transient couple */

      transient_couple[j].final_search_idx = nbr_final_searches-1;
    }
  }
#ifdef VERBOSE
  for ( i = 0; i < nbr_final_searches; i++ ) {
    printf ( "... create_task_list %i: %i %i %i %i %i \n", i,
             final_search[i].source_comp_id,
             final_search[i].source_domain_id,
             final_search[i].target_comp_id,
             final_search[i].target_domain_id,
             final_search[i].interpolation[0]);
  }
  printf ( " ------------ \n");
#endif
  /* Now, we establish a task list for the basic search. By ignoring the
     requested interpolation we build a possibly reduced list based on
     components and domains only. */

  basic_search = malloc ( nbr_basic_searches * sizeof(basic_search[0]) );

  /* Initialise struct for first search round (without considering the interpolation */

  basic_search[0].source_comp_id   = final_search[0].source_comp_id;
  basic_search[0].target_comp_id   = final_search[0].target_comp_id;
  basic_search[0].source_domain_id = final_search[0].source_domain_id;
  basic_search[0].target_domain_id = final_search[0].target_domain_id;
  basic_search[0].role             = final_search[0].role;
  basic_search[0].nbr_relations    = 1;

  final_search[0].basic_search_idx = 0;

  /* Loop over final search steps and find identical domain configurations.
     Note that the interpolation is ignored here.. */

  for ( j = 1; j < nbr_final_searches ; j++ ) {

    for ( i = 0; i < nbr_basic_searches ; i++ ) {

      if ( (final_search[j].source_comp_id   == basic_search[i].source_comp_id)   &&
           (final_search[j].target_comp_id   == basic_search[i].target_comp_id)   &&
           (final_search[j].source_domain_id == basic_search[i].source_domain_id) &&
           (final_search[j].target_domain_id == basic_search[i].target_domain_id) ) {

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

      basic_search[nbr_basic_searches-1].role             = NONE;
      basic_search[nbr_basic_searches-1].source_comp_id   = final_search[j].source_comp_id;
      basic_search[nbr_basic_searches-1].target_comp_id   = final_search[j].target_comp_id;
      basic_search[nbr_basic_searches-1].source_domain_id = final_search[j].source_domain_id;
      basic_search[nbr_basic_searches-1].target_domain_id = final_search[j].target_domain_id;
      basic_search[nbr_basic_searches-1].role             = final_search[j].role;
      basic_search[nbr_basic_searches-1].nbr_relations    = 1;

      /* store relation to final search */

      final_search[j].basic_search_idx = nbr_basic_searches - 1;
    }
  }
 #ifdef VERBOSE
  for ( i = 0; i < nbr_basic_searches; i++ ) {
    printf ( "... create_task_list %i: %i %i %i %i\n", i,
             final_search[i].source_comp_id,
             basic_search[i].source_domain_id,
             basic_search[i].target_comp_id,
             basic_search[i].target_domain_id );
  }
  printf ( " ============= \n");
#endif
  nbr_of_final_searches = nbr_final_searches;
  nbr_of_basic_searches = nbr_basic_searches;

  return action;
}
/* ---------------------------------------- */

void delete_task_list () {
  if (basic_search) free (basic_search);
  if (final_search) free (final_search);
}

/* ---------------------------------------- */

void get_transient_configuration ( int * nbr_transient_couples, struct transient_couple **transient_couple ) {

  int i,j;
  int nbr_couples;
  int couple;

  int nbr_previous_transient_couples = 0;
  int nbr_current_transient_couples = 0;

   0;

  nbr_couples = get_number_of_couples();
#ifdef VERBOSE
  printf ("... get_transient_configuration: Number of couples in xml is %i\n", nbr_couples); 
#endif
  for ( couple = 0; couple < nbr_couples; couple++ ) {

    nbr_previous_transient_couples = *nbr_transient_couples;
    nbr_current_transient_couples  = *nbr_transient_couples;
    nbr_current_transient_couples += get_number_of_transient_couples ( couple );
#ifdef VERBOSE
    printf ("... get_transient_configuration: Number of transfer task from xml is %i\n", *nbr_transient_couples); 
#endif
    if ( couple == 0 ) {
#ifdef VERBOSE
      printf ("... get_transient_configuration: malloc %i transient couple\n", *nbr_transient_couples );
#endif
      *transient_couple = malloc ( nbr_current_transient_couples * sizeof(**transient_couple) );
    }
    else {
#ifdef VERBOSE
      printf ("... get_transient_configuration: realloc %i transient couple\n", nbr_current_transient_couples );
#endif
      *transient_couple = transient_realloc ( nbr_previous_transient_couples, nbr_current_transient_couples, *transient_couple );
    }

    /* Use XML input to describe transfer tasks */

#ifdef VERBOSE
    printf ("... get_transient_configuration: fill %i transient couple\n", nbr_current_transient_couples); 
#endif
    for ( i = nbr_previous_transient_couples; i < nbr_current_transient_couples; i++ ) {
#ifdef VERBOSE
      printf ("... get_transient_configuration: fill %i\n", i);
#endif
      (*transient_couple)[i].role              = NONE;
      (*transient_couple)[i].global_field_id   = get_target_transient_id     (couple,i);
      (*transient_couple)[i].source_comp_id    = get_source_component_id     (couple,i);
      (*transient_couple)[i].source_domain_id  = get_source_grid_id          (couple,i);
      (*transient_couple)[i].target_comp_id    = get_target_component_id     (couple,i);
      (*transient_couple)[i].target_domain_id  = get_target_grid_id          (couple,i);
      (*transient_couple)[i].no_interpolations = get_number_of_interpolations(couple,i);
      (*transient_couple)[i].interpolation = malloc ( (*transient_couple)[i].no_interpolations * sizeof( (*transient_couple)[i].interpolation[0]));
      for ( j = 0; j < (*transient_couple)[i].no_interpolations; j++ ) {
	(*transient_couple)[i].interpolation[j]  = get_interpolation ( couple, i, j );
        printf ("... get_transient_configuration: interpolation %i \n", (*transient_couple)[i].interpolation[j]); 
      }
#ifdef VERBOSE
      printf ("... get_transient_configuration: source_comp_id %i \n", (*transient_couple)[i].source_comp_id); 
      printf ("... get_transient_configuration: target_comp_id %i \n", (*transient_couple)[i].target_comp_id); 
      printf ("... get_transient_configuration: source_field_id %i \n", get_source_transient_id (couple,i));
      printf ("... get_transient_configuration: target_field_id %i \n", get_target_transient_id (couple,i)); 
#endif
    }
  }
  *nbr_transient_couples = nbr_current_transient_couples;
}

/* ---------------------------------------- */

int get_role ( int source_comp_id, int target_comp_id,
               int nbr_components,
               int * component_ids ) {

  unsigned int i;

  /* The search can be applied for a sending and/or receiving component. */

  for ( i = 0; i < nbr_components; i++ ) {
  
#ifdef VERBOSE
    printf ("... get_role: comparing global component %i with %i and %i \n", component_ids[i], source_comp_id, target_comp_id ); 
#endif
    if ( component_ids[i] == source_comp_id ) {
#ifdef VERBOSE
      printf ("... get_role: global component %i is SENDER\n", component_ids[i] ); 
#endif
      return SENDER;
    }
    else if ( component_ids[i] == target_comp_id ) {
#ifdef VERBOSE
      printf ("... get_role: global component %i is RECEIVER\n", component_ids[i] ); 
#endif
      return RECEIVER;
    }
    else if ( component_ids[i] == source_comp_id &&
              component_ids[i] == target_comp_id ) {
#ifdef VERBOSE
      printf ("... get_role: global component %i is HYBRID\n", component_ids[i] ); 
#endif
      return HYBRID; // coupled to oneself
    }         
    else {
#ifdef VERBOSE
      printf ("... get_role: global component %i is NONE\n", component_ids[i] ); 
#endif
      return NONE;
    }
  }

  // till now this routine will not reach this point
  return NONE;
}

/* ---------------------------------------- */

void get_transient_domain ( struct transient_couple * transient,
                            int nbr_components,
                            int * component_ids,
                            int nbr_fields,
                            int * field_ids ) {
  unsigned int i, j;

  struct coupling_field * cpl_field;

  /* get the correct coupling field as we may have
     the same field name defined in more than one
     component of this process. */

  /**  \todo Link domain with transient
   *         - get global field IDs
   *         - get global domain/grid IDs
   *         - consider fields defined on several grid within one component
   **/

  if ( transient->role != NONE ) {

    for ( j = 0; j < nbr_fields; j++ ) {

      cpl_field = unique_id_to_pointer(field_ids[j]);
#ifdef VERBOSE
      printf ("... get_transient_domain: global_field_id %i %i \n", 
              cpl_field->global_field_id, transient->global_field_id );
      printf ("... get_transient_domain: component_id    %i %i \n",
              cpl_field->component_id   , component_ids[i] );
#endif
      if ( ( cpl_field->global_field_id == transient->global_field_id) &&
           ( cpl_field->component_id    == component_ids[i]          ) ) break;
    }

    if ( j == nbr_fields ) {
      printf ("WARNING: role is reset to NONE because we did not find any corresponding coupling field.\n");
      transient->role = NONE;
    }
    else {
      transient->domain_id = pointer_to_unique_id(cpl_field->domain);
    }
  }
#ifdef VERBOSE
  switch (transient->role) {
  case (SENDER):
    printf ( "... get_transient_domain: transient role is SENDER\n");
    break;
  case (RECEIVER):
    printf ( "... get_transient_domain: transient role is RECEIVER\n");
    break;
  case (HYBRID):
    printf ( "... get_transient_domain: transient role is HYBRID\n");
    break;
  default:
    printf ( "... get_transient_domain: transient role is NONE\n");
    break;
  }
#endif
}

/* ---------------------------------------- */

struct transient_couple * transient_realloc ( int nbr_previous_transient_couples,
                                              int nbr_transient_couples,
                                              struct transient_couple * transient_couple ) {
  int i,j;

  struct transient_couple * transient_couple_new = malloc ( nbr_transient_couples * sizeof(*transient_couple_new) );

  for ( i = 0; i < nbr_previous_transient_couples; i++ ) {
    transient_couple_new[i].role              = transient_couple[i].role;
    transient_couple_new[i].global_field_id   = transient_couple[i].global_field_id;
    transient_couple_new[i].source_comp_id    = transient_couple[i].source_comp_id;
    transient_couple_new[i].source_domain_id  = transient_couple[i].source_domain_id;
    transient_couple_new[i].target_comp_id    = transient_couple[i].target_comp_id;
    transient_couple_new[i].target_domain_id  = transient_couple[i].target_domain_id;
    transient_couple_new[i].no_interpolations = transient_couple[i].no_interpolations;
    transient_couple_new[i].interpolation = malloc ( transient_couple_new[i].no_interpolations * sizeof(transient_couple_new[i].interpolation[0]));
    for ( j = 0; j <  transient_couple_new[i].no_interpolations; j++ ) {
      transient_couple_new[i].interpolation[j] = transient_couple[i].interpolation[j];
    }
  }

  for ( i = 0; i < nbr_previous_transient_couples; i++ ) {
    free(transient_couple[i].interpolation);
  }
  free(transient_couple);
  transient_couple = NULL;

  return transient_couple_new;
}


/* ---------------------------------------- */

struct final_search * final_search_realloc ( int nbr_previous,
                                             struct final_search * final_search ) {
  int i,j;

  struct final_search * final_search_new = malloc ( (nbr_previous+1) * sizeof(*final_search_new) );

  for ( i = 0; i < nbr_previous; i++ ) {
    final_search_new[i].role              = final_search[i].role;
    final_search_new[i].source_comp_id    = final_search[i].source_comp_id;
    final_search_new[i].source_domain_id  = final_search[i].source_domain_id;
    final_search_new[i].target_comp_id    = final_search[i].target_comp_id;
    final_search_new[i].target_domain_id  = final_search[i].target_domain_id;
    final_search_new[i].basic_search_idx  = final_search[i].basic_search_idx;
    final_search_new[i].nbr_relations     = final_search[i].nbr_relations;
    final_search_new[i].no_interpolations = final_search[i].no_interpolations;
    final_search_new[i].interpolation = malloc ( final_search_new[i].no_interpolations * sizeof(final_search_new[i].interpolation[0]));
    for ( j = 0; j <  final_search_new[i].no_interpolations; j++ ) {
      final_search_new[i].interpolation[j] = final_search[i].interpolation[j];
    }
  }

  for ( i = 0; i < nbr_previous; i++ ) {
    free(final_search[i].interpolation);
  }
  free(final_search);
  final_search = NULL;

  return final_search_new;
}


/* ---------------------------------------- */

int get_number_of_basic_searches () {
  return nbr_of_basic_searches;
}

/* ---------------------------------------- */

int get_number_of_final_searches () {
  return nbr_of_final_searches;
}

