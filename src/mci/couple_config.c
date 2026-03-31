// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <math.h>

#include <mpi.h>

#include "couple_config.h"
#include "couple_config/couple_config_component.h"
#include "couple_config/couple_config_config_output.h"
#include "couple_config/couple_config_couple.h"
#include "couple_config/couple_config_grid.h"
#include "couple_config/couple_config_internal.h"
#include "couple_config/couple_config_field_couple.h"
#include "couple_config/couple_config_field.h"
#include "yac_mpi_common.h"
#include "yac.h"
#include "mtime_calendar.h"
#include "utils_common.h"
#include "config_yaml.h"
#include "dist_merge.h"
#include "mtime_datetime.h"
#include "interpolation/interpolation_internal.h"
#include "interpolation/interpolation_gen_config.h"
#include "yac_mpi_internal.h"
#include "collection_selection_internal.h"

struct yac_couple_config * yac_couple_config_new() {

  struct yac_couple_config * couple_config =
    xmalloc(1 * sizeof(*couple_config));

  couple_config->start_datetime = NULL;
  couple_config->end_datetime = NULL;

  couple_config->config_outputs = NULL;
  couple_config->num_config_outputs = 0;

  couple_config->grids = NULL;
  couple_config->num_grids = 0;

  couple_config->components = NULL;
  couple_config->num_components = 0;

  couple_config->couples = NULL;
  couple_config->num_couples = 0;

  couple_config->missing_definition_is_fatal = FLAG_UNSET;

  return couple_config;
}

/**
 * Returns the component with the given name from the coupling configuration.
 */
static struct yac_couple_config_component * yac_couple_config_get_component(
  struct yac_couple_config * couple_config, char const * component_name) {

  size_t component_idx =
    yac_couple_config_get_component_idx(couple_config, component_name);

  YAC_ASSERT(couple_config->components != NULL,
    "couple_config->components is NULL");

  YAC_ASSERT_F(component_idx < couple_config->num_components,
    "invalid component index %zu (number of components: %zu)",
    component_idx, couple_config->num_components);

  return couple_config->components + component_idx;
}

/**
 * Returns the field with the given name belonging to the specified component
 * and grid from the coupling configuration.
 */
static struct yac_couple_config_field * yac_couple_config_get_field(
  struct yac_couple_config * couple_config,
  char const * component_name, char const * grid_name,
  char const * field_name) {

  const struct yac_couple_config_component * component =
    yac_couple_config_get_component(couple_config, component_name);

  size_t curr_grid_idx =
    yac_couple_config_get_grid_idx(couple_config, grid_name);
  size_t curr_field_idx =
    yac_couple_config_component_get_field_idx(
      component, curr_grid_idx, field_name);

  YAC_ASSERT(component->fields != NULL,
    "component->fields is NULL");

  YAC_ASSERT_F(curr_field_idx < component->num_fields,
    "invalid field index %zu (number of fields: %zu)",
    curr_field_idx, component->num_fields);

  return component->fields + curr_field_idx;
}

static void couple_config_sync_calendar(MPI_Comm comm) {

  int calendar = (int)getCalendarType();
  if (calendar == CALENDAR_NOT_SET) calendar = INT_MAX;

  // broadcast calendar
  yac_mpi_call(
    MPI_Allreduce(
      MPI_IN_PLACE, &calendar, 1, MPI_INT, MPI_MIN, comm), comm);

  // if no process has defined a calendar
  if (calendar == INT_MAX) return;

  // set calendar (if local process has already defined a calendar,
  // the definition is checked for consistency)
  yac_cdef_calendar(calendar);
}

void yac_couple_config_delete(struct yac_couple_config * couple_config) {

  deallocateDateTime((void*)couple_config->start_datetime);
  deallocateDateTime((void*)couple_config->end_datetime);

  for (size_t i = 0; i < couple_config->num_config_outputs; ++i) {
    yac_couple_config_config_output_vtable().free_data(
      couple_config->config_outputs + i);
  }
  free((void*)couple_config->config_outputs);

  for (size_t i = 0; i < couple_config->num_grids; ++i){
    yac_couple_config_grid_vtable().free_data(couple_config->grids + i);
  }
  free(couple_config->grids);

  for (size_t i = 0; i < couple_config->num_components; ++i) {
    yac_couple_config_component_vtable().free_data(
      couple_config->components + i);
  }
  free(couple_config->components);

  for (size_t couple_idx = 0; couple_idx < couple_config->num_couples;
       ++couple_idx)
    yac_couple_config_couple_vtable().free_data(
      couple_config->couples + couple_idx);
  free(couple_config->couples);
  free(couple_config);
}

static size_t yac_couple_config_add_grid_(
  struct yac_couple_config * couple_config, char const * name) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_add_grid_): "
    "invalid name (NULL is not allowed)")

  for (size_t i = 0; i < couple_config->num_grids; ++i)
    if (!strcmp(couple_config->grids[i].name, name)) return i;

  size_t grid_idx = couple_config->num_grids;
  couple_config->num_grids++;
  couple_config->grids =
    xrealloc(
      couple_config->grids,
      couple_config->num_grids * sizeof(*(couple_config->grids)));
  couple_config->grids[grid_idx].name = string_dup(name);
  couple_config->grids[grid_idx].output_filename = NULL;
  couple_config->grids[grid_idx].metadata = NULL;
  return grid_idx;
}

void yac_couple_config_add_grid(
  struct yac_couple_config * couple_config, char const * name) {

  yac_couple_config_add_grid_(couple_config, name);
}

static size_t yac_couple_config_add_component_(
  struct yac_couple_config * couple_config, char const * name) {

  YAC_ASSERT(
    name != NULL,
    "ERROR(yac_couple_config_add_component_): "
    "invalid name (NULL is not allowed)")

  for (size_t i = 0; i < couple_config->num_components; ++i)
    if (!strcmp(couple_config->components[i].name, name)) return i;

  size_t component_idx = couple_config->num_components;
  couple_config->num_components++;
  couple_config->components =
    xrealloc(
      couple_config->components,
      couple_config->num_components * sizeof(*(couple_config->components)));
  couple_config->components[component_idx].fields = NULL;
  couple_config->components[component_idx].num_fields = 0;
  couple_config->components[component_idx].name = xstrdup(name);
  couple_config->components[component_idx].metadata = NULL;
  return component_idx;
}

void yac_couple_config_add_component(
  struct yac_couple_config * couple_config, char const * name) {

  yac_couple_config_add_component_(couple_config, name);
}

void yac_couple_config_component_set_metadata(
  struct yac_couple_config * couple_config,
    char const * comp_name, const char* metadata) {
  struct yac_couple_config_component * component =
    yac_couple_config_get_component(couple_config, comp_name);
  free(component->metadata);
  component->metadata
    = metadata==NULL?NULL:xstrdup(metadata);
}

