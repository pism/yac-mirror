/**
 * @file couple_config.c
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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "couple_config.h"
#include "utils.h"
#include "communicator.h"
#include "domain.h"
#include "config_xml.h"
#include "event.h"
#include "yacpar.h"
#include "fields.h"
#include "component.h"
#include "global_search.h"
#include "xml/interpolation_enum.h"
#include "interpolation_method.h"
#include "interpolation_method_avg.h"
#include "interpolation_method_nnn.h"
#include "interpolation_method_fixed.h"
#include "interpolation_method_conserv.h"
#include "interpolation_method_patch.h"
#include "interpolation_method_check.h"
#include "field_interpolation_gen.h"
#include "field_interpolation_gen_src.h"
#include "field_interpolation_gen_tgt.h"

#ifdef USE_XML2

enum couple_status {
  INITIALISED  = 0,
  FINALIZED    = 1,
  FREED        = 2
};

enum transient_type {

  SRC = 1,
  TGT = 2
};

/**
 * contains all information of a transient
 */
struct transient {

  struct coupling_field * field;
  enum transient_type type;
  unsigned points_idx;

  struct field_interpolation_gen * interpolation_gen;

  int couple_idx;    //!< couple index for XML access
  int transient_idx; //!< transient index for XML access

  struct interpolation_method ** interpolation_method_stack;

  int event_id;
};

/**
 * contains all coupling information on a specific domain pair
 */
struct domain_pair_couple {

  struct domain * local_domain;
  char * remote_domain_name;

  struct global_search * search;

  struct transient * transients;
  unsigned num_transients;
};

/**
 * contains all coupling information on a specific component pair
 */
struct component_pair_couple {

  struct component * local_component;
  const char* remote_component_name;

  struct communicator * comm;

  struct domain_pair_couple * domain_pairs;
  unsigned num_domain_pairs;
};

/**
 * global coupling information
 */
static struct {

  enum couple_status status;

  struct component_pair_couple * component_pairs;
  unsigned num_component_pairs;

} couple_config = {.status = FREED,
                   .component_pairs = NULL,
                   .num_component_pairs = 0};

void check_status(enum couple_status desired_status) {

  if (couple_config.status != desired_status) {

    char const * msg_template = "ERROR: couple_config status is %d, "
                                "but should be %d\n";
    char msg[sizeof(msg_template)];
    sprintf(msg, msg_template, couple_config.status, desired_status);
    abort_message(msg, __FILE__, __LINE__);
    exit(EXIT_FAILURE);
  }
}

void check_status_or(enum couple_status desired_status_a,
                     enum couple_status desired_status_b) {

  if (couple_config.status != desired_status_a &&
      couple_config.status != desired_status_b) {

    char const * msg_template = "ERROR: couple_config status is %d, "
                                "but should be %d or %d\n";
    char msg[sizeof(msg_template)];
    sprintf(msg, msg_template, couple_config.status, desired_status_a,
            desired_status_b);
    abort_message(msg, __FILE__, __LINE__);
    exit(EXIT_FAILURE);
  }
}

