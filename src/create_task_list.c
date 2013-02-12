/**
 * @file create_task_list.c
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

//#define VERBOSE
#include <stdlib.h>
#include <stdio.h>

#include "component.h"
#include "yacpar.h"
#include "fields.h"
#include "utils.h"
#include "config_xml.h"
#include "create_task_list.h"

static int nbr_final_searches;
static int nbr_basic_searches;

int set_basic_search_role ( struct basic_search basic_search, struct final_search final_search );

int create_task_list ( int nbr_transient_couples,
                       struct transient_couple * transient_couple,
                       int nbr_components, int * component_ids ) {

  int action;

  /* returned action: 0 if no search has to be performed
                      1 if some search has to be performed. */
  int i,j;

  /* Initialisation */

  action = 0;

  nbr_final_searches = 0;
  nbr_basic_searches = 0;

  /* check whether local components are included in the xml list
     action == 0 means that no search tasks are requested for the
     local process. */

  for ( i = 0; i < nbr_transient_couples; ++i ) {
#ifdef VERBOSE
    printf ("... create_task_list: transient_couple[%i].role = %i\n", i, transient_couple[i].role);
#endif
    if ( transient_couple[i].role != INACTIVE ) {
      action = 1;
      break;
    }
  }
  if ( action == 0 ) return action;

  /* as there is at least one search required we continue ... */

  nbr_final_searches = 1;
  nbr_basic_searches = 1;

  /* First, we establish the complete list for the final search. Out of this
     a possibly reduced list is generated for the initial search, a search
     which does not consider any interpolation but just performs a cell search
     for all couples. Note that a cell search is the starting point for all
     subsequent search steps including a point search.
   */

  final_search = malloc ( nbr_final_searches * sizeof(*final_search) );

  final_search[0].role              = transient_couple[0].role;
  final_search[0].couple            = transient_couple[0].couple;
  final_search[0].index             = transient_couple[0].index;
  final_search[0].source_comp_id    = transient_couple[0].source_comp_id;
  final_search[0].target_comp_id    = transient_couple[0].target_comp_id;
  final_search[0].domain_id         = transient_couple[0].domain_id;
  final_search[0].source_domain_id  = transient_couple[0].source_domain_id;
  final_search[0].target_domain_id  = transient_couple[0].target_domain_id;
  final_search[0].nbr_relations     = 1;
  final_search[0].no_interpolations = transient_couple[0].no_interpolations;

  final_search[0].interpolation = malloc ( final_search[0].no_interpolations *
                                            sizeof(final_search[0].interpolation[0]) );

  for ( j = 0; j < final_search[0].no_interpolations; ++j ) {
    final_search[0].interpolation[j] = transient_couple[0].interpolation[j];
  }

  transient_couple[0].final_search_idx = 0;

  /* Loop over all exchanges defined in the xml file */

  for ( j = 1; j < nbr_transient_couples; ++j ) {

    for ( i = 0; i < nbr_final_searches; ++i ) {

      if ( (transient_couple[j].source_comp_id    == final_search[i].source_comp_id)   &&
           (transient_couple[j].target_comp_id    == final_search[i].target_comp_id)   &&
           (transient_couple[j].source_domain_id  == final_search[i].source_domain_id) &&
           (transient_couple[j].target_domain_id  == final_search[i].target_domain_id) &&
           (transient_couple[j].no_interpolations == final_search[i].no_interpolations) ) {
#ifdef USE_XML2
        int new_interpolation = compare_interpolation_lists ( transient_couple[j].couple, transient_couple[j].index,
                                                              final_search[i].couple, final_search[i].index );
#else
        int new_interpolation = 0;
#endif
        if ( new_interpolation > 0 ) break;

        transient_couple[j].final_search_idx = i;
        final_search[i].nbr_relations++;
      }
    }

    if ( i == nbr_final_searches ) {

      /* as we do not have any such request in our existing list
         we add another task to the final search */

      final_search = realloc(final_search, ++nbr_final_searches *
                                           sizeof(*final_search));

      final_search[nbr_final_searches-1].role              = transient_couple[j].role;
      final_search[nbr_final_searches-1].couple            = transient_couple[j].couple;
      final_search[nbr_final_searches-1].index             = transient_couple[j].index;
      final_search[nbr_final_searches-1].source_comp_id    = transient_couple[j].source_comp_id;
      final_search[nbr_final_searches-1].target_comp_id    = transient_couple[j].target_comp_id;
      final_search[nbr_final_searches-1].domain_id         = transient_couple[j].domain_id;
      final_search[nbr_final_searches-1].source_domain_id  = transient_couple[j].source_domain_id;
      final_search[nbr_final_searches-1].target_domain_id  = transient_couple[j].target_domain_id;
      final_search[nbr_final_searches-1].nbr_relations     = 1;
      final_search[nbr_final_searches-1].no_interpolations = transient_couple[j].no_interpolations;

      final_search[nbr_final_searches-1].interpolation =
         malloc ( transient_couple[j].no_interpolations *
                  sizeof(*(final_search[nbr_final_searches-1].interpolation)) );

      for ( i = 0; i < transient_couple[j].no_interpolations; ++i ) {
        final_search[nbr_final_searches-1].interpolation[i] = transient_couple[j].interpolation[i];
      }
      /* remember the position where we can find the task descripton for a given transient couple */

      transient_couple[j].final_search_idx = nbr_final_searches-1;
    }
  }
