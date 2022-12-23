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

#include "yac_mpi.h"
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
#include "interp_method_callback.h"

struct yac_couple_config_grid {
  char const * name;
  char* metadata;
};

struct yac_couple_config_transient {
  char const * name;
  size_t collection_size;
};

struct yac_couple_config_component_transient {
  size_t transient_idx;
  size_t grid_idx;
  char const * timestep;
  char * metadata;
};

struct yac_couple_config_component {

  struct yac_couple_config_component_transient * component_transients;
  size_t num_component_transients;

  char const * name;
  char * metadata;
};

struct yac_couple_config_transient_couple {

  struct {
    size_t component_idx;
    size_t component_transient_idx;
    int lag;
  } source, target;

  int mapping_on_source;

  struct yac_interp_stack_config * interp_stack;

  enum yac_reduction_type coupling_period_operation;
  char const * coupling_period;

  int enforce_write_weight_file;
  char const * weight_file_name;
};

struct yac_couple_config_couple {

  size_t component_indices[2];

  struct yac_couple_config_transient_couple * transient_couples;
  size_t num_transient_couples;
};

struct yac_couple_config {

  char const * start_datetime;
  char const * end_datetime;

  struct yac_couple_config_grid * grids;
  size_t num_grids;

  struct yac_couple_config_component * components;
  size_t num_components;

  struct yac_couple_config_transient * transients;
  size_t num_transients;

  struct yac_couple_config_couple * couples;
  size_t num_couples;

  int redirect_stdout;
};

struct yac_couple_config * yac_couple_config_new() {

  struct yac_couple_config * couple_config =
    xmalloc(1 * sizeof(*couple_config));

  couple_config->start_datetime = NULL;
  couple_config->end_datetime = NULL;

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

static char const * string_dup(char const * string) {
  return (string != NULL)?strdup(string):NULL;
}

static void yac_couple_config_component_transient_free(
  struct yac_couple_config_component_transient * component_transient){
  free((void*)component_transient->timestep);
  free(component_transient->metadata);
}


static void yac_couple_config_component_free(
  struct yac_couple_config_component * component) {

  for (size_t i = 0; i < component->num_component_transients; ++i)
    yac_couple_config_component_transient_free(component->component_transients + i);
  free(component->component_transients);
  free((void*)(component->name));
  free(component->metadata);
}

static void yac_couple_config_transient_couple_free(
    struct yac_couple_config_transient_couple * transient_couple) {

  yac_interp_stack_config_delete(transient_couple->interp_stack);
  free((void*)transient_couple->coupling_period);
  free((void*)transient_couple->weight_file_name);
}

static void yac_couple_config_grid_free(
    struct yac_couple_config_grid * grid) {

  free((void*)grid->name);
  free(grid->metadata);
}

void yac_couple_config_delete(struct yac_couple_config * couple_config) {

  free((void*)couple_config->start_datetime);
  free((void*)couple_config->end_datetime);

  for (size_t i = 0; i < couple_config->num_grids; ++i){
    yac_couple_config_grid_free(couple_config->grids + i);
  }
  free(couple_config->grids);

  for (size_t i = 0;
       i < couple_config->num_components; ++i)
    yac_couple_config_component_free(couple_config->components + i);
  free(couple_config->components);

  for (size_t i = 0;
       i < couple_config->num_transients; ++i)
    free((void*)couple_config->transients[i].name);
  free(couple_config->transients);

  for (size_t couple_idx = 0; couple_idx < couple_config->num_couples;
       ++couple_idx) {
    for (size_t transient_couple_idx = 0;
         transient_couple_idx <
           couple_config->couples[couple_idx].num_transient_couples;
         ++transient_couple_idx)
      yac_couple_config_transient_couple_free(
        couple_config->couples[couple_idx].transient_couples +
        transient_couple_idx);
    free(
      (void*)couple_config->
        couples[couple_idx].
          transient_couples);
  }
  free(couple_config->couples);
  free(couple_config);
}

void yac_couple_config_add_grid(
  struct yac_couple_config * couple_config, char const * name) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_add_grid): invalid name (NULL is not allowed)")

  for (size_t i = 0; i < couple_config->num_grids; ++i)
    YAC_ASSERT(
      strcmp(couple_config->grids[i].name, name),
      "ERROR(yac_couple_config_add_grid): duplicated grid name")

  size_t grid_idx = couple_config->num_grids;
  couple_config->num_grids++;
  couple_config->grids =
    xrealloc(
      couple_config->grids,
      couple_config->num_grids * sizeof(*(couple_config->grids)));
  couple_config->grids[grid_idx].name = string_dup(name);
  couple_config->grids[grid_idx].metadata = NULL;
}

void yac_couple_config_add_component(
  struct yac_couple_config * couple_config, char const * name) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_add_component): "
    "invalid name (NULL is not allowed)")

  for (size_t i = 0; i < couple_config->num_components; ++i)
    YAC_ASSERT(
      strcmp(couple_config->components[i].name, name),
      "ERROR(yac_couple_config_add_component): duplicated component name")

  size_t component_idx = couple_config->num_components;
  couple_config->num_components++;
  couple_config->components =
    xrealloc(
      couple_config->components,
      couple_config->num_components * sizeof(*(couple_config->components)));
  couple_config->components[component_idx].component_transients = NULL;
  couple_config->components[component_idx].num_component_transients = 0;
  couple_config->components[component_idx].name = strdup(name);
  couple_config->components[component_idx].metadata = NULL;
}

void yac_couple_config_component_set_metadata(
  struct yac_couple_config * couple_config,
    char const * comp_name, const char* metadata) {
  size_t comp_idx = yac_couple_config_get_component_idx(couple_config, comp_name);
  free(couple_config->components[comp_idx].metadata);
  couple_config->components[comp_idx].metadata
    = metadata==NULL?NULL:strdup(metadata);
}

void yac_couple_config_grid_set_metadata(
  struct yac_couple_config * couple_config,
    char const * grid_name, const char* metadata) {
  if(!yac_couple_config_contains_grid_name(couple_config, grid_name))
    yac_couple_config_add_grid(couple_config, grid_name);
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  free(couple_config->grids[grid_idx].metadata);
  couple_config->grids[grid_idx].metadata
    = metadata==NULL?NULL:strdup(metadata);
}

void yac_couple_config_field_set_metadata(
  struct yac_couple_config * couple_config,
    const char* comp_name, const char * grid_name, const char* field_name,
    const char* metadata) {
  size_t comp_idx = yac_couple_config_get_component_idx(couple_config, comp_name);
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  size_t comp_trans_idx = yac_couple_config_get_component_transient_idx(couple_config,
    comp_idx, grid_idx, field_name);
  free(couple_config->components[comp_idx].component_transients[comp_trans_idx].metadata);
  couple_config->components[comp_idx].component_transients[comp_trans_idx].metadata
    = metadata==NULL?NULL:strdup(metadata);
}

const char* yac_couple_config_component_get_metadata(
  struct yac_couple_config * couple_config,
    const char * comp_name) {
  size_t comp_idx = yac_couple_config_get_component_idx(couple_config, comp_name);
  return couple_config->components[comp_idx].metadata;
}

const char* yac_couple_config_grid_get_metadata(
  struct yac_couple_config * couple_config,
    const char * grid_name) {
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  return couple_config->grids[grid_idx].metadata;
}

const char* yac_couple_config_field_get_metadata(
  struct yac_couple_config * couple_config,
    const char* comp_name, const char * grid_name, const char* field_name) {
  size_t comp_idx = yac_couple_config_get_component_idx(couple_config, comp_name);
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  size_t comp_trans_idx = yac_couple_config_get_component_transient_idx(couple_config,
    comp_idx, grid_idx, field_name);
  return couple_config->components[comp_idx].component_transients[comp_trans_idx].metadata;
}

void yac_couple_config_add_transient(
  struct yac_couple_config * couple_config,
  char const * name, size_t collection_size) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_add_transient): "
    "invalid name (NULL is not allowed)")

  // check whether the field is already defined
  for (size_t i = 0; i < couple_config->num_transients; ++i) {
    if (!strcmp(couple_config->transients[i].name, name)) {
      YAC_ASSERT_F(
        couple_config->transients[i].collection_size == collection_size,
        "ERROR(yac_couple_config_add_transient): "
        "inconsistent definition of collection size for transient \"%s\"",
      name);
      return;
    }
  }

  size_t transient_idx = couple_config->num_transients;
  couple_config->num_transients++;
  couple_config->transients =
    xrealloc(
      couple_config->transients,
      couple_config->num_transients * sizeof(*(couple_config->transients)));
  couple_config->transients[transient_idx].name = strdup(name);
  couple_config->transients[transient_idx].collection_size = collection_size;
}

void yac_couple_config_set_transient_collection_size(
  struct yac_couple_config * couple_config,
  char const * name, size_t collection_size) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_set_transient_collection_size): "
    "invalid name (NULL is not allowed)")

  YAC_ASSERT(
    collection_size != SIZE_MAX,
    "ERROR(yac_couple_config_set_transient_collection_size): "
    "invalid collection size (SIZE_MAX is not allowed)")

  struct yac_couple_config_transient * transient = NULL;
  for (size_t i = 0; (i < couple_config->num_transients) && !transient; ++i)
    if (!strcmp(couple_config->transients[i].name, name))
      transient = couple_config->transients + i;

  YAC_ASSERT_F(
    transient,
    "ERROR(yac_couple_config_set_transient_collection_size): "
    "transient \"%s\" not yet defined", name)
  YAC_ASSERT_F(
    (transient->collection_size == SIZE_MAX) ||
    (transient->collection_size == collection_size),
    "ERROR(yac_couple_config_set_transient_collection_size): "
    "inconsistent collection size for transient \"%s\" "
    "(%zu != %zu)", name, transient->collection_size, collection_size)

  transient->collection_size = collection_size;
}