static struct interpolation_method **
generate_interpolation_method_stack(int couple_idx, int transient_idx,
                                    struct global_search * search,
                                    struct coupling_field * field,
                                    unsigned points_idx) {

  int num_interpolations = yac_xml_get_number_of_interpolations(couple_idx,
                                                        transient_idx);

  int use_source_mask = 1; // default

  // use_source_mask is currently required. If the xml validates
  // against the xsd this check is not required.
  if (yac_xml_use_source_mask_is_set(couple_idx, transient_idx))
    use_source_mask = yac_xml_get_use_source_mask(couple_idx, transient_idx);

  struct interpolation_method ** interpolation_method_stack =
    malloc((num_interpolations + 1) * sizeof(*interpolation_method_stack));
  interpolation_method_stack[num_interpolations] = NULL;

  for (int i = 0; i < num_interpolations; ++i) {

    enum interpolation_list interpolation_method_type =
      yac_xml_get_interpolation_method(couple_idx, transient_idx, i);

    struct interpolation_method * interp_method;

    switch (interpolation_method_type) {

      case (BILINEAR):
      {
        abort_message("ERROR: start_search: bilinear interpolation not yet "
                      "implemented!", __FILE__, __LINE__ );
        // interp_method = new_interpolation_method_bilinear(fixed_value, &search, domain_comm);
        break;
      }
      case (BICUBIC):
      {
        abort_message("ERROR: start_search: bicubic interpolation not yet "
                      "implemented!", __FILE__, __LINE__ );
        // interp_method = new_interpolation_method_bicubic(fixed_value, &search, domain_comm);
        break;
      }
      case (AVERAGE):
      {
        unsigned partial_cov = 0;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx,
                                                i, "partial_coverage")) {

        const char * partial_cov_str =
          yac_xml_get_interpolation_parameter_value_string(couple_idx,
                                                           transient_idx,
                                                           i,
                                                           "partial_coverage");

        if (!strcmp(partial_cov_str, "true") ||
            !strcmp(partial_cov_str, "True") ||
            !strcmp(partial_cov_str, "TRUE")) {

          partial_cov = 1;
        } else if (!(!strcmp(partial_cov_str, "false") ||
                     !strcmp(partial_cov_str, "False") ||
                     !strcmp(partial_cov_str, "FALSE"))) {

          abort_message("ERROR: invalid value for average remapping "
                        "XML parameter partial_coverage", __FILE__, __LINE__);
        }

        yac_xml_free_xml_string(partial_cov_str);
      }

        interp_method =
          new_interpolation_method_avg(search, get_coupling_field_domain(field),
                                       get_coupling_field_name(field),
                                       get_coupling_field_pointsets(field),
                                       get_coupling_field_masks(field),
                                       get_coupling_field_num_pointsets(field),
                                       points_idx, partial_cov);
        break;
      }
      case (N_NEAREST_NEIGHBOR):
      {
        int nn;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx, i, "n") == 0)
          abort_message("ERROR: start_search:  N_NEAREST_NEIGHBOR requires n!",
            __FILE__, __LINE__ );

        nn = yac_xml_get_interpolation_parameter_value_int(couple_idx, transient_idx,
                                                   i, "n" );

        unsigned distance_weighted = 0;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx,
                                                i, "distance_weighted")) {

            const char * distance_weighted_str =
               yac_xml_get_interpolation_parameter_value_string(couple_idx,
                                                                transient_idx, i,
                                                                "distance_weighted");
            if (!strcmp(distance_weighted_str, "true") ||
                !strcmp(distance_weighted_str, "True") ||
                !strcmp(distance_weighted_str, "TRUE")) {

                distance_weighted = 1;
            } else if (!(!strcmp(distance_weighted_str, "false") ||
                         !strcmp(distance_weighted_str, "False") ||
                         !strcmp(distance_weighted_str, "FALSE"))) {

              abort_message("ERROR: invalid value for n-nearest neighbour "
              "XML parameter distance_weighted", __FILE__, __LINE__);
            }

            yac_xml_free_xml_string(distance_weighted_str);
        }

        interp_method =
          new_interpolation_method_nnn_mask(search,
                                            get_coupling_field_domain(field),
                                            get_coupling_field_name(field),
                                            get_coupling_field_pointsets(field),
                                            get_coupling_field_masks(field),
                                            get_coupling_field_num_pointsets(field),
                                            distance_weighted,
                                            nn, points_idx, use_source_mask);
        break;
      }
      case (CONSERVATIVE):
      {
        int enforced_conserv = 0;
        int partial_cov = 0;
        enum interpolation_method_conserv_normalisation
          normalisation = CONSERV_DESTAREA;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx,
                                                i, "enforced_conservation")) {
          const char * enforced_conserv_str =
            yac_xml_get_interpolation_parameter_value_string(couple_idx,
                                                             transient_idx, i,
                                                             "enforced_conservation");
          if (!strcmp(enforced_conserv_str, "true") ||
              !strcmp(enforced_conserv_str, "True") ||
              !strcmp(enforced_conserv_str, "TRUE")) {

            enforced_conserv = 1;
          } else if (!(!strcmp(enforced_conserv_str, "false") ||
                       !strcmp(enforced_conserv_str, "False") ||
                       !strcmp(enforced_conserv_str, "FALSE"))) {

            abort_message("ERROR: invalid value for conservative remapping "
            "XML parameter enforced_conservation", __FILE__, __LINE__);
          }

          yac_xml_free_xml_string(enforced_conserv_str);
        }

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx,
                                                i, "partial_coverage")) {

          const char * partial_cov_str =
            yac_xml_get_interpolation_parameter_value_string(couple_idx,
                                                             transient_idx,
                                                             i,
                                                             "partial_coverage");

          if (!strcmp(partial_cov_str, "true") ||
              !strcmp(partial_cov_str, "True") ||
              !strcmp(partial_cov_str, "TRUE")) {

            partial_cov = 1;
          } else if (!(!strcmp(partial_cov_str, "false") ||
                       !strcmp(partial_cov_str, "False") ||
                       !strcmp(partial_cov_str, "FALSE"))) {

            abort_message("ERROR: invalid value for conservative remapping "
                          "XML parameter partial_coverage", __FILE__, __LINE__);
          }

          yac_xml_free_xml_string(partial_cov_str);
        }

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx,
                                                i, "normalisation")) {

          const char * normalisation_str =
            yac_xml_get_interpolation_parameter_value_string(couple_idx,
                                                             transient_idx,
                                                             i,
                                                             "normalisation");

          if (!strcmp(normalisation_str, "fracarea") ||
              !strcmp(normalisation_str, "FRACAREA")) {

            normalisation = CONSERV_FRACAREA;

          } else if (!(!strcmp(normalisation_str, "destarea") ||
                       !strcmp(normalisation_str, "DESTAREA"))) {

            abort_message("ERROR: invalid value for conservative remapping "
                          "XML parameter normalisation", __FILE__, __LINE__);
          }

          yac_xml_free_xml_string(normalisation_str);
        }

        interp_method =
          new_interpolation_method_conserv(search,
                                           get_coupling_field_domain(field),
                                           get_coupling_field_name(field),
                                           get_coupling_field_pointsets(field),
                                           get_coupling_field_masks(field),
                                           get_coupling_field_num_pointsets(field),
                                           points_idx, enforced_conserv,
                                           partial_cov, normalisation);
        break;
      }
      case (INDEX_BASED):
      {
        abort_message("ERROR: start_search: index based repartitioning not "
                      "yet implemented!", __FILE__, __LINE__ );
        // interp_method = new_interpolation_method_index(search, field,
        //                                                points_idx);
        break;
      }
      case (PATCH_RECOVERY):
      {
        unsigned p_order;
        unsigned g_order;
        unsigned extension;
        unsigned extrapolation;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx, i,
                                        "polynomial_order" ) == 1)
          p_order =
            yac_xml_get_interpolation_parameter_value_int(couple_idx, transient_idx,
                                                  i, "polynomial_order" );
        else
          p_order = 1;

        // if gauss_order is zero we work on nodes else we have to get the gauss points

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx, i,
                                         "gauss_order" ) == 1)
          g_order =
            yac_xml_get_interpolation_parameter_value_int(couple_idx, transient_idx,
                                      i, "gauss_order" );
        else
          g_order = 1;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx, i,
                                         "extend_source_patch" ) == 1)
          extension =
            yac_xml_get_interpolation_parameter_value_int(couple_idx, transient_idx,
                                      i, "extend_source_patch" );
        else
          extension = 1;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx, i,
                                         "allow_extrapolation" ) == 1)
          extrapolation =
            yac_xml_get_interpolation_parameter_value_int(couple_idx, transient_idx,
                                      i, "allow_extrapolation" );
        else
           extrapolation = 0;

        interp_method =
          new_interpolation_method_patch_mask(search,
                                              get_coupling_field_domain(field),
                                              get_coupling_field_name(field),
                                              get_coupling_field_pointsets(field),
                                              get_coupling_field_masks(field),
                                              get_coupling_field_num_pointsets(field),
                                              p_order, g_order, extension,
                                              extrapolation, points_idx,
                                              use_source_mask);
        break;
      }
      case (FIXED_VALUE):
      {
        double fixed_value;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx,
                                        i, "user_value" ) == 0)
          abort_message("ERROR: start_search: FIXED_VALUE requires a value "
                         "defined by the user!", __FILE__, __LINE__);

        fixed_value =
          yac_xml_get_interpolation_parameter_value_double(couple_idx, transient_idx,
                                                   i, "user_value" );

        struct communicator * domain_comm =
          get_domain_comm(get_coupling_field_domain(field));

        interp_method = new_interpolation_method_fixed(fixed_value, search,
                                                       domain_comm);
        break;
      }
      case (USER_DEFINED):
      {
        abort_message("ERROR: start_search: user defined interpolation not "
                      "yet implemented!", __FILE__, __LINE__ );
        // interp_method = new_interpolation_method_user(search, field,
        //                                               points_idx);
        break;
      }
      case (CHECK):
      {
        func_constructor constructor_callback = NULL;
        void * constructor_user_data = NULL;
        func_do_search do_search_callback = NULL;
        void * do_search_user_data = NULL;

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx,
                                                i, "constructor_key") != 0) {

          char const * constructor_key = NULL;
          constructor_key =
            yac_xml_get_interpolation_parameter_value_string(
              couple_idx, transient_idx, i, "constructor_key");
          interpolation_method_get_constructor_callback(constructor_key,
                                                        &constructor_callback,
                                                        &constructor_user_data);
          yac_xml_free_xml_string(constructor_key);
        }

        if (yac_xml_interpolation_has_parameter(couple_idx, transient_idx,
                                                i, "do_search_key") != 0) {

          char const * do_search_key = NULL;
          do_search_key =
            yac_xml_get_interpolation_parameter_value_string(
              couple_idx, transient_idx, i, "do_search_key");
          interpolation_method_get_do_search_callback(do_search_key,
                                                      &do_search_callback,
                                                      &do_search_user_data);
          yac_xml_free_xml_string(do_search_key);
        }



        interp_method =
          new_interpolation_method_check(constructor_callback,
                                         constructor_user_data,
                                         do_search_callback,
                                         do_search_user_data, search);

        break;
      }

      default:
        abort_message ( "ERROR: start_search: unknown interpolation!",
                        __FILE__, __LINE__ );
    };

    interpolation_method_stack[i] = interp_method;
  }

  return interpolation_method_stack;
}

