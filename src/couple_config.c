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
#include "interp_method_avg.h"
#include "interp_method_check.h"
#include "interp_method_conserv.h"
#include "interp_method_creep.h"
#include "interp_method_nnn.h"
#include "interp_method_fixed.h"
#include "interp_method_file.h"
#include "interp_method_hcsbb.h"
#include "interp_method_spmap.h"

struct yac_couple_config * yac_couple_config_new() {

  struct yac_couple_config * couple_config =
    xmalloc(1 * sizeof(*couple_config));

  couple_config->timestep_unit = C_SECOND;
  couple_config->start_datetime = NULL;
  couple_config->end_datetime = NULL;
  couple_config->calendar = CALENDAR_NOT_SET;

  couple_config->grids = NULL;
  couple_config->num_grids = 0;

  couple_config->components = NULL;
  couple_config->num_components = 0;

  couple_config->transients = NULL;
  couple_config->num_transients = 0;

  couple_config->couples = NULL;
  couple_config->num_couples = 0;

  couple_config->redirect_stdout = 0;

  return couple_config;
}

void yac_couple_config_delete(struct yac_couple_config * couple_config) {

  free((void*)couple_config->start_datetime);
  free((void*)couple_config->end_datetime);

  for (size_t grid_idx = 0; grid_idx < couple_config->num_grids; ++grid_idx)
    free((void*)couple_config->grids[grid_idx].name);
  free(couple_config->grids);

  for (size_t component_idx = 0;
       component_idx < couple_config->num_components; ++component_idx) {
    free(couple_config->components[component_idx].component_transients);
    free((void*)couple_config->components[component_idx].name);
  }
  free(couple_config->components);

  for (size_t transient_idx = 0;
       transient_idx < couple_config->num_transients; ++transient_idx)
    free((void*)couple_config->transients[transient_idx].name);
  free(couple_config->transients);

  for (size_t couple_idx = 0; couple_idx < couple_config->num_couples;
       ++couple_idx) {
    for (size_t transient_couple_idx = 0;
         transient_couple_idx <
           couple_config->couples[couple_idx].num_transient_couples;
         ++transient_couple_idx) {

      free(
        (void*)couple_config->
          couples[couple_idx].
            transient_couples[transient_couple_idx].
              source.timestep);
      free(
        (void*)couple_config->
          couples[couple_idx].
            transient_couples[transient_couple_idx].
              target.timestep);

      free(
        couple_config->
          couples[couple_idx].
            transient_couples[transient_couple_idx].
              interp_stack.config);

      free(
        (void*)couple_config->
          couples[couple_idx].
            transient_couples[transient_couple_idx].
              coupling_period);

      free(
        (void*)couple_config->
          couples[couple_idx].
            transient_couples[transient_couple_idx].
              weight_file_name);
    }
    free(
      (void*)couple_config->
        couples[couple_idx].
          transient_couples);
  }
  free(couple_config->couples);
  free(couple_config);
}

void yac_couple_config_set_timestep_unit(
  struct yac_couple_config * couple_config,
  enum yac_time_unit_type timestep_unit) {

  YAC_ASSERT(
    (timestep_unit == C_MILLISECOND) ||
    (timestep_unit == C_SECOND) ||
    (timestep_unit == C_MINUTE) ||
    (timestep_unit == C_HOUR) ||
    (timestep_unit == C_DAY) ||
    (timestep_unit == C_MONTH) ||
    (timestep_unit == C_YEAR) ||
    (timestep_unit == C_ISO_FORMAT),
    "ERROR(yac_couple_config_set_timestep_unit): invalid timestep_unit");

  couple_config->timestep_unit = timestep_unit;
}

static char const * string_dup(char const * string) {
  return (string != NULL)?strdup(string):NULL;
}

void yac_couple_config_set_calendar(
  struct yac_couple_config * couple_config, calendarType calendar) {

  YAC_ASSERT(
    (calendar == PROLEPTIC_GREGORIAN) ||
    (calendar == YEAR_OF_360_DAYS) ||
    (calendar == YEAR_OF_365_DAYS),
    "ERROR(yac_couple_config_set_calendar): invalid calendar")

  couple_config->calendar = calendar;
}

void yac_couple_config_add_grid(
  struct yac_couple_config * couple_config, char const * name, int id) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_add_grid): invalid name (NULL is not allowed)")

  for (size_t i = 0; i < couple_config->num_grids; ++i)
    YAC_ASSERT(
      (couple_config->grids[i].id != id) &&
      strcmp(couple_config->grids[i].name, name),
      "ERROR(yac_couple_config_add_grid): duplicated grid id or name")

  size_t grid_idx = couple_config->num_grids;
  couple_config->num_grids++;
  couple_config->grids =
    xrealloc(
      couple_config->grids,
      couple_config->num_grids * sizeof(*(couple_config->grids)));
  couple_config->grids[grid_idx].name = string_dup(name);
  couple_config->grids[grid_idx].id = id;
}