static size_t yac_couple_config_component_add_transient(
  struct yac_couple_config_component * component,
  size_t transient_idx, size_t grid_idx, char const * timestep) {

  for (size_t i = 0; i < component->num_component_transients; i++) {
    if((component->component_transients[i].transient_idx == transient_idx) &&
       (component->component_transients[i].grid_idx == grid_idx)) {
      // if there no timestep defined for the component transient
      if (!component->component_transients[i].timestep && timestep)
        component->component_transients[i].timestep = strdup(timestep);
      YAC_ASSERT(
        !timestep ||
        !strcmp(timestep, component->component_transients[i].timestep),
        "ERROR(yac_couple_config_component_add_transient): "
        "inconsistent timestep definition");
      return i;
    }
  }

  size_t component_transient_idx = component->num_component_transients;
  component->num_component_transients++;

  component->component_transients =
    xrealloc(
      component->component_transients,
      component->num_component_transients *
      sizeof(*(component->component_transients)));
  struct yac_couple_config_component_transient * component_transient =
    component->component_transients + component_transient_idx;

  component_transient->transient_idx = transient_idx;
  component_transient->grid_idx = grid_idx;
  component_transient->timestep = timestep?strdup(timestep):NULL;
  component_transient->metadata = NULL;

  return component_transient_idx;
}

void yac_couple_config_component_add_transient_by_name(
  struct yac_couple_config * couple_config,
    const char * component_name,
    const char * grid_name,
    const char * transient_name,
    const char * timestep) {

  struct yac_couple_config_component * component = NULL;
  for(size_t i = 0; (i < couple_config->num_components) && !component; ++i)
    if(!strcmp(component_name, couple_config->components[i].name))
      component = couple_config->components + i;
  YAC_ASSERT_F(
    component,
    "ERROR(yac_couple_config_component_add_transient_by_name): "
    "Component \"%s\" not found in coupling configuration", component_name);

  size_t grid_idx;
  for(grid_idx = 0;
      (grid_idx < couple_config->num_grids) &&
      strcmp(grid_name, couple_config->grids[grid_idx].name); ++grid_idx);
  YAC_ASSERT_F(
    grid_idx < couple_config->num_grids,
    "ERROR(yac_couple_config_component_add_transient_by_name): "
    "Grid \"%s\" not found in coupling configuration", grid_name);

  size_t transient_idx;
  for(transient_idx = 0;
      (transient_idx < couple_config->num_transients) &&
      strcmp(transient_name, couple_config->transients[transient_idx].name);
      ++transient_idx);
  YAC_ASSERT_F(
    transient_idx < couple_config->num_transients,
    "ERROR(yac_couple_config_component_add_transient_by_name): "
    "Transient \"%s\" not found in coupling configuration", transient_name);
  yac_couple_config_component_add_transient(
    component, transient_idx, grid_idx, timestep);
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

void yac_couple_config_get_couple_component_names(
  struct yac_couple_config * couple_config, size_t couple_idx,
  char const * couple_component_names[2]) {

  check_couple_idx(
    couple_config, couple_idx, "yac_couple_config_get_couple_component_names",
    __LINE__);

  for (int i = 0; i < 2; ++i)
    couple_component_names[i] =
      couple_config->components[
        couple_config->couples[couple_idx].component_indices[i]].name;
}

int yac_couple_config_component_name_is_valid(
  struct yac_couple_config * couple_config, char const * component_name) {

  YAC_ASSERT(
    component_name,
    "ERROR(yac_couple_config_component_name_is_valid): component name is NULL")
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


size_t yac_couple_config_get_num_grids(
  struct yac_couple_config * couple_config) {

  return couple_config->num_grids;
}

static void check_component_idx(
  struct yac_couple_config * couple_config, size_t component_idx,
  char const * routine_name, int line) {

  YAC_ASSERT_F(
    (component_idx >= 0) && (component_idx < couple_config->num_components),
    "ERROR(%s:%d:%s): invalid component_idx", __FILE__, line, routine_name)
}

size_t yac_couple_config_get_num_component_transients(
  struct yac_couple_config * couple_config, size_t component_idx) {
  check_component_idx(couple_config, component_idx,
    "yac_couple_config_get_num_component_transients", __LINE__);
  return couple_config->components[component_idx].num_component_transients;
}

size_t yac_couple_config_get_component_idx(
  struct yac_couple_config * couple_config, char const * component_name) {

  size_t component_idx = SIZE_MAX;
  for (size_t i = 0; (i < couple_config->num_components) &&
                     (component_idx == SIZE_MAX); ++i)
    if (!strcmp(couple_config->components[i].name, component_name))
      component_idx = i;

  YAC_ASSERT(
    component_idx != SIZE_MAX,
    "ERROR(yac_couple_config_get_component_idx): "
    "component name not in list of components")

  return component_idx;
}

size_t yac_couple_config_get_grid_idx(
  struct yac_couple_config * couple_config, char const * grid_name) {

  size_t grid_idx = SIZE_MAX;
  for (size_t i = 0;
       (i < couple_config->num_grids) && (grid_idx == SIZE_MAX); ++i)
    if (!strcmp(couple_config->grids[i].name, grid_name))
      grid_idx = i;

  YAC_ASSERT_F(
    grid_idx != SIZE_MAX,
    "ERROR(yac_couple_config_get_grid_idx): "
    "grid name \"%s\" not in list of grids", grid_name)

  return grid_idx;
}

size_t yac_couple_config_get_component_transient_idx(
  struct yac_couple_config * couple_config, size_t component_idx,
    size_t grid_idx, char const * field_name) {
  check_component_idx(
    couple_config, component_idx,
    "yac_couple_config_get_component_name", __LINE__);

  size_t component_transient_idx = SIZE_MAX;
  struct yac_couple_config_component * component =
    couple_config->components + component_idx;
  size_t nbr_comptrans = component->num_component_transients;
  for(size_t i=0;
      (i<nbr_comptrans) && (component_transient_idx == SIZE_MAX); ++i)
    if((component->component_transients[i].grid_idx == grid_idx) &&
       !strcmp(
          field_name,
          couple_config->transients[
            component->component_transients[i].transient_idx].name))
      component_transient_idx = i;

  YAC_ASSERT_F(
    component_transient_idx != INT_MAX,
    "ERROR(yac_couple_config_get_component_transient_idx): "
    "component_transient not found "
    "(component_idx %zu grid_idx %zu field_name \"%s\"",
    component_idx, grid_idx, field_name);

  return component_transient_idx;
}

char const * yac_couple_config_get_component_name(
  struct yac_couple_config * couple_config, size_t component_idx) {

  check_component_idx(
    couple_config, component_idx,
    "yac_couple_config_get_component_name", __LINE__);

  return couple_config->components[component_idx].name;
}

static void check_component_transient_idx(
  struct yac_couple_config * couple_config, size_t component_idx,
  size_t component_transient_idx, char const * routine_name, int line) {

  check_component_idx(
    couple_config, component_idx, routine_name, __LINE__);

  YAC_ASSERT_F(
    (component_transient_idx >= 0) &&
    (component_transient_idx <
     couple_config->components[component_idx].num_component_transients),
    "ERROR(%s:%d:%s): invalid component_transient_idx", __FILE__,
    line, routine_name)
}

char const * yac_couple_config_get_component_transient_grid_name(
  struct yac_couple_config * couple_config, size_t component_idx,
  size_t component_transient_idx) {

  check_component_transient_idx(
    couple_config, component_idx, component_transient_idx,
    "yac_couple_config_get_component_transient_grid_name", __LINE__);

  return
    couple_config->grids[
      couple_config->
        components[component_idx].
        component_transients[component_transient_idx].grid_idx].name;
}

char const * yac_couple_config_get_component_transient_transient_name(
  struct yac_couple_config * couple_config, size_t component_idx,
  size_t component_transient_idx) {

  check_component_transient_idx(
    couple_config, component_idx, component_transient_idx,
    "yac_couple_config_get_component_transient_transient_name", __LINE__);

  return
    couple_config->transients[
      couple_config->
        components[component_idx].
        component_transients[component_transient_idx].transient_idx].name;
}

char const * yac_couple_config_get_component_transient_timestep(
  struct yac_couple_config * couple_config, size_t component_idx,
    size_t component_transient_idx) {
  check_component_transient_idx(
    couple_config, component_idx, component_transient_idx,
      "yac_couple_config_component_transient_set_timestep", __LINE__);

  struct yac_couple_config_component_transient * component_transient =
    couple_config->components[component_idx].component_transients +
    component_transient_idx;
  return component_transient->timestep;
}

void yac_couple_config_component_transient_set_timestep(
  struct yac_couple_config * couple_config, size_t component_idx,
  size_t component_transient_idx, char const * timestep) {

  check_component_transient_idx(
    couple_config, component_idx, component_transient_idx,
    "yac_couple_config_component_transient_set_timestep", __LINE__);

  struct yac_couple_config_component_transient * component_transient =
    couple_config->components[component_idx].component_transients +
    component_transient_idx;

  if (component_transient->timestep == NULL)
    component_transient->timestep = strdup(timestep);

  YAC_ASSERT_F(
    !strcmp(component_transient->timestep, timestep),
    "ERROR(yac_couple_config_component_transient_set_timestep): "
    "timestep has already been set to a different value (\"%s\" vs. \"%s\")",
    component_transient->timestep, timestep);
}

int yac_couple_config_get_component_transient_role(
  struct yac_couple_config * couple_config, size_t component_idx,
    size_t component_transient_idx) {
  size_t nbr_couples = couple_config->num_couples;
  for(size_t couple_idx = 0; couple_idx<nbr_couples; ++couple_idx){
    struct yac_couple_config_couple * couple = couple_config->couples + couple_idx;
    if(couple->component_indices[0] != component_idx &&
       couple->component_indices[1] != component_idx)
      continue;
    size_t nbr_trans_couples = couple->num_transient_couples;
    for(size_t trans_couple_idx = 0; trans_couple_idx < nbr_trans_couples;
        ++trans_couple_idx){
      struct yac_couple_config_transient_couple * transcouple =
        couple->transient_couples + trans_couple_idx;
      if(transcouple->source.component_idx == component_idx &&
        transcouple->source.component_transient_idx == component_transient_idx)
        return YAC_EXCHANGE_TYPE_SOURCE;
      if(transcouple->target.component_idx == component_idx &&
        transcouple->target.component_transient_idx == component_transient_idx)
        return YAC_EXCHANGE_TYPE_TARGET;
    }
  }
  return YAC_EXCHANGE_TYPE_NONE;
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

struct yac_interp_stack_config * yac_couple_config_get_interp_stack(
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


size_t yac_couple_config_get_collection_size(
  struct yac_couple_config * couple_config,
  size_t component_idx, size_t component_transient_idx) {

  check_component_transient_idx(couple_config, component_idx, component_transient_idx,
    "yac_couple_config_get_collection_size", __LINE__);

  return
    couple_config->transients[
      couple_config->components[component_idx].
        component_transients[component_transient_idx].
          transient_idx].collection_size;
}

void yac_couple_config_get_transient_couple_component_names(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx,
  char const ** src_component_name, char const ** tgt_component_name) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_transient_couple_component_names", __LINE__);

  *src_component_name =
    couple_config->components[
      couple_config->couples[couple_idx].
        transient_couples[transient_couple_idx].source.component_idx].name;
  *tgt_component_name =
    couple_config->components[
      couple_config->couples[couple_idx].
        transient_couples[transient_couple_idx].target.component_idx].name;
}

void yac_couple_config_get_transient_names(
  struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_couple_idx,
    char const ** src_transient_name, const char ** tgt_transient_name) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_transient_names", __LINE__);

  size_t src_component_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].source.component_idx;
  size_t tgt_component_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].target.component_idx;
  size_t src_component_transient_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].source.component_transient_idx;
  size_t tgt_component_transient_idx =
    couple_config->couples[couple_idx].
      transient_couples[transient_couple_idx].target.component_transient_idx;

  *src_transient_name =
    couple_config->transients[
      couple_config->components[src_component_idx].
        component_transients[src_component_transient_idx].
          transient_idx].name;
  *tgt_transient_name =
    couple_config->transients[
      couple_config->components[tgt_component_idx].
        component_transients[tgt_component_transient_idx].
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

int yac_couple_config_get_source_lag(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_source_lag", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          source.lag;
}

int yac_couple_config_get_target_lag(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_target_lag", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        transient_couples[transient_couple_idx].
          target.lag;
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

char const * yac_couple_config_get_source_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_source_timestep", __LINE__);

  struct yac_couple_config_transient_couple * tcouple =
    couple_config->couples[couple_idx].transient_couples + transient_couple_idx;
  return
    couple_config->components[tcouple->source.component_idx].
      component_transients[tcouple->source.component_transient_idx].
        timestep;
}

char const * yac_couple_config_get_target_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_couple_idx) {

  check_transient_couple_idx(
    couple_config, couple_idx, transient_couple_idx,
    "yac_couple_config_get_target_timestep", __LINE__);

  struct yac_couple_config_transient_couple * tcouple =
    couple_config->couples[couple_idx].transient_couples + transient_couple_idx;
  return
    couple_config->components[tcouple->target.component_idx].
      component_transients[tcouple->target.component_transient_idx].
        timestep;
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

    // in case start points to couple_config->start_datetime,
    // we have to first strdup start, before freeing it
    char const * old_start = couple_config->start_datetime;
    couple_config->start_datetime = strdup(start);
    free((void*)old_start);
  }

  if ((end != NULL) && (strlen(end) > 0)) {

    // in case end points to couple_config->end_datetime,
    // we have to first strdup end, before freeing it
    char const * old_end = couple_config->end_datetime;
    couple_config->end_datetime = strdup(end);
    free((void*)old_end);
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

char const * yac_couple_config_get_grid_name(
  struct yac_couple_config * couple_config, size_t grid_idx) {

  YAC_ASSERT_F(
    grid_idx < couple_config->num_grids,
      "ERROR(yac_couple_config_get_grid_name): "
      "Invalid grid idx %zu", grid_idx);

  return couple_config->grids[grid_idx].name;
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

int yac_couple_config_get_redirect_stdout(
  struct yac_couple_config * couple_config) {

  return couple_config->redirect_stdout;
}

void yac_couple_config_set_redirect_stdout(
  struct yac_couple_config * couple_config, int redirect_stdout) {

  YAC_ASSERT(
    (redirect_stdout >= 0) && (redirect_stdout <= 2),
    "ERROR(yac_couple_config_set_redirect_stdout): "
    "invalid redirect_stdout out value (has to be 0 <= x <= 2)");

  couple_config->redirect_stdout = redirect_stdout;
}

int yac_couple_config_contains_grid_name(
  struct yac_couple_config * couple_config, char const * grid_name) {

  for (size_t grid_idx = 0; grid_idx < couple_config->num_grids;
       ++grid_idx)
    if (!strcmp(couple_config->grids[grid_idx].name, grid_name))
      return 1;
  return 0;
}

static size_t yac_couple_config_get_string_pack_size(
  char const * string, MPI_Comm comm) {

  int strlen_pack_size, string_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &strlen_pack_size), comm);

  if (string != NULL) {
    yac_mpi_call(
      MPI_Pack_size(
        (int)(strlen(string)), MPI_CHAR, comm, &string_pack_size), comm);
  } else {
    string_pack_size = 0;
  }

  return (size_t)strlen_pack_size + (size_t)string_pack_size;
}

