/**
 * @file start_search.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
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
#include "interpolation_method_nnn.h"
#include "interpolation_method_fixed.h"
#include "field_interpolation.h"

struct interpolation_method **fill_interpolation_method_stack ( struct coupling_field *cpl_field,
                                                                struct final_search *final_search,
                                                                int final_search_idx,
                                                                struct global_search *search );

int start_search ( int nbr_comps,
                   int * comp_ids,
                   int nbr_fields,
                   int * field_ids ) {

#ifdef USE_XML2

  int i, j;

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
  for ( i = 0 ; i < nbr_of_all_transient_couples; ++i )
    get_transient_domain ( &transient_couple[i], nbr_fields, field_ids );

#ifdef VERBOSE
  printf (".. start_search: calling create_task_list\n");
#endif

  action = create_task_list ( nbr_of_all_transient_couples, transient_couple, nbr_comps, global_comp_ids );

  for ( i = 0 ; i < nbr_of_all_transient_couples; ++i )
    set_cpl_field_events ( &transient_couple[i], nbr_fields, field_ids );

#ifdef VERBOSE
  printf (".. start_search: create_task_list returned %i\n", action);
#endif

  if ( action == 0 ) abort_message ( "ERROR: We could not detect any coupling in the XML config file.", __FILE__, __LINE__ );

  /* First do the basic search by using the cells only */

  int nbr_basic_searches = get_number_of_basic_searches ();

  unsigned local_domain_is_source;
  unsigned local_domain_is_target;

  struct global_search ** search;
  struct domain * local_domain;
  const char * remote_domain_name;
  const char * remote_component_name;
  char * remote_name;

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
    search[i] = global_search_new ( local_domain, remote_name, basic_search[i].global_comm,
                         local_domain_is_source, local_domain_is_target );
    free(remote_name);
    free_xml_string(remote_domain_name);
  }

  for ( i = 0; i < nbr_basic_searches; ++i )
    enddef_global_search ( search[i] );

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
  struct coupling_field *cpl_field;

  for ( i = 0 ; i < nbr_of_all_transient_couples; ++i ) {

    cpl_field = unique_id_to_pointer(field_ids[i]);

    int final_search_idx = transient_couple[i].final_search_idx;
    int search_idx = final_search[final_search_idx].basic_search_idx;

    interpolation_method_stack =
      fill_interpolation_method_stack ( cpl_field, final_search, final_search_idx, search[search_idx] );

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

    int nbr_point_sets = get_num_pointsets(*(cpl_field));

    for ( int points_idx = 0; points_idx < nbr_point_sets; ++points_idx ) {
      interpolation = 
        new_field_interpolation ( cpl_field, search[search_idx], cpl_field->name,
                                  local_domain_is_source, local_domain_is_target,
                                  interpolation_method_stack, points_idx );

      cpl_field->interpolation_id[points_idx] = pointer_to_unique_id(interpolation);

      enddef_field_interpolation(interpolation);
    }

    for (j = 0; j < final_search[final_search_idx].no_interpolations; ++j)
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

#endif

  return 0;
}

/* ------------------------------------------ */