void yac_couple_config_grid_set_output_filename(
  struct yac_couple_config * couple_config,
    char const * grid_name, const char* output_filename) {
  if(!yac_couple_config_contains_grid_name(couple_config, grid_name))
    yac_couple_config_add_grid(couple_config, grid_name);
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  YAC_ASSERT_F(
    output_filename != NULL,
    "ERROR(yac_couple_config_grid_set_output_filename): invalid output filename "
    "for grid \"%s\" (NULL is not allowed)",
    grid_name);
  YAC_ASSERT_F(
    (couple_config->grids[grid_idx].output_filename == NULL) ||
    (!strcmp(couple_config->grids[grid_idx].output_filename, output_filename)),
    "ERROR(yac_couple_config_grid_set_output_filename): output file name for grid "
    "\"%s\" has already been set (\"%s\" != \"%s\")",
    grid_name, couple_config->grids[grid_idx].output_filename, output_filename);
  if (couple_config->grids[grid_idx].output_filename == NULL)
    couple_config->grids[grid_idx].output_filename = xstrdup(output_filename);
}

void yac_couple_config_grid_set_metadata(
  struct yac_couple_config * couple_config,
    char const * grid_name, const char* metadata) {
  if(!yac_couple_config_contains_grid_name(couple_config, grid_name))
    yac_couple_config_add_grid(couple_config, grid_name);
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  free(couple_config->grids[grid_idx].metadata);
  couple_config->grids[grid_idx].metadata
    = metadata==NULL?NULL:xstrdup(metadata);
}

void yac_couple_config_field_set_metadata(
  struct yac_couple_config * couple_config,
    const char* comp_name, const char * grid_name, const char* field_name,
    const char* metadata) {
  size_t comp_idx = yac_couple_config_get_component_idx(couple_config, comp_name);
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  size_t field_idx = yac_couple_config_get_field_idx(couple_config,
    comp_idx, grid_idx, field_name);
  free(couple_config->components[comp_idx].fields[field_idx].metadata);
  couple_config->components[comp_idx].fields[field_idx].metadata
    = metadata==NULL?NULL:xstrdup(metadata);
}

const char* yac_couple_config_component_get_metadata(
  struct yac_couple_config * couple_config,
    const char * comp_name) {
  size_t comp_idx = yac_couple_config_get_component_idx(couple_config, comp_name);
  return couple_config->components[comp_idx].metadata;
}

const char* yac_couple_config_grid_get_output_filename(
  struct yac_couple_config * couple_config,
    const char * grid_name) {
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  return couple_config->grids[grid_idx].output_filename;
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
  struct yac_couple_config_component * component =
    yac_couple_config_get_component(couple_config, comp_name);
  size_t grid_idx = yac_couple_config_get_grid_idx(couple_config, grid_name);
  size_t field_idx = yac_couple_config_component_get_field_idx(
    component, grid_idx, field_name);

  return component->fields[field_idx].metadata;
}

static void check_component_idx(
  struct yac_couple_config * couple_config, size_t component_idx,
  char const * routine_name, int line) {

  YAC_ASSERT_F(
    component_idx < couple_config->num_components,
    "ERROR(%s:%d:%s): invalid component_idx", __FILE__, line, routine_name)
}

static void check_grid_idx(
  struct yac_couple_config * couple_config, size_t grid_idx,
  char const * routine_name, int line) {

  YAC_ASSERT_F(
    grid_idx < couple_config->num_grids,
    "ERROR(%s:%d:%s): invalid grid_idx", __FILE__, line, routine_name)
}

static size_t yac_couple_config_component_add_field_(
  struct yac_couple_config * couple_config,
  size_t comp_idx, size_t grid_idx, char const * name,
  char const * timestep, size_t collection_size) {

  check_component_idx(
    couple_config, comp_idx,
    "yac_couple_config_component_add_field_", __LINE__);
  check_grid_idx(
    couple_config, grid_idx,
    "yac_couple_config_component_add_field_", __LINE__);

  // check whether the field already exists
  struct yac_couple_config_component * component =
    couple_config->components + comp_idx;
  for (size_t i = 0; i < component->num_fields; i++) {
    if((strcmp(component->fields[i].name, name) == 0) &&
       (component->fields[i].grid_idx == grid_idx)) {
      // if no timestep is defined for the field
      if (!component->fields[i].timestep && timestep)
        component->fields[i].timestep = xstrdup(timestep);
      // if no collection size is defined for the field
      if (component->fields[i].collection_size == SIZE_MAX)
        component->fields[i].collection_size = collection_size;
      YAC_ASSERT_F(
        !timestep ||
        !strcmp(timestep, component->fields[i].timestep),
        "ERROR(yac_couple_config_component_add_field): "
        "inconsistent timestep definition (\"%s\" != \"%s\")",
        timestep, component->fields[i].timestep);
      YAC_ASSERT_F(
        collection_size == SIZE_MAX ||
        collection_size == component->fields[i].collection_size,
        "ERROR(yac_couple_config_component_add_field): "
        "inconsistent collection_size definition (%zu != %zu)",
        collection_size, component->fields[i].collection_size);
      return i;
    }
  }

  size_t field_idx = component->num_fields;
  component->num_fields++;

  component->fields =
    xrealloc(
      component->fields,
      component->num_fields *
      sizeof(*(component->fields)));
  struct yac_couple_config_field * field =
    component->fields + field_idx;

  yac_couple_config_field_init(
    field, xstrdup(name), grid_idx,
    timestep ? xstrdup(timestep) : NULL, collection_size);

  return field_idx;
}

void yac_couple_config_component_add_field(
  struct yac_couple_config * couple_config, const char* component_name,
    const char* grid_name, const char* name, char const * timestep,
    size_t collection_size) {

  yac_couple_config_component_add_field_(
    couple_config,
    yac_couple_config_get_component_idx(couple_config, component_name),
    yac_couple_config_get_grid_idx(couple_config, grid_name),
    name, timestep, collection_size);
}

size_t yac_couple_config_get_num_couples(
  struct yac_couple_config * couple_config) {

  return couple_config->num_couples;
}

int yac_couple_config_get_missing_definition_is_fatal(
  struct yac_couple_config * couple_config) {

  switch(couple_config->missing_definition_is_fatal) {
    case(FLAG_FALSE): return 0;
    case(FLAG_TRUE): return 1;
    default:
    case(FLAG_UNSET): return MISSING_DEFINITION_IS_FATAL_DEFAULT_VALUE;
  }
}

void yac_couple_config_set_missing_definition_is_fatal(
  struct yac_couple_config * couple_config,
  int missing_definition_is_fatal) {

  enum flag_value user_value =
    (missing_definition_is_fatal != 0)?FLAG_TRUE:FLAG_FALSE;

  YAC_ASSERT_F(
    (couple_config->missing_definition_is_fatal == FLAG_UNSET) ||
    (couple_config->missing_definition_is_fatal == user_value),
    "ERROR(yac_couple_config_set_missing_definition_is_fatal): "
    "inconsistent setting of \"missing_definition_is_fatal\"-flag "
    "(old: %s new: %s)",
    (couple_config->missing_definition_is_fatal == FLAG_TRUE)?"TRUE":"FALSE",
    (user_value == FLAG_TRUE)?"TRUE":"FALSE");

  couple_config->missing_definition_is_fatal = user_value;
}