void yac_couple_config_add_component(
  struct yac_couple_config * couple_config, char const * name, int id) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_add_component): "
    "invalid name (NULL is not allowed)")

  for (size_t i = 0; i < couple_config->num_components; ++i)
    YAC_ASSERT(
      (couple_config->components[i].id != id) &&
      strcmp(couple_config->components[i].name, name),
      "ERROR(yac_couple_config_add_component): "
      "duplicated component id or name")

  size_t component_idx = couple_config->num_components;
  couple_config->num_components++;
  couple_config->components =
    xrealloc(
      couple_config->components,
      couple_config->num_components * sizeof(*(couple_config->components)));
  couple_config->components[component_idx].component_transients = NULL;
  couple_config->components[component_idx].num_component_transients = 0;
  couple_config->components[component_idx].name = strdup(name);
  couple_config->components[component_idx].id = id;
}

void yac_couple_config_add_transient(
  struct yac_couple_config * couple_config,
  char const * name, int id, size_t collection_size) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_add_transient): "
    "invalid name (NULL is not allowed)")

  for (size_t i = 0; i < couple_config->num_transients; ++i)
    YAC_ASSERT(
      (couple_config->transients[i].id != id) &&
      strcmp(couple_config->transients[i].name, name),
      "ERROR(yac_couple_config_add_transient): "
      "duplicated transient id or name")

  size_t transient_idx = couple_config->num_transients;
  couple_config->num_transients++;
  couple_config->transients =
    xrealloc(
      couple_config->transients,
      couple_config->num_transients * sizeof(*(couple_config->transients)));
  couple_config->transients[transient_idx].name = strdup(name);
  couple_config->transients[transient_idx].id = id;
  couple_config->transients[transient_idx].collection_size = collection_size;
}

void yac_couple_config_set_transient_collection_size(
  struct yac_couple_config * couple_config,
  char const * name, size_t collection_size) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_set_transient_collection_size): "
    "invalid name (NULL is not allowed)")

  size_t transient_idx;
  for (transient_idx = 0; transient_idx < couple_config->num_transients;
       ++transient_idx)
    if (!strcmp(couple_config->transients[transient_idx].name, name)) break;

  YAC_ASSERT(
    transient_idx != couple_config->num_transients,
    "ERROR(yac_couple_config_set_transient_collection_size): "
    "invalid transient name")

  couple_config->transients[transient_idx].collection_size = collection_size;
}

static size_t yac_couple_config_component_add_transient(
  struct yac_couple_config_component * component,
  size_t transient_idx, size_t grid_idx) {

  for (size_t i = 0; i < component->num_component_transients; i++)
    YAC_ASSERT(
      (component->component_transients[i].transient_idx != transient_idx) ||
      (component->component_transients[i].grid_idx != grid_idx),
      "ERROR(yac_couple_config_component_add_transient): "
      "duplicated component transient configuration")

  size_t component_transient_idx = component->num_component_transients;
  component->num_component_transients++;

  component->component_transients =
    xrealloc(
      component->component_transients,
      component->num_component_transients *
      sizeof(*(component->component_transients)));

  component->component_transients[component_transient_idx].transient_idx =
    transient_idx;
  component->component_transients[component_transient_idx].grid_idx = grid_idx;

  return component_transient_idx;
}

static struct yac_interp_stack_config copy_interp_stack(
  struct yac_interp_stack_config interp_stack) {

  struct yac_interp_stack_config interp_stack_copy;
  interp_stack_copy.size = interp_stack.size;
  interp_stack_copy.config =
    xmalloc(interp_stack_copy.size * sizeof(*(interp_stack_copy.config)));
  memcpy(
    interp_stack_copy.config, interp_stack.config,
    interp_stack_copy.size * sizeof(*(interp_stack_copy.config)));
  return interp_stack_copy;
}

static void yac_couple_config_transient_couple_init(
  struct yac_couple_config_transient_couple * transient_couple,
  struct yac_couple_config_component * components, size_t transient_idx,
  size_t src_component_idx, size_t src_grid_idx, char const * src_timestep, int src_lag,
  size_t tgt_component_idx, size_t tgt_grid_idx, char const * tgt_timestep, int tgt_lag,
  int mapping_on_source, struct yac_interp_stack_config interp_stack,
  enum yac_reduction_type coupling_period_operation,
  char const * coupling_period,
  int enforce_write_weight_file, char const * weight_file_name) {

  size_t src_component_transient_idx =
    yac_couple_config_component_add_transient(
      components + src_component_idx, transient_idx, src_grid_idx);
  size_t tgt_component_transient_idx =
    yac_couple_config_component_add_transient(
      components + tgt_component_idx, transient_idx, tgt_grid_idx);

  transient_couple->source.component_idx = src_component_idx;
  transient_couple->source.component_transient_idx =
    src_component_transient_idx;
  transient_couple->source.timestep = string_dup(src_timestep);
  transient_couple->source.lag = src_lag;

  transient_couple->target.component_idx = tgt_component_idx;
  transient_couple->target.component_transient_idx =
    tgt_component_transient_idx;
  transient_couple->target.timestep = string_dup(tgt_timestep);
  transient_couple->target.lag = tgt_lag;

  transient_couple->mapping_on_source = mapping_on_source;

  transient_couple->interp_stack = copy_interp_stack(interp_stack);

  transient_couple->coupling_period_operation = coupling_period_operation;
  transient_couple->coupling_period = string_dup(coupling_period);

  transient_couple->enforce_write_weight_file = enforce_write_weight_file;
  transient_couple->weight_file_name = string_dup(weight_file_name);
}