void generate_transient(struct domain_pair_couple * domain_pair,
                        enum transient_type type, int couple_idx,
                        int transient_idx, unsigned num_fields,
                        struct coupling_field * coupling_fields[num_fields]) {

  struct transient * curr_transient = NULL;

  domain_pair->transients =
    realloc(domain_pair->transients,
            (domain_pair->num_transients + 1) *
            sizeof(*(domain_pair->transients)));
  curr_transient = domain_pair->transients +
                   domain_pair->num_transients;
  domain_pair->num_transients++;

  const char * transient_name =
    yac_xml_get_transient_standard_name_by_transient_id(
      yac_xml_get_transient_couple_transient_id(couple_idx, transient_idx));

  curr_transient->field = NULL;

  for (int i = 0; i < num_fields; ++i) {

    if (strcmp(transient_name,
               get_coupling_field_name(coupling_fields[i])) == 0) {
      curr_transient->field = coupling_fields[i];
      break;
    }
  }

  if (curr_transient->field == NULL) {
    printf ("no corresponding field for %s \n", transient_name );
    abort_message("ERROR: could not find field for current transient\n",
                  __FILE__, __LINE__);
  }
  int local_comp_id;
  int transient_grid_ref_id;

  if ( type == SRC ) {
     local_comp_id = yac_xml_get_source_component_id(couple_idx, transient_idx);
     transient_grid_ref_id = yac_xml_get_source_transient_grid_ref_id(couple_idx, transient_idx);
  }
  else if ( type == TGT ) {
     local_comp_id = yac_xml_get_target_component_id(couple_idx, transient_idx);
     transient_grid_ref_id = yac_xml_get_target_transient_grid_ref_id(couple_idx, transient_idx);
  }
  else
     abort_message ( "ERROR in xml configuration file: unsupported transient unit", __FILE__, __LINE__ );

  unsigned collection_size = yac_xml_get_transient_collection_size ( local_comp_id, transient_grid_ref_id );

  set_coupling_field_collection_size ( curr_transient->field , collection_size );

  curr_transient->couple_idx = couple_idx;
  curr_transient->transient_idx = transient_idx;
  curr_transient->type = type;
  curr_transient->points_idx = 0; //!< \todo get points_idx from somewhere (XML?)
  curr_transient->interpolation_method_stack = NULL;
  curr_transient->interpolation_gen = NULL;

  enum reduction_type reduction_operation;

  switch (yac_xml_get_coupling_period_operation(couple_idx, transient_idx)) {
    case (T_AVERAGE):
      reduction_operation = TIME_AVERAGE;
      break;
    case (T_ACCUMULATE):
      reduction_operation = ACCUMULATE;
      break;
    default:
      reduction_operation = INSTANT;
      break;
  };

  enum time_unit_type time_unit;

  switch ( yac_xml_get_timestep_unit() ) {
    case (T_MILLISECOND):
      time_unit = C_MILLISECOND;
      break;
    case (T_SECOND):
      time_unit = C_SECOND;
      break;
    case (T_MINUTE):
      time_unit = C_MINUTE;
      break;
    case (T_HOUR):
      time_unit = C_HOUR;
      break;
    default:
      time_unit = 0;
      abort_message ( "ERROR in xml configuration file: unsupported time unit", __FILE__, __LINE__ );
  };

  // make sure that the calendar is defined and consistent

  calendarType set_calendar = getCalendarType ();
  calendarType my_calendar  = PROLEPTIC_GREGORIAN; //< \todo get calendar type from XML.

  if ( set_calendar == CALENDAR_NOT_SET )
     initCalendar(my_calendar);
  else if ( set_calendar != my_calendar )
     abort_message("ERROR: different calendars in use! Reconfigure model setup.\n",  __FILE__, __LINE__);

  // generate an event

  int period = yac_xml_get_coupling_period(couple_idx, transient_idx);
  int timestep;

  if ( curr_transient->type == SRC )
      timestep = yac_xml_get_source_timestep(couple_idx, transient_idx);
  else
      timestep = yac_xml_get_target_timestep(couple_idx, transient_idx);

  event_init(&(curr_transient->event_id));

  event_add(curr_transient->event_id, timestep, period, time_unit,
            yac_xml_get_coupling_lag(couple_idx, transient_idx),
            reduction_operation,
            yac_xml_get_start_date(), yac_xml_get_end_date(), NULL );

  yac_xml_free_xml_string(transient_name);
}