static size_t yac_couple_config_get_grid_pack_size(
  struct yac_couple_config_grid * grid, MPI_Comm comm) {

  return yac_couple_config_get_string_pack_size(grid->name, comm) +
    yac_couple_config_get_string_pack_size(grid->metadata, comm);
}

static size_t yac_couple_config_get_grids_pack_size(
  size_t num_grids, struct yac_couple_config_grid * grids, MPI_Comm comm) {

  int num_grids_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &num_grids_pack_size), comm);

  size_t grids_pack_size = 0;
  for (size_t i = 0; i < num_grids; ++i)
    grids_pack_size +=
      yac_couple_config_get_grid_pack_size(grids + i, comm);

  return (size_t)num_grids_pack_size + grids_pack_size;
}

static size_t yac_couple_config_get_component_transient_pack_size(
  struct yac_couple_config_component_transient * component_transient,
  MPI_Comm comm) {

  YAC_ASSERT(
    (component_transient->transient_idx >= 0) &&
    (component_transient->transient_idx <= INT_MAX),
    "ERROR(yac_couple_config_get_component_transient_pack_size):"
    "transient_idx is too big")

  YAC_ASSERT(
    (component_transient->grid_idx >= 0) &&
    (component_transient->grid_idx <= INT_MAX),
    "ERROR(yac_couple_config_get_component_transient_pack_size):"
    "grid_idx is too big")

  int indices_pack_size;
  yac_mpi_call(MPI_Pack_size(2, MPI_INT, comm, &indices_pack_size), comm);
  size_t timestep_pack_size = yac_couple_config_get_string_pack_size(
    component_transient->timestep, comm);
  size_t metadata_pack_size = yac_couple_config_get_string_pack_size(
    component_transient->metadata, comm);

  return (size_t)indices_pack_size + timestep_pack_size + metadata_pack_size;
}

static size_t yac_couple_config_get_component_transients_pack_size(
  size_t num_component_transients,
  struct yac_couple_config_component_transient * component_transients,
  MPI_Comm comm) {

  int num_component_transients_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, MPI_INT, comm, &num_component_transients_pack_size), comm);

  size_t component_transients_pack_size = 0;
  for (size_t i = 0; i < num_component_transients; ++i)
    component_transients_pack_size +=
      yac_couple_config_get_component_transient_pack_size(
        component_transients + i, comm);

  return (size_t)num_component_transients_pack_size +
         component_transients_pack_size;
}

static size_t yac_couple_config_get_component_pack_size(
  struct yac_couple_config_component * component, MPI_Comm comm) {

  return
    yac_couple_config_get_string_pack_size(component->name, comm) +
    yac_couple_config_get_component_transients_pack_size(
      component->num_component_transients,
      component->component_transients, comm) +
    yac_couple_config_get_string_pack_size(component->metadata, comm);
}

static size_t yac_couple_config_get_components_pack_size(
  size_t num_components, struct yac_couple_config_component * components,
  MPI_Comm comm) {

  int num_components_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, MPI_INT, comm, &num_components_pack_size), comm);

  size_t components_pack_size = 0;
  for (size_t i = 0; i < num_components; ++i)
    components_pack_size +=
      yac_couple_config_get_component_pack_size(components + i, comm);

  return (size_t)num_components_pack_size + components_pack_size;
}

static size_t yac_couple_config_get_transient_pack_size(
  struct yac_couple_config_transient * transient, MPI_Comm comm) {

  int collection_size_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, MPI_INT, comm, &collection_size_pack_size), comm);

  return
    (size_t)collection_size_pack_size + // collection_size
    yac_couple_config_get_string_pack_size(transient->name, comm);
}

static size_t yac_couple_config_get_transients_pack_size(
  size_t num_transients, struct yac_couple_config_transient * transients,
  MPI_Comm comm) {

  int num_transients_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, MPI_INT, comm, &num_transients_pack_size), comm);

  size_t transients_pack_size = 0;
  for (size_t i = 0; i < num_transients; ++i)
    transients_pack_size +=
      yac_couple_config_get_transient_pack_size(transients + i, comm);

  return (size_t)num_transients_pack_size + transients_pack_size;
}

static size_t yac_couple_config_get_transient_couple_pack_size(
  struct yac_couple_config_transient_couple * transient_couple, MPI_Comm comm) {

  int ints_pack_size;
  yac_mpi_call(MPI_Pack_size(9, MPI_INT, comm, &ints_pack_size), comm);

  return
    (size_t)ints_pack_size + // source.component_idx
                             // source.component_transient_idx
                             // source.lag
                             // target.component_idx
                             // target.component_transient_idx
                             // target.lag
                             // mapping_on_source
                             // coupling_period_operation
                             // enforce_write_weight_file
    yac_interp_stack_config_get_pack_size(
      transient_couple->interp_stack, comm) +
    yac_couple_config_get_string_pack_size(
      transient_couple->coupling_period, comm) +
    yac_couple_config_get_string_pack_size(
      transient_couple->weight_file_name, comm);
}