static size_t get_transient_idx(
  struct yac_couple_config_transient * transients, size_t num_transients,
  int transient_id) {

  size_t transient_idx = SIZE_MAX;
  for (size_t i = 0; (i < num_transients) && (transient_idx == SIZE_MAX); ++i)
    if (transients[i].id == transient_id) transient_idx = i;

  YAC_ASSERT(
    transient_idx != SIZE_MAX,
    "ERROR(get_transient_idx): transient id not in list of transients")

  return transient_idx;
}

static size_t get_component_idx(
  struct yac_couple_config_component * components, size_t num_components,
  int component_id) {

  size_t component_idx = SIZE_MAX;
  for (size_t i = 0; (i < num_components) && (component_idx == SIZE_MAX); ++i)
    if (components[i].id == component_id) component_idx = i;

  YAC_ASSERT(
    component_idx != SIZE_MAX,
    "ERROR(get_component_idx): component id not in list of components")

  return component_idx;
}

static size_t get_grid_idx(
  struct yac_couple_config_grid * grids, size_t num_grids,
  int grid_id) {

  size_t grid_idx = SIZE_MAX;
  for (size_t i = 0; (i < num_grids) && (grid_idx == SIZE_MAX); ++i)
    if (grids[i].id == grid_id) grid_idx = i;

  YAC_ASSERT(
    grid_idx != SIZE_MAX,
    "ERROR(get_grid_idx): grid id not in list of grids")

  return grid_idx;
}

void yac_couple_config_add_transient_couple(
  struct yac_couple_config * couple_config, int transient_id,
  int src_component_id, int src_grid_id, char const * src_timestep, int src_lag,
  int tgt_component_id, int tgt_grid_id, char const * tgt_timestep, int tgt_lag,
  int mapping_on_source, struct yac_interp_stack_config interp_stack,
  enum yac_reduction_type coupling_period_operation,
  char const * coupling_period,
  int enforce_write_weight_file, char const * weight_file_name) {

  size_t transient_idx =
    get_transient_idx(
      couple_config->transients, couple_config->num_transients, transient_id);

  size_t src_component_idx =
    get_component_idx(
      couple_config->components, couple_config->num_components,
      src_component_id);
  size_t tgt_component_idx =
    get_component_idx(
      couple_config->components, couple_config->num_components,
      tgt_component_id);
  size_t component_indices[2] = {src_component_idx, tgt_component_idx};
  if (src_component_idx > tgt_component_idx) {
    size_t temp_component_idx = component_indices[0];
    component_indices[0] = component_indices[1];
    component_indices[1] = temp_component_idx;
  }

  size_t src_grid_idx =
    get_grid_idx(couple_config->grids, couple_config->num_grids, src_grid_id);
  size_t tgt_grid_idx =
    get_grid_idx(couple_config->grids, couple_config->num_grids, tgt_grid_id);

  size_t couple_idx = 0;
  for (; couple_idx < couple_config->num_couples; ++couple_idx)
    if (!memcmp(
           couple_config->couples[couple_idx].component_indices,
           component_indices, sizeof(component_indices))) break;
  if (couple_idx == couple_config->num_couples) {
    couple_config->num_couples++;
    couple_config->couples =
      xrealloc(
        couple_config->couples,
        couple_config->num_couples * sizeof(*(couple_config->couples)));
    memcpy(couple_config->couples[couple_idx].component_indices,
           component_indices, sizeof(component_indices));
    couple_config->couples[couple_idx].transient_couples = NULL;
    couple_config->couples[couple_idx].num_transient_couples = 0;
  }

  struct yac_couple_config_couple * couple =
    couple_config->couples + couple_idx;
  couple->num_transient_couples++;
  couple->transient_couples =
    xrealloc(
      couple->transient_couples,
      couple->num_transient_couples * sizeof(*(couple->transient_couples)));

  struct yac_couple_config_transient_couple * transient_couple =
    couple->transient_couples + (couple->num_transient_couples - 1);

  yac_couple_config_transient_couple_init(
    transient_couple, couple_config->components, transient_idx,
    src_component_idx, src_grid_idx, src_timestep, src_lag,
    tgt_component_idx, tgt_grid_idx, tgt_timestep, tgt_lag,
    mapping_on_source, interp_stack, coupling_period_operation,
    coupling_period, enforce_write_weight_file, weight_file_name);
}

size_t yac_couple_config_get_num_couples(
  struct yac_couple_config * couple_config) {

  return couple_config->num_couples;
}

static void check_couple_idx(
  struct yac_couple_config * couple_config, size_t couple_idx,
  char const * routine_name, int line) {

  YAC_ASSERT_F(
    (couple_idx >= 0) && (couple_idx < couple_config->num_couples),
    "ERROR(%s:%d:%s): invalid couple_idx", __FILE__, line, routine_name);
}