static void check_couple_idx(
  struct yac_couple_config * couple_config, size_t couple_idx,
  char const * routine_name, int line) {

  YAC_ASSERT_F(
    couple_idx < couple_config->num_couples,
    "ERROR(%s:%d:%s): invalid couple_idx", __FILE__, line, routine_name);
}

size_t yac_couple_config_get_num_couple_fields(
  struct yac_couple_config * couple_config, size_t couple_idx) {

  check_couple_idx(
    couple_config, couple_idx, "yac_couple_config_get_num_couple_fields",
    __LINE__);

  return couple_config->couples[couple_idx].num_field_couples;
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

size_t yac_couple_config_get_num_fields(
  struct yac_couple_config * couple_config, size_t component_idx) {
  check_component_idx(couple_config, component_idx,
    "yac_couple_config_get_num_fields", __LINE__);
  return couple_config->components[component_idx].num_fields;
}

size_t yac_couple_config_get_component_idx(
  struct yac_couple_config * couple_config, char const * component_name) {

  size_t component_idx = SIZE_MAX;
  for (size_t i = 0; (i < couple_config->num_components) &&
                     (component_idx == SIZE_MAX); ++i)
    if (!strcmp(couple_config->components[i].name, component_name))
      component_idx = i;

  YAC_ASSERT_F(
    component_idx != SIZE_MAX,
    "ERROR(yac_couple_config_get_component_idx): "
    "Component \"%s\" not found in coupling configuration",
    component_name);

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

size_t yac_couple_config_get_field_idx(
  struct yac_couple_config * couple_config, size_t component_idx,
    size_t grid_idx, char const * field_name) {
  check_component_idx(
    couple_config, component_idx,
    "yac_couple_config_get_component_name", __LINE__);

  struct yac_couple_config_component * component =
    couple_config->components + component_idx;

  return yac_couple_config_component_get_field_idx(
    component, grid_idx, field_name);
}

char const * yac_couple_config_get_component_name(
  struct yac_couple_config * couple_config, size_t component_idx) {

  check_component_idx(
    couple_config, component_idx,
    "yac_couple_config_get_component_name", __LINE__);

  return couple_config->components[component_idx].name;
}

static void check_field_idx(
  struct yac_couple_config * couple_config, size_t component_idx,
  size_t field_idx, char const * routine_name, int line) {

  check_component_idx(
    couple_config, component_idx, routine_name, __LINE__);

  YAC_ASSERT_F(
    field_idx <
      couple_config->components[component_idx].num_fields,
    "ERROR(%s:%d:%s): invalid field_idx", __FILE__,
    line, routine_name)
}

char const * yac_couple_config_get_field_grid_name(
  struct yac_couple_config * couple_config, size_t component_idx,
  size_t field_idx) {

  check_field_idx(
    couple_config, component_idx, field_idx,
    "yac_couple_config_get_field_grid_name", __LINE__);

  return
    couple_config->grids[
      couple_config->
        components[component_idx].
        fields[field_idx].grid_idx].name;
}

char const * yac_couple_config_get_field_name(
  struct yac_couple_config * couple_config, size_t component_idx,
  size_t field_idx) {

  check_field_idx(
    couple_config, component_idx, field_idx,
    "yac_couple_config_get_field_name", __LINE__);

  return
      couple_config->
        components[component_idx].
        fields[field_idx].name;
}

char const * yac_couple_config_get_field_timestep(
  struct yac_couple_config * couple_config,
  char const * component_name, char const * grid_name,
  char const * field_name) {

  size_t component_idx =
    yac_couple_config_get_component_idx(couple_config, component_name);
  size_t grid_idx =
    yac_couple_config_get_grid_idx(couple_config, grid_name);
  size_t field_idx =
    yac_couple_config_get_field_idx(
      couple_config, component_idx, grid_idx, field_name);

  struct yac_couple_config_field * field =
    couple_config->components[component_idx].fields +
    field_idx;

  return field->timestep;
}

/**
 * Check if a couple contains given component as source or target.
 */
static int yac_couple_config_couple_has_component(
  struct yac_couple_config_couple * couple, size_t component_idx) {
    return (couple->component_indices[0] == component_idx) ||
           (couple->component_indices[1] == component_idx);
}

int yac_couple_config_get_field_role(
  struct yac_couple_config * couple_config,
  char const * component_name, char const * grid_name,
  char const * field_name) {

  size_t const component_idx =
    yac_couple_config_get_component_idx(couple_config, component_name);

  // TODO: remove grid_name? Currently unused. But is this correct?
  UNUSED(grid_name);

  int field_role = YAC_EXCHANGE_TYPE_NONE;

  size_t nbr_couples = couple_config->num_couples;

  for(size_t couple_idx = 0;
      (couple_idx<nbr_couples) && (field_role == YAC_EXCHANGE_TYPE_NONE);
      ++couple_idx)
  {
    struct yac_couple_config_couple * couple = couple_config->couples + couple_idx;

    const int couple_has_component = yac_couple_config_couple_has_component(
      couple, component_idx);

    if(couple_has_component) {
      size_t nbr_field_couples = couple->num_field_couples;
      for(
        size_t field_couple_idx = 0;
        (field_couple_idx < nbr_field_couples) &&
          (field_role == YAC_EXCHANGE_TYPE_NONE);
        ++field_couple_idx)
      {
          struct yac_couple_config_field_couple * field_couple =
          couple->field_couples + field_couple_idx;

          field_role = yac_couple_config_field_couple_get_field_role(
            couple_config, field_couple, field_name, component_name
          );
      }
    }
  }

  return field_role;
}

int yac_couple_config_field_is_valid(
  struct yac_couple_config * couple_config,
  size_t component_idx, size_t field_idx) {

  check_component_idx(
    couple_config, component_idx,
      "yac_couple_config_field_is_valid", __LINE__);
  check_field_idx(
    couple_config, component_idx, field_idx,
      "yac_couple_config_field_is_valid", __LINE__);

  struct yac_couple_config_field * field =
    couple_config->components[component_idx].fields +
    field_idx;

  return (field->collection_size != SIZE_MAX) &&
         (field->timestep != NULL);
}

static void check_field_couple_idx(
  struct yac_couple_config * couple_config, size_t couple_idx,
  size_t field_couple_idx, char const * routine_name, int line) {

  check_couple_idx(couple_config, couple_idx, routine_name, __LINE__);

  YAC_ASSERT_F(
    field_couple_idx <
      couple_config->couples[couple_idx].num_field_couples,
    "ERROR(%s:%d:%s): invalid field_couple_idx",
    __FILE__, line, routine_name)
}

struct yac_interp_stack_config * yac_couple_config_get_interp_stack(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_interp_stack", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].interp_stack;
}

void yac_couple_config_get_field_grid_names(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx,
  char const ** src_grid_name, char const ** tgt_grid_name) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_field_grid_names", __LINE__);

  size_t src_component_idx =
    couple_config->couples[couple_idx].
      field_couples[field_couple_idx].
        source.component_idx;
  size_t src_field_idx =
    couple_config->couples[couple_idx].
      field_couples[field_couple_idx].
        source.field_idx;

  size_t tgt_component_idx =
    couple_config->couples[couple_idx].
      field_couples[field_couple_idx].
        target.component_idx;
  size_t tgt_field_idx =
    couple_config->couples[couple_idx].
      field_couples[field_couple_idx].
        target.field_idx;

  *src_grid_name =
    couple_config->grids[
      couple_config->components[src_component_idx].
        fields[src_field_idx].grid_idx].name;
  *tgt_grid_name =
    couple_config->grids[
      couple_config->components[tgt_component_idx].
        fields[tgt_field_idx].grid_idx].name;
}

void yac_couple_config_field_enable_frac_mask(
  struct yac_couple_config * couple_config,
  char const * comp_name, char const * grid_name, char const * field_name,
  double frac_mask_fallback_value) {

  YAC_ASSERT_F(
    YAC_FRAC_MASK_VALUE_IS_VALID(frac_mask_fallback_value),
    "ERROR(yac_couple_config_field_enable_frac_mask): "
    "\"%lf\" is not a valid fractional mask fallback value "
    "(component: \"%s\" grid: \"%s\" field \"%s\")",
    frac_mask_fallback_value, comp_name, grid_name, field_name);

  struct yac_couple_config_field * field =
    yac_couple_config_get_field(
      couple_config, comp_name, grid_name, field_name);

  double old_frac_mask_fallback_value =
    field->frac_mask_fallback_value;

  // (use memcmp for comparison, because it can be nan)
  YAC_ASSERT_F(
    !YAC_FRAC_MASK_VALUE_IS_VALID(old_frac_mask_fallback_value) ||
    !memcmp(
      &old_frac_mask_fallback_value, &frac_mask_fallback_value,
      sizeof(frac_mask_fallback_value)),
    "ERROR(yac_couple_config_field_enable_frac_mask): "
    "fractional mask fallback value was already set:\n"
    "\told value \"%lf\" new value \"%lf\" "
    "(component: \"%s\" grid: \"%s\" field \"%s\")",
    old_frac_mask_fallback_value, frac_mask_fallback_value,
    comp_name, grid_name, field_name);

  field->frac_mask_fallback_value = frac_mask_fallback_value;
}

double yac_couple_config_get_frac_mask_fallback_value(
  struct yac_couple_config * couple_config,
  char const * component_name, char const * grid_name,
  char const * field_name) {

  struct yac_couple_config_field * field =
    yac_couple_config_get_field(
      couple_config, component_name, grid_name, field_name);

  YAC_ASSERT_F(
    YAC_FRAC_MASK_VALUE_IS_SET(field->frac_mask_fallback_value),
    "ERROR(yac_couple_config_get_frac_mask_fallback_value): "
    "no valid fractional mask fallback value defined "
    "(component: \"%s\" grid: \"%s\" field \"%s\")",
    component_name, grid_name, field->name);

  return field->frac_mask_fallback_value;
}

size_t yac_couple_config_get_field_collection_size(
  struct yac_couple_config * couple_config,
  char const * component_name, char const * grid_name,
  char const * field_name) {

  struct yac_couple_config_field * field =
    yac_couple_config_get_field(
      couple_config, component_name, grid_name, field_name);

  return field->collection_size;
}

void yac_couple_config_get_field_couple_component_names(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx,
  char const ** src_component_name, char const ** tgt_component_name) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_field_couple_component_names", __LINE__);

  struct yac_couple_config_field_couple * field_couple =
    couple_config->couples[couple_idx].field_couples + field_couple_idx;

  struct yac_couple_config_component * src_component =
    yac_couple_config_field_couple_get_source_component(
      couple_config, field_couple);
  struct yac_couple_config_component * tgt_component =
    yac_couple_config_field_couple_get_target_component(
      couple_config, field_couple);

  *src_component_name = src_component->name;
  *tgt_component_name = tgt_component->name;
}