static size_t yac_couple_config_get_transient_couples_pack_size(
  size_t num_transient_couples,
  struct yac_couple_config_transient_couple * transient_couples,
  MPI_Comm comm) {

  int num_transient_couples_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, MPI_INT, comm, &num_transient_couples_pack_size), comm);

  size_t transient_couples_pack_size = 0;
  for (size_t i = 0; i < num_transient_couples; ++i)
    transient_couples_pack_size +=
      yac_couple_config_get_transient_couple_pack_size(transient_couples + i, comm);

  return (size_t)num_transient_couples_pack_size +
         transient_couples_pack_size;
}

static size_t yac_couple_config_get_couple_pack_size(
  struct yac_couple_config_couple * couple, MPI_Comm comm) {

  int component_indices_pack_size;
  yac_mpi_call(
    MPI_Pack_size(2, MPI_INT, comm, &component_indices_pack_size), comm);

  return
    (size_t)component_indices_pack_size +
    yac_couple_config_get_transient_couples_pack_size(
      couple->num_transient_couples, couple->transient_couples, comm);
}

static size_t yac_couple_config_get_couples_pack_size(
  size_t num_couples, struct yac_couple_config_couple * couples,
  MPI_Comm comm) {

  int num_couples_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, MPI_INT, comm, &num_couples_pack_size), comm);

  size_t couples_pack_size = 0;
  for (size_t i = 0; i < num_couples; ++i)
    couples_pack_size +=
      yac_couple_config_get_couple_pack_size(couples + i, comm);

  return (size_t)num_couples_pack_size + couples_pack_size;
}

static size_t  yac_couple_config_get_pack_size(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  int int_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);

  return yac_couple_config_get_string_pack_size(
           couple_config->start_datetime, comm) +
         yac_couple_config_get_string_pack_size(
           couple_config->end_datetime, comm) +
         yac_couple_config_get_grids_pack_size(
           couple_config->num_grids, couple_config->grids, comm) +
         yac_couple_config_get_components_pack_size(
           couple_config->num_components, couple_config->components, comm) +
         yac_couple_config_get_transients_pack_size(
           couple_config->num_transients, couple_config->transients, comm) +
         yac_couple_config_get_couples_pack_size(
           couple_config->num_couples, couple_config->couples, comm) +
         (size_t)int_pack_size;  // redirect_stdout
}