#ifdef VERBOSE
  for ( i = 0; i < nbr_final_searches; ++i ) {
    printf ( "... create_task_list %i: %i %i %i %i %i, %i \n", i,
             final_search[i].source_comp_id,
             final_search[i].source_domain_id,
             final_search[i].target_comp_id,
             final_search[i].target_domain_id,
             final_search[i].interpolation[0],
             final_search[i].role );
  }
  printf ( " ------------ \n");
#endif
  /* Now, we establish a task list for the basic search. By ignoring the
     requested interpolation we build a possibly reduced list based on
     components and domains only. */

  basic_search = malloc ( nbr_basic_searches * sizeof(basic_search[0]) );

  /* Initialise struct for first search round (without considering the interpolation */

  basic_search[0].role             = final_search[0].role;
  basic_search[0].couple           = final_search[0].couple;
  basic_search[0].index            = final_search[0].index;
  basic_search[0].source_comp_id   = final_search[0].source_comp_id;
  basic_search[0].target_comp_id   = final_search[0].target_comp_id;
  basic_search[0].domain_id        = final_search[0].domain_id;
  basic_search[0].source_domain_id = final_search[0].source_domain_id;
  basic_search[0].target_domain_id = final_search[0].target_domain_id;
  basic_search[0].nbr_relations    = 1;
  basic_search[0].global_comm      = NULL;

  final_search[0].basic_search_idx = 0;

  /* Loop over final search steps and find identical domain configurations.
     Note that the interpolation is ignored here.. */

  for ( j = 1; j < nbr_final_searches ; ++j ) {

    for ( i = 0; i < nbr_basic_searches ; ++i ) {

      if ( ( (final_search[j].source_comp_id   == basic_search[i].source_comp_id)     &&
             (final_search[j].target_comp_id   == basic_search[i].target_comp_id)     &&
             (final_search[j].source_domain_id == basic_search[i].source_domain_id)   &&
             (final_search[j].target_domain_id == basic_search[i].target_domain_id) ) || 
           ( (final_search[j].source_comp_id   == basic_search[i].target_comp_id)     &&
             (final_search[j].target_comp_id   == basic_search[i].source_comp_id)     &&
             (final_search[j].source_domain_id == basic_search[i].target_domain_id)   &&
             (final_search[j].target_domain_id == basic_search[i].source_domain_id) ) ) {

        /* store relation to basic_search in final search */

        final_search[j].basic_search_idx = i;
        basic_search[i].nbr_relations++;

        /* check for hybrid basic search */

        if ( basic_search[i].role != HYBRID )
          basic_search[i].role = set_basic_search_role ( basic_search[i], final_search[j] );
        break;
      }
    }

    if ( i == nbr_basic_searches ) {

      /* as we do not have any such request in our existing list
         we add another task to the basic search */

      nbr_basic_searches++;
      basic_search = realloc ( basic_search, nbr_basic_searches * sizeof(basic_search[0]) );

      basic_search[nbr_basic_searches-1].role             = final_search[j].role;
      basic_search[nbr_basic_searches-1].couple           = final_search[j].couple;
      basic_search[nbr_basic_searches-1].index            = final_search[j].index;
      basic_search[nbr_basic_searches-1].source_comp_id   = final_search[j].source_comp_id;
      basic_search[nbr_basic_searches-1].target_comp_id   = final_search[j].target_comp_id;
      basic_search[nbr_basic_searches-1].domain_id        = final_search[j].domain_id;
      basic_search[nbr_basic_searches-1].source_domain_id = final_search[j].source_domain_id;
      basic_search[nbr_basic_searches-1].target_domain_id = final_search[j].target_domain_id;
      basic_search[nbr_basic_searches-1].nbr_relations    = 1;
      basic_search[nbr_basic_searches-1].global_comm      = NULL;

      /* store relation to final search */

      final_search[j].basic_search_idx = nbr_basic_searches - 1;
    }
  }
 #ifdef VERBOSE
  for ( i = 0; i < nbr_basic_searches; ++i ) {
    printf ( "... create_task_list %i: %i %i %i %i, %i\n", i,
             basic_search[i].source_comp_id,
             basic_search[i].source_domain_id,
             basic_search[i].target_comp_id,
             basic_search[i].target_domain_id,
             basic_search[i].role );
  }
  printf ( " ============= \n");