void yac_couple_config_get_field_names(
  struct yac_couple_config * couple_config,
    size_t couple_idx, size_t field_couple_idx,
    char const ** src_field_name, const char ** tgt_field_name) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_field_names", __LINE__);

  struct yac_couple_config_field_couple * field_couple =
    couple_config->couples[couple_idx].field_couples + field_couple_idx;

  struct yac_couple_config_field * src_field =
    yac_couple_config_field_couple_get_source_field(
      couple_config, field_couple);
  struct yac_couple_config_field * tgt_field =
    yac_couple_config_field_couple_get_target_field(
      couple_config, field_couple);

  *src_field_name = src_field->name;
  *tgt_field_name = tgt_field->name;
}

int yac_couple_config_mapping_on_source(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_mapping_on_source", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          mapping_on_source;
}

int yac_couple_config_get_source_lag(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_source_lag", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          source.lag;
}

int yac_couple_config_get_target_lag(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_target_lag", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          target.lag;
}

char const * yac_couple_config_get_coupling_period(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_coupling_period", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          coupling_period;
}

char const * yac_couple_config_get_source_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_source_timestep", __LINE__);

  struct yac_couple_config_field_couple * field_couple =
    couple_config->couples[couple_idx].field_couples + field_couple_idx;

  struct yac_couple_config_field * source_field =
    yac_couple_config_field_couple_get_source_field(
      couple_config, field_couple);

  struct yac_couple_config_component * source_component =
    yac_couple_config_field_couple_get_source_component(
      couple_config, field_couple);

  char const * timestep = source_field->timestep;

  YAC_ASSERT_F(
    timestep,
    "ERROR(yac_couple_config_get_source_timestep): "
    "no valid timestep defined (component: \"%s\" field \"%s\")",
    source_component->name, source_field->name);

  return timestep;
}

char const * yac_couple_config_get_target_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_target_timestep", __LINE__);

  struct yac_couple_config_field_couple * field_couple =
    couple_config->couples[couple_idx].field_couples + field_couple_idx;

  struct yac_couple_config_field * target_field =
    yac_couple_config_field_couple_get_target_field(
      couple_config, field_couple);

  struct yac_couple_config_component * target_component =
    yac_couple_config_field_couple_get_target_component(
      couple_config, field_couple);

  char const * timestep = target_field->timestep;

  YAC_ASSERT_F(
    timestep,
    "ERROR(yac_couple_config_get_target_timestep): "
    "no valid timestep defined (component: \"%s\" field \"%s\")",
    target_component->name, target_field->name);

  return timestep;
}

enum yac_reduction_type yac_couple_config_get_coupling_period_operation(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_coupling_period_operation", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          coupling_period_operation;
}