size_t yac_couple_config_get_num_couple_transients(
  struct yac_couple_config * couple_config, size_t couple_idx) {

  check_couple_idx(
    couple_config, couple_idx, "yac_couple_config_get_num_couple_transients",
    __LINE__);

  return couple_config->couples[couple_idx].num_transient_couples;
}

void yac_couple_config_get_couple_component_ids(
  struct yac_couple_config * couple_config, size_t couple_idx,
  int couple_component_ids[2]) {

  check_couple_idx(
    couple_config, couple_idx, "yac_couple_config_get_couple_component_ids",
    __LINE__);

  for (int i = 0; i < 2; ++i)
    couple_component_ids[i] =
      couple_config->components[
        couple_config->couples[couple_idx].component_indices[i]].id;
}


int yac_couple_config_component_name_is_valid(
  struct yac_couple_config * couple_config, char const * component_name) {

  YAC_ASSERT(
    strlen(component_name) <= YAC_MAX_CHARLEN,
    "ERROR(yac_couple_config_component_name_is_valid): "
    "component name is too long (maximum is YAC_MAX_CHARLEN)")

  for (size_t component_idx = 0; component_idx < couple_config->num_components;
       ++component_idx)
    if (!strcmp(component_name, couple_config->components[component_idx].name))
      return 1;
  return 0;
}

size_t yac_couple_config_get_num_components(
  struct yac_couple_config * couple_config) {

  return couple_config->num_components;
}

static void check_component_idx(
  struct yac_couple_config * couple_config, size_t component_idx,
  char const * routine_name, int line) {

  YAC_ASSERT_F(
    (component_idx >= 0) && (component_idx < couple_config->num_components),
    "ERROR(%s:%d:%s): invalid component_idx", __FILE__, line, routine_name)
}

int yac_couple_config_get_component_id(
  struct yac_couple_config * couple_config, size_t component_idx) {

  check_component_idx(
    couple_config, component_idx,
    "yac_couple_config_get_component_id", __LINE__);

  return couple_config->components[component_idx].id;
}

char const * yac_couple_config_get_component_name(
  struct yac_couple_config * couple_config, size_t component_idx) {

  check_component_idx(
    couple_config, component_idx,
    "yac_couple_config_get_component_name", __LINE__);

  return couple_config->components[component_idx].name;
}

char const * yac_couple_config_get_component_name_by_id(
  struct yac_couple_config * couple_config, int component_id) {

  char const * comp_name = NULL;
  for (size_t component_idx = 0;
       (component_idx < couple_config->num_components) && (comp_name == NULL);
       ++component_idx)
    if (couple_config->components[component_idx].id == component_id)
      comp_name = couple_config->components[component_idx].name;

  YAC_ASSERT_F(
    comp_name != NULL,
    "ERROR(yac_couple_config_get_component_name_by_id): "
    "No component with ID %d found.", component_id)
  return comp_name;
}

int yac_couple_config_get_component_id_by_name(
  struct yac_couple_config * couple_config, char const * component_name) {

  int comp_id = INT_MAX;
  for (size_t component_idx = 0;
       (component_idx < couple_config->num_components) && (comp_id == INT_MAX);
       ++component_idx)
    if (!strcmp(couple_config->components[component_idx].name, component_name))
      comp_id = couple_config->components[component_idx].id;

  YAC_ASSERT_F(
    comp_id != INT_MAX,
    "ERROR(yac_couple_config_get_component_id_by_name): "
    "No component with name \"%s\" found.", component_name)
  return comp_id;
}

static void check_transient_couple_idx(
  struct yac_couple_config * couple_config, size_t couple_idx,
  size_t transient_couple_idx, char const * routine_name, int line) {

  check_couple_idx(couple_config, couple_idx, routine_name, __LINE__);

  YAC_ASSERT_F(
    (transient_couple_idx >= 0) &&
    (transient_couple_idx <
       couple_config->couples[couple_idx].num_transient_couples),
    "ERROR(%s:%d:%s): invalid transient_couple_idx",
    __FILE__, line, routine_name)
}

struct yac_interp_stack_config yac_couple_config_get_interp_stack(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_interp_stack", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].interp_stack;
}

void yac_couple_config_get_transient_grid_names(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx,
  char const ** src_grid_name, char const ** tgt_grid_name) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_transient_grid_names", __LINE__);

  size_t src_component_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].
        source.component_idx;
  size_t src_component_transient_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].
        source.component_transient_idx;

  size_t tgt_component_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].
        target.component_idx;
  size_t tgt_component_transient_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].
        target.component_transient_idx;

  *src_grid_name =
    couple_config->grids[
      couple_config->components[src_component_idx].
        component_transients[src_component_transient_idx].grid_idx].name;
  *tgt_grid_name =
    couple_config->grids[
      couple_config->components[tgt_component_idx].
        component_transients[tgt_component_transient_idx].grid_idx].name;
}


size_t yac_couple_config_get_transient_collection_size(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_transient_collection_size", __LINE__);

  size_t component_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].source.component_idx;
  size_t component_transient_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].source.component_transient_idx;

  return
    couple_config->transients[
      couple_config->components[component_idx].
        component_transients[component_transient_idx].
          transient_idx].collection_size;
}