static void yac_couple_config_pack_string(
  char const * string, void * buffer, int buffer_size, int * position,
  MPI_Comm comm) {

  size_t len = (string == NULL)?0:strlen(string);

  YAC_ASSERT(
    len <= INT_MAX, "ERROR(yac_couple_config_pack_string): string too long")

  int len_int = (int)len;

  yac_mpi_call(
    MPI_Pack(
      &len_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  if (len > 0)
    yac_mpi_call(
      MPI_Pack(
        string, len_int, MPI_CHAR, buffer, buffer_size, position, comm),
      comm);
}

static void yac_couple_config_pack_grid(
  struct yac_couple_config_grid * grid,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  yac_couple_config_pack_string(
    grid->name, buffer, buffer_size, position, comm);
  yac_couple_config_pack_string(
    grid->metadata, buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_grids(
  size_t num_grids, struct yac_couple_config_grid * grids,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    num_grids <= INT_MAX,
    "ERROR(yac_couple_config_pack_grids): num_grids bigger than INT_MAX")

  int num_grids_int = (int)num_grids;
  yac_mpi_call(
    MPI_Pack(
      &num_grids_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < num_grids; ++i)
    yac_couple_config_pack_grid(
      grids + i, buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_component_transient(
  struct yac_couple_config_component_transient * component_transient,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    (component_transient->transient_idx >= 0) &&
    (component_transient->transient_idx <= INT_MAX),
    "ERROR(yac_couple_config_pack_component_transient):"
    "transient_idx is too big")

  YAC_ASSERT(
    (component_transient->grid_idx >= 0) &&
    (component_transient->grid_idx <= INT_MAX),
    "ERROR(yac_couple_config_pack_component_transient):"
    "grid_idx is too big")

  int indices[2] = {(int)(component_transient->transient_idx),
                    (int)(component_transient->grid_idx)};

  yac_mpi_call(
    MPI_Pack(
      indices, 2, MPI_INT, buffer, buffer_size, position, comm), comm);
  yac_couple_config_pack_string(component_transient->timestep, buffer,
    buffer_size, position, comm);
  yac_couple_config_pack_string(component_transient->metadata, buffer,
    buffer_size, position, comm);
}

static void yac_couple_config_pack_component_transients(
  size_t num_component_transients,
  struct yac_couple_config_component_transient * component_transients,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    num_component_transients <= INT_MAX,
    "ERROR(yac_couple_config_pack_component_transients): "
    "num_component_transients bigger than INT_MAX")

  int num_component_transients_int = (int)num_component_transients;
  yac_mpi_call(
    MPI_Pack(
      &num_component_transients_int, 1, MPI_INT,
      buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < num_component_transients; ++i)
    yac_couple_config_pack_component_transient(
      component_transients + i, buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_component(
  struct yac_couple_config_component * component,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  yac_couple_config_pack_component_transients(
    component->num_component_transients, component->component_transients,
    buffer, buffer_size, position, comm);

  yac_couple_config_pack_string(
    component->name, buffer, buffer_size, position, comm);
  yac_couple_config_pack_string(
    component->metadata, buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_components(
  size_t num_components, struct yac_couple_config_component * components,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    num_components <= INT_MAX,
    "ERROR(yac_couple_config_pack_components): "
    "num_components bigger than INT_MAX")

  int num_components_int = (int)num_components;
  yac_mpi_call(
    MPI_Pack(
      &num_components_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < num_components; ++i)
    yac_couple_config_pack_component(
      components + i, buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_transient(
  struct yac_couple_config_transient * transient,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    transient->collection_size <= INT_MAX,
    "ERROR(yac_couple_config_pack_components): "
    "collection_size bigger than INT_MAX")

  yac_couple_config_pack_string(
    transient->name, buffer, buffer_size, position, comm);

  int collection_size = (int)(transient->collection_size);
  yac_mpi_call(
    MPI_Pack(
      &collection_size, 1, MPI_INT, buffer, buffer_size, position, comm),
    comm);
}

static void yac_couple_config_pack_transients(
  size_t num_transients, struct yac_couple_config_transient * transients,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    num_transients <= INT_MAX,
    "ERROR(yac_couple_config_pack_transients): "
    "num_transients bigger than INT_MAX")

  int num_transients_int = (int)num_transients;
  yac_mpi_call(
    MPI_Pack(
      &num_transients_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < num_transients; ++i)
    yac_couple_config_pack_transient(
      transients + i, buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_transient_couple(
  struct yac_couple_config_transient_couple * transient_couple,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    (transient_couple->source.component_idx >= 0) &&
    (transient_couple->source.component_idx <= INT_MAX),
    "ERROR(yac_couple_config_pack_transient_couple): "
    "source.component_idx bigger than INT_MAX")
  YAC_ASSERT(
    (transient_couple->source.component_transient_idx >= 0) &&
    (transient_couple->source.component_transient_idx <= INT_MAX),
    "ERROR(yac_couple_config_pack_transient_couple): "
    "source.component_transient_idx bigger than INT_MAX")
  YAC_ASSERT(
    (transient_couple->target.component_idx >= 0) &&
    (transient_couple->target.component_idx <= INT_MAX),
    "ERROR(yac_couple_config_pack_transient_couple): "
    "target.component_idx bigger than INT_MAX")
  YAC_ASSERT(
    (transient_couple->target.component_transient_idx >= 0) &&
    (transient_couple->target.component_transient_idx <= INT_MAX),
    "ERROR(yac_couple_config_pack_transient_couple): "
    "target.component_transient_idx bigger than INT_MAX")
  YAC_ASSERT(
    transient_couple->mapping_on_source <= INT_MAX,
    "ERROR(yac_couple_config_pack_transient_couple): "
    "mapping_on_source bigger than INT_MAX")
  YAC_ASSERT(
    transient_couple->coupling_period_operation <= INT_MAX,
    "ERROR(yac_couple_config_pack_transient_couple): "
    "coupling_period_operation bigger than INT_MAX")
  YAC_ASSERT(
    transient_couple->enforce_write_weight_file <= INT_MAX,
    "ERROR(yac_couple_config_pack_transient_couple): "
    "enforce_write_weight_file bigger than INT_MAX")

  int ints[9] = {
    transient_couple->source.component_idx,
    transient_couple->source.component_transient_idx,
    transient_couple->source.lag,
    transient_couple->target.component_idx,
    transient_couple->target.component_transient_idx,
    transient_couple->target.lag,
    transient_couple->mapping_on_source,
    transient_couple->coupling_period_operation,
    transient_couple->enforce_write_weight_file};

  yac_mpi_call(
    MPI_Pack(ints, 9, MPI_INT, buffer, buffer_size, position, comm), comm);

  yac_couple_config_pack_string(
    transient_couple->coupling_period, buffer, buffer_size, position, comm);
  yac_couple_config_pack_string(
    transient_couple->weight_file_name, buffer, buffer_size, position, comm);

  yac_interp_stack_config_pack(
    transient_couple->interp_stack, buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_transient_couples(
  size_t num_transient_couples, struct yac_couple_config_transient_couple * transient_couples,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    num_transient_couples <= INT_MAX,
    "ERROR(yac_couple_config_pack_transient_couples): "
    "num_transient_couples bigger than INT_MAX")

  int num_transient_couples_int = (int)num_transient_couples;
  yac_mpi_call(
    MPI_Pack(
      &num_transient_couples_int, 1, MPI_INT,
      buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < num_transient_couples; ++i)
    yac_couple_config_pack_transient_couple(
      transient_couples + i, buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_couple(
  struct yac_couple_config_couple * couple,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    (couple->component_indices[0] <= INT_MAX) &&
    (couple->component_indices[1] <= INT_MAX),
    "ERROR(yac_couple_config_pack_couple): "
    "component_indices bigger than INT_MAX")

  int component_indices[2] = {(int)(couple->component_indices[0]),
                              (int)(couple->component_indices[1])};

  yac_mpi_call(
    MPI_Pack(
      component_indices, 2, MPI_INT, buffer, buffer_size, position, comm),
    comm);

  yac_couple_config_pack_transient_couples(
    couple->num_transient_couples, couple->transient_couples,
    buffer, buffer_size, position, comm);
}

static void yac_couple_config_pack_couples(
  size_t num_couples, struct yac_couple_config_couple * couples,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  YAC_ASSERT(
    num_couples <= INT_MAX,
    "ERROR(yac_couple_config_pack_couples): num_couples bigger than INT_MAX")

  int num_couples_int = (int)num_couples;
  yac_mpi_call(
    MPI_Pack(
      &num_couples_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < num_couples; ++i)
    yac_couple_config_pack_couple(
      couples + i, buffer, buffer_size, position, comm);
}

void yac_couple_config_pack(
  struct yac_couple_config * couple_config,
  int * buffer_size, void ** buffer, MPI_Comm comm) {

  size_t pack_size = yac_couple_config_get_pack_size(couple_config, comm);

  YAC_ASSERT(
    pack_size <= INT_MAX,
    "ERROR(yac_couple_config_pack): "
    "pack size of coupling configuration is too big")

  void * pack_buffer = xmalloc(pack_size);

  *buffer_size = (int)pack_size;
  *buffer = pack_buffer;

  int pack_size_int = (int)pack_size;
  int position = 0;

  yac_couple_config_pack_string(
    couple_config->start_datetime, pack_buffer, pack_size_int, &position,
    comm);
  yac_couple_config_pack_string(
    couple_config->end_datetime, pack_buffer, pack_size_int, &position,
    comm);

  yac_couple_config_pack_grids(
    couple_config->num_grids, couple_config->grids,
    pack_buffer, pack_size_int, &position, comm);
  yac_couple_config_pack_components(
    couple_config->num_components, couple_config->components,
    pack_buffer, pack_size_int, &position, comm);
  yac_couple_config_pack_transients(
    couple_config->num_transients, couple_config->transients,
    pack_buffer, pack_size_int, &position, comm);
  yac_couple_config_pack_couples(
    couple_config->num_couples, couple_config->couples,
    pack_buffer, pack_size_int, &position, comm);

  yac_mpi_call(
    MPI_Pack(
      &(couple_config->redirect_stdout), 1, MPI_INT,
      pack_buffer, pack_size_int, &position, comm), comm);
}

static char * yac_couple_config_unpack_string(
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int string_len;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &string_len, 1, MPI_INT, comm), comm);

  if (string_len <= 0) return NULL;

  char * string = xmalloc(((size_t)string_len + 1) * sizeof(*string));
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, string, string_len, MPI_CHAR, comm), comm);
  string[string_len] = '\0';
  return string;
}

static void yac_couple_config_unpack_grid(
  void * buffer, int buffer_size, int * position,
  struct yac_couple_config_grid * grid, MPI_Comm comm) {

  grid->name =
    yac_couple_config_unpack_string(buffer, buffer_size, position, comm);
  grid->metadata =
    yac_couple_config_unpack_string(buffer, buffer_size, position, comm);
}

static void yac_couple_config_unpack_grids(
  void * buffer, int buffer_size, int * position,
  size_t * num_grids, struct yac_couple_config_grid ** grids, MPI_Comm comm) {

  int num_grids_int;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &num_grids_int, 1, MPI_INT, comm), comm);

  YAC_ASSERT(
    num_grids_int >= 0,
    "ERROR(yac_couple_config_unpack_grids): invalid number of grids")

  *num_grids = (size_t)num_grids_int;
  *grids = xmalloc(*num_grids * sizeof(**grids));

  for (size_t i = 0; i < *num_grids; ++i)
    yac_couple_config_unpack_grid(
      buffer, buffer_size, position, *grids + i, comm);
}

static void yac_couple_config_unpack_component_transient(
  void * buffer, int buffer_size, int * position,
  struct yac_couple_config_component_transient * component_transient, MPI_Comm comm) {

  int indices[2];

  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, indices, 2, MPI_INT, comm), comm);

  YAC_ASSERT(
    indices[0] >= 0,
    "ERROR(yac_couple_config_unpack_component_transient): "
    "invalid number of transient_idx")
  YAC_ASSERT(
    indices[1] >= 0,
    "ERROR(yac_couple_config_unpack_component_transient): "
    "invalid number of grid_idx")

  component_transient->transient_idx = (size_t)(indices[0]);
  component_transient->grid_idx = (size_t)(indices[1]);
  component_transient->timestep = yac_couple_config_unpack_string(buffer,
    buffer_size, position, comm);
  component_transient->metadata = yac_couple_config_unpack_string(buffer,
    buffer_size, position, comm);
}

static void yac_couple_config_unpack_component_transients(
  void * buffer, int buffer_size, int * position,
  size_t * num_component_transients,
  struct yac_couple_config_component_transient ** component_transients,
  MPI_Comm comm) {

  int num_component_transients_int;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &num_component_transients_int, 1,
      MPI_INT, comm), comm);

  YAC_ASSERT(
    num_component_transients_int >= 0,
    "ERROR(yac_couple_config_unpack_component_transients): "
    "invalid number of component_transients")

  *num_component_transients = (size_t)num_component_transients_int;
  *component_transients =
    xmalloc(*num_component_transients * sizeof(**component_transients));

  for (size_t i = 0; i < *num_component_transients; ++i)
    yac_couple_config_unpack_component_transient(
      buffer, buffer_size, position, *component_transients + i, comm);
}

static void yac_couple_config_unpack_component(
  void * buffer, int buffer_size, int * position,
  struct yac_couple_config_component * component, MPI_Comm comm) {

  yac_couple_config_unpack_component_transients(
    buffer, buffer_size, position, &(component->num_component_transients),
    &(component->component_transients), comm);
  component->name =
    yac_couple_config_unpack_string(buffer, buffer_size, position, comm);
  component->metadata =
    yac_couple_config_unpack_string(buffer, buffer_size, position, comm);
}

static void yac_couple_config_unpack_components(
  void * buffer, int buffer_size, int * position,
  size_t * num_components, struct yac_couple_config_component ** components,
  MPI_Comm comm) {

  int num_components_int;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &num_components_int, 1, MPI_INT, comm),
    comm);

  YAC_ASSERT(
    num_components_int >= 0,
    "ERROR(yac_couple_config_unpack_components): "
    "invalid number of components")

  *num_components = (size_t)num_components_int;
  *components = xmalloc(*num_components * sizeof(**components));

  for (size_t i = 0; i < *num_components; ++i)
    yac_couple_config_unpack_component(
      buffer, buffer_size, position, *components + i, comm);
}

static void yac_couple_config_unpack_transient(
  void * buffer, int buffer_size, int * position,
  struct yac_couple_config_transient * transient, MPI_Comm comm) {

  transient->name =
    yac_couple_config_unpack_string(buffer, buffer_size, position, comm);

  int collection_size;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &collection_size, 1, MPI_INT, comm),
    comm);

  YAC_ASSERT(
    collection_size >= 0,
    "ERROR(yac_couple_config_unpack_transient): invalid collection size")

  transient->collection_size = (size_t)collection_size;
}

static void yac_couple_config_unpack_transients(
  void * buffer, int buffer_size, int * position,
  size_t * num_transients, struct yac_couple_config_transient ** transients,
  MPI_Comm comm) {

  int num_transients_int;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &num_transients_int, 1, MPI_INT, comm),
    comm);

  YAC_ASSERT(
    num_transients_int >= 0,
    "ERROR(yac_couple_config_unpack_transients): "
    "invalid number of transients")

  *num_transients = (size_t)num_transients_int;
  *transients = xmalloc(*num_transients * sizeof(**transients));

  for (size_t i = 0; i < *num_transients; ++i)
    yac_couple_config_unpack_transient(
      buffer, buffer_size, position, *transients + i, comm);
}

static void yac_couple_config_unpack_transient_couple(
  void * buffer, int buffer_size, int * position,
  struct yac_couple_config_transient_couple * transient_couple,
  MPI_Comm comm) {

  int ints[9];
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, ints, 9, MPI_INT, comm), comm);

  YAC_ASSERT(
    ints[0] >= 0,
    "ERROR(yac_couple_config_unpack_transient_couple): "
    "invalid source.component_idx")
  YAC_ASSERT(
    ints[1] >= 0,
    "ERROR(yac_couple_config_unpack_transient_couple): "
    "invalid source.component_transient_idx")
  YAC_ASSERT(
    ints[3] >= 0,
    "ERROR(yac_couple_config_unpack_transient_couple): "
    "target.component_idx bigger than INT_MAX")
  YAC_ASSERT(
    ints[4] >= 0,
    "ERROR(yac_couple_config_unpack_transient_couple): "
    "invalid target.component_transient_idx")
  YAC_ASSERT(
    ints[6] >= 0,
    "ERROR(yac_couple_config_unpack_transient_couple): "
    "invalid mapping_on_source")
  YAC_ASSERT(
    ints[7] >= 0,
    "ERROR(yac_couple_config_unpack_transient_couple): "
    "invalid coupling_period_operation")
  YAC_ASSERT(
    ints[8] >= 0,
    "ERROR(yac_couple_config_unpack_transient_couple): "
    "invalid enforce_write_weight_file")

  transient_couple->source.component_idx = (size_t)(ints[0]);
  transient_couple->source.component_transient_idx = (size_t)(ints[1]);
  transient_couple->source.lag = ints[2];
  transient_couple->target.component_idx = (size_t)(ints[3]);
  transient_couple->target.component_transient_idx = (size_t)(ints[4]);
  transient_couple->target.lag = ints[5];
  transient_couple->mapping_on_source = ints[6];
  transient_couple->coupling_period_operation =
    (enum yac_reduction_type)(ints[7]);
  transient_couple->enforce_write_weight_file = ints[8];

  transient_couple->coupling_period =
    yac_couple_config_unpack_string(buffer, buffer_size, position, comm);
  transient_couple->weight_file_name =
    yac_couple_config_unpack_string(buffer, buffer_size, position, comm);

  transient_couple->interp_stack =
    yac_interp_stack_config_unpack(buffer, buffer_size, position, comm);
}