#endif
  nbr_of_final_searches = nbr_final_searches;
  nbr_of_basic_searches = nbr_basic_searches;

  return action;
}
/* ---------------------------------------- */

void delete_task_list () {
  int i;
  if (basic_search)  {

    if (basic_search->global_comm) {
      free_communicator(basic_search->global_comm);
      free(basic_search->global_comm);
    }
    free (basic_search);
  }

  if (final_search) {
    for ( i = 0; i < nbr_final_searches; ++i ) {
      free (final_search[i].interpolation);
    }
    free (final_search);
  }
}

/* ---------------------------------------- */

void get_transient_configuration ( int * nbr_transient_couples, struct transient_couple **transient_couple ) {
#ifdef USE_XML2
  int i,j;
  int nbr_couples;
  int couple;

  int nbr_previous_transient_couples = 0;
  int nbr_current_transient_couples = 0;

  nbr_couples = get_number_of_couples();
#ifdef VERBOSE
  printf ("... get_transient_configuration: Number of couples in xml is %i\n", nbr_couples); 
#endif

  *nbr_transient_couples = 0;

  for ( couple = 0; couple < nbr_couples; ++couple ) {

    nbr_previous_transient_couples = *nbr_transient_couples;
    nbr_current_transient_couples  = nbr_previous_transient_couples;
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
      *transient_couple = realloc ( *transient_couple,
                                    nbr_current_transient_couples *
                                    sizeof(**transient_couple) );
    }

    /* Use XML input to describe transfer tasks */

#ifdef VERBOSE
    printf ("... get_transient_configuration: fill %i transient couple\n", nbr_current_transient_couples); 
#endif
    for ( i = nbr_previous_transient_couples; i < nbr_current_transient_couples; ++i ) {
#ifdef VERBOSE
      printf ("... get_transient_configuration: fill %i\n", i);
#endif
      (*transient_couple)[i].role              = INACTIVE;
      (*transient_couple)[i].couple            = couple;
      (*transient_couple)[i].index             = i;
      (*transient_couple)[i].final_search_idx  = -1;
      (*transient_couple)[i].global_field_id   = get_transient_couple_transient_id ( couple, i );
      (*transient_couple)[i].source_comp_id    = get_source_component_id ( couple, i );
      (*transient_couple)[i].target_comp_id    = get_target_component_id ( couple, i );
      (*transient_couple)[i].source_domain_id  = get_source_grid_id ( couple, i );
      (*transient_couple)[i].target_domain_id  = get_target_grid_id ( couple, i );

      /* get the timing information for coupling */

      // TODO: *transient_couple should have a field "source_timestep" and "target_timestep"
      (*transient_couple)[i].time_step         = get_source_timestep ( couple, i ); // get_component_timestep_by_component_id ((*transient_couple)[i].source_comp_id);
      (*transient_couple)[i].coupling_period   = get_coupling_period ( couple, i );
      (*transient_couple)[i].lag               = get_coupling_lag ( couple, i );

      enum time_operation time_operation       = get_coupling_period_operation (couple,i);

      if ( time_operation == T_AVERAGE ) 
        (*transient_couple)[i].time_operation = TIME_AVERAGE;
      else if ( time_operation == T_ACCUMULATE )
        (*transient_couple)[i].time_operation = ACCUMULATE;
      else
        (*transient_couple)[i].time_operation = INSTANT;

      // const char * get_component_timestep_unit_by_component_id ((*transient_couple)[i].source_comp_id);
      // const char * get_coupling_period_unit (couple,i);
      // const char *         get_coupling_lag_unit (couple,i);

      /* get info about the interpolation */

      (*transient_couple)[i].no_interpolations = get_number_of_interpolations(couple,i);
      (*transient_couple)[i].interpolation     = malloc ( (*transient_couple)[i].no_interpolations * 
                                                          sizeof( (*transient_couple)[i].interpolation[0]));
      for ( j = 0; j < (*transient_couple)[i].no_interpolations; ++j ) {
        (*transient_couple)[i].interpolation[j]  = get_interpolation_method ( couple, i, j );
      }
#ifdef VERBOSE
      printf ("... get_transient_configuration: source_comp_id %i \n", (*transient_couple)[i].source_comp_id); 
      printf ("... get_transient_configuration: target_comp_id %i \n", (*transient_couple)[i].target_comp_id);
#endif
    }
  }
  *nbr_transient_couples = nbr_current_transient_couples;
