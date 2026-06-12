// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdint.h>
#include <string.h>

#include "couple_config_internal.h"
#include "couple_config_component.h"
#include "couple_config_couple.h"
#include "couple_config_field.h"

#include "yac_mpi_common.h"
#include "yac_mpi_internal.h"
#include "dist_merge.h"
#include "utils_core.h"

static size_t yac_couple_config_component_get_pack_size(
  void * component_, MPI_Comm comm) {

  struct yac_couple_config_component * component =
    (struct yac_couple_config_component *)component_;

  return
    yac_string_get_pack_size(
      "yac_couple_config_component_get_pack_size",
      component->name, comm, 1);
}

static void yac_couple_config_component_pack(
  void * component_, void * buffer, int buffer_size,
  int * position, MPI_Comm comm) {

  struct yac_couple_config_component * component =
    (struct yac_couple_config_component *)component_;

  yac_string_pack(
    "yac_couple_config_component_pack", component->name,
    buffer, buffer_size, position, comm, 1);
}

static void yac_couple_config_component_unpack(
  void * buffer, int buffer_size, int * position, void * component_,
  MPI_Comm comm) {

  struct yac_couple_config_component * component =
    (struct yac_couple_config_component *)component_;

  component->name = yac_string_unpack(buffer, buffer_size, position, comm);
  component->metadata = NULL;
  component->num_fields = 0;
  component->fields = NULL;
}

static int yac_couple_config_component_compare(
  void const * a_, void const * b_) {
  struct yac_couple_config_component const * a = a_;
  struct yac_couple_config_component const * b = b_;
  YAC_ASSERT(a->name != NULL && b->name != NULL,
    "ERROR(yac_couple_config_component_compare): "
    "invalid name (NULL is not allowed)");
  return strcmp(a->name, b->name);
}

static void yac_couple_config_component_merge(
  void * a_, void * b_, MPI_Comm comm) {

  struct yac_couple_config_component * a = a_;
  struct yac_couple_config_component * b = b_;

  if (b) {
    a->num_fields = b->num_fields;
    a->fields = b->fields;
    b->num_fields = 0;
    b->fields = NULL;
    a->metadata = b->metadata;
    b->metadata = NULL;
  }

  yac_couple_config_sync_string(
    "component metadata", (char **)&(a->metadata), comm);
}

/**
 * Initialise a component with the given name and zero fields.
 *
 * @param[in,out] component Component to initialise.
 * @param[in]     name      Component name (will be duplicated).
 */
static void yac_couple_config_component_init(
  struct yac_couple_config_component * component, char const * name) {

  YAC_ASSERT(
    (name != NULL) && (name[0] != '\0'),
    "ERROR(yac_couple_config_component_init): "
    "invalid name (NULL or empty string is not allowed)")

  component->name = xstrdup(name);
  component->metadata = NULL;
  component->fields = NULL;
  component->num_fields = 0;
}

size_t yac_couple_config_component_append(
  struct yac_couple_config_component ** components, size_t * num_components,
  char const * name) {

  YAC_ASSERT(
    (components != NULL) && (num_components != NULL),
    "ERROR(yac_couple_config_component_append): invalid argument")

  YAC_ASSERT(
    (name != NULL) && (name[0] != '\0'),
    "ERROR(yac_couple_config_component_append): "
    "invalid name (NULL or empty string is not allowed)")

  for (size_t i = 0; i < *num_components; ++i)
    if (!strcmp((*components)[i].name, name)) return i;

  size_t component_idx = *num_components;
  (*num_components)++;
  *components =
    xrealloc(*components, (*num_components) * sizeof(**components));
  yac_couple_config_component_init((*components) + component_idx, name);
  return component_idx;
}

static void yac_couple_config_component_free(
  struct yac_couple_config_component * component) {

  for (size_t i = 0; i < component->num_fields; ++i) {
    yac_couple_config_field_free(component->fields + i);
  }
  free(component->fields);
  component->fields = NULL;
  component->num_fields = 0;
  free((void*)(component->name));
  component->name = NULL;
  free(component->metadata);
  component->metadata = NULL;
}

static void yac_couple_config_component_free_(
  void * component) {

  yac_couple_config_component_free(component);
}

static struct yac_dist_merge_vtable
  dist_merge_vtable_component =
    {.get_pack_size = yac_couple_config_component_get_pack_size,
     .pack = yac_couple_config_component_pack,
     .unpack = yac_couple_config_component_unpack,
     .compare = yac_couple_config_component_compare,
     .merge = yac_couple_config_component_merge,
     .free_data = yac_couple_config_component_free_};