static void yac_couple_config_unpack_transient_couples(
  void * buffer, int buffer_size, int * position,
  size_t * num_transient_couples,
  struct yac_couple_config_transient_couple ** transient_couples,
  MPI_Comm comm) {

  int num_transient_couples_int;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &num_transient_couples_int, 1,
      MPI_INT, comm), comm);

  YAC_ASSERT(
    num_transient_couples_int >= 0,
    "ERROR(yac_couple_config_unpack_transient_couples): "
    "invalid number of transient_couples")

  *num_transient_couples = (size_t)num_transient_couples_int;
  *transient_couples =
    xmalloc(*num_transient_couples * sizeof(**transient_couples));

  for (size_t i = 0; i < *num_transient_couples; ++i)
    yac_couple_config_unpack_transient_couple(
      buffer, buffer_size, position, *transient_couples + i, comm);
}

static void yac_couple_config_unpack_couple(
  void * buffer, int buffer_size, int * position,
  struct yac_couple_config_couple * couple, MPI_Comm comm) {

  int component_indices[2];
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, component_indices, 2, MPI_INT, comm),
    comm);

  YAC_ASSERT(
    (component_indices[0] >= 0) && (component_indices[1] >= 0),
    "ERROR(yac_couple_config_unpack_couple): invalid component indices")

  couple->component_indices[0] = (size_t)(component_indices[0]);
  couple->component_indices[1] = (size_t)(component_indices[1]);

  yac_couple_config_unpack_transient_couples(
    buffer, buffer_size, position,
    &(couple->num_transient_couples), &(couple->transient_couples), comm);
}

static void yac_couple_config_unpack_couples(
  void * buffer, int buffer_size, int * position,
  size_t * num_couples, struct yac_couple_config_couple ** couples,
  MPI_Comm comm) {

  int num_couples_int;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &num_couples_int, 1, MPI_INT, comm),
    comm);

  YAC_ASSERT(
    num_couples_int >= 0,
    "ERROR(yac_couple_config_unpack_couples): invalid number of couples")

  *num_couples = (size_t)num_couples_int;
  *couples = xmalloc(*num_couples * sizeof(**couples));

  for (size_t i = 0; i < *num_couples; ++i)
    yac_couple_config_unpack_couple(
      buffer, buffer_size, position, *couples + i, comm);
}

struct yac_couple_config * yac_couple_config_unpack(
  void * buffer, int buffer_size, MPI_Comm comm) {

  struct yac_couple_config * couple_config =
    xmalloc(1 * sizeof(*couple_config));

  int position = 0;

  couple_config->start_datetime =
    yac_couple_config_unpack_string(buffer, buffer_size, &position, comm);
  couple_config->end_datetime =
    yac_couple_config_unpack_string(buffer, buffer_size, &position, comm);

  yac_couple_config_unpack_grids(
    buffer, buffer_size, &position,
    &(couple_config->num_grids), &(couple_config->grids), comm);
  yac_couple_config_unpack_components(
    buffer, buffer_size, &position,
    &(couple_config->num_components), &(couple_config->components), comm);
  yac_couple_config_unpack_transients(
    buffer, buffer_size, &position,
    &(couple_config->num_transients), &(couple_config->transients), comm);
  yac_couple_config_unpack_couples(
    buffer, buffer_size, &position,
    &(couple_config->num_couples), &(couple_config->couples), comm);

  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, &position,
      &(couple_config->redirect_stdout), 1, MPI_INT, comm), comm);

  return couple_config;
}

void yac_couple_config_def_couple(
  struct yac_couple_config * couple_config,
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
  char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
  char const * coupling_period, int time_reduction,
  struct yac_interp_stack_config * interp_stack,
  int src_lag, int tgt_lag,
  const char* weight_file_name, int mapping_on_source) {

  YAC_ASSERT(src_comp_name && src_comp_name[0] != '\0',
    "ERROR(yac_couple_config_def_couple): invalid parameter: src_comp_name");
  YAC_ASSERT(src_grid_name && src_grid_name[0] != '\0',
    "ERROR(yac_couple_config_def_couple): invalid parameter: src_grid_name");
  YAC_ASSERT(src_field_name && src_field_name[0] != '\0',
    "ERROR(yac_couple_config_def_couple): invalid parameter: src_field_name");
  YAC_ASSERT(tgt_comp_name && tgt_comp_name[0] != '\0',
    "ERROR(yac_couple_config_def_couple): invalid parameter: tgt_comp_name");
  YAC_ASSERT(tgt_grid_name && tgt_grid_name[0] != '\0',
    "ERROR(yac_couple_config_def_couple): invalid parameter: tgt_grid_name");
  YAC_ASSERT(tgt_field_name && tgt_field_name[0] != '\0',
    "ERROR(yac_couple_config_def_couple): invalid parameter: tgt_field_name");
  YAC_ASSERT(coupling_period && coupling_period[0] != '\0',
    "ERROR(yac_couple_config_def_couple): invalid parameter: coupling_period");
  YAC_ASSERT(
    (time_reduction == INSTANT) ||
    (time_reduction == ACCUMULATE) ||
    (time_reduction == TIME_AVERAGE) ||
    (time_reduction == TIME_MINIMUM) ||
    (time_reduction == TIME_MAXIMUM),
    "ERROR(yac_couple_config_def_couple): invalid parameter: time_reduction");

  // search component idx
  size_t src_comp_idx = 0, tgt_comp_idx = 0;
  for(; src_comp_idx < couple_config->num_components; ++src_comp_idx)
    if(strcmp(src_comp_name, couple_config->components[src_comp_idx].name) == 0)
      break;
  YAC_ASSERT_F(src_comp_idx < couple_config->num_components,
    "ERROR(yac_couple_config_def_couple): "
    "Source component \"%s\" not found", src_comp_name);
  for(; tgt_comp_idx < couple_config->num_components; ++tgt_comp_idx)
    if(strcmp(tgt_comp_name, couple_config->components[tgt_comp_idx].name) == 0)
      break;
  YAC_ASSERT_F(tgt_comp_idx < couple_config->num_components,
    "ERROR(yac_couple_config_def_couple): "
    "Target component \"%s\" not found", tgt_comp_name);
  // check if couple exists
  size_t component_indices[2];
  if(src_comp_idx < tgt_comp_idx){
    component_indices[0] = src_comp_idx;
    component_indices[1] = tgt_comp_idx;
  }else{
    component_indices[0] = tgt_comp_idx;
    component_indices[1] = src_comp_idx;
  }

  struct yac_couple_config_couple * couple = NULL;
  for(size_t i = 0; (i < couple_config->num_couples) && !couple; ++i)
    if(couple_config->couples[i].component_indices[0] == component_indices[0] &&
       couple_config->couples[i].component_indices[1] == component_indices[1])
      couple = &couple_config->couples[i];
  // check if couple exists, create if not
  if(!couple){
    couple_config->couples =
      xrealloc(
        couple_config->couples,
        (couple_config->num_couples + 1) * sizeof(*couple_config->couples));
    couple = &couple_config->couples[couple_config->num_couples];
    couple_config->num_couples++;
    couple->component_indices[0] = component_indices[0];
    couple->component_indices[1] = component_indices[1];
    couple->num_transient_couples = 0;
    couple->transient_couples = NULL;
  }

  // find component_transient idxes
  size_t src_comptrans_idx = 0;
  struct yac_couple_config_component * src_component = couple_config->components + src_comp_idx;
  for(;src_comptrans_idx < src_component->num_component_transients;
      ++src_comptrans_idx)
    if(strcmp(src_grid_name,
        couple_config->grids[src_component->component_transients[src_comptrans_idx].grid_idx].name) == 0 &&
       strcmp(src_field_name,
        couple_config->transients[src_component->component_transients[src_comptrans_idx].transient_idx].name) == 0)
      break;
  YAC_ASSERT_F(
    src_comptrans_idx < src_component->num_component_transients,
    "ERROR(yac_couple_config_def_couple): "
    "source component_transient not found "
    "(component \"%s\" grid \"%s\" field \"%s\")",
    src_component->name, src_grid_name, src_field_name);

  size_t tgt_comptrans_idx = 0;
  struct yac_couple_config_component * tgt_component = couple_config->components + tgt_comp_idx;
  for(;tgt_comptrans_idx < tgt_component->num_component_transients;
      ++tgt_comptrans_idx)
    if(strcmp(tgt_grid_name,
        couple_config->grids[tgt_component->component_transients[tgt_comptrans_idx].grid_idx].name) == 0 &&
       strcmp(tgt_field_name,
        couple_config->transients[tgt_component->component_transients[tgt_comptrans_idx].transient_idx].name) == 0)
      break;
  YAC_ASSERT_F(
    tgt_comptrans_idx < tgt_component->num_component_transients,
    "ERROR(yac_couple_config_def_couple): "
    "target component_transient not found "
    "(component \"%s\" grid \"%s\" field \"%s\")",
     tgt_component->name, tgt_grid_name, tgt_field_name);

  // check if transient_couple exists
  for(size_t i = 0; i < couple->num_transient_couples; ++i)
    YAC_ASSERT_F(
      !(couple->transient_couples[i].source.component_idx == src_comp_idx &&
        couple->transient_couples[i].target.component_idx == tgt_comp_idx &&
        couple->transient_couples[i].source.component_transient_idx == src_comptrans_idx &&
        couple->transient_couples[i].target.component_transient_idx == tgt_comptrans_idx),
      "ERROR(yac_couple_config_def_couple): Coupling is already defined \n"
      "source (comp_name: \"%s\" grid_name: \"%s\" field_name: \"%s\")\n"
      "target (comp_name: \"%s\" grid_name: \"%s\" field_name: \"%s\")\n",
      src_comp_name, src_grid_name, src_field_name,
      tgt_comp_name, tgt_grid_name, tgt_field_name);

  couple->transient_couples = xrealloc(couple->transient_couples,
    (couple->num_transient_couples + 1) * sizeof(*couple->transient_couples));
  struct yac_couple_config_transient_couple * transient_couple =
    couple->transient_couples + couple->num_transient_couples;
  couple->num_transient_couples++;
  transient_couple->source.component_idx = src_comp_idx;
  transient_couple->source.component_transient_idx = src_comptrans_idx;
  transient_couple->source.lag = src_lag;
  transient_couple->target.component_idx = tgt_comp_idx;
  transient_couple->target.component_transient_idx = tgt_comptrans_idx;
  transient_couple->target.lag = tgt_lag;
  transient_couple->coupling_period = strdup(coupling_period);
  transient_couple->coupling_period_operation = time_reduction;
  transient_couple->interp_stack = yac_interp_stack_config_copy(interp_stack);
  transient_couple->mapping_on_source = mapping_on_source;
  transient_couple->weight_file_name =
    weight_file_name?strdup(weight_file_name):NULL;
  transient_couple->enforce_write_weight_file = weight_file_name != NULL;
}