#endif
}

/* ---------------------------------------- */

int get_role ( int source_comp_id, int target_comp_id,
               int nbr_components,
               int * component_ids ) {

  int i;

  /* The search can be applied for a sending and/or receiving component. */

  for ( i = 0; i < nbr_components; ++i ) {
  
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
      printf ("... get_role: global component %i is INACTIVE\n", component_ids[i] ); 
#endif
      return INACTIVE;
    }
  }

  // till now this routine will not reach this point
  return INACTIVE;
}

/* ---------------------------------------- */

int set_basic_search_role (  struct basic_search basic_search, struct final_search final_search ) {

  int result = basic_search.role;

    if ( ( final_search.source_comp_id   == basic_search.target_comp_id)     &&
         ( final_search.target_comp_id   == basic_search.source_comp_id)     &&
         ( final_search.source_domain_id == basic_search.target_domain_id)   &&
         ( final_search.target_domain_id == basic_search.source_domain_id) )
      return HYBRID;

    return result;
}

/* ---------------------------------------- */

void get_transient_domain ( struct transient_couple * transient,
                            int nbr_fields,
                            int * field_ids ) {
  int j;

  struct coupling_field * cpl_field;

  /* get the correct coupling field as we may have
     the same field name defined in more than one
     component of this process. */

  if ( transient->role != INACTIVE ) {

    for ( j = 0; j < nbr_fields; ++j ) {
      cpl_field = unique_id_to_pointer(field_ids[j]);

#ifdef VERBOSE
      printf ("... get_transient_domain: global_field_id %i %i \n", 
              cpl_field->global_field_id, transient->global_field_id );
#endif
        if ( ( ( cpl_field->global_comp_id  == transient->source_comp_id )   ||
               ( cpl_field->global_comp_id  == transient->target_comp_id ) ) &&
               ( cpl_field->global_field_id == transient->global_field_id ) ) break;
    }

    if ( j == nbr_fields ) {
      printf ("WARNING: role is reset to INACTIVE because we did not find any corresponding coupling field.\n");
      transient->role = INACTIVE;
    }
    else {
      transient->domain_id = pointer_to_unique_id(cpl_field->domain);
#ifdef VERBOSE
      printf ("... get_transient_domain: domain_id is %i \n",  transient->domain_id );
#endif
    }
  }
}