static void merge_fields(
  struct yac_couple_config_component * components, size_t comp_idx,
  struct yac_couple_config_couple * couples, size_t num_couples,
  MPI_Comm comm) {

  struct yac_couple_config_component * component = components + comp_idx;

  // Merge the fields of the component
  size_t * old_to_new_idx;
  yac_couple_config_fields_merge(
    &component->num_fields, &component->fields, comm, &old_to_new_idx);

  // Update the field indices in the couples accordingly
  yac_couple_config_couple_update_field_indices(
    couples, num_couples, comp_idx, old_to_new_idx);

  free(old_to_new_idx);
}

void yac_couple_config_components_merge(
  struct yac_couple_config_component ** components, size_t * num_components,
  struct yac_couple_config_couple * couples, size_t num_couples,
  MPI_Comm comm) {

  size_t * old_to_new_idx;
  void * p_components = *components;

  // Merge the components of the couple_config
  yac_dist_merge(
    num_components, &p_components,
      sizeof((*components)[0]),
      comm, &dist_merge_vtable_component, &old_to_new_idx);
  *components = p_components;

  // Update the component indices in the couples accordingly
  for (size_t couple_idx = 0; couple_idx < num_couples;
       ++couple_idx) {
    struct yac_couple_config_couple * couple =
      couples + couple_idx;
    yac_couple_config_couple_update_component_indices(couple, old_to_new_idx);
  }
  free(old_to_new_idx);

  // Merge the fields of each component and update the field indices in
  // the couples accordingly
  for (size_t comp_idx = 0; comp_idx < *num_components; ++comp_idx) {
    merge_fields(*components, comp_idx, couples, num_couples, comm);
  }
}

void yac_couple_config_components_free(
  struct yac_couple_config_component ** components, size_t * num_components) {

  for (size_t i = 0; i < *num_components; ++i)
    yac_couple_config_component_free((*components) + i);

  free(*components);
  *components = NULL;
  *num_components = 0;
}

void yac_couple_config_set_component_metadata_value(
  struct yac_couple_config_component * component, char const * metadata) {

  YAC_ASSERT_F(
    metadata != NULL,
    "ERROR(yac_couple_config_set_component_metadata_value): "
    "invalid metadata for component \"%s\" (NULL is not allowed)",
    component->name);
  YAC_ASSERT_F(
    (component->metadata == NULL) || (!strcmp(component->metadata, metadata)),
    "ERROR(yac_couple_config_set_component_metadata_value): "
    "metadata for component \"%s\" has already been set "
    "(\"%s\" != \"%s\")",
    component->name, component->metadata, metadata);

  if (component->metadata == NULL)
    component->metadata = xstrdup(metadata);
}

char const * yac_couple_config_component_get_name(
  struct yac_couple_config_component const * component) {

  YAC_ASSERT(
    component != NULL,
    "ERROR(yac_couple_config_component_get_name): invalid argument")

  return component->name;
}

/**
 * Return the field identified by grid index and field name.
 *
 * @param[in] component  Component.
 * @param[in] grid_idx   Grid index.
 * @param[in] field_name Field name.
 *
 * @return Pointer to the matching field.
 */
static struct yac_couple_config_field * yac_couple_config_component_get_field(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name) {

  struct yac_couple_config_field * field =
    yac_couple_config_component_find_field(component, grid_idx, field_name);

  YAC_ASSERT_F(
    field != NULL,
    "ERROR(yac_couple_config_component_get_field): "
    "field \"%s\" not found (component: %s, grid_idx %zu)",
    field_name,
    yac_couple_config_component_get_name(component),
    grid_idx);

  return field;
}

char const * yac_couple_config_component_get_field_metadata(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name) {

  struct yac_couple_config_field const * field =
    yac_couple_config_component_get_field(component, grid_idx, field_name);

  return yac_couple_config_field_get_metadata(field);
}

double yac_couple_config_component_get_field_frac_mask_fallback_value(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name) {

  struct yac_couple_config_field const * field =
    yac_couple_config_component_get_field(component, grid_idx, field_name);

  return yac_couple_config_field_get_frac_mask_fallback_value(field);
}

void yac_couple_config_component_set_field_frac_mask_fallback_value(
  struct yac_couple_config_component * component,
  size_t grid_idx, char const * field_name, double value) {

  struct yac_couple_config_field * field =
    yac_couple_config_component_get_field(component, grid_idx, field_name);

  yac_couple_config_field_set_frac_mask_fallback_value(field, value);
}

size_t yac_couple_config_component_get_field_collection_size(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name) {

  struct yac_couple_config_field const * field =
    yac_couple_config_component_get_field(component, grid_idx, field_name);

  return yac_couple_config_field_get_collection_size(field);
}

/**
 * Append a new field to a component.
 *
 * @param[in,out] component       Component to append to.
 * @param[in]     field_name      Field name.
 * @param[in]     grid_idx        Grid index.
 * @param[in]     timestep        Timestep string.
 * @param[in]     collection_size Collection size.
 *
 * @return Index of the appended field.
 */