static void couple_config_sync_time(
  struct yac_couple_config * couple_config, MPI_Comm comm){
  int rank;
  MPI_Comm_rank(comm, &rank);
  int broadcaster = couple_config->start_datetime != NULL ? rank : INT_MAX;
  yac_mpi_call(
    MPI_Allreduce(
      MPI_IN_PLACE, &broadcaster,1 , MPI_INT, MPI_MIN, comm), comm);
  YAC_ASSERT(broadcaster != INT_MAX,
    "ERROR(couple_config_sync_time): "
    "start_datetime not defined on any process");
  int bufsize =
    yac_couple_config_get_string_pack_size(
      couple_config->start_datetime, comm) +
    yac_couple_config_get_string_pack_size(
      couple_config->end_datetime, comm);
  yac_mpi_call(
    MPI_Bcast(&bufsize, 1, MPI_INT, broadcaster, comm), comm);
  char * buffer = xmalloc(bufsize);
  if(rank == broadcaster){

    int position = 0;
    yac_couple_config_pack_string(
      couple_config->start_datetime, buffer, bufsize, &position, comm);
    yac_couple_config_pack_string(
      couple_config->end_datetime, buffer, bufsize, &position, comm);
  }
  yac_mpi_call(
    MPI_Bcast(buffer, bufsize, MPI_PACKED, broadcaster, comm), comm);

  int position = 0;

  const char * start_datetime =
    yac_couple_config_unpack_string(buffer, bufsize, &position, comm);
  YAC_ASSERT(couple_config->start_datetime == NULL ||
    !strcmp(couple_config->start_datetime, start_datetime),
    "ERROR(couple_config_sync_time): inconsistent start_datetime definition");
  free((void*)couple_config->start_datetime);
  couple_config->start_datetime = start_datetime;

  const char * end_datetime =
    yac_couple_config_unpack_string(buffer, bufsize, &position, comm);
  YAC_ASSERT(couple_config->end_datetime == NULL ||
    !strcmp(couple_config->end_datetime, end_datetime),
    "ERROR(couple_config_sync_time): inconsistent end_datetime definition");
  free((void*)couple_config->end_datetime);
  couple_config->end_datetime = end_datetime;
  free(buffer);
}

void yac_couple_config_sync(
  struct yac_couple_config * couple_config, MPI_Comm comm){

  int rank;
  MPI_Comm_rank(comm, &rank);

  // remove all grids and transients from couple_config
  // to ensure consistent order and ids
  struct yac_couple_config_grid * grids = couple_config->grids;
  size_t num_grids = couple_config->num_grids;
  couple_config->grids = NULL;
  couple_config->num_grids = 0;
  struct yac_couple_config_transient * transients = couple_config->transients;
  size_t num_transients = couple_config->num_transients;
  couple_config->transients = NULL;
  couple_config->num_transients = 0;

  // sync for each component
  for(int c = 0; c < couple_config->num_components;++c){
    struct yac_couple_config_component * component =
      couple_config->components + c;

    // sync component metadata
    int broadcaster = component->metadata ? rank : INT_MAX;
    yac_mpi_call(
      MPI_Allreduce(MPI_IN_PLACE, &broadcaster, 1, MPI_INT, MPI_MIN, comm),
        comm);
    if(broadcaster != INT_MAX){
      uint64_t metadata_size = component->metadata==NULL?0:strlen(component->metadata)+1;
      yac_mpi_call(
        MPI_Bcast(&metadata_size, 1, MPI_UINT64_T, broadcaster, comm), comm);
      char * buffer = xmalloc((size_t)metadata_size);
      if(rank == broadcaster)
        strcpy(buffer, component->metadata);
      yac_mpi_call(
        MPI_Bcast(buffer, metadata_size, MPI_CHAR, broadcaster, comm), comm);
      YAC_ASSERT_F(component->metadata == NULL ||
        strcmp(buffer, component->metadata) == 0,
        "Component metadata not consistent: Component: %s", component->name);
      free(component->metadata);
      component->metadata = strdup(buffer);
      free(buffer);
    }

    // sync component transients
    size_t num_comptrans = component->num_component_transients;
    component->num_component_transients = 0;
    struct yac_couple_config_component_transient * comptrans =
      component->component_transients;
    component->component_transients = NULL;
    char const * dummy_timestep = "dummy_timestep";
    while(1){
      struct yac_couple_config_component_transient * curr_comptrans = NULL;
      for(size_t i = 0; (i < num_comptrans) && !curr_comptrans; ++i)
        if(comptrans[i].timestep != dummy_timestep)
          curr_comptrans = comptrans + i;
      int broadcaster = curr_comptrans ? rank : INT_MAX;
      yac_mpi_call(
        MPI_Allreduce(MPI_IN_PLACE, &broadcaster, 1, MPI_INT, MPI_MIN, comm),
        comm);
      if(broadcaster == INT_MAX) break;
      uint64_t buffer_size =
        (broadcaster == rank)?
          buffer_size =
            (uint64_t)(
              yac_couple_config_get_grid_pack_size(
                grids + curr_comptrans->grid_idx, comm) +
              yac_couple_config_get_transient_pack_size(
                transients + curr_comptrans->transient_idx, comm) +
                yac_couple_config_get_component_transients_pack_size(1, curr_comptrans, comm)):0;
      yac_mpi_call(
        MPI_Bcast(&buffer_size, 1, MPI_UINT64_T, broadcaster, comm), comm);
      void * buffer = xmalloc((size_t)buffer_size);
      if(broadcaster == rank){
        int position = 0;
        yac_couple_config_pack_grid(
          grids + curr_comptrans->grid_idx,
          buffer, (int)buffer_size, &position, comm);
        yac_couple_config_pack_transient(
          transients + curr_comptrans->transient_idx,
          buffer, (int)buffer_size, &position, comm);
        yac_couple_config_pack_component_transient(curr_comptrans, buffer,
          (int)buffer_size, &position, comm);
      }
      yac_mpi_call(
        MPI_Bcast(buffer, buffer_size, MPI_PACKED, broadcaster, comm), comm);
      // unpack data
      int position = 0;
      struct yac_couple_config_grid grid;
      yac_couple_config_unpack_grid(
        buffer, (int)buffer_size, &position, &grid, comm);
      struct yac_couple_config_transient transient;
      yac_couple_config_unpack_transient(
        buffer, (int)buffer_size, &position, &transient, comm);
      struct yac_couple_config_component_transient comp_trans;
      yac_couple_config_unpack_component_transient(buffer, (int)buffer_size, &position,
        &comp_trans, comm);
      // search for broadcasted comptrans
      int grid_idx = 0;
      for(;grid_idx < couple_config->num_grids; ++grid_idx)
        if(!strcmp(grid.name, couple_config->grids[grid_idx].name))
          break;
      if(grid_idx == couple_config->num_grids){
        yac_couple_config_add_grid(couple_config, grid.name);
        yac_couple_config_grid_set_metadata(couple_config, grid.name, grid.metadata);
      }else{
        YAC_ASSERT_F(grid.metadata==NULL ||
          strcmp(couple_config->grids[grid_idx].metadata,
            grid.metadata) == 0,
          "Inconsistent metadata for grid \"%s\"", grid.name);
      }
      int transient_idx = 0;
      for(;transient_idx < couple_config->num_transients; ++transient_idx)
        if(strcmp(transient.name,
                  couple_config->transients[transient_idx].name) == 0)
          break;
      if(transient_idx == couple_config->num_transients)
        yac_couple_config_add_transient(
          couple_config, transient.name, transient.collection_size);

      yac_couple_config_component_add_transient(
        component, transient_idx, grid_idx, comp_trans.timestep);
      yac_couple_config_field_set_metadata(couple_config, component->name, grid.name,
        transient.name, comp_trans.metadata);
      for(size_t i = 0; i<num_comptrans; ++i){
        if((comptrans[i].timestep != dummy_timestep) &&
           !strcmp(grids[comptrans[i].grid_idx].name, grid.name) &&
           !strcmp(
              transients[comptrans[i].transient_idx].name, transient.name) &&
           ((comptrans[i].timestep == NULL) == (comp_trans.timestep == NULL))) {
          YAC_ASSERT_F(
            !comp_trans.timestep || !strcmp(comptrans[i].timestep, comp_trans.timestep),
            "ERROR(couple_config_sync_component_transients): "
            "Inconsistent timestep for component transient "
            "\"%s\" != \"%s\" (component: %s, grid: %s, transient: %s)",
            comp_trans.timestep, comptrans[i].timestep,
            component->name, grids[comptrans[i].grid_idx].name, transient.name);
          YAC_ASSERT_F(
            transients[comptrans[i].transient_idx].collection_size ==
            transient.collection_size,
            "ERROR(couple_config_sync_component_transients): "
            "Inconsistent collection_size for component transient "
            "(component: %s, grid: %s, transient: %s)",
            component->name, grids[comptrans[i].grid_idx].name, transient.name);
          yac_couple_config_component_transient_free(comptrans + i);
          // mark component transient as being processed
          comptrans[i].timestep = dummy_timestep;
        }
      }
      free((void*)transient.name);
      yac_couple_config_grid_free(&grid);
      yac_couple_config_component_transient_free(&comp_trans);
      free(buffer);
    }
    free(comptrans);
  }

  for (size_t i = 0; i < num_grids; ++i) free((void*)grids[i].name);
  free(grids);

  for (size_t i = 0; i < num_transients; ++i) free((void*)transients[i].name);
  free(transients);
}

