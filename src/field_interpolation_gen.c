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
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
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

static void generate_tag_string(char * buf, char const * tag_base_str,
                                char const * source_comp_name,
                                char const * target_comp_name,
                                char const * source_domain_name,
                                char const * target_domain_name,
                                char const * source_field_name,
                                char const * target_field_name,
                                char const * tag_str) {

   strcpy(buf, tag_base_str);
   strcat(buf, source_comp_name);
   strcat(buf, target_comp_name);
   strcat(buf, source_domain_name);
   strcat(buf, target_domain_name);
   strcat(buf, source_field_name);
   strcat(buf, target_field_name);
   strcat(buf, tag_str);
}

struct field_interpolation_tags
yac_field_interpolation_generate_tag(struct communicator * comm,
                                     char const * source_comp_name,
                                     char const * target_comp_name,
                                     char const * source_domain_name,
                                     char const * target_domain_name,
                                     char const * source_field_name,
                                     char const * target_field_name) {

   char const * str_base_str              = "field interpolation gen";
   char const * str_generator_string      = "generator string";
   char const * str_results               = "results";
   char const * str_point_data_header     = "point data header";
   char const * str_point_data            = "point data";
   char const * str_tgt_point_location    = "tgt point location";
   char const * str_interp_data_msg_count = "interp data msg count";
   char const * str_interp_data_header    = "interp data header";
   char const * str_interp_data           = "interp data";

   char const * str_point_put_get           = "point put get";

   unsigned max_tag_strlen = strlen(str_interp_data_msg_count);

   unsigned max_str_buf_size = max_tag_strlen;
   max_str_buf_size += strlen(str_base_str);
   max_str_buf_size += strlen(source_comp_name);
   max_str_buf_size += strlen(target_comp_name);
   max_str_buf_size += strlen(source_domain_name);
   max_str_buf_size += strlen(target_domain_name);
   max_str_buf_size += strlen(source_field_name);
   max_str_buf_size += strlen(target_field_name) + 1;

   char * unique_generator_string = xmalloc(max_str_buf_size);
   generate_tag_string(unique_generator_string, str_base_str, target_comp_name,
                       source_comp_name, target_domain_name, source_domain_name,
                       target_field_name, source_field_name,
                       str_generator_string);

   char * tag_strings[8];
   tag_strings[0] = xmalloc(max_str_buf_size);
   generate_tag_string(tag_strings[0], str_base_str, target_comp_name,
                       source_comp_name, target_domain_name, source_domain_name,
                       target_field_name, source_field_name, str_results);

   tag_strings[1] = xmalloc(max_str_buf_size);
   generate_tag_string(tag_strings[1], str_base_str, source_comp_name,
                       target_comp_name, source_domain_name, target_domain_name,
                       source_field_name, target_field_name, str_point_data);

   tag_strings[2] = xmalloc(max_str_buf_size);
   generate_tag_string(tag_strings[2], str_base_str, source_comp_name,
                       target_comp_name, source_domain_name, target_domain_name,
                       source_field_name, target_field_name,
                       str_point_data_header);

   tag_strings[3] = xmalloc(max_str_buf_size);
   generate_tag_string(tag_strings[3], str_base_str, target_comp_name,
                       source_comp_name, target_domain_name, source_domain_name,
                       target_field_name, source_field_name,
                       str_tgt_point_location);

   tag_strings[4] = xmalloc(max_str_buf_size);
   generate_tag_string(tag_strings[4], str_base_str, source_comp_name,
                       target_comp_name, source_domain_name, target_domain_name,
                       source_field_name, target_field_name,
                       str_interp_data_msg_count);

   tag_strings[5] = xmalloc(max_str_buf_size);
   generate_tag_string(tag_strings[5], str_base_str, source_comp_name,
                       target_comp_name, source_domain_name, target_domain_name,
                       source_field_name, target_field_name,
                       str_interp_data_header);

   tag_strings[6] = xmalloc(max_str_buf_size);
   generate_tag_string(tag_strings[6], str_base_str, source_comp_name,
                       target_comp_name, source_domain_name, target_domain_name,
                       source_field_name, target_field_name,
                       str_interp_data);

   tag_strings[7] = xmalloc(max_str_buf_size);
   generate_tag_string(tag_strings[7], str_base_str, target_comp_name,
                       source_comp_name, target_domain_name, source_domain_name,
                       target_field_name, source_field_name, str_point_put_get);

   unsigned search_tags[8];

   yac_get_unique_comm_tags(
      comm, unique_generator_string, (char const **)tag_strings, 8,
      search_tags);

   free(unique_generator_string);

   struct field_interpolation_tags tags;

   tags.results_exchange = search_tags[0];
   tags.point_data_exchange = search_tags[1];
   tags.point_data_header_exchange = search_tags[2];
   tags.tgt_point_location_exchange = search_tags[3];
   tags.interp_data_msg_count = search_tags[4];
   tags.interp_data_header = search_tags[5];
   tags.interp_data = search_tags[6];
   tags.exchange = search_tags[7];

   for (unsigned i = 0; i < 8; ++i) free(tag_strings[i]);

   return tags;
}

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
                                     unsigned io_proc_step,
                                     int mapping_on_source) {


   if (is_source && is_target)
      return yac_new_field_interpolation_gen_src_tgt_mask(
        points, masks, num_pointsets, field_config_name, search,
        other_field_config_name, methods, points_idx, mask_handling,
        weight_file_name, io_proc_step, mapping_on_source);
   else if (is_source)
      return yac_new_field_interpolation_gen_src(
        points, num_pointsets, field_config_name, search,
        other_field_config_name, methods,
        weight_file_name, io_proc_step, mapping_on_source);
   else if (is_target)
      return yac_new_field_interpolation_gen_tgt_mask(
        points, masks, num_pointsets, field_config_name, search,
        other_field_config_name, points_idx, mask_handling, mapping_on_source);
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
                                unsigned io_proc_step, int mapping_on_source) {


   if (is_source && is_target)
      return yac_new_field_interpolation_gen_src_tgt(points, num_pointsets,
                                                     field_config_name, search,
                                                     other_field_config_name,
                                                     methods, points_idx,
                                                     weight_file_name,
                                                     io_proc_step,
                                                     mapping_on_source);
   else if (is_source)
      return yac_new_field_interpolation_gen_src(points, num_pointsets,
                                                 field_config_name, search,
                                                 other_field_config_name, methods,
                                                 weight_file_name, io_proc_step,
                                                 mapping_on_source);
   else if (is_target)
      return yac_new_field_interpolation_gen_tgt(points, num_pointsets,
                                                 field_config_name, search,
                                                 other_field_config_name,
                                                 points_idx, mapping_on_source);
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

struct field_interpolation * yac_get_field_interpolation(
  struct field_interpolation_gen * interpolation_gen) {

  return
    interpolation_gen->vtable->get_field_interpolation(interpolation_gen);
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

void yac_exchange_field(
  struct field_interpolation * interpolation,
  double **** source_data, double *** target_data, int collection_size) {

  interpolation->vtable->exchange(
    interpolation, source_data, target_data, collection_size);
}

void yac_delete_field_interpolation(struct field_interpolation * interpolation) {

   interpolation->vtable->delete(interpolation);
}