static size_t yac_couple_config_component_append_field(
  struct yac_couple_config_component * component,
  char const * field_name, size_t grid_idx,
  char const * timestep, size_t collection_size) {

  size_t field_idx = component->num_fields;
  component->num_fields++;
  component->fields =
    xrealloc(
      component->fields, component->num_fields * sizeof(*component->fields));
  yac_couple_config_field_init(
    component->fields + field_idx, field_name, grid_idx,
    timestep, collection_size);
  return field_idx;
}

struct yac_couple_config_field * yac_couple_config_component_find_field(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name) {

  struct yac_couple_config_field search_field = {
    .name = field_name,
    .grid_idx = grid_idx,
    .timestep = NULL,
    .metadata = NULL,
    .frac_mask_fallback_value = 0.0,
    .collection_size = 0,
  };

  return
    yac_couple_config_field_find(
      component->num_fields, component->fields, &search_field);
}

#define CHECK_FIELD_IDX(COMPONENT, FIELD_IDX, ROUTINE) \
  YAC_ASSERT_F( \
    (FIELD_IDX) < (COMPONENT)->num_fields, \
    "ERROR(%s:%d:%s): invalid field_idx", \
    __FILE__, __LINE__, (ROUTINE))

char const * yac_couple_config_component_get_field_name(
  struct yac_couple_config_component const * component, size_t field_idx) {

  CHECK_FIELD_IDX(
    component, field_idx, "yac_couple_config_component_get_field_name");

  return component->fields[field_idx].name;
}

size_t yac_couple_config_component_get_field_grid_idx(
  struct yac_couple_config_component const * component, size_t field_idx) {

  CHECK_FIELD_IDX(
    component, field_idx, "yac_couple_config_component_get_field_grid_idx");

  return component->fields[field_idx].grid_idx;
}

void yac_couple_config_component_update_all_grid_idx(
  struct yac_couple_config_component * component,
  size_t const * old_to_new_idx) {

  for (size_t field_idx = 0; field_idx < component->num_fields; ++field_idx) {
    component->fields[field_idx].grid_idx =
      old_to_new_idx[component->fields[field_idx].grid_idx];
  }
}

int yac_couple_config_component_field_is_valid(
  struct yac_couple_config_component const * component, size_t field_idx) {

  CHECK_FIELD_IDX(
    component, field_idx, "yac_couple_config_component_field_is_valid");

  struct yac_couple_config_field const * field =
    component->fields + field_idx;

  return yac_couple_config_field_has_valid_definition(field);
}

size_t yac_couple_config_component_get_field_collection_size_by_idx(
  struct yac_couple_config_component const * component, size_t field_idx) {

  CHECK_FIELD_IDX(
    component, field_idx,
    "yac_couple_config_component_get_field_collection_size_by_idx");

  return
    yac_couple_config_field_get_collection_size(component->fields + field_idx);
}

double yac_couple_config_component_get_field_frac_mask_fallback_value_by_idx(
  struct yac_couple_config_component const * component,
  size_t field_idx) {

  CHECK_FIELD_IDX(
    component, field_idx,
    "yac_couple_config_component_"
    "get_field_frac_mask_fallback_value_by_idx");

  return yac_couple_config_field_get_frac_mask_fallback_value(
    component->fields + field_idx);
}

char const * yac_couple_config_component_get_field_timestep(
  struct yac_couple_config_component const * component,
  size_t grid_idx, char const * field_name) {

  struct yac_couple_config_field const * field =
    yac_couple_config_component_get_field(component, grid_idx, field_name);
  return yac_couple_config_field_get_timestep(field);
}

char const * yac_couple_config_component_get_field_timestep_by_idx(
  struct yac_couple_config_component const * component, size_t field_idx) {

  CHECK_FIELD_IDX(
    component, field_idx,
    "yac_couple_config_component_get_field_timestep_by_idx");

  return yac_couple_config_field_get_timestep(component->fields + field_idx);
}

void yac_couple_config_component_set_field_metadata(
  struct yac_couple_config_component * component,
  size_t grid_idx, char const * field_name, char const * metadata) {

  struct yac_couple_config_field * field =
    yac_couple_config_component_get_field(component, grid_idx, field_name);

  yac_couple_config_set_field_metadata_value(field, metadata);
}

size_t yac_couple_config_component_update_or_append_field(
  struct yac_couple_config_component * component,
  char const * field_name, size_t grid_idx,
  char const * timestep, size_t collection_size) {

  struct yac_couple_config_field * field =
    yac_couple_config_component_find_field(component, grid_idx, field_name);

  if (field != NULL) {
    yac_couple_config_field_set_timestep(field, timestep);
    yac_couple_config_field_set_collection_size(field, collection_size);
    return (size_t)(field - component->fields);
  } else {
    return yac_couple_config_component_append_field(
      component, field_name, grid_idx, timestep, collection_size);
  }
}