void yac_couple_config_get_transient_couple_component_ids(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx,
  int * src_component_id, int * tgt_component_id) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_transient_couple_component_ids", __LINE__);

  *src_component_id =
    couple_config->components[
      couple_config->couples[couple_idx].
        transient_couples[transient_couple_idx].source.component_idx].id;
  *tgt_component_id =
    couple_config->components[
      couple_config->couples[couple_idx].
        transient_couples[transient_couple_idx].target.component_idx].id;
}

char const * yac_couple_config_get_transient_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_transient_name", __LINE__);

  size_t component_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].source.component_idx;
  size_t component_transient_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].source.component_transient_idx;

  return
    couple_config->transients[
      couple_config->components[component_idx].
        component_transients[component_transient_idx].
          transient_idx].name;
}

int yac_couple_config_mapping_on_source(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_mapping_on_source", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          mapping_on_source;
}

enum yac_time_unit_type yac_couple_config_get_timestep_unit(
  struct yac_couple_config * couple_config) {

  return couple_config->timestep_unit;
}

char const * yac_couple_config_get_coupling_period(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_coupling_period", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          coupling_period;
}

void yac_couple_config_get_source_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx,
  char const ** timestep, int * lag) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_source_timestep", __LINE__);

  *timestep =
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          source.timestep;
  *lag =
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          source.lag;
}

void yac_couple_config_get_target_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx,
  char const ** timestep, int * lag) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_target_timestep", __LINE__);

  *timestep =
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          target.timestep;
  *lag =
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          target.lag;
}

enum yac_reduction_type yac_couple_config_get_coupling_period_operation(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_coupling_period_operation", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          coupling_period_operation;
}

void yac_couple_config_set_datetime(
  struct yac_couple_config * couple_config,
  char const * start, char const * end) {

  if ((start != NULL) && (strlen(start) > 0)) {

    free((void*)couple_config->start_datetime);
    couple_config->start_datetime = strdup(start);
  }

  if ((end != NULL) && (strlen(end) > 0)) {

    free((void*)couple_config->end_datetime);
    couple_config->end_datetime = strdup(end);
  }
}

char const * yac_couple_config_get_start_datetime(
  struct yac_couple_config * couple_config) {

  return couple_config->start_datetime;
}

char const * yac_couple_config_get_end_datetime(
  struct yac_couple_config * couple_config) {

  return couple_config->end_datetime;
}

int yac_couple_config_get_grid_id_by_name(
  struct yac_couple_config * couple_config, char const * grid_name) {

  int grid_id = INT_MAX;
  for (size_t grid_idx = 0;
      (grid_idx < couple_config->num_grids) && (grid_id == INT_MAX); ++grid_idx)
    if (!strcmp(couple_config->grids[grid_idx].name, grid_name))
      grid_id = couple_config->grids[grid_idx].id;

  YAC_ASSERT_F(
    grid_id != INT_MAX,
    "ERROR(yac_couple_config_get_grid_id_by_name): "
    "No grid with name \"%s\" found.", grid_name)
  return grid_id;
}

int yac_couple_config_enforce_write_weight_file(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_enforce_write_weight_file", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          enforce_write_weight_file;
}

char const * yac_couple_config_get_weight_file_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_weight_file_name", __LINE__);

  static char dummy[] = "\0";
  char const * weight_file_name =
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          weight_file_name;

  return (weight_file_name != NULL)?weight_file_name:dummy;
}

int yac_couple_config_redirect_stdout(
  struct yac_couple_config * couple_config) {

  return couple_config->redirect_stdout;
}

int yac_couple_config_contains_grid_name(
  struct yac_couple_config * couple_config, char const * grid_name) {

  for (size_t grid_idx = 0; grid_idx < couple_config->num_grids;
       ++grid_idx)
    if (!strcmp(couple_config->grids[grid_idx].name, grid_name))
      return 1;
  return 0;
}

int yac_couple_config_get_transient_id_by_name(
  struct yac_couple_config * couple_config, char const * transient_name) {

  int transient_id = INT_MAX;
  for (size_t transient_idx = 0;
       (transient_idx < couple_config->num_transients) &&
       (transient_id == INT_MAX); ++transient_idx)
    if (!strcmp(couple_config->transients[transient_idx].name, transient_name))
      transient_id = couple_config->transients[transient_idx].id;

  YAC_ASSERT_F(
    transient_id != INT_MAX,
    "ERROR(yac_couple_config_get_transient_id_by_name): "
    "No transient with name \"%s\" found.", transient_name)
  return transient_id;
}

