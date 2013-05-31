/**
 * @file fields.c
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
#include "event.h"
#include "utils.h"
#include "component.h"
#include "fields.h"
#include "field_interpolation.h"

void init_coupling_field ( struct coupling_field * cpl_field, char * field_name,
                           const int local_comp_id,
                           struct domain * domain, struct points *** points,
                           struct mask *** masks, unsigned num_pointsets ) {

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

   cpl_field->exchange_type = NOTHING;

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

unsigned get_num_pointsets(struct coupling_field field) {

   return field.num_pointsets;
}

const char * get_coupling_field_name(struct coupling_field * field) {

  return field->name;
}

void set_coupling_field_put(struct coupling_field * field, int event_id,
                            struct field_interpolation * interpolation) {

   if (field->exchange_type == TARGET)
      abort_message("ERROR: a get operation has already been set\n",
                    __FILE__, __LINE__);

   if (field->exchange_type == NOTHING) {
      field->exchange_data.put.puts = NULL;
      field->exchange_data.put.num_puts = 0;
      field->exchange_type = SOURCE;
   }

   unsigned num_puts = field->exchange_data.put.num_puts;
   field->exchange_data.put.num_puts++;

   field->exchange_data.put.puts =
      realloc(field->exchange_data.put.puts, (num_puts + 1) *
              sizeof(*(field->exchange_data.put.puts)));

   field->exchange_data.put.puts[num_puts].event_id = event_id;
   field->exchange_data.put.puts[num_puts].interpolation = interpolation;
   field->exchange_data.put.puts[num_puts].time_accumulation_count = 0;
   field->exchange_data.put.puts[num_puts].send_field_acc = NULL;
}

void set_coupling_field_get(struct coupling_field * field, int event_id,
                            struct field_interpolation * interpolation) {

   if (field->exchange_type != NOTHING)
      abort_message("ERROR: a put or get operation has already been set\n",
                    __FILE__, __LINE__);
   field->exchange_type = TARGET;
   field->exchange_data.get.event_id = event_id;
   field->exchange_data.get.interpolation = interpolation;
}

void free_field(struct coupling_field * cpl_field) {

  cpl_field->global_field_id = -1;

  unsigned num_subdomains = get_num_subdomains(cpl_field->domain);
  unsigned num_pointsets = cpl_field->num_pointsets;

  if (cpl_field->exchange_type == SOURCE) {

    for (unsigned put_idx = 0; put_idx < cpl_field->exchange_data.put.num_puts;
         ++put_idx) {

      int event_id = cpl_field->exchange_data.put.puts[put_idx].event_id;
      struct field_interpolation * interpolation =
        cpl_field->exchange_data.put.puts[put_idx].interpolation;
      double ***send_field_acc =
        cpl_field->exchange_data.put.puts[put_idx].send_field_acc;

      if (send_field_acc != NULL) {
        for (unsigned i = 0; i < num_subdomains; ++i) {

          for (unsigned j = 0; j < num_pointsets; ++j)
            free(send_field_acc[i][j]);

          free(send_field_acc[i]);
        }
        free(send_field_acc);
      }

      event_free(event_id);
      delete_field_interpolation(interpolation);
    }

    free(cpl_field->exchange_data.put.puts);

  } else if (cpl_field->exchange_type == TARGET) {

    event_free(cpl_field->exchange_data.get.event_id);
    delete_field_interpolation(cpl_field->exchange_data.get.interpolation);
  }

  cpl_field->exchange_type = NOTHING;
}