static void set_datetime(
  char const * type_datetime, struct _datetime ** old, char const * str_new) {

  if ((str_new == NULL) || (strlen(str_new) == 0)) return;

  YAC_ASSERT(
    yac_cget_calendar() != YAC_CALENDAR_NOT_SET,
    "ERROR(set_datetime): calendar has not yet been set");

  struct _datetime * new = newDateTime(str_new);

  YAC_ASSERT_F(
    new != NULL,
    "ERROR(set_datetime): failed to parse datetime \"%s\"", str_new);

  char old_datetime_buffer[MAX_DATETIME_STR_LEN],
       new_datetime_buffer[MAX_DATETIME_STR_LEN];

  YAC_ASSERT_F(
    (*old == NULL) || (equal_to == compareDatetime(*old, new)),
    "ERROR(set_datetime): inconsistent %s datetime "
    "(old: \"%s\" new: \"%s\")", type_datetime,
    datetimeToString(*old, old_datetime_buffer),
    datetimeToString(new, new_datetime_buffer));

  deallocateDateTime(*old);

  *old = new;
}

void yac_couple_config_set_datetime(
  struct yac_couple_config * couple_config,
  char const * start, char const * end) {

  set_datetime("start", &(couple_config->start_datetime), start);
  set_datetime("end", &(couple_config->end_datetime), end);
}

char * yac_couple_config_get_start_datetime(
  struct yac_couple_config * couple_config) {

  YAC_ASSERT(couple_config->start_datetime,
    "ERROR(yac_couple_config_get_start_datetime): "
    "start_datetime not yet defined");

  char datetime_buffer[MAX_DATETIME_STR_LEN];

  return
    xstrdup(datetimeToString(couple_config->start_datetime, datetime_buffer));
}

char * yac_couple_config_get_end_datetime(
  struct yac_couple_config * couple_config) {

  YAC_ASSERT(couple_config->end_datetime,
    "ERROR(yac_couple_config_get_end_datetime): "
    "end_datetime not yet defined");

  char datetime_buffer[MAX_DATETIME_STR_LEN];

  return
    xstrdup(datetimeToString(couple_config->end_datetime, datetime_buffer));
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
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_enforce_write_weight_file", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          enforce_write_weight_file;
}

char const * yac_couple_config_get_weight_file_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_weight_file_name", __LINE__);

  static char dummy[] = "\0";
  char const * weight_file_name =
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          weight_file_name;

  return (weight_file_name != NULL)?weight_file_name:dummy;
}

enum yac_weight_file_on_existing yac_couple_config_get_weight_file_on_existing(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_weight_file_on_existing", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          weight_file_on_existing;
}

double yac_couple_config_get_scale_factor(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_scale_factor", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          scale_factor;
}

double yac_couple_config_get_scale_summand(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_scale_summand", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          scale_summand;
}

void yac_couple_config_get_src_mask_names(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx,
  char const * const ** mask_names, size_t * num_mask_names) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_src_mask_names", __LINE__);

  *mask_names =
    (char const * const *)(
      couple_config->
        couples[couple_idx].
          field_couples[field_couple_idx].
            src_mask_names);
  *num_mask_names =
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          num_src_mask_names;
}

char const * yac_couple_config_get_tgt_mask_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_tgt_mask_name", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          tgt_mask_name;
}

char const * yac_couple_config_get_yaxt_exchanger_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_yaxt_exchanger_name", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          yaxt_exchanger_name;
}

struct yac_collection_selection const *
  yac_couple_config_get_collection_selection(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_collection_selection", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          collection_selection;
}

int yac_couple_config_get_use_raw_exchange(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_use_raw_exchange", __LINE__);

  return
    couple_config->
      couples[couple_idx].
        field_couples[field_couple_idx].
          use_raw_exchange;
}

int yac_couple_config_contains_grid_name(
  struct yac_couple_config * couple_config, char const * grid_name) {

  for (size_t grid_idx = 0; grid_idx < couple_config->num_grids;
       ++grid_idx)
    if (!strcmp(couple_config->grids[grid_idx].name, grid_name))
      return 1;
  return 0;
}

void yac_couple_config_def_couple(
  struct yac_couple_config * couple_config,
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
  char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
  char const * coupling_period, int time_reduction,
  struct yac_interp_stack_config * interp_stack, int src_lag, int tgt_lag,
  const char* weight_file_name, int weight_file_on_existing,
  int mapping_on_source, double scale_factor, double scale_summand,
  size_t num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name, char const * yaxt_exchanger_name,
  struct yac_collection_selection const * collection_selection,
  int use_raw_exchange) {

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
    (time_reduction == TIME_NONE) ||
    (time_reduction == TIME_ACCUMULATE) ||
    (time_reduction == TIME_AVERAGE) ||
    (time_reduction == TIME_MINIMUM) ||
    (time_reduction == TIME_MAXIMUM),
    "ERROR(yac_couple_config_def_couple): invalid parameter: time_reduction");
  YAC_ASSERT_F(isnormal(scale_factor),
    "ERROR(yac_couple_config_def_couple): \"%lf\" is not a valid scale factor",
    scale_factor);
  YAC_ASSERT_F(isnormal(scale_summand) || (scale_summand == 0.0),
    "ERROR(yac_couple_config_def_couple): \"%lf\" is not a valid scale summand",
    scale_summand);
  YAC_ASSERT(
    (collection_selection == NULL) ||
    (yac_collection_selection_get_collection_size(collection_selection) > 0),
    "ERROR(yac_couple_config_def_couple): invalid collection selection "
    "(size has to be > 0, if provided)");
  YAC_ASSERT(
    (weight_file_on_existing == YAC_WEIGHT_FILE_ERROR) ||
    (weight_file_on_existing == YAC_WEIGHT_FILE_KEEP) ||
    (weight_file_on_existing == YAC_WEIGHT_FILE_OVERWRITE),
    "ERROR(yac_couple_config_def_couple): invalid parameter: weight_file_on_existing");

  // get component indices
  size_t src_comp_idx =
    yac_couple_config_add_component_(couple_config, src_comp_name);
  size_t tgt_comp_idx =
    yac_couple_config_add_component_(couple_config, tgt_comp_name);
  size_t src_grid_idx =
    yac_couple_config_add_grid_(couple_config, src_grid_name);
  size_t tgt_grid_idx =
    yac_couple_config_add_grid_(couple_config, tgt_grid_name);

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

  // create if couple does not exists
  if(!couple){
    couple_config->couples =
      xrealloc(
        couple_config->couples,
        (couple_config->num_couples + 1) * sizeof(*couple_config->couples));
    couple = &couple_config->couples[couple_config->num_couples];
    couple_config->num_couples++;
    couple->component_indices[0] = component_indices[0];
    couple->component_indices[1] = component_indices[1];
    couple->num_field_couples = 0;
    couple->field_couples = NULL;
  }

  // get field indices
  size_t src_field_idx =
    yac_couple_config_component_add_field_(
      couple_config, src_comp_idx, src_grid_idx,
      src_field_name, NULL, SIZE_MAX);
  size_t tgt_field_idx =
    yac_couple_config_component_add_field_(
      couple_config, tgt_comp_idx, tgt_grid_idx,
      tgt_field_name, NULL, SIZE_MAX);

  struct yac_couple_config_field_couple field_couple;
  field_couple.source.component_idx = src_comp_idx;
  field_couple.source.field_idx = src_field_idx;
  field_couple.source.lag = src_lag;
  field_couple.target.component_idx = tgt_comp_idx;
  field_couple.target.field_idx = tgt_field_idx;
  field_couple.target.lag = tgt_lag;
  field_couple.coupling_period = xstrdup(coupling_period);
  field_couple.coupling_period_operation =
    (enum yac_reduction_type)time_reduction;
  field_couple.interp_stack = yac_interp_stack_config_copy(interp_stack);
  field_couple.mapping_on_source = mapping_on_source;
  field_couple.weight_file_name =
    weight_file_name?xstrdup(weight_file_name):NULL;
  field_couple.scale_factor = scale_factor;
  field_couple.scale_summand = scale_summand;
  field_couple.enforce_write_weight_file = weight_file_name != NULL;
  field_couple.weight_file_on_existing =
    (enum yac_weight_file_on_existing)weight_file_on_existing;
  field_couple.num_src_mask_names = num_src_mask_names;
  if (num_src_mask_names > 0) {
    field_couple.src_mask_names =
      xmalloc(num_src_mask_names * sizeof(*src_mask_names));
    for (size_t i = 0; i < num_src_mask_names; ++i)
      field_couple.src_mask_names[i] = xstrdup(src_mask_names[i]);
  } else {
    field_couple.src_mask_names = NULL;
  }
  field_couple.tgt_mask_name = string_dup(tgt_mask_name);
  field_couple.yaxt_exchanger_name = string_dup(yaxt_exchanger_name);
  field_couple.collection_selection =
    yac_collection_selection_copy(collection_selection);
  field_couple.use_raw_exchange = use_raw_exchange != 0;

  // check if field_couple exists
  int found_flag = 0;
  for(size_t i = 0; (i < couple->num_field_couples) && !found_flag; ++i) {
    if (!yac_couple_config_field_couple_vtable().compare(
           couple->field_couples + i, &field_couple)) {
      yac_couple_config_field_couple_vtable().merge(
        couple->field_couples + i, &field_couple, MPI_COMM_SELF);
      yac_couple_config_field_couple_vtable().free_data(&field_couple);
      found_flag = 1;
    }
  }

  if (!found_flag) {
    couple->field_couples = xrealloc(couple->field_couples,
      (couple->num_field_couples + 1) * sizeof(*couple->field_couples));
    couple->field_couples[couple->num_field_couples] = field_couple;
    couple->num_field_couples++;
  }
}