int yac_couple_config_transient_config_is_valid(
  struct yac_couple_config * couple_config,
  int component_id, int grid_id, int transient_id) {

  size_t component_idx;
  for (component_idx = 0; component_idx < couple_config->num_components;
       ++component_idx)
    if (couple_config->components[component_idx].id == component_id) break;
  if (component_idx >= couple_config->num_components) return 0;

  size_t grid_idx;
  for (grid_idx = 0; grid_idx < couple_config->num_grids;
       ++grid_idx)
    if (couple_config->grids[grid_idx].id == grid_id) break;
  if (grid_idx >= couple_config->num_grids) return 0;

  size_t transient_idx;
  for (transient_idx = 0; transient_idx < couple_config->num_transients;
       ++transient_idx)
    if (couple_config->transients[transient_idx].id == transient_id) break;
  if (transient_idx >= couple_config->num_transients) return 0;

  for (size_t component_transient_idx = 0;
       component_transient_idx <
         couple_config->components[component_idx].num_component_transients;
       ++component_transient_idx)
    if ((couple_config->
           components[component_idx].
             component_transients[component_transient_idx].
               transient_idx == transient_idx) &&
        (couple_config->
           components[component_idx].
             component_transients[component_transient_idx].
               grid_idx == grid_idx)) return 1;
  return 0;
}

calendarType yac_couple_config_get_calendar(
  struct yac_couple_config * couple_config) {

  return couple_config->calendar;
}

int yac_interp_stack_config_entry_compare(void const * a_, void const * b_) {

  union yac_interp_stack_config_entry const * a =
   (union yac_interp_stack_config_entry const *)a_;
  union yac_interp_stack_config_entry const * b =
   (union yac_interp_stack_config_entry const *)b_;

  if (a->general.type != b->general.type)
    return (a->general.type > b->general.type) -
           (a->general.type < b->general.type);

  YAC_ASSERT(
    (a->general.type == AVERAGE) ||
    (a->general.type == N_NEAREST_NEIGHBOR) ||
    (a->general.type == CONSERVATIVE) ||
    (a->general.type == SOURCE_TO_TARGET_MAP) ||
    (a->general.type == FIXED_VALUE) ||
    (a->general.type == USER_FILE) ||
    (a->general.type == CHECK) ||
    (a->general.type == BERNSTEIN_BEZIER) ||
    (a->general.type == RADIAL_BASIS_FUNCTION) ||
    (a->general.type == CREEP),
    "ERROR(yac_interp_stack_config_entry_compare): invalid interpolation type")

  switch(a->general.type) {
    default:
    case (BERNSTEIN_BEZIER):
      return 0;
    case (AVERAGE): {
      if (a->average.reduction_type != b->average.reduction_type)
        return (a->average.reduction_type > b->average.reduction_type) -
               (a->average.reduction_type < b->average.reduction_type);
      return (a->average.partial_coverage > b->average.partial_coverage) -
             (a->average.partial_coverage < b->average.partial_coverage);
    }
    case (RADIAL_BASIS_FUNCTION):
    case (N_NEAREST_NEIGHBOR): {
      if (a->n_nearest_neighbor.config.n !=
          b->n_nearest_neighbor.config.n)
        return (a->n_nearest_neighbor.config.n >
                b->n_nearest_neighbor.config.n) -
               (a->n_nearest_neighbor.config.n <
                b->n_nearest_neighbor.config.n);
      if (a->n_nearest_neighbor.config.type !=
          b->n_nearest_neighbor.config.type)
        return (a->n_nearest_neighbor.config.type >
                b->n_nearest_neighbor.config.type) -
               (a->n_nearest_neighbor.config.type <
                b->n_nearest_neighbor.config.type);
      switch (a->n_nearest_neighbor.config.type) {
        case (NNN_GAUSS):
          return (a->n_nearest_neighbor.config.data.gauss_scale >
                  b->n_nearest_neighbor.config.data.gauss_scale) -
                 (a->n_nearest_neighbor.config.data.gauss_scale <
                  b->n_nearest_neighbor.config.data.gauss_scale);
        case (NNN_RBF):
          return (a->n_nearest_neighbor.config.data.rbf_scale >
                  b->n_nearest_neighbor.config.data.rbf_scale) -
                 (a->n_nearest_neighbor.config.data.rbf_scale <
                  b->n_nearest_neighbor.config.data.rbf_scale);
        default:
          return 0;
      };
    }
    case (CONSERVATIVE): {
      if (a->conservative.order !=
          b->conservative.order)
        return (a->conservative.order >
                b->conservative.order) -
               (a->conservative.order <
                b->conservative.order);
      if (a->conservative.enforced_conserv !=
          b->conservative.enforced_conserv)
        return (a->conservative.enforced_conserv >
                b->conservative.enforced_conserv) -
               (a->conservative.enforced_conserv <
                b->conservative.enforced_conserv);
      if (a->conservative.partial_coverage !=
          b->conservative.partial_coverage)
        return (a->conservative.partial_coverage >
                b->conservative.partial_coverage) -
               (a->conservative.partial_coverage <
                b->conservative.partial_coverage);
      return (a->conservative.normalisation >
              b->conservative.normalisation) -
              (a->conservative.normalisation <
              b->conservative.normalisation);
    }
    case (SOURCE_TO_TARGET_MAP): {
      if (a->spmap.spread_distance !=
          b->spmap.spread_distance)
        return (a->spmap.spread_distance >
                b->spmap.spread_distance) -
               (a->spmap.spread_distance <
                b->spmap.spread_distance);
      if (a->spmap.max_search_distance !=
          b->spmap.max_search_distance)
        return (a->spmap.max_search_distance >
                b->spmap.max_search_distance) -
               (a->spmap.max_search_distance <
                b->spmap.max_search_distance);
      return (a->spmap.weight_type >
              b->spmap.weight_type) -
             (a->spmap.weight_type <
              b->spmap.weight_type);
    }
    case (FIXED_VALUE): {
      return (a->fixed.value >
              b->fixed.value) -
             (a->fixed.value <
              b->fixed.value);
    }
    case (USER_FILE): {
      int ret;
      if ((ret = strcmp(a->user_file.filename, b->user_file.filename)))
        return ret;
      if ((ret = strcmp(a->user_file.src_grid_name, b->user_file.src_grid_name)))
        return ret;
      if ((ret = strcmp(a->user_file.tgt_grid_name, b->user_file.tgt_grid_name)))
        return ret;
      return (a->user_file.io_proc_step >
              b->user_file.io_proc_step) -
             (a->user_file.io_proc_step <
              b->user_file.io_proc_step);
    }
    case (CHECK): {
      int ret;
      if ((ret = strncmp(a->check.constructor_key, b->check.constructor_key,
                         sizeof(a->check.constructor_key)))) return ret;
      return
        strncmp(
          a->check.do_search_key, b->check.do_search_key,
          sizeof(a->check.do_search_key));
    };
    case (CREEP): {
      return
        (a->creep.creep_distance > b->creep.creep_distance) -
        (a->creep.creep_distance < b->creep.creep_distance);
    }
  };
}

