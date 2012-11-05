//#define VERBOSE

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "utils.h"
#include "search.h"
#include "config_xml.h"
#include "create_task_list.h"
#include "global_search.h"
#include "points.h"
#include "domain.h"
#include "xml/interpolation_enum.h"
#include "config_xml.h"
#include "interpolation_method.h"
#include "interpolation_method_avg.h"
#include "interpolation_method_fixed.h"
#include "field_interpolation.h"

int start_search ( int nbr_comps,
                   int * comp_ids,
                   int nbr_fields,
                   int * field_ids ) {

  int i, ii, j;

  struct transient_couple *transient_couple;
  int nbr_of_all_transient_couples;
  int action;

  int * global_comp_ids;
  struct component * component;

  global_comp_ids = malloc ( nbr_comps * sizeof(*global_comp_ids) );

  for ( i = 0; i < nbr_comps; ++i ) {
    component = unique_id_to_pointer(comp_ids[i]);
    global_comp_ids[i] = component->global_comp_id;
  }

  /* Extract and store data from the XML tree in transient_couple */
#ifdef VERBOSE
  printf (".. start_search: get transient configuration\n");
#endif

  get_transient_configuration( &nbr_of_all_transient_couples, &transient_couple  );

#ifdef VERBOSE
  printf (".. start_search: XML file contains %i transient couples.\n", nbr_of_all_transient_couples);
#endif

  /* Determine the role of the local process, whether it serves as a
     target or a source and add information to transient_couple. */

#ifdef VERBOSE
  printf (".. start_search: get_role\n");
#endif
  for ( i = 0 ; i < nbr_of_all_transient_couples; ++i ) {
    transient_couple[i].role = get_role ( transient_couple[i].source_comp_id,
                                          transient_couple[i].target_comp_id,
                                          nbr_comps, global_comp_ids );
  }

  /* Find the domain on which the coupling field/transient is defined
     and add information to transient_couple. */

#ifdef VERBOSE
  printf (".. start_search: get_transient_domain\n");
#endif
  for ( i = 0 ; i < nbr_of_all_transient_couples; ++i ) {
    get_transient_domain ( &transient_couple[i], nbr_fields, field_ids );
  }

#ifdef VERBOSE
  printf (".. start_search: calling create_task_list\n");
#endif

  action = create_task_list ( nbr_of_all_transient_couples, transient_couple, nbr_comps, global_comp_ids );

#ifdef VERBOSE
  printf (".. start_search: create_task_list returned %i\n", action);
#endif

  if ( action == 0 ) abort_message ( "ERROR: We could not detect any coupling in the XML config file.", __FILE__, __LINE__ );

  /* First do the basic search by using the cells only */

  int nbr_basic_searches = get_number_of_basic_searches ();

  unsigned local_domain_is_source;
  unsigned local_domain_is_target;

  struct global_search * search;
  struct domain * local_domain;
  const char * remote_domain_name;
  const char * remote_component_name;
  char * remote_name;

  double fixed_value = 4711.0;

  search = malloc ( nbr_basic_searches * sizeof(*search) );
  local_domain = malloc ( 1 * sizeof(*local_domain) );

  for ( i = 0; i < nbr_basic_searches; ++i ) {

    switch (basic_search[i].role) {

    case (SENDER):
      {
        local_domain_is_source = 1;
        local_domain_is_target = 0;

        local_domain = unique_id_to_pointer ( basic_search[i].domain_id );

        remote_domain_name = get_grid_alias_name_by_grid_id ( basic_search[i].target_domain_id );
        remote_component_name = get_component_name_by_component_id(basic_search[i].target_comp_id);

        remote_name = malloc((strlen(remote_domain_name) +
                              strlen(remote_component_name) + 1) * sizeof(*(remote_name)));
        strcpy(remote_name, remote_component_name);
        strcpy(remote_name+strlen(remote_component_name), remote_domain_name);

#ifdef VERBOSE
        printf (".. start_search: local domain ID of sender is %i \n", basic_search[i].domain_id );
#endif
        break;
      }

    case (RECEIVER):
      {
        local_domain_is_source = 0;
        local_domain_is_target = 1;

        local_domain = unique_id_to_pointer ( basic_search[i].domain_id);

        remote_domain_name = get_grid_alias_name_by_grid_id ( basic_search[i].source_domain_id );
        remote_component_name = get_component_name_by_component_id(basic_search[i].source_comp_id);

        remote_name = malloc((strlen(remote_domain_name) +
                              strlen(remote_component_name) + 1) * sizeof(*(remote_name)));
        strcpy(remote_name, remote_component_name);
        strcpy(remote_name+strlen(remote_component_name), remote_domain_name);

#ifdef VERBOSE
        printf (".. start_search: local domain ID of receiver is %i \n", basic_search[i].domain_id );
#endif
        break;
      }

    case (HYBRID):
      {
        local_domain_is_source = 1;
        local_domain_is_target = 1;
 
	local_domain = unique_id_to_pointer ( basic_search[i].domain_id);

	remote_domain_name = get_grid_alias_name_by_grid_id ( basic_search[i].source_domain_id );
	remote_component_name = get_component_name_by_component_id ( basic_search[i].source_comp_id);

	remote_name = malloc((strlen(remote_domain_name) +
			      strlen(remote_component_name) + 1) * sizeof(*(remote_name)));
	strcpy(remote_name, remote_component_name);
	strcpy(remote_name+strlen(remote_component_name), remote_domain_name);

        // we need to find a more elegant way to achieve this
        if ( strcmp(local_domain->name,remote_name) == 0 ) {
          free(remote_name);

	  remote_domain_name = get_grid_alias_name_by_grid_id ( basic_search[i].target_domain_id );
	  remote_component_name = get_component_name_by_component_id ( basic_search[i].target_comp_id);
	  remote_name = malloc((strlen(remote_domain_name) +
				strlen(remote_component_name) + 1) * sizeof(*(remote_name)));
	  strcpy(remote_name, remote_component_name);
	  strcpy(remote_name+strlen(remote_component_name), remote_domain_name);
	}

#ifdef VERBOSE
        printf (".. start_search: HYBRID basic search\n");
#endif
	break;
      }

    default:
      abort_message ( "ERROR: start_search: cannot yet handle NONE.", __FILE__, __LINE__ );

    };

    create_global_comm ( nbr_of_all_transient_couples, transient_couple );

#ifdef VERBOSE
    printf ( ".. start_search basic: names %s %s \n", local_domain->name, remote_name );
#endif
    init_global_search ( &search[i], local_domain, remote_name, basic_search[i].global_comm,
                         local_domain_is_source, local_domain_is_target );
    free(remote_name);
  }

  for ( i = 0; i < nbr_basic_searches; ++i )
    enddef_global_search ( &search[i] );

#ifdef VERBOSE
  for ( i = 0; i < nbr_basic_searches; ++i ) {
    printf ( ".. start_search basic: %i : %i %i %i %i\n", i,
             basic_search[i].source_comp_id,
             basic_search[i].source_domain_id,
             basic_search[i].target_comp_id,
             basic_search[i].target_domain_id );
  }
  printf ( " ------------ \n");
#endif

  /* Next, perform the final search */

  struct field_interpolation * interpolation;
  struct interpolation_method **interpolation_method_stack;
  struct coupling_field *field;
  struct communicator * domain_comm;

  for ( i = 0 ; i < nbr_of_all_transient_couples; ++i ) {

    field = unique_id_to_pointer(field_ids[i]);

    domain_comm = get_domain_comm(field->domain);

    ii = transient_couple[i].final_search_idx;

    interpolation_method_stack = malloc ( (final_search[ii].no_interpolations+1) * sizeof(*interpolation_method_stack) );

    for ( j = 0; j < final_search[ii].no_interpolations; ++j ) {

      switch (final_search[ii].interpolation[j]) {

      case (BILINEAR):
        {
          abort_message ( "ERROR: start_search: bilinear interpolation not yet implemented!",
                          __FILE__, __LINE__ );
          //interpolation_method_stack[j] =
          //  new_interpolation_method_bilinear ( fixed_value,
          //                                      &search[final_search[ii].basic_search_idx],
          //                                      domain_comm );
          break;
        }

      case (BICUBIC):
        {
          abort_message ( "ERROR: start_search: bicubic interpolation not yet implemented!",
                          __FILE__, __LINE__ );
          //interpolation_method_stack[j] =
          //  new_interpolation_method_bicubic ( fixed_value,
          //                                     &search[final_search[ii].basic_search_idx],
          //                                     domain_comm );
          break;
        }

      case (AVERAGE):
        {
          interpolation_method_stack[j] =
            new_interpolation_method_avg ( &search[final_search[ii].basic_search_idx],
                                           field, 0 );
          break;
        }

      case (N_NEAREST_NEIGHBOR):
        {
          // int nn = interpolation_has_parameter ( final_search[ii].couple, ii, j, "n");

          interpolation_method_stack[j] =
            new_interpolation_method_nnn ( &search[final_search[ii].basic_search_idx],
                                           field, 4, 0 );
          break;
        }

      case (CONSERVATIVE):
        {
          abort_message ( "ERROR: start_search: conservative remapping not yet implemented!",
                          __FILE__, __LINE__ );
          //interpolation_method_stack[j] =
          //  new_interpolation_method_cons_remap ( &search[final_search[ii].basic_search_idx],
          //                                 field, 0 );
          break;
        }

      case (INDEX_BASED):
        {
          abort_message ( "ERROR: start_search: index based repartitioning not yet implemented!",
                          __FILE__, __LINE__ );
          //interpolation_method_stack[j] =
          //  new_interpolation_method_index ( &search[final_search[ii].basic_search_idx],
          //                                 field, 0 );
          break;
        }

      case (PATCH_RECOVERY):
        {
          abort_message ( "ERROR: start_search: patch recovery interpolation not yet implemented!",
                          __FILE__, __LINE__ );
          //interpolation_method_stack[j] =
          //  new_interpolation_method_nnn ( &search[final_search[ii].basic_search_idx],
          //                                 field, 0 );
          break;
        }

      case (FIXED_VALUE):
        {
          interpolation_method_stack[j] =
            new_interpolation_method_fixed ( fixed_value,
                                             &search[final_search[ii].basic_search_idx],
                                             domain_comm );
          break;
        }

      case (USER_DEFINED):
        {
          abort_message ( "ERROR: start_search: user defined interpolation not yet implemented!",
                          __FILE__, __LINE__ );
          //interpolation_method_stack[j] =
          //  new_interpolation_method_user ( &search[final_search[ii].basic_search_idx],
          //                                 field, 0 );
          break;
        }

      case (CHECK):
        {
          abort_message ( "ERROR: start_search: interpolation check not yet implemented!",
                          __FILE__, __LINE__ );
          //interpolation_method_stack[j] =
          //  new_interpolation_method_check ( &search[final_search[ii].basic_search_idx],
          //                                 field, 0 );
          break;
        }

      default:
        abort_message ( "ERROR: start_search: unknown interpolation!",
                        __FILE__, __LINE__ );
      };
    }

    interpolation_method_stack[final_search[ii].no_interpolations] = NULL;

    switch (transient_couple[i].role) {

    case (SENDER):
      {
        local_domain_is_source = 1;
        local_domain_is_target = 0;
        break;
      }

    case (RECEIVER):
      {
        local_domain_is_source = 0;
        local_domain_is_target = 1;
        break;
      }

    case (HYBRID):
      {
        local_domain_is_source = 1;
        local_domain_is_target = 1;
        break;
      }

    default:
      abort_message ( "ERROR: start_search: cannot yet handle NONE.", __FILE__, __LINE__ );
    };

    // Rene: 0 should be replaced by the location, but how?
    interpolation = 
      new_field_interpolation ( field, &search[final_search[ii].basic_search_idx], field->name,
                                local_domain_is_source, local_domain_is_target,
                                interpolation_method_stack, 0 );

    field->interpolation_id = pointer_to_unique_id(interpolation);

    enddef_field_interpolation(interpolation);

    for (j = 0; j < final_search[ii].no_interpolations; ++j)
      delete_interpolation_method(interpolation_method_stack[j]);
    free(interpolation_method_stack);

  }

#ifdef VERBOSE
  int nbr_final_searches = get_number_of_final_searches ();

  for ( i = 0; i < nbr_final_searches; ++i ) {
    printf ( ".. start_search final: %i : %i %i %i %i %i\n", i,
             final_search[i].source_comp_id,
             final_search[i].source_domain_id,
             final_search[i].target_comp_id,
             final_search[i].target_domain_id,
             final_search[i].interpolation[0]);
  }
#endif
  free(global_comp_ids);

  /* XML configuration is no longer needed */

  destroy_config_xml ();

  return 0;
}

