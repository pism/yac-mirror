/**
 * @file couple_config.c
 *
 * @copyright Copyright  (C)  2021 Moritz Hanke <hanke@dkrz.de>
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
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "couple_config.h"
#include "yac_interface.h"

void yac_couple_config_delete(struct yac_couple_config * couple_config) {

  couple_config->vtable->delete(couple_config);
}

size_t yac_couple_config_get_num_couples(
  struct yac_couple_config * couple_config) {

  return couple_config->vtable->get_num_couples(couple_config);
}

size_t yac_couple_config_get_num_couple_transients(
  struct yac_couple_config * couple_config, size_t couple_idx) {

  return 
    couple_config->vtable->get_num_couple_transients(couple_config, couple_idx);
}

void yac_couple_config_get_couple_component_ids(
  struct yac_couple_config * couple_config, size_t couple_idx,
  int couple_component_ids[2]) {

  couple_config->vtable->get_couple_component_ids(
    couple_config, couple_idx, couple_component_ids);
}


int yac_couple_config_component_name_is_valid(
  struct yac_couple_config * couple_config, char const * component_name) {

  if (strlen(component_name) > YAC_MAX_CHARLEN)
    yac_internal_abort_message(
      "ERROR(yac_couple_config_component_name_is_valid): "
      "component name is too long (maximum is YAC_MAX_CHARLEN)",
      __FILE__, __LINE__);
  return
    couple_config->vtable->component_name_is_valid(
      couple_config, component_name);
}

size_t yac_couple_config_get_num_components(
  struct yac_couple_config * couple_config) {

  return couple_config->vtable->get_num_components(couple_config);
}

int yac_couple_config_get_component_id(
  struct yac_couple_config * couple_config, size_t component_index) {

  if (component_index >= yac_couple_config_get_num_components(couple_config))
    yac_internal_abort_message(
      "ERROR(yac_couple_config_get_component_id): invalid component index",
      __FILE__, __LINE__);

  return
    couple_config->vtable->get_component_id(couple_config, component_index);
}

char const * yac_couple_config_get_component_name(
  struct yac_couple_config * couple_config, size_t component_index) {

  if (component_index >= yac_couple_config_get_num_components(couple_config))
    yac_internal_abort_message(
      "ERROR(yac_couple_config_get_component_name): invalid component index",
      __FILE__, __LINE__);

  return
    couple_config->vtable->get_component_name(couple_config, component_index);
}

char const * yac_couple_config_get_component_name_by_id(
  struct yac_couple_config * couple_config, int component_id) {

  return
    couple_config->vtable->get_component_name_by_id(
      couple_config, component_id);
}

int yac_couple_config_get_component_id_by_name(
  struct yac_couple_config * couple_config, char const * component_name) {

  if (!yac_couple_config_component_name_is_valid(couple_config, component_name))
    yac_internal_abort_message(
      "ERROR(yac_couple_config_get_component_id_by_name): "
      "invalid component name", __FILE__, __LINE__);

  return
    couple_config->vtable->get_component_id_by_name(
      couple_config, component_name);
}

struct yac_interp_stack_config yac_couple_config_get_interp_stack(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  return
    couple_config->vtable->get_interp_stack(
      couple_config, couple_idx, transient_idx);
}

void yac_couple_config_get_transient_grid_names(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx,
  char const ** src_grid_name, char const ** tgt_grid_name) {

  couple_config->vtable->get_transient_grid_names(
    couple_config, couple_idx, transient_idx, src_grid_name, tgt_grid_name);
}


size_t yac_couple_config_get_transient_collection_size(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  return
    couple_config->vtable->get_transient_collection_size(
      couple_config, couple_idx, transient_idx);
}

void yac_couple_config_get_transient_component_ids(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx,
  int * src_component_id, int * tgt_component_id) {

  couple_config->vtable->get_transient_component_ids(
    couple_config, couple_idx, transient_idx,
    src_component_id, tgt_component_id);
}

char const * yac_couple_config_get_transient_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  return
    couple_config->vtable->get_transient_name(
      couple_config, couple_idx, transient_idx);
}

int yac_couple_config_mapping_on_source(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  return
    couple_config->vtable->mapping_on_source(
      couple_config, couple_idx, transient_idx);
}

enum yac_time_unit_type yac_couple_config_get_timestep_unit(
  struct yac_couple_config * couple_config) {

  return couple_config->vtable->get_timestep_unit(couple_config);
}

char const * yac_couple_config_get_coupling_period(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  return
    couple_config->vtable->get_coupling_period(
      couple_config, couple_idx, transient_idx);
}

void yac_couple_config_get_source_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag) {

  couple_config->vtable->get_source_timestep(
    couple_config, couple_idx, transient_idx, timestep, lag);
}

void yac_couple_config_get_target_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag) {

  couple_config->vtable->get_target_timestep(
    couple_config, couple_idx, transient_idx, timestep, lag);
}

enum yac_reduction_type yac_couple_config_get_coupling_period_operation(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  return
    couple_config->vtable->get_coupling_period_operation(
      couple_config, couple_idx, transient_idx);
}

void yac_couple_config_set_datetime(
  struct yac_couple_config * couple_config,
  char const * start, char const * end) {

  couple_config->vtable->set_datetime(couple_config, start, end);
}

char const * yac_couple_config_get_start_datetime(
  struct yac_couple_config * couple_config) {

  return couple_config->vtable->get_start_datetime(couple_config);
}

char const * yac_couple_config_get_end_datetime(
  struct yac_couple_config * couple_config) {

  return couple_config->vtable->get_end_datetime(couple_config);
}

int yac_couple_config_get_grid_id_by_name(
  struct yac_couple_config * couple_config, char const * grid_name) {

  return couple_config->vtable->get_grid_id_by_name(couple_config, grid_name);
}

int yac_couple_config_enforce_write_weight_file(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  return
    couple_config->vtable->enforce_write_weight_file(
      couple_config, couple_idx, transient_idx);
}

char const * yac_couple_config_get_weight_file_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx) {

  return
    couple_config->vtable->get_weight_file_name(
      couple_config, couple_idx, transient_idx);
}

int yac_couple_config_redirect_stdout(
  struct yac_couple_config * couple_config) {

  return couple_config->vtable->redirect_stdout(couple_config);
}

int yac_couple_config_contains_grid_name(
  struct yac_couple_config * couple_config, char const * grid_name) {

  return couple_config->vtable->contains_grid_name(couple_config, grid_name);
}

int yac_couple_config_get_transient_id_by_transient_name(
  struct yac_couple_config * couple_config, char const * transient_name) {

  return
    couple_config->vtable->get_transient_id_by_transient_name(
      couple_config, transient_name);
}

int yac_couple_config_transient_config_is_valid(
  struct yac_couple_config * couple_config,
  int component_id, int grid_id, int transient_id) {

  return
    couple_config->vtable->transient_config_is_valid(
      couple_config, component_id, grid_id, transient_id);
}

calendarType yac_couple_config_get_calendar(
  struct yac_couple_config * couple_config) {

  return couple_config->vtable->get_calendar(couple_config);
}