static void couple_config_sync_datetime(
  char const * type_datetime, struct _datetime ** datetime, MPI_Comm comm) {

  // convert datetime to string
  char datetime_buffer[MAX_DATETIME_STR_LEN];
  char * str_datetime = datetimeToString(*datetime, datetime_buffer);

  // copy from static to dynamic memory
  if (str_datetime != NULL) str_datetime = xstrdup(str_datetime);

  // delete old datetime
  deallocateDateTime(*datetime);

  // synchronize datetime string across processes
  couple_config_sync_string(type_datetime, &str_datetime, comm);

  // convert datetime string to _datetime struct
  *datetime = newDateTime(str_datetime);

  free(str_datetime);
}

static void couple_config_sync_time(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  couple_config_sync_calendar(comm);
  couple_config_sync_datetime(
    "start_datetime", &(couple_config->start_datetime), comm);
  couple_config_sync_datetime(
    "end_datetime", &(couple_config->end_datetime), comm);
}

static void merge_grids(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  size_t* old_to_new_idx;
  void * p_grids = couple_config->grids;
  struct yac_dist_merge_vtable vtable = yac_couple_config_grid_vtable();
  yac_dist_merge(
    &couple_config->num_grids, &p_grids,
      sizeof(couple_config->grids[0]),
      comm, &vtable, &old_to_new_idx);
  couple_config->grids = p_grids;

  // set new grid_idx in fields
  for(size_t comp_idx = 0; comp_idx < couple_config->num_components;
      ++comp_idx) {
    struct yac_couple_config_component * component =
      couple_config->components + comp_idx;
    for(size_t field_idx = 0; field_idx < component->num_fields; ++field_idx)
      component->fields[field_idx].grid_idx =
        old_to_new_idx[component->fields[field_idx].grid_idx];
  }

  free(old_to_new_idx);
}

static void merge_fields(
  struct yac_couple_config * couple_config, size_t comp_idx, MPI_Comm comm) {

  struct yac_couple_config_component * component =
    couple_config->components + comp_idx;

  size_t* old_to_new_idx;
  void * p_fields = component->fields;
  struct yac_dist_merge_vtable vtable = yac_couple_config_field_vtable();
  yac_dist_merge(
    &component->num_fields, &p_fields,
    sizeof(component->fields[0]),
    comm, &vtable, &old_to_new_idx);
  component->fields = p_fields;

  // set new field_idx in all field_couples
  for(size_t couple_idx = 0; couple_idx < couple_config->num_couples;
      ++couple_idx) {
    struct yac_couple_config_couple * couple =
      couple_config->couples + couple_idx;
    for(size_t field_couple_idx = 0;
        field_couple_idx < couple->num_field_couples; ++field_couple_idx){
      struct yac_couple_config_field_couple * field_couple =
        couple->field_couples + field_couple_idx;
      if(field_couple->source.component_idx == comp_idx)
        field_couple->source.field_idx =
          old_to_new_idx[field_couple->source.field_idx];
      if(field_couple->target.component_idx == comp_idx)
        field_couple->target.field_idx =
          old_to_new_idx[field_couple->target.field_idx];
    }
  }

  free(old_to_new_idx);
}

static void merge_components(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  // distribute and merge basic component information while keeping the
  // individual fields
  size_t* old_to_new_idx;
  void * p_components = couple_config->components;
  struct yac_dist_merge_vtable vtable = yac_couple_config_component_vtable();

  yac_dist_merge(
    &couple_config->num_components, &p_components,
      sizeof(couple_config->components[0]),
      comm, &vtable, &old_to_new_idx);
  couple_config->components = p_components;

  // set new component_idx in couples
  for(size_t couple_idx = 0; couple_idx < couple_config->num_couples;
      ++couple_idx) {
    struct yac_couple_config_couple * couple =
      couple_config->couples + couple_idx;
    couple->component_indices[0] = old_to_new_idx[couple->component_indices[0]];
    couple->component_indices[1] = old_to_new_idx[couple->component_indices[1]];
    if (couple->component_indices[1] < couple->component_indices[0]) {
      size_t temp_component_index = couple->component_indices[0];
      couple->component_indices[0] = couple->component_indices[1];
      couple->component_indices[1] = temp_component_index;
    }
    for(size_t field_couple_idx = 0;
        field_couple_idx < couple->num_field_couples; ++field_couple_idx) {
      couple->field_couples[field_couple_idx].source.component_idx =
        old_to_new_idx[
          couple->field_couples[field_couple_idx].source.component_idx];
      couple->field_couples[field_couple_idx].target.component_idx =
        old_to_new_idx[
          couple->field_couples[field_couple_idx].target.component_idx];
    }
  }
  free(old_to_new_idx);

  // merge the fields of each component
  for (size_t comp_idx = 0; comp_idx < couple_config->num_components; ++comp_idx)
    merge_fields(couple_config, comp_idx, comm);
}