int yac_interp_stack_config_compare(void const * a_, void const * b_) {

  struct yac_interp_stack_config const * a =
   (struct yac_interp_stack_config const *)a_;
  struct yac_interp_stack_config const * b =
   (struct yac_interp_stack_config const *)b_;

  int ret;
  if ((ret = (a->size > b->size) - (a->size < b->size))) return ret;

  size_t stack_size = a->size;
  for (size_t method_idx = 0; method_idx < stack_size; ++method_idx)
    if ((ret =
           yac_interp_stack_config_entry_compare(
             &(a->config[method_idx]), &(b->config[method_idx]))))
      return ret;
  return 0;
}

struct interp_method ** yac_interp_stack_config_generate(
  struct yac_interp_stack_config interp_stack) {

  size_t interp_stack_size = interp_stack.size;
  struct interp_method ** method_stack =
    xmalloc((interp_stack_size + 1) * sizeof(*method_stack));
  method_stack[interp_stack_size] = NULL;

  for (size_t i = 0; i < interp_stack_size; ++i) {

    switch((int)(interp_stack.config[i].general.type)) {
      case(AVERAGE): {
        enum yac_interp_avg_weight_type weight_type =
          interp_stack.config[i].average.reduction_type;
        int partial_coverage =
          (int)interp_stack.config[i].average.partial_coverage;
        method_stack[i] =
          yac_interp_method_avg_new(weight_type, partial_coverage);
        break;
      }
      case(CONSERVATIVE): {
        int order =
          interp_stack.config[i].conservative.order;
        int enforced_conserv =
          interp_stack.config[i].conservative.enforced_conserv;
        int partial_coverage =
          interp_stack.config[i].conservative.partial_coverage;
        enum yac_interp_method_conserv_normalisation normalisation =
          interp_stack.config[i].conservative.normalisation;

        method_stack[i] =
          yac_interp_method_conserv_new(
            order, enforced_conserv, partial_coverage, normalisation);
        break;
      }
      case(FIXED_VALUE): {
        double fixed_value =
          interp_stack.config[i].fixed.value;
        method_stack[i] = yac_interp_method_fixed_new(fixed_value);
        break;
      }
      case(USER_FILE): {
        char const * weight_file_name =
          interp_stack.config[i].user_file.filename;
        int io_proc_step =
          interp_stack.config[i].user_file.io_proc_step;
        char const * src_grid_name =
          interp_stack.config[i].user_file.src_grid_name;
        char const * tgt_grid_name =
          interp_stack.config[i].user_file.tgt_grid_name;
        method_stack[i] =
          yac_interp_method_file_new(
            weight_file_name, io_proc_step, src_grid_name, tgt_grid_name);
        break;
      }
      case(CHECK): {
        func_constructor constructor_callback;
        void * constructor_user_data;
        func_do_search do_search_callback;
        void * do_search_user_data;

        yac_interp_method_check_get_constructor_callback(
          interp_stack.config[i].check.constructor_key,
          &constructor_callback, &constructor_user_data);
        yac_interp_method_check_get_do_search_callback(
          interp_stack.config[i].check.do_search_key,
          &do_search_callback, &do_search_user_data);

        method_stack[i] =
          yac_interp_method_check_new(
            constructor_callback, constructor_user_data,
            do_search_callback, do_search_user_data);
        break;
      }
      case (N_NEAREST_NEIGHBOR): {
        method_stack[i] =
          yac_interp_method_nnn_new(
            interp_stack.config[i].
              n_nearest_neighbor.config);
        break;
      }
      case (BERNSTEIN_BEZIER): {
        method_stack[i] =
          yac_interp_method_hcsbb_new();
        break;
      }
      case (RADIAL_BASIS_FUNCTION): {
        method_stack[i] =
          yac_interp_method_nnn_new(
            interp_stack.config[i].
              radial_basis_function.config);
        break;
      }
      case (SOURCE_TO_TARGET_MAP): {
        method_stack[i] =
          yac_interp_method_spmap_new(
            interp_stack.config[i].spmap.spread_distance,
            interp_stack.config[i].spmap.max_search_distance,
            interp_stack.config[i].spmap.weight_type);
        break;
      }
      case (CREEP): {
        method_stack[i] =
          yac_interp_method_creep_new(
            interp_stack.config[i].creep.creep_distance);
        break;
      }
      default:
        YAC_ABORT(
          "ERROR(yac_interp_stack_config_generate): "
          "unsupported interpolation method")
    };
  }

  return method_stack;
}