void yac_couple_config_sync_couples(struct yac_couple_config * couple_config,
  MPI_Comm comm){

  // sync time stuff
  couple_config_sync_time(couple_config, comm);

  int rank;
  MPI_Comm_rank(comm, &rank);
  // sync couples
  struct yac_couple_config_couple * couples = couple_config->couples;
  couple_config->couples = NULL;
  size_t num_couples = couple_config->num_couples;
  couple_config->num_couples = 0;
  while(1){
    struct yac_couple_config_couple * curr_couple = NULL;
    for(size_t i = 0; (i < num_couples) && !curr_couple; ++i)
      if(!(couples[i].component_indices[0] == SIZE_MAX &&
           couples[i].component_indices[1] == SIZE_MAX))
        curr_couple = couples +i;
    int broadcaster = curr_couple ? rank : INT_MAX;
    yac_mpi_call(
      MPI_Allreduce(MPI_IN_PLACE, &broadcaster,1, MPI_INT, MPI_MIN, comm),
        comm);
    if(broadcaster == INT_MAX) break;

    int component_indices[2];
    if(broadcaster == rank){
      component_indices[0] = curr_couple->component_indices[0];
      component_indices[1] = curr_couple->component_indices[1];
    }
    yac_mpi_call(
      MPI_Bcast(component_indices, 2, MPI_INT, broadcaster, comm),
        comm);

    // find couple
    struct yac_couple_config_transient_couple * transcouples = NULL;
    size_t num_transcouples = 0;
    for(size_t i=0; (i < num_couples) && !transcouples; ++i){
      if(couples[i].component_indices[0] == component_indices[0] &&
         couples[i].component_indices[1] == component_indices[1]){
        transcouples = couples[i].transient_couples;
        num_transcouples = couples[i].num_transient_couples;
        couples[i].component_indices[0] = SIZE_MAX;
        couples[i].component_indices[1] = SIZE_MAX;
      }
    }
    // add new couple
    couple_config->couples = xrealloc(couple_config->couples,
      (couple_config->num_couples + 1) * sizeof(*couple_config->couples));
    curr_couple = couple_config->couples + couple_config->num_couples;
    couple_config->num_couples++;
    curr_couple->component_indices[0] = component_indices[0];
    curr_couple->component_indices[1] = component_indices[1];
    curr_couple->num_transient_couples = 0;
    curr_couple->transient_couples = NULL;
    while(1){
      struct yac_couple_config_transient_couple * curr_transcouple = NULL;
      for(size_t i = 0; (i < num_transcouples) && !curr_transcouple; ++i)
        if(transcouples[i].coupling_period != NULL)
          curr_transcouple = transcouples + i;
      int broadcaster = curr_transcouple ? rank : INT_MAX;
      yac_mpi_call(
        MPI_Allreduce(MPI_IN_PLACE, &broadcaster,1, MPI_INT, MPI_MIN, comm),
        comm);
      if(broadcaster == INT_MAX) break;
      int bufsize;
      if(broadcaster == rank)
        bufsize =
          yac_couple_config_get_transient_couple_pack_size(
            curr_transcouple, comm);
      yac_mpi_call(
        MPI_Bcast(&bufsize, 1, MPI_INT, broadcaster, comm), comm);
      char * buffer = xmalloc(bufsize);
      if(broadcaster == rank){
        int position = 0;
        yac_couple_config_pack_transient_couple(curr_transcouple, buffer,
          bufsize, &position, comm);
      }
      yac_mpi_call(
        MPI_Bcast(buffer, bufsize, MPI_PACKED, broadcaster, comm), comm);
      // add new transient_couple
      curr_couple->transient_couples =
        xrealloc(curr_couple->transient_couples,
                 (curr_couple->num_transient_couples + 1) *
                 sizeof(*curr_couple->transient_couples));
      curr_transcouple =
        curr_couple->transient_couples + curr_couple->num_transient_couples;
      curr_couple->num_transient_couples++;
      int position = 0;
      yac_couple_config_unpack_transient_couple(
        buffer, bufsize, &position, curr_transcouple, comm);
      for(size_t i = 0; i < num_transcouples; ++i){
        if(curr_transcouple->source.component_idx
          == transcouples[i].source.component_idx &&
          curr_transcouple->source.component_transient_idx
          == transcouples[i].source.component_transient_idx &&
          curr_transcouple->target.component_idx
          == transcouples[i].target.component_idx &&
          curr_transcouple->target.component_transient_idx
          == transcouples[i].target.component_transient_idx){
          struct yac_couple_config_component * src_comp
            = couple_config->components + curr_transcouple->source.component_idx;
          struct yac_couple_config_component * tgt_comp
            = couple_config->components + curr_transcouple->target.component_idx;
          struct yac_couple_config_component_transient * src_comptrans
            = src_comp->component_transients + curr_transcouple->source.component_transient_idx;
          struct yac_couple_config_component_transient * tgt_comptrans
            = tgt_comp->component_transients + curr_transcouple->target.component_transient_idx;
          YAC_ASSERT_F(
            transcouples[i].source.lag == curr_transcouple->source.lag,
            "ERROR(yac_couple_config_sync_couples): "
            "Source lag not consistently defined for couple (%s, %s, %s) and (%s, %s, %s)",
            src_comp->name,
            couple_config->grids[src_comptrans->grid_idx].name,
            couple_config->transients[src_comptrans->transient_idx].name,
            tgt_comp->name,
            couple_config->grids[tgt_comptrans->grid_idx].name,
            couple_config->transients[tgt_comptrans->transient_idx].name);
          YAC_ASSERT_F(
            transcouples[i].target.lag == curr_transcouple->target.lag,
            "ERROR(yac_couple_config_sync_couples): "
            "Target lag not consistently defined for couple (%s, %s, %s) and (%s, %s, %s)",
            src_comp->name,
            couple_config->grids[src_comptrans->grid_idx].name,
            couple_config->transients[src_comptrans->transient_idx].name,
            tgt_comp->name,
            couple_config->grids[tgt_comptrans->grid_idx].name,
            couple_config->transients[tgt_comptrans->transient_idx].name);
          YAC_ASSERT_F(
            transcouples[i].mapping_on_source == curr_transcouple->mapping_on_source,
            "ERROR(yac_couple_config_sync_couples): "
            "mapping_on_source not consistently defined for couple (%s, %s, %s) and (%s, %s, %s)",
            src_comp->name,
            couple_config->grids[src_comptrans->grid_idx].name,
            couple_config->transients[src_comptrans->transient_idx].name,
            tgt_comp->name,
            couple_config->grids[tgt_comptrans->grid_idx].name,
            couple_config->transients[tgt_comptrans->transient_idx].name);
          YAC_ASSERT_F(
            transcouples[i].coupling_period_operation == curr_transcouple->coupling_period_operation,
            "ERROR(yac_couple_config_sync_couples): "
            "coupling_period_operation not consistently defined for couple (%s, %s, %s) and (%s, %s, %s)",
            src_comp->name,
            couple_config->grids[src_comptrans->grid_idx].name,
            couple_config->transients[src_comptrans->transient_idx].name,
            tgt_comp->name,
            couple_config->grids[tgt_comptrans->grid_idx].name,
            couple_config->transients[tgt_comptrans->transient_idx].name);
          YAC_ASSERT_F(
            strcmp(transcouples[i].coupling_period, curr_transcouple->coupling_period) == 0,
            "ERROR(yac_couple_config_sync_couples): "
            "Coupling period not consistently defined for couple (%s, %s, %s) and (%s, %s, %s)",
            src_comp->name,
            couple_config->grids[src_comptrans->grid_idx].name,
            couple_config->transients[src_comptrans->transient_idx].name,
            tgt_comp->name,
            couple_config->grids[tgt_comptrans->grid_idx].name,
            couple_config->transients[tgt_comptrans->transient_idx].name);
          YAC_ASSERT_F(
            (transcouples[i].weight_file_name == NULL && curr_transcouple->weight_file_name == NULL) ||
            strcmp(transcouples[i].coupling_period, curr_transcouple->coupling_period) == 0,
            "ERROR(yac_couple_config_sync_couples): "
            "weight_file_name not consistently defined for couple (%s, %s, %s) and (%s, %s, %s)",
            src_comp->name,
            couple_config->grids[src_comptrans->grid_idx].name,
            couple_config->transients[src_comptrans->transient_idx].name,
            tgt_comp->name,
            couple_config->grids[tgt_comptrans->grid_idx].name,
            couple_config->transients[tgt_comptrans->transient_idx].name);
          YAC_ASSERT_F(
            yac_interp_stack_config_compare(transcouples[i].interp_stack,
                                            curr_transcouple->interp_stack) == 0,
            "ERROR(yac_couple_config_sync_couples): "
            "Interpolation stack not consistently defined for couple (%s, %s, %s) and (%s, %s, %s)",
            src_comp->name,
            couple_config->grids[src_comptrans->grid_idx].name,
            couple_config->transients[src_comptrans->transient_idx].name,
            tgt_comp->name,
            couple_config->grids[tgt_comptrans->grid_idx].name,
            couple_config->transients[tgt_comptrans->transient_idx].name);
          yac_couple_config_transient_couple_free(transcouples + i);
          transcouples[i].coupling_period = NULL;
          transcouples[i].weight_file_name = NULL;
        }
      }
      free(buffer);
    }
    free(transcouples);
  }
  free(couples);
}
