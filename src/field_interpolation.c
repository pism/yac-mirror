/**
 * @file field_interpolation.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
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
#include <string.h>

#include "field_interpolation.h"
#include "field_interpolation_src.h"
#include "field_interpolation_src_tgt.h"
#include "field_interpolation_tgt.h"
#include "interpolation_method.h"
#include "interpolation_plan.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "global_search.h"

/**
 * initialisation routines for target and source processes
 */
struct field_interpolation *
new_field_interpolation_mask(struct coupling_field * field,
                             struct global_search * search,
                             const char * other_field_name,
                             unsigned is_source, unsigned is_target,
                             struct interpolation_method ** methods,
                             unsigned points_idx,
                             enum field_interpolation_tgt_mask_handling mask_handling) {


   if (is_source && is_target)
      return new_field_interpolation_src_tgt_mask(
        get_coupling_field_pointsets(field), get_coupling_field_masks(field),
        get_coupling_field_num_pointsets(field), get_coupling_field_name(field),
        search, other_field_name, methods, points_idx, mask_handling);
   else if (is_source)
      return new_field_interpolation_src(get_coupling_field_pointsets(field),
                                         get_coupling_field_num_pointsets(field),
                                         get_coupling_field_name(field), search,
                                         other_field_name, methods);
   else if (is_target)
      return new_field_interpolation_tgt_mask(get_coupling_field_pointsets(field),
                                              get_coupling_field_masks(field),
                                              get_coupling_field_num_pointsets(field),
                                              get_coupling_field_name(field),
                                              search, other_field_name,
                                              points_idx, mask_handling);
   else
      return NULL;
}

/**
 * initialisation routines for target and source processes
 */
struct field_interpolation *
new_field_interpolation(struct coupling_field * field,
                        struct global_search * search,
                        const char * other_field_name,
                        unsigned is_source, unsigned is_target,
                        struct interpolation_method ** methods,
                        unsigned points_idx) {


   if (is_source && is_target)
      return new_field_interpolation_src_tgt(
        get_coupling_field_pointsets(field),
        get_coupling_field_num_pointsets(field),
        get_coupling_field_name(field), search, other_field_name, methods,
        points_idx);
   else if (is_source)
      return new_field_interpolation_src(get_coupling_field_pointsets(field),
                                         get_coupling_field_num_pointsets(field),
                                         get_coupling_field_name(field), search,
                                         other_field_name, methods);
   else if (is_target)
      return new_field_interpolation_tgt(get_coupling_field_pointsets(field),
                                         get_coupling_field_num_pointsets(field),
                                         get_coupling_field_name(field),
                                         search, other_field_name, points_idx);
   else
      return NULL;
}

/**
 * enddef routine for source an target processes
 */
void enddef_field_interpolation(struct field_interpolation * interpolation) {

   interpolation->vtable->enddef(interpolation);
}

void put_field(struct field_interpolation * interpolation, double *** data) {

   interpolation->vtable->put(interpolation, data);
}

void get_field(struct field_interpolation * interpolation, double ** data) {

   interpolation->vtable->get(interpolation, data);
}

void delete_field_interpolation(struct field_interpolation * interpolation) {

   interpolation->vtable->delete(interpolation);
}
