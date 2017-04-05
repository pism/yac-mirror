/**
 * @file field_interpolation_gen.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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

#include "field_interpolation_gen.h"
#include "field_interpolation_gen_src.h"
#include "field_interpolation_gen_src_tgt.h"
#include "field_interpolation_gen_tgt.h"
#include "interpolation_method.h"
#include "interpolation_plan.h"
#include "utils.h"
#include "global_search.h"

/**
 * initialisation routines for target and source processes
 */
struct field_interpolation_gen *
yac_new_field_interpolation_gen_mask(struct points *** points,
                                     struct mask *** masks,
                                     unsigned num_pointsets,
                                     char const * field_config_name,
                                     struct global_search * search,
                                     const char * other_field_config_name,
                                     unsigned is_source, unsigned is_target,
                                     struct interpolation_method ** methods,
                                     unsigned points_idx,
                                     enum yac_field_interpolation_tgt_mask_handling
                                     mask_handling,
                                     char const * weight_file_name,
                                     unsigned io_proc_step) {


   if (is_source && is_target)
      return yac_new_field_interpolation_gen_src_tgt_mask(
        points, masks, num_pointsets, field_config_name, search,
        other_field_config_name, methods, points_idx, mask_handling,
        weight_file_name, io_proc_step);
   else if (is_source)
      return yac_new_field_interpolation_gen_src(
        points, num_pointsets, field_config_name, search,
        other_field_config_name, methods,
        weight_file_name, io_proc_step);
   else if (is_target)
      return yac_new_field_interpolation_gen_tgt_mask(
        points, masks, num_pointsets, field_config_name, search,
        other_field_config_name, points_idx, mask_handling);
   else
      return NULL;
}

/**
 * initialisation routines for target and source processes
 */
struct field_interpolation_gen *
yac_new_field_interpolation_gen(struct points *** points,
                                unsigned num_pointsets,
                                char const * field_config_name,
                                struct global_search * search,
                                const char * other_field_config_name,
                                unsigned is_source, unsigned is_target,
                                struct interpolation_method ** methods,
                                unsigned points_idx,
                                char const * weight_file_name,
                                unsigned io_proc_step) {


   if (is_source && is_target)
      return yac_new_field_interpolation_gen_src_tgt(points, num_pointsets,
                                                     field_config_name, search,
                                                     other_field_config_name,
                                                     methods, points_idx,
                                                     weight_file_name,
                                                     io_proc_step);
   else if (is_source)
      return yac_new_field_interpolation_gen_src(points, num_pointsets,
                                                 field_config_name, search,
                                                 other_field_config_name, methods,
                                                 weight_file_name, io_proc_step);
   else if (is_target)
      return yac_new_field_interpolation_gen_tgt(points, num_pointsets,
                                                 field_config_name, search,
                                                 other_field_config_name,
                                                 points_idx);
   else
      return NULL;
}

/**
 * enddef routine for source an target processes
 */
void yac_enddef_field_interpolation_gen
  (struct field_interpolation_gen * interpolation_gen) {

   interpolation_gen->vtable->enddef(interpolation_gen);
}

struct field_interpolation *
yac_get_field_interpolation(struct field_interpolation_gen * interpolation_gen,
                            char const * local_field_name,
                            char const * remote_field_name) {

  return
    interpolation_gen->vtable->get_field_interpolation(interpolation_gen,
                                                       local_field_name,
                                                       remote_field_name);
}

void yac_field_interpolation_gen_add_weight_file_name(
  field_interpolation_gen interpolation_gen, char const * weight_file_name) {

  interpolation_gen->vtable->add_weight_file_name(interpolation_gen,
                                                  weight_file_name);
}

void yac_delete_field_interpolation_gen
  (struct field_interpolation_gen * interpolation_gen) {

   interpolation_gen->vtable->delete(interpolation_gen);
}

void yac_put_field(struct field_interpolation * interpolation, double **** data, int collection_size) {

   interpolation->vtable->put(interpolation, data, collection_size);
}

void yac_get_field(struct field_interpolation * interpolation, double *** data, int collection_size) {

   interpolation->vtable->get(interpolation, data, collection_size);
}

void yac_delete_field_interpolation(struct field_interpolation * interpolation) {

   interpolation->vtable->delete(interpolation);
}