static void merge_couples(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  // distribute and merge basic couple information while keeping the
  // individual field couples
  void * p_couples = couple_config->couples;
  struct yac_dist_merge_vtable vtable = yac_couple_config_couple_vtable();

  yac_dist_merge(
    &couple_config->num_couples, &p_couples,
    sizeof(couple_config->couples[0]),
    comm, &vtable, NULL);
  couple_config->couples = p_couples;
}

static void merge_config_output(
  struct yac_couple_config * couple_config, MPI_Comm comm) {

  // distribute and merge basic couple information while keeping the
  // individual field couples
  void * p_config_outputs = couple_config->config_outputs;
  struct yac_dist_merge_vtable vtable =
    yac_couple_config_config_output_vtable();

  yac_dist_merge(
    &couple_config->num_config_outputs, &p_config_outputs,
    sizeof(couple_config->config_outputs[0]),
    comm, &vtable, NULL);
  couple_config->config_outputs = p_config_outputs;
}

void yac_couple_config_sync(
  struct yac_couple_config * couple_config, MPI_Comm comm,
  char const * output_ref){

  // sync time stuff
  couple_config_sync_time(couple_config, comm);

  merge_config_output(couple_config, comm);
  merge_grids(couple_config, comm);
  merge_components(couple_config, comm);
  merge_couples(couple_config, comm);

  couple_config_sync_flag_value(
    "missing_definition_is_fatal",
    &(couple_config->missing_definition_is_fatal), comm);

  struct yac_couple_config_config_output * config_output = NULL;
  if (output_ref != NULL)
    for (size_t i = 0; (i < couple_config->num_config_outputs) &&
         (config_output == NULL); ++i)
      if (!strcmp(output_ref, couple_config->config_outputs[i].ref))
        config_output = couple_config->config_outputs + i;

  if (config_output != NULL) {

    int rank;
    MPI_Comm_rank(comm, &rank);

    // rank 0 writes the coupling configuration to file
    if (rank == 0) {

      FILE * config_file = fopen(config_output->name, "w");

      YAC_ASSERT_F(
        config_file != NULL,
        "ERROR(yac_couple_config_sync): "
        "failed to create coupling configuration file \"%s\" (%s)",
        config_output->name, strerror(errno));

      YAC_ASSERT_F(
        (config_output->type == YAC_TEXT_FILETYPE_YAML) ||
        (config_output->type == YAC_TEXT_FILETYPE_JSON),
        "ERROR(yac_couple_config_sync): "
        "invalid coupling configuration filetype (type = %d)",
        config_output->type);

      int emit_flags;
      switch(config_output->type) {
        default:
        case(YAC_TEXT_FILETYPE_YAML):
          emit_flags = YAC_YAML_EMITTER_DEFAULT;
          break;
        case(YAC_TEXT_FILETYPE_JSON):
          emit_flags = YAC_YAML_EMITTER_JSON;
          break;
      }

      enum flag_value include_definitions = FLAG_FALSE; // default value
      if (config_output->include_definitions != FLAG_UNSET)
        include_definitions = config_output->include_definitions;
      char * str_couple_config =
        yac_yaml_emit_coupling(
          couple_config, emit_flags, (int)include_definitions);

      fputs(str_couple_config, config_file);
      free(str_couple_config);
      fclose(config_file);
    }
    yac_mpi_call(MPI_Barrier(comm), comm);
  }
}

void yac_couple_config_set_config_output_filename(
  struct yac_couple_config * couple_config,
  char const * filename, enum yac_text_filetype filetype, char const * ref,
  int include_definitions) {

  YAC_ASSERT(
    filename != NULL,
    "ERROR(yac_couple_config_set_config_output_filename): filename is NULL");

  YAC_ASSERT_F(
    (filetype == YAC_TEXT_FILETYPE_YAML) ||
    (filetype == YAC_TEXT_FILETYPE_JSON),
    "ERROR(yac_couple_config_set_config_output_filename): "
    "invalid output configuration filetype (type = %d)",
    (int)filetype);

  YAC_ASSERT(
    ref != NULL,
    "ERROR(yac_couple_config_set_config_output_filename): ref is NULL");

  // check whether there already exists a config output with the same reference
  for (size_t i = 0; i < couple_config->num_config_outputs; ++i) {
    if (!strcmp(couple_config->config_outputs[i].ref, ref)) {
      YAC_ASSERT_F(
        !strcmp(couple_config->config_outputs[i].name, filename) &&
        couple_config->config_outputs[i].type == filetype,
        "ERROR(yac_couple_config_set_config_output_filename): "
        "an filename has already been set for reference "
        "(ref \"%s\" curr filename \"%s\" filetype %d; "
        "new filename \"%s\" filetype %d",
        ref, couple_config->config_outputs[i].name,
        couple_config->config_outputs[i].type, filename, filetype);
      return;
    }
  }

  couple_config->config_outputs =
    xrealloc(
      couple_config->config_outputs,
      (couple_config->num_config_outputs + 1) *
      sizeof(*(couple_config->config_outputs)));

  couple_config->config_outputs[
    couple_config->num_config_outputs].name = xstrdup(filename);
  couple_config->config_outputs[
    couple_config->num_config_outputs].type = filetype;
  couple_config->config_outputs[
    couple_config->num_config_outputs].ref = xstrdup(ref);
  couple_config->config_outputs[
    couple_config->num_config_outputs].include_definitions =
      (enum flag_value)(include_definitions != 0);
  couple_config->num_config_outputs++;
}

void yac_couple_config_get_field_source(
  struct yac_couple_config * couple_config,
  char const * tgt_component_name, char const * tgt_grid_name,
  char const * tgt_field_name, char const ** src_component_name,
  char const ** src_grid_name, char const ** src_field_name) {

  size_t tgt_comp_idx =
    yac_couple_config_get_component_idx(couple_config, tgt_component_name);
  size_t tgt_grid_idx =
    yac_couple_config_get_grid_idx(couple_config, tgt_grid_name);
  size_t tgt_field_idx =
    yac_couple_config_get_field_idx(
      couple_config, tgt_comp_idx, tgt_grid_idx, tgt_field_name);

  struct yac_couple_config_field_couple * field_couple = NULL;
  for (size_t couple_idx = 0; couple_idx < couple_config->num_couples;
       ++couple_idx) {

    struct yac_couple_config_couple * couple =
      couple_config->couples + couple_idx;

    if ((couple->component_indices[0] != tgt_comp_idx) &&
        (couple->component_indices[1] != tgt_comp_idx))
      continue;

    for (size_t temp_field_couple_idx = 0;
         temp_field_couple_idx < couple->num_field_couples;
         ++temp_field_couple_idx) {

      struct yac_couple_config_field_couple * temp_field_couple =
        couple->field_couples + temp_field_couple_idx;

      if ((temp_field_couple->target.component_idx == tgt_comp_idx) &&
          (temp_field_couple->target.field_idx == tgt_field_idx)) {

        YAC_ASSERT_F(
          field_couple == NULL,
          "ERROR(yac_couple_config_get_field_source): "
          "multiple couples with the same target field is not supported by "
          "this routine (target component: \"%s\" target grid: \"%s\""
          "target field: \"%s\")", tgt_component_name, tgt_grid_name,
          tgt_field_name);

        field_couple = temp_field_couple;
      }
    }
  }

  YAC_ASSERT_F(
    field_couple != NULL,
    "ERROR(yac_couple_config_get_field_source): "
    "provided field is not defined as a target in any coupling "
    "(target component: \"%s\" target grid: \"%s\" target field: \"%s\")",
    tgt_component_name, tgt_grid_name, tgt_field_name);

  struct yac_couple_config_component * src_component =
    couple_config->components + field_couple->source.component_idx;
  struct yac_couple_config_field * src_field =
    src_component->fields + field_couple->source.field_idx;
  struct yac_couple_config_grid * src_grid =
    couple_config->grids + src_field->grid_idx;

  *src_component_name = src_component->name;
  *src_grid_name = src_grid->name;
  *src_field_name = src_field->name;
}