struct interpolation_method **fill_interpolation_method_stack ( struct coupling_field *cpl_field,
                                                                struct final_search *final_search,
                                                                int final_search_idx,
                                                                struct global_search *search ) {

  struct interpolation_method **interpolation_method_stack;
  struct communicator * domain_comm;

  int j;

  int transient_idx   = final_search_idx;
  int couple_idx      = final_search[final_search_idx].couple;
  int no_interpolations = final_search[final_search_idx].no_interpolations;

  domain_comm = get_domain_comm(cpl_field->domain);

  interpolation_method_stack = malloc ( (no_interpolations+1) * sizeof(*interpolation_method_stack) );

#ifdef USE_XML2

  for ( j = 0; j < no_interpolations; ++j ) {

    int interpolation_idx = j;

    switch (final_search[final_search_idx].interpolation[j]) {

    case (BILINEAR):
      {
        abort_message ( "ERROR: start_search: bilinear interpolation not yet implemented!",
                        __FILE__, __LINE__ );
        //interpolation_method_stack[j] = new_interpolation_method_bilinear ( fixed_value, &search, domain_comm );
        break;
      }

    case (BICUBIC):
      {
        abort_message ( "ERROR: start_search: bicubic interpolation not yet implemented!",
                        __FILE__, __LINE__ );
        //interpolation_method_stack[j] = new_interpolation_method_bicubic ( fixed_value, &search, domain_comm );
        break;
      }

    case (AVERAGE):
      {
        // int mh = interpolation_has_parameter ( couple_idx, transient_idx, interpolation_idx, "mask_handling" );
        interpolation_method_stack[j] = new_interpolation_method_avg ( search, cpl_field, 0 );
        break;
      }

    case (N_NEAREST_NEIGHBOR):
      {
        int nn;

        if ( interpolation_has_parameter ( couple_idx, transient_idx, interpolation_idx, "n" ) == 0 )
          abort_message ( "ERROR: start_search:  N_NEAREST_NEIGHBOR requires n!", __FILE__, __LINE__ );

        nn = get_interpolation_parameter_value_int ( couple_idx, transient_idx, interpolation_idx, "n" );

        interpolation_method_stack[j] = new_interpolation_method_nnn ( search, cpl_field, nn, 0 );

        break;
      }

    case (CONSERVATIVE):
      {
        int enforced_cons;
        int partial_cov;

        // currently we assume that the parameter is true when set.
        enforced_cons = interpolation_has_parameter ( couple_idx, transient_idx, interpolation_idx, "enforced_conservation" );
        partial_cov   = interpolation_has_parameter ( couple_idx, transient_idx, interpolation_idx, "partial_coverage" );

        printf ("CONSERVATIVE: enforced_conservation: %i, partial_coverage: %i\n", enforced_cons, partial_cov);

        abort_message ( "ERROR: start_search: conservative remapping not yet implemented!", __FILE__, __LINE__ );

        //interpolation_method_stack[j] = new_interpolation_method_cons_remap ( search, cpl_field, 0 );
        break;
      }

    case (INDEX_BASED):
      {
        abort_message ( "ERROR: start_search: index based repartitioning not yet implemented!",
                        __FILE__, __LINE__ );
        //interpolation_method_stack[j] = new_interpolation_method_index ( search, cpl_field, 0 );
        break;
      }

    case (PATCH_RECOVERY):
      {

        int p_order;
        int g_order;

        if ( interpolation_has_parameter ( couple_idx, transient_idx, interpolation_idx, "polynomial_order" ) == 1 )
          p_order = get_interpolation_parameter_value_int ( couple_idx, transient_idx, interpolation_idx, "polynomial_order" );
        else
          p_order = 2;

        // if gauss_order is zero we work on nodes else we have to get the gauss points

        if ( interpolation_has_parameter ( couple_idx, transient_idx, interpolation_idx, "gauss_order" ) )
          g_order = get_interpolation_parameter_value_int ( couple_idx, transient_idx, interpolation_idx, "gauss_order" );
       else
         g_order = 1;

        printf (
         // "polynomial_degree: %i "
         "polynomial_order: %i "
         // "gauss_points: %i "
         "gauss_order: %i "
         // "node_points: %i"
         "\n",
         p_order, g_order );

        abort_message ( "ERROR: start_search: patch recovery interpolation not yet implemented!",
                        __FILE__, __LINE__ );
        //interpolation_method_stack[j] = new_interpolation_method_nnn ( search, cpl_field, 0 );
        break;
      }

    case (FIXED_VALUE):
      {
        double fixed_value;

        if ( interpolation_has_parameter ( couple_idx, transient_idx, interpolation_idx, "user_value" ) == 0 )
          abort_message ( "ERROR: start_search: FIXED_VALUE requires a value defined by the user!", __FILE__, __LINE__ );

        fixed_value = get_interpolation_parameter_value_double ( couple_idx, transient_idx, interpolation_idx, "user_value" );

        interpolation_method_stack[j] = new_interpolation_method_fixed ( fixed_value, search, domain_comm );
        break;
      }

    case (USER_DEFINED):
      {
        abort_message ( "ERROR: start_search: user defined interpolation not yet implemented!",
                        __FILE__, __LINE__ );
        //interpolation_method_stack[j] = new_interpolation_method_user ( search, cpl_field, 0 );
        break;
      }

    case (CHECK):
      {
        abort_message ( "ERROR: start_search: interpolation check not yet implemented!",
                        __FILE__, __LINE__ );
        //interpolation_method_stack[j] = new_interpolation_method_check ( search, cpl_field, 0 );
        break;
      }

    default:
      abort_message ( "ERROR: start_search: unknown interpolation!",
                      __FILE__, __LINE__ );
    };
  }
#endif
  interpolation_method_stack[no_interpolations] = NULL;

  return interpolation_method_stack;
}