struct yac_interp_stack_config yac_interp_stack_config_new() {

  return (struct yac_interp_stack_config){.config = NULL, .size = 0};
}
void yac_interp_stack_config_delete(
  struct yac_interp_stack_config interp_stack_config) {
  free(interp_stack_config.config);
}

static union yac_interp_stack_config_entry *
  yac_interp_stack_config_add_entry(
    struct yac_interp_stack_config * interp_stack_config) {

  interp_stack_config->size++;
  interp_stack_config->config =
    xrealloc(
      interp_stack_config->config,
      interp_stack_config->size * sizeof(*(interp_stack_config->config)));

  return interp_stack_config->config + (interp_stack_config->size - 1);
}

void yac_interp_stack_config_add_average(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_avg_weight_type reduction_type, int partial_coverage) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->average.type = AVERAGE;
  entry->average.reduction_type = reduction_type;
  entry->average.partial_coverage = partial_coverage;
}

void yac_interp_stack_config_add_nnn(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_nnn_weight_type type, size_t n, double scale) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  if (type == NNN_RBF) {
    entry->radial_basis_function.type = RADIAL_BASIS_FUNCTION;
    entry->radial_basis_function.config =
      (struct yac_nnn_config){
        .type = NNN_RBF, .n = n, .data.rbf_scale = scale};
  } else {
    entry->n_nearest_neighbor.type = N_NEAREST_NEIGHBOR;
    entry->n_nearest_neighbor.config =
      (struct yac_nnn_config){
        .type = type, .n = n, .data.rbf_scale = scale};
  }
}

void yac_interp_stack_config_add_conservative(
  struct yac_interp_stack_config * interp_stack_config,
  int order, int enforced_conserv, int partial_coverage,
  enum yac_interp_method_conserv_normalisation normalisation) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->conservative.type = CONSERVATIVE;
  entry->conservative.order = order;
  entry->conservative.enforced_conserv = enforced_conserv;
  entry->conservative.partial_coverage = partial_coverage;
  entry->conservative.normalisation = normalisation;
}

void yac_interp_stack_config_add_spmap(
  struct yac_interp_stack_config * interp_stack_config,
  double spread_distance, double max_search_distance,
  enum yac_interp_spmap_weight_type weight_type) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->spmap.type = SOURCE_TO_TARGET_MAP;
  entry->spmap.spread_distance = spread_distance;
  entry->spmap.max_search_distance = max_search_distance;
  entry->spmap.weight_type = weight_type;
}

void yac_interp_stack_config_add_hcsbb(
  struct yac_interp_stack_config * interp_stack_config) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->hcsbb.type = BERNSTEIN_BEZIER;
}

static void check_string(char * string, char const * file, int line) {

  YAC_ASSERT(string != NULL, "ERROR(check_string): string is NULL")
  YAC_ASSERT(
    strlen(string) < MAX_FILE_NAME_LENGTH,
    "ERROR(check_string): string is too long")
}

void yac_interp_stack_config_add_user_file(
  struct yac_interp_stack_config * interp_stack_config,
  char * filename, char * src_grid_name, char * tgt_grid_name,
  int io_proc_step) {

  check_string(filename, __FILE__, __LINE__);
  check_string(src_grid_name, __FILE__, __LINE__);
  check_string(tgt_grid_name, __FILE__, __LINE__);

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->user_file.type = USER_FILE;
  strcpy(entry->user_file.filename, filename);
  strcpy(entry->user_file.src_grid_name, src_grid_name);
  strcpy(entry->user_file.tgt_grid_name, tgt_grid_name);
  entry->user_file.io_proc_step = io_proc_step;
}

void yac_interp_stack_config_add_fixed(
  struct yac_interp_stack_config * interp_stack_config, double value) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->fixed.type = FIXED_VALUE;
  entry->fixed.value = value;
}

void yac_interp_stack_config_add_check(
  struct yac_interp_stack_config * interp_stack_config,
  char * constructor_key, char * do_search_key) {

  check_string(constructor_key, __FILE__, __LINE__);
  check_string(do_search_key, __FILE__, __LINE__);

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->check.type = CHECK;
  strcpy(entry->check.constructor_key, constructor_key);
  strcpy(entry->check.do_search_key, do_search_key);
}

void yac_interp_stack_config_add_creep(
  struct yac_interp_stack_config * interp_stack_config, int creep_distance) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->creep.type = CREEP;
  entry->creep.creep_distance = creep_distance;
}

