// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "couple_config_component.h"
#include "couple_config_field.h"
#include "couple_config_internal.h"

#include "yac_mpi_common.h"
#include "collection_selection_internal.h"
#include "dist_merge.h"

#include <stdint.h>
#include <string.h>
#include "utils_core.h"

static size_t yac_couple_config_get_component_pack_size(
  void * component_, MPI_Comm comm) {

  struct yac_couple_config_component * component =
    (struct yac_couple_config_component *)component_;

  return
    yac_string_get_pack_size(
      "yac_couple_config_get_component_pack_size",
      component->name, comm, 1);
}

static void yac_couple_config_pack_component(
  void * component_, void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  struct yac_couple_config_component * component =
    (struct yac_couple_config_component *)component_;

  yac_string_pack(
    "yac_couple_config_pack_component", component->name,
    buffer, buffer_size, position, comm, 1);
}

static void yac_couple_config_unpack_component(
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

  couple_config_sync_string(
    "component metadata", (char **)&(a->metadata), comm);
}

static void yac_couple_config_component_free(void * component_) {

  struct yac_couple_config_component * component = component_;

  struct yac_dist_merge_vtable vtable = yac_couple_config_field_vtable();

  for (size_t i = 0; i < component->num_fields; ++i) {
    vtable.free_data(component->fields + i);
  }
  free(component->fields);
  component->fields = NULL;
  component->num_fields = 0;
  free((void*)(component->name));
  component->name = NULL;
  free(component->metadata);
  component->metadata = NULL;
}

struct yac_dist_merge_vtable
  dist_merge_vtable_component =
    {.get_pack_size = yac_couple_config_get_component_pack_size,
     .pack = yac_couple_config_pack_component,
     .unpack = yac_couple_config_unpack_component,
     .compare = yac_couple_config_component_compare,
     .merge = yac_couple_config_component_merge,
     .free_data = yac_couple_config_component_free};

struct yac_dist_merge_vtable yac_couple_config_component_vtable() {
  return dist_merge_vtable_component;
}

size_t yac_couple_config_component_get_field_idx(
  const struct yac_couple_config_component * component, size_t grid_idx,
  char const * field_name) {

  size_t field_idx = SIZE_MAX;
  size_t nbr_fields = component->num_fields;
  for(size_t i=0;
      (i<nbr_fields) && (field_idx == SIZE_MAX); ++i)
    if((component->fields[i].grid_idx == grid_idx) &&
       !strcmp(
          field_name,
            component->fields[i].name))
      field_idx = i;

  YAC_ASSERT_F(
    field_idx != SIZE_MAX,
    "ERROR(yac_couple_config_component_get_field_idx): "
    "field not found "
    "(grid_idx %zu field_name \"%s\"",
    grid_idx, field_name);

  return field_idx;
}