struct yac_interpolation_gen_config *
  yac_couple_config_get_interpolation_gen_config(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t field_couple_idx) {

  check_field_couple_idx(
    couple_config, couple_idx, field_couple_idx,
    "yac_couple_config_get_interpolation_gen_config", __LINE__);

  struct yac_couple_config_couple * couple =
    &couple_config->couples[couple_idx];
  struct yac_couple_config_field_couple * field_couple =
    &couple->field_couples[field_couple_idx];

  struct yac_couple_config_component * src_comp =
    &couple_config->components[field_couple->source.component_idx];
  struct yac_couple_config_field * src_field =
    &src_comp->fields[field_couple->source.field_idx];
  struct yac_couple_config_grid * src_grid =
    &couple_config->grids[src_field->grid_idx];

  struct yac_couple_config_component * tgt_comp =
    &couple_config->components[field_couple->target.component_idx];
  struct yac_couple_config_field * tgt_field =
    &tgt_comp->fields[field_couple->target.field_idx];
  struct yac_couple_config_grid * tgt_grid =
    &couple_config->grids[tgt_field->grid_idx];

  // generate new interpolation generation configuration object
  struct yac_interpolation_gen_config * interp_gen_config =
    yac_interpolation_gen_config_new();

  // set reorder type
  yac_interpolation_gen_config_set_reorder(
    interp_gen_config,
    field_couple->mapping_on_source?YAC_MAPPING_ON_SRC:YAC_MAPPING_ON_TGT);

  // set fractional masking fallback value
  double frac_mask_fallback_value = src_field->frac_mask_fallback_value;
  YAC_ASSERT_F(
    YAC_FRAC_MASK_VALUE_IS_SET(frac_mask_fallback_value),
    "ERROR(yac_couple_config_get_interpolation_gen_config): "
    "no valid fractional mask fallback value defined "
    "(component: \"%s\" grid: \"%s\" field \"%s\")",
    src_comp->name, src_grid->name, src_field->name);
  // if it is not NO_VALUE
  if (YAC_FRAC_MASK_VALUE_IS_VALID(frac_mask_fallback_value)) {
    yac_interpolation_gen_config_set_frac_mask_fallback_value(
      interp_gen_config, frac_mask_fallback_value);
  }

  // set scaling factor, scaling summand, and yaxt exchanger name
  yac_interpolation_gen_config_set_scaling_factor(
    interp_gen_config, field_couple->scale_factor);
  yac_interpolation_gen_config_set_scaling_summand(
    interp_gen_config, field_couple->scale_summand);
  yac_interpolation_gen_config_set_yaxt_exchanger_name(
    interp_gen_config, field_couple->yaxt_exchanger_name);

  // get source and target field collection size
  size_t src_collection_size = src_field->collection_size;
  size_t tgt_collection_size = tgt_field->collection_size;

  // if the user provided a collection selection for the couple
  if (field_couple->collection_selection != NULL) {

    YAC_ASSERT_F(
      yac_collection_selection_get_collection_size(
        field_couple->collection_selection) == tgt_field->collection_size,
      "ERROR(yac_couple_config_get_interpolation_gen_config): "
      "target field collection size does not match size of provided "
      "collection selection: \n"
      "  source:\n"
      "    component name:  \"%s\"\n"
      "    grid name:       \"%s\"\n"
      "    field name:      \"%s\"\n"
      "    collection_size: %zu\n"
      "  target:\n"
      "    component name:  \"%s\"\n"
      "    grid name:       \"%s\"\n"
      "    field name:      \"%s\"\n"
      "    collection_size: %zu\n"
      "  collection selection:\n"
      "    size:            %zu\n"
      "    max_index:       %zu\n",
      src_comp->name, src_grid->name, src_field->name, src_collection_size,
      tgt_comp->name, tgt_grid->name, tgt_field->name, tgt_collection_size,
      yac_collection_selection_get_collection_size(
        field_couple->collection_selection),
      yac_collection_selection_get_max_index(
        field_couple->collection_selection));
    YAC_ASSERT_F(
      yac_collection_selection_get_max_index(
        field_couple->collection_selection) < src_field->collection_size,
      "ERROR(yac_couple_config_get_interpolation_gen_config): "
      "maximum index of provided collection selection exceeds source "
      "field collection size: \n"
      "  source:\n"
      "    component name:  \"%s\"\n"
      "    grid name:       \"%s\"\n"
      "    field name:      \"%s\"\n"
      "    collection_size: %zu\n"
      "  target:\n"
      "    component name:  \"%s\"\n"
      "    grid name:       \"%s\"\n"
      "    field name:      \"%s\"\n"
      "    collection_size: %zu\n"
      "  collection selection:\n"
      "    size:            %zu\n"
      "    max_index:       %zu\n",
      src_comp->name, src_grid->name, src_field->name, src_collection_size,
      tgt_comp->name, tgt_grid->name, tgt_field->name, tgt_collection_size,
      yac_collection_selection_get_collection_size(
        field_couple->collection_selection),
      yac_collection_selection_get_max_index(
        field_couple->collection_selection));

    yac_interpolation_gen_config_set_collection_selection(
      interp_gen_config, field_couple->collection_selection);

  } else { // no collection selection was provided by the user
    YAC_ASSERT_F(
      src_collection_size == tgt_collection_size,
      "ERROR(yac_couple_config_get_interpolation_gen_config): "
      "collection sizes do not match for coupled fields (%zu != %zu): \n"
      "  source:\n"
      "    component name: \"%s\"\n"
      "    grid name:      \"%s\"\n"
      "    field name:     \"%s\"\n"
      "  target:\n"
      "    component name: \"%s\"\n"
      "    grid name:      \"%s\"\n"
      "    field name:     \"%s\"\n",
      src_collection_size, tgt_collection_size,
      src_comp->name, src_grid->name, src_field->name,
      tgt_comp->name, tgt_grid->name, tgt_field->name);

    yac_interpolation_gen_config_set_collection_size(
      interp_gen_config, src_collection_size);
  }

  return interp_gen_config;
}