/* ---------------------------------------- */

void set_cpl_field_events ( struct transient_couple * transient,
                            int nbr_fields,
                            int * field_ids ) {
  int j;

  struct coupling_field * cpl_field;

  /* get the correct coupling field as we may have
     the same field name defined in more than one
     component of this process. */

  if ( transient->role != INACTIVE ) {

    for ( j = 0; j < nbr_fields; ++j ) {
      cpl_field = unique_id_to_pointer(field_ids[j]);

#ifdef VERBOSE
      printf ("... set_cpl_field_events for %s: global_field_id %i %i \n", 
              cpl_field->name, cpl_field->global_field_id, transient->global_field_id );
#endif
        if ( ( ( cpl_field->global_comp_id  == transient->source_comp_id )   ||
               ( cpl_field->global_comp_id  == transient->target_comp_id ) ) &&
               ( cpl_field->global_field_id == transient->global_field_id ) ) break;
    }

    if ( j == nbr_fields )
      printf ("WARNING: No corresponding coupling field has been found for %s.\n", cpl_field->name);
    else {

      /* -------------- Basic settings ---------------

      Get these values from an input file        */

      struct timeFormat current;
      struct timeFormat final;

      current.day    = 0;
      current.second = 0;

      final.day      = 30;
      final.second   = 0;

      /* -------------------------------------------- */

#ifdef VERBOSE
      printf ("event for coupling field %s has been found with event ID %i .\n",
	      cpl_field->name, cpl_field->event_id);
#endif
      event_add ( cpl_field->event_id,
		  transient->coupling_period,
		  transient->time_step,
		  transient->lag,
		  transient->time_operation,
		  current,
		  final );

    }
  }
}

/* ---------------------------------------- */

int get_number_of_basic_searches () {
  return nbr_of_basic_searches;
}

/* ---------------------------------------- */

int get_number_of_final_searches () {
  return nbr_of_final_searches;
}

/* ---------------------------------------- */

void create_global_comm ( int nbr_transient_couples,
                          struct transient_couple * transient_couple ) {
  int i, j;
  int color;

  int key = 0;
  int index;
  int basic_index;
  int final_index;

  int *pair_of_domain_ids;

  struct communicator * new_comm;

  pair_of_domain_ids = malloc ( 2 * nbr_transient_couples * sizeof(*pair_of_domain_ids) );

  for ( i = 0; i < 2 * nbr_transient_couples; ++i )
    pair_of_domain_ids[i] = 0;

  for ( i = 0; i < nbr_transient_couples; ++i ) {

    final_index = transient_couple[i].final_search_idx;
    basic_index = final_search[final_index].basic_search_idx;

    index = 0;

    /* check whether we have handled the pair of grids already
       a not very intelligent search through the list of domain pairs */

    for ( j = 0; j < index; ++j ) {
      if ( ( transient_couple[i].source_domain_id == pair_of_domain_ids[index*2+0] ) &&
           ( transient_couple[i].target_domain_id == pair_of_domain_ids[index*2+1] ) ) break;
    }

    /* if not, create a new communicator */
    if ( j == index ) {

      if ( transient_couple[i].role != INACTIVE )
        color = 1;
      else
        color = -1;

      new_comm = malloc(1 * sizeof(*new_comm));

      comm_split ( world_comm, color, key, new_comm );

      /* What do we have to do here in the non-MPI version ? */

      if ( color == 1 )
        basic_search[basic_index].global_comm = new_comm;

      pair_of_domain_ids[index*2+0] = transient_couple[i].source_domain_id;
      pair_of_domain_ids[index*2+1] = transient_couple[i].target_domain_id;
      index++;
    }
  }
  free(pair_of_domain_ids);
}