static struct domain *
get_local_domain_(const char * domain_name, unsigned num_fields,
                 struct coupling_field * coupling_fields[num_fields]) {

  for (unsigned i = 0; i < num_fields; ++i) {

    struct domain * domain = get_coupling_field_domain(coupling_fields[i]);

    if (strcmp(domain_name, get_domain_name(domain)) == 0)
      return domain;
  }

  return NULL;
}

void generate_domain_pairs(struct component_pair_couple * comp_pair,
                           int couple_idx, unsigned num_components,
                           struct component * components[num_components],
                           int local_global_component_id,
                           unsigned num_fields,
                           struct coupling_field * coupling_fields[num_fields]) {

  int num_transients = yac_xml_get_number_of_transient_couples(couple_idx);

  const char * local_component_name =
    component_get_name(comp_pair->local_component);
  const char * remote_component_name =
    comp_pair->remote_component_name;

  size_t max_comp_name_length;

  if (strlen(local_component_name) > strlen(remote_component_name))
    max_comp_name_length = strlen(local_component_name);
  else
    max_comp_name_length = strlen(remote_component_name);

  if (max_comp_name_length > 1023)
    abort_message("ERROR: component name is too long\n",
                  __FILE__, __LINE__);

  char local_domain_name[1024];
  char remote_domain_name[1024];

  for (int transient_idx = 0; transient_idx < num_transients;
       ++transient_idx) {

    int source_comp_id = yac_xml_get_source_component_id(couple_idx, transient_idx);
    int target_comp_id = yac_xml_get_target_component_id(couple_idx, transient_idx);

    if (source_comp_id == target_comp_id)
      abort_message("ERROR: source and target component are the same for a "
                    "transient\n", __FILE__, __LINE__);

    enum transient_type transient_type;

    if (source_comp_id == local_global_component_id)
      transient_type = SRC;
    else if (target_comp_id == local_global_component_id)
      transient_type = TGT;
    else {
      abort_message("ERROR: local component is neither source nor target\n",
                    __FILE__, __LINE__);
      exit(EXIT_FAILURE);
    }

    int source_transient_grid_ref_id = 
      yac_xml_get_source_transient_grid_ref_id(couple_idx, transient_idx);
    int source_grid_id = 
      yac_xml_get_grid_id_by_transient_grid_ref_id_by_component_id(source_comp_id, 
      source_transient_grid_ref_id);
    const char * source_grid_name =
      yac_xml_get_grid_alias_name_by_grid_id(source_grid_id);
    int target_transient_grid_ref_id = 
      yac_xml_get_target_transient_grid_ref_id(couple_idx, transient_idx);
    int target_grid_id = 
      yac_xml_get_grid_id_by_transient_grid_ref_id_by_component_id(target_comp_id, 
      target_transient_grid_ref_id);
    const char * target_grid_name =
      yac_xml_get_grid_alias_name_by_grid_id(target_grid_id);

    if ((max_comp_name_length + strlen(source_grid_name) > 1023) ||
        (max_comp_name_length + strlen(target_grid_name) > 1023))
      abort_message("ERROR: grid name is too long\n", __FILE__, __LINE__);

    strcpy(local_domain_name, local_component_name);
    strcpy(remote_domain_name, remote_component_name);

    if (transient_type == SRC) {

      strcat(local_domain_name, source_grid_name);
      strcat(remote_domain_name, target_grid_name);
    } else {
      strcat(local_domain_name, target_grid_name);
      strcat(remote_domain_name, source_grid_name);
    }

    int found = 0;

    for (int i = 0; i < comp_pair->num_domain_pairs; ++i) {

      char const * curr_local_domain_name =
        get_domain_name(comp_pair->domain_pairs[i].local_domain);
      char const * curr_remote_domain_name =
        comp_pair->domain_pairs[i].remote_domain_name;

      if (strcmp(local_domain_name, curr_local_domain_name) == 0 &&
          strcmp(remote_domain_name, curr_remote_domain_name) == 0) {

        generate_transient(comp_pair->domain_pairs + i, transient_type, couple_idx,
                           transient_idx, num_fields, coupling_fields);
        found = 1;
      }
    }

    if (found) {

      yac_xml_free_xml_string(target_grid_name);
      yac_xml_free_xml_string(source_grid_name);
      continue;
    }

    struct domain * local_domains[2] = {
      get_local_domain_(local_domain_name, num_fields, coupling_fields),
      get_local_domain_(remote_domain_name, num_fields, coupling_fields)};

    if (local_domains[0] == NULL && local_domains[1] == NULL) {
      fprintf ( stderr, "Search for domain name %s or %s in the following list failed.\n",
                local_domain_name, remote_domain_name );
      for (unsigned i = 0; i < num_fields; ++i) {
        struct domain * domain = get_coupling_field_domain(coupling_fields[i]);
        fprintf ( stderr, "- Field %d domain name: %s\n", i, get_domain_name(domain) );
      }
      fprintf ( stderr, "The domain name was generated from component and grid name.\n");
      fprintf ( stderr, "Thus, either your domain name or grid name is inconsistent.\n");

      abort_message("ERROR: could not find matching local domain\n",
                    __FILE__, __LINE__);
    }

    for (int i = 0; i < 2; ++i) {

      if (local_domains[i] == NULL) continue;

      comp_pair->domain_pairs =
        realloc(comp_pair->domain_pairs,
                (comp_pair->num_domain_pairs + 1) *
                sizeof(*(comp_pair->domain_pairs)));

      struct domain_pair_couple * curr_domain_pair = 
        comp_pair->domain_pairs + comp_pair->num_domain_pairs;

      comp_pair->num_domain_pairs++;

      curr_domain_pair->local_domain = local_domains[i];
      curr_domain_pair->remote_domain_name = malloc((strlen(remote_domain_name) + 1));
      strcpy(curr_domain_pair->remote_domain_name, remote_domain_name);
      curr_domain_pair->search = NULL;

      curr_domain_pair->transients = NULL;
      curr_domain_pair->num_transients = 0;

      generate_transient(curr_domain_pair, transient_type, couple_idx,
                         transient_idx, num_fields, coupling_fields);

      if (transient_type == SRC)
        transient_type = TGT;
      else
        transient_type = SRC;
    }

    yac_xml_free_xml_string(target_grid_name);
    yac_xml_free_xml_string(source_grid_name);
  }
}

