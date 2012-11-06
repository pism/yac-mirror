#include <stdlib.h>
#include "event.h"
#include "utils.h"
#include "component.h"
#include "fields.h"

void init_coupling_field ( struct coupling_field * cpl_field, char * field_name,
                           const int local_comp_id,
                           struct domain * domain, struct points *** points,
                           struct mask *** masks, unsigned num_pointsets ) {
   int i;

   struct component * component;
   component = unique_id_to_pointer(local_comp_id);

   if ( component != NULL ) 
   cpl_field->global_comp_id  = component->global_comp_id;
   else cpl_field->global_comp_id = -1;

   cpl_field->name            = field_name;
   cpl_field->local_comp_id   = local_comp_id;
   cpl_field->domain          = domain;
   cpl_field->points          = points;
   cpl_field->masks           = masks;
   cpl_field->num_pointsets   = num_pointsets;
   cpl_field->global_field_id = (int) hash(cpl_field->name);

   cpl_field->send_field_acc  = NULL;
   cpl_field->source_locs     = NULL;
   cpl_field->target_locs     = NULL;

   cpl_field->target_loc_size = 0;
   cpl_field->source_loc_size = 0;

   cpl_field->time_accumulation_count = 0;

   cpl_field->interpolation_id = malloc ( num_pointsets * sizeof(cpl_field->interpolation_id) );
   for ( i = 0; i < num_pointsets; ++i ) cpl_field->interpolation_id[i] = -1; 

   /* -------------- Basic settings ----------------

         Get these values from an input file

      ----------------------------------------------

   */

   struct timeFormat current;
   struct timeFormat final;

   int delta_time;
   int time_step;
   int lag;

   enum reduction_type time_operation;

   current.day    = 0;
   current.second = 0;

   final.day      = 30;
   final.second   = 0;

   delta_time = 100;
   time_step  = 10;
   lag        = 0;
   time_operation = AVERAGE;

   event_init ( &(cpl_field->event_id) );
   event_add ( cpl_field->event_id, delta_time, time_step, lag, time_operation, current,
               final );

   //-------------------------------
   // test consistency of input data
   //-------------------------------

   if (points != NULL) {

      unsigned num_subdomains, i, j;

      num_subdomains = get_num_subdomains(domain);

      for (i = 1; i < num_subdomains; ++i)
         for (j = 0; j < num_pointsets; ++j)
            if (points[0][j]->location != points[i][j]->location)
               abort_message ( "ERROR: inconsistent points location in init_coupling_field",
                               __FILE__, __LINE__ );
   }
}

unsigned get_num_points_per_subdomain(struct coupling_field field) {

   return field.num_pointsets;
}

void free_field(struct coupling_field * cpl_field) {

  event_free ( cpl_field->event_id );

  cpl_field->global_field_id = -1;

  cpl_field->target_loc_size = 0;
  cpl_field->source_loc_size = 0;

  cpl_field->time_accumulation_count = 0;

  if (cpl_field->send_field_acc   != NULL) free(cpl_field->send_field_acc);
  if (cpl_field->source_locs      != NULL) free(cpl_field->source_locs);
  if (cpl_field->target_locs      != NULL) free(cpl_field->target_locs);
  if (cpl_field->interpolation_id != NULL) free(cpl_field->interpolation_id);

}