static struct component *
get_local_component(int global_comp_id, unsigned num_components,
                    struct component * components[num_components]) {

  for (unsigned i = 0; i < num_components; ++i)
    if (component_get_global_id(components[i]) == global_comp_id)
      return components[i];

  return NULL;
}

void generate_component_pairs(unsigned num_components,
                              struct component * components[num_components],
                              unsigned num_fields,
                              struct coupling_field * coupling_fields[num_fields]) {

  int num_couples = yac_xml_get_number_of_couples();

  couple_config.component_pairs =
    malloc(2 * num_couples * sizeof(*(couple_config.component_pairs)));
  couple_config.num_component_pairs = 0;

  struct {
    int local, remote;
  } * global_component_ids = malloc(2 * num_couples * sizeof(*global_component_ids));

  for (int couple_idx = 0; couple_idx < num_couples; ++couple_idx) {

    int global_comp_ids[2] = {yac_xml_get_first_component_id(couple_idx),
                              yac_xml_get_second_component_id(couple_idx)};

    if (global_comp_ids[0] == global_comp_ids[1])
      abort_message("ERROR: both global component ids are identical\n",
                    __FILE__, __LINE__);

    int found = 0;

    for (int i = 0; i < couple_config.num_component_pairs; ++i) {
      if (global_component_ids[i].local  == global_comp_ids[0] &&
          global_component_ids[i].remote == global_comp_ids[1]) {

        generate_domain_pairs(couple_config.component_pairs + i, couple_idx,
                              num_components, components,
                              global_component_ids[i].local,
                              num_fields, coupling_fields);
        found = 1;
      } else if (global_component_ids[i].remote == global_comp_ids[0] &&
                 global_component_ids[i].local  == global_comp_ids[1]) {

        generate_domain_pairs(couple_config.component_pairs + i, couple_idx,
                              num_components, components,
                              global_component_ids[i].local,
                              num_fields, coupling_fields);
        found = 1;
      }
    }

    if (found) continue;

    // check if the components are available locally

    struct component * local_component[2] =
      {get_local_component(global_comp_ids[0], num_components, components),
       get_local_component(global_comp_ids[1], num_components, components)};

    struct communicator * comm;

    comm = comm_split(yac_world_comm, (local_component[0] != NULL ||
                      local_component[1] != NULL)?1:-1, 0);

    if (local_component[0] == NULL && local_component[1] == NULL) {

      // none of the components is available locally
      // -> we do not need a component pair for this
      free_communicator(comm);
      continue;
    }

    for (int i = 0; i < 2; ++i) {

      if (local_component[i] == NULL) continue;

      struct component_pair_couple * curr_comp_pair =
        couple_config.component_pairs + couple_config.num_component_pairs;
      global_component_ids[couple_config.num_component_pairs].local =
        global_comp_ids[i];
      global_component_ids[couple_config.num_component_pairs].remote =
        global_comp_ids[i^1];

      couple_config.num_component_pairs++;

      curr_comp_pair->local_component = local_component[i];
      curr_comp_pair->remote_component_name =
        yac_xml_get_component_name_by_component_id(global_comp_ids[i^1]);
      curr_comp_pair->comm = comm;
      curr_comp_pair->domain_pairs = NULL;
      curr_comp_pair->num_domain_pairs = 0;

      generate_domain_pairs(curr_comp_pair, couple_idx, num_components,
                            components, global_comp_ids[i], num_fields,
                            coupling_fields);
    }
  }

  free(global_component_ids);

  couple_config.component_pairs =
    realloc(couple_config.component_pairs,
            couple_config.num_component_pairs *
            sizeof(*(couple_config.component_pairs)));
}

void generate_global_search_information() {

  for (int component_pair_idx = 0;
       component_pair_idx < couple_config.num_component_pairs;
       ++component_pair_idx) {

    struct component_pair_couple * curr_comp_pair =
      couple_config.component_pairs + component_pair_idx;

    for (int domain_pair_idx = 0;
         domain_pair_idx < curr_comp_pair->num_domain_pairs;
         ++domain_pair_idx) {

      struct domain_pair_couple * curr_domain_pair =
        curr_comp_pair->domain_pairs + domain_pair_idx;

      unsigned is_source = 0, is_target = 0;

      for (int i = 0; i < curr_domain_pair->num_transients; ++i) {

        switch (curr_domain_pair->transients[i].type) {
          case (SRC):
            is_source = 1;
            break;
          case (TGT):
            is_target = 1;
            break;
          default:
            abort_message("ERROR: invalid transient type (has to be SRC or "
                          "TGT)\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        };
      }

      curr_domain_pair->search =
        global_search_new(curr_domain_pair->local_domain,
                          curr_domain_pair->remote_domain_name,
                          curr_comp_pair->comm, is_source, is_target);
    }
  }

  for (int component_pair_idx = 0;
       component_pair_idx < couple_config.num_component_pairs;
       ++component_pair_idx) {

    struct component_pair_couple * curr_comp_pair =
      couple_config.component_pairs + component_pair_idx;

    for (int domain_pair_idx = 0;
         domain_pair_idx < curr_comp_pair->num_domain_pairs;
         ++domain_pair_idx) {

      struct domain_pair_couple * curr_domain_pair =
        curr_comp_pair->domain_pairs + domain_pair_idx;

      enddef_global_search(curr_domain_pair->search);
    }
  }
}

static void
generate_interpolations() {

  //MoHa: I belief it is better for the performance if the target fields are
  //      initialised first.
  //      This is because they to not produce much work, but have to answer the
  //      source fields.
  for (unsigned field_type = 0; field_type < 2; ++field_type) {

    enum transient_type curr_transient_type = (field_type)?SRC:TGT;
  
    // for all component pairs
    for (unsigned i = 0; i < couple_config.num_component_pairs; ++i) {

      struct component_pair_couple * curr_comp_pair =
        couple_config.component_pairs + i;

      // for all domain pairs
      for (unsigned j = 0; j < curr_comp_pair->num_domain_pairs; ++j) {

        struct domain_pair_couple * curr_domain_pair =
          curr_comp_pair->domain_pairs + j;

        // for all transients
        for (unsigned k = 0; k < curr_domain_pair->num_transients; ++k) {

          struct transient * curr_transient =
            curr_domain_pair->transients + k;

          if (curr_transient->type != curr_transient_type) continue;

          if (curr_transient->type == SRC) {

            // generate interpolation method stack
            curr_transient->interpolation_method_stack =
              generate_interpolation_method_stack(curr_transient->couple_idx,
                                                  curr_transient->transient_idx,
                                                  curr_domain_pair->search,
                                                  curr_transient->field,
                                                  curr_transient->points_idx);

            // generate field_interpolation_gen
            curr_transient->interpolation_gen =
              new_field_interpolation_gen_src(get_coupling_field_pointsets(
                                                curr_transient->field),
                                              get_coupling_field_num_pointsets(
                                                curr_transient->field),
                                              get_coupling_field_name(
                                                curr_transient->field),
                                              curr_domain_pair->search,
                                              get_coupling_field_name(
                                                curr_transient->field),
                                              curr_transient->interpolation_method_stack);
          } else {

            curr_transient->interpolation_method_stack = NULL;

            int use_target_mask = 0;

            // use_target_mask is currently required. If the xml validates
            // against the xsd this check is not required.
            if (yac_xml_use_target_mask_is_set(curr_transient->couple_idx,
                                               curr_transient->transient_idx))
              use_target_mask = yac_xml_get_use_target_mask(curr_transient->couple_idx,
                                                            curr_transient->transient_idx);

            enum field_interpolation_tgt_mask_handling mask_handling;

            if ( use_target_mask ) mask_handling = TGT_NO_INTERP;
            else mask_handling = TGT_IGNORE_MASK;

            curr_transient->interpolation_gen =
              new_field_interpolation_gen_tgt_mask(get_coupling_field_pointsets(
                                                     curr_transient->field),
                                                   get_coupling_field_masks(
                                                     curr_transient->field),
                                                   get_coupling_field_num_pointsets(
                                                     curr_transient->field),
                                                   get_coupling_field_name(
                                                     curr_transient->field),
                                                   curr_domain_pair->search,
                                                   get_coupling_field_name(
                                                     curr_transient->field),
                                                   curr_transient->points_idx,
                                                   mask_handling);
          }
        }
      }
    }
  }
}

static void
finalise_interpolations() {

  // for all component pairs
  for (unsigned i = 0; i < couple_config.num_component_pairs; ++i) {

    struct component_pair_couple * curr_comp_pair =
      couple_config.component_pairs + i;

    // for all domain pairs
    for (unsigned j = 0; j < curr_comp_pair->num_domain_pairs; ++j) {

      struct domain_pair_couple * curr_domain_pair =
        curr_comp_pair->domain_pairs + j;

      // for all transients
      for (unsigned k = 0; k < curr_domain_pair->num_transients; ++k) {

        struct transient * curr_transient =
          curr_domain_pair->transients + k;

        enddef_field_interpolation_gen(curr_transient->interpolation_gen);

        if (curr_transient->type == SRC) {

          set_coupling_field_put_op(curr_transient->field,
                                    curr_transient->event_id,
                                    get_field_interpolation(
                                      curr_transient->interpolation_gen,
                                      get_coupling_field_name(
                                        curr_transient->field),
                                      get_coupling_field_name(
                                        curr_transient->field)));

          for (int i = 0; curr_transient->interpolation_method_stack[i] != NULL; ++i)
            delete_interpolation_method(
              curr_transient->interpolation_method_stack[i]);

          free(curr_transient->interpolation_method_stack);
          curr_transient->interpolation_method_stack = NULL;

          delete_field_interpolation_gen(curr_transient->interpolation_gen);

        } else {
          set_coupling_field_get_op(curr_transient->field,
                                    curr_transient->event_id,
                                    get_field_interpolation(
                                      curr_transient->interpolation_gen,
                                      get_coupling_field_name(
                                        curr_transient->field),
                                      get_coupling_field_name(
                                        curr_transient->field)));
          delete_field_interpolation_gen(curr_transient->interpolation_gen);
        }
                                 
        curr_transient->event_id = -1;
        curr_transient->interpolation_gen = NULL;
      }
    }
  }
}

void setup_couple_config(unsigned num_components,
                         struct component * components[num_components],
                         unsigned num_fields,
                         struct coupling_field * coupling_fields[num_fields]) {

  check_status(FREED);

  generate_component_pairs(num_components, components, num_fields, coupling_fields);

  generate_global_search_information();

  generate_interpolations();

  couple_config.status = INITIALISED;
}

void enddef_couple_config() {

  check_status(INITIALISED);

  finalise_interpolations();

  couple_config.status = FINALIZED;
}

static void
free_transient(struct transient * transient) {

  // note: interpolation_method_stack has already been deleted by
  //       finalise_interpolations
  // note: event_id and interpolation are freed by the coupling field
  //       they were generated for

  return;
}

static void
free_domain_pair(struct domain_pair_couple * domain_pair) {

  for (unsigned i = 0; i < domain_pair->num_transients; ++i)
    free_transient(domain_pair->transients + i);

  free(domain_pair->remote_domain_name);
  global_search_delete(domain_pair->search);
  free(domain_pair->transients);
}

static void
free_component_pair(struct component_pair_couple * comp_pair) {

  for (unsigned i = 0; i < comp_pair->num_domain_pairs; ++i)
    free_domain_pair(comp_pair->domain_pairs + i);

  free_communicator(comp_pair->comm);
  free(comp_pair->domain_pairs);
}

void free_couple_config() {

  check_status_or(FINALIZED, FREED);

  for (unsigned i = 0; i < couple_config.num_component_pairs; ++i)
    free_component_pair(couple_config.component_pairs + i);

  freeCalendar();

  free(couple_config.component_pairs);

  couple_config.component_pairs = NULL;
  couple_config.num_component_pairs = 0;

  couple_config.status = FREED;
}

#else // USE_XML2

void setup_couple_config(unsigned num_components,
                         struct component * components[num_components],
                         unsigned num_fields,
                         struct coupling_field * coupling_fields[num_fields]) {
#ifdef VERBOSE
  fprintf (stderr, "WARNING: Compiled without xml support!\n");
#endif
}
void enddef_couple_config() {return;}
void free_couple_config() {return;}

#endif // USE_XML2
