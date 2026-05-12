// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "couple_config_field.h"

#include "collection_selection_internal.h"
#include "dist_merge.h"
#include "interpolation/interpolation_internal.h"

#include "yac_assert.h"

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

void yac_couple_config_field_init(
  struct yac_couple_config_field * field, char const * name, size_t grid_idx,
  char const * timestep, size_t collection_size) {

  YAC_ASSERT(
    (name != NULL) && (name[0] != '\0'),
    "ERROR(yac_couple_config_field_init): "
    "invalid name (NULL or empty string is not allowed)")

  field->name = xstrdup(name);
  field->grid_idx = grid_idx;
  field->timestep = yac_string_dup(timestep);
  field->metadata = NULL;
  field->frac_mask_fallback_value = YAC_FRAC_MASK_NO_VALUE;
  field->collection_size = collection_size;
}

void yac_couple_config_field_set_timestep(
  struct yac_couple_config_field * field,
  char const * timestep) {

  YAC_ASSERT_F(
    timestep != NULL,
    "ERROR(yac_couple_config_field_set_timestep): "
    "invalid timestep for field \"%s\" (NULL is not allowed)",
    field->name);
  YAC_ASSERT_F(
    (field->timestep == NULL) || !strcmp(timestep, field->timestep),
    "ERROR(yac_couple_config_field_set_timestep): "
    "timestep for field \"%s\" has already been set "
     "(\"%s\" != \"%s\")",
    field->name, timestep, field->timestep);

  if (field->timestep == NULL) {
    field->timestep = xstrdup(timestep);
  }
}


char const * yac_couple_config_field_get_timestep(
  struct yac_couple_config_field const * field) {
  return field->timestep;
}

void yac_couple_config_field_set_collection_size(
  struct yac_couple_config_field * field,
  size_t collection_size) {

  YAC_ASSERT_F(
    collection_size != SIZE_MAX,
    "ERROR(yac_couple_config_field_set_collection_size): "
    "invalid collection size for field \"%s\" (SIZE_MAX is not allowed)",
    field->name);
  YAC_ASSERT_F(
    (field->collection_size == SIZE_MAX) ||
    (collection_size == field->collection_size),
    "ERROR(yac_couple_config_field_set_collection_size): "
    "collection size for field \"%s\" has already been set "
    "(\"%zu\" != \"%zu\")",
    field->name, collection_size, field->collection_size);

  if (field->collection_size == SIZE_MAX) {
    field->collection_size = collection_size;
  }
}

void yac_couple_config_field_set_metadata_value(
  struct yac_couple_config_field * field, char const * metadata) {

  YAC_ASSERT_F(
    metadata != NULL,
    "ERROR(yac_couple_config_field_set_metadata_value): "
    "invalid metadata for field \"%s\" (NULL is not allowed)",
    field->name);
  YAC_ASSERT_F(
    (field->metadata == NULL) || (!strcmp(metadata, field->metadata)),
    "ERROR(yac_couple_config_field_set_metadata_value): "
    "metadata for field \"%s\" has already been set "
    "(\"%s\" != \"%s\")",
    field->name, metadata, field->metadata);

  if (field->metadata == NULL) {
    field->metadata = xstrdup(metadata);
  }
}

char const * yac_couple_config_field_get_metadata(
  struct yac_couple_config_field const * field) {

  return field->metadata;
}

double yac_couple_config_field_get_frac_mask_fallback_value(
  struct yac_couple_config_field const * field) {

  double const frac_mask_fallback_value = field->frac_mask_fallback_value;

  YAC_ASSERT_F(
    YAC_FRAC_MASK_VALUE_IS_SET(frac_mask_fallback_value),
    "ERROR(yac_couple_config_field_get_frac_mask_fallback_value): "
    "no valid fractional mask fallback value defined"
    "(field: \"%s\", grid_idx: %zu)",
    field->name, field->grid_idx);

  return frac_mask_fallback_value;
}

void yac_couple_config_field_set_frac_mask_fallback_value(
  struct yac_couple_config_field * field, double value) {

  double old_value = field->frac_mask_fallback_value;

  // use memcmp for comparison because values can be NaN
  YAC_ASSERT_F(
    !YAC_FRAC_MASK_VALUE_IS_VALID(old_value) ||
    !memcmp(&old_value, &value, sizeof(value)),
    "ERROR(yac_couple_config_field_set_frac_mask_fallback_value): "
    "inconsistent fractional mask fallback value"
    "(old: %lf, new: %lf, field: \"%s\", grid_idx: %zu)",
    old_value, value, field->name, field->grid_idx);

  field->frac_mask_fallback_value = value;
}

size_t yac_couple_config_field_get_collection_size(
  struct yac_couple_config_field const * field) {

  return field->collection_size;
}

static size_t yac_couple_config_field_get_pack_size(
  void * field_, MPI_Comm comm) {

  struct yac_couple_config_field * field =
    (struct yac_couple_config_field *)field_;

  YAC_ASSERT(
    field->grid_idx <= INT_MAX,
    "ERROR(yac_couple_config_field_get_pack_size):"
    "grid_idx is too big")

  int int_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);
  size_t name_pack_size =
    yac_string_get_pack_size(
      "yac_couple_config_field_get_pack_size", field->name, comm, 1);

  return int_pack_size + // grid_idx
         name_pack_size;
}

static void yac_couple_config_field_pack(
  void * field_, void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  struct yac_couple_config_field * field =
    (struct yac_couple_config_field *)field_;

  YAC_ASSERT(
    field->grid_idx <= INT_MAX,
    "ERROR(yac_couple_config_field_pack): grid_idx is too big")

  int grid_idx = (int)field->grid_idx;

  yac_mpi_call(
    MPI_Pack(
      &grid_idx, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
  yac_string_pack(
    "yac_couple_config_field_pack", field->name, buffer,
    buffer_size, position, comm, 1);
}

static void yac_couple_config_field_unpack(
  void * buffer, int buffer_size, int * position, void * field_,
  MPI_Comm comm) {

  struct yac_couple_config_field * field =
    (struct yac_couple_config_field *)field_;

  int grid_idx_int;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &grid_idx_int, 1, MPI_INT, comm), comm);

  YAC_ASSERT(
    grid_idx_int >= 0,
    "ERROR(yac_couple_config_field_unpack): invalid number of grid_idx_int")

  char * field_name = yac_string_unpack(buffer, buffer_size, position, comm);
  yac_couple_config_field_init(
    field, field_name, (size_t)grid_idx_int, NULL, SIZE_MAX);
  free(field_name);
}

static int yac_couple_config_field_compare(void const * a_, void const * b_) {
  struct yac_couple_config_field const * a = a_;
  struct yac_couple_config_field const * b = b_;
  int ret = (a->grid_idx > b->grid_idx) - (a->grid_idx < b->grid_idx);
  if (ret) return ret;
  YAC_ASSERT(
    a->name != NULL && b->name != NULL,
    "ERROR(yac_couple_config_field_compare): "
    "invalid name (NULL is not allowed)");
  return strcmp(a->name, b->name);
}

static void yac_couple_config_field_merge(
  void * a_, void * b_, MPI_Comm comm) {

  struct yac_couple_config_field * a = a_;
  struct yac_couple_config_field * b = b_;

  enum {
    TIMESTEP_IDX,
    METADATA_IDX,
    FRAC_MASK_IDX,
    COLLECTION_SIZE_IDX,
    DATA_PAIR_COUNT
  };

  int rank;
  MPI_Comm_rank(comm, &rank);
  struct {
    int len;
    int rank;
  } data_pairs[DATA_PAIR_COUNT];
  size_t timestep_len =
    ((b != NULL) && (b->timestep != NULL))?(strlen(b->timestep) + 1):0;
  size_t metadata_len =
    ((b != NULL) && (b->metadata != NULL))?(strlen(b->metadata) + 1):0;
  YAC_ASSERT(
    timestep_len <= INT_MAX,
    "ERROR(yac_couple_config_field_merge): timestep string too long");
  YAC_ASSERT(
    metadata_len <= INT_MAX,
    "ERROR(yac_couple_config_field_merge): metadata string too long");
  YAC_ASSERT_F(
    (b == NULL) || (b->collection_size <= INT_MAX) ||
    (b->collection_size == SIZE_MAX),
    "ERROR(yac_couple_config_field_merge): invalid collection size \"%zu\"",
    b->collection_size);
  data_pairs[TIMESTEP_IDX].len = (int)timestep_len;
  data_pairs[TIMESTEP_IDX].rank = rank;
  data_pairs[METADATA_IDX].len = (int)metadata_len;
  data_pairs[METADATA_IDX].rank = rank;
  data_pairs[FRAC_MASK_IDX].len =
    (b != NULL) && YAC_FRAC_MASK_VALUE_IS_VALID(b->frac_mask_fallback_value);
  data_pairs[FRAC_MASK_IDX].rank = rank;
  data_pairs[COLLECTION_SIZE_IDX].len =
    ((b == NULL) || (b->collection_size == SIZE_MAX))?
      -1:(int)b->collection_size;
  data_pairs[COLLECTION_SIZE_IDX].rank = rank;

  // determine the broadcaster
  yac_mpi_call(
    MPI_Allreduce(
      MPI_IN_PLACE, data_pairs, DATA_PAIR_COUNT, MPI_2INT,
      MPI_MAXLOC, comm), comm);

  // if at least one process has a valid timestep
  if (data_pairs[TIMESTEP_IDX].len > 0) {

    // broadcast timestep
    char * timestep_buffer = xmalloc((size_t)data_pairs[TIMESTEP_IDX].len);
    if (data_pairs[TIMESTEP_IDX].rank == rank)
      strcpy(timestep_buffer, b->timestep);
    yac_mpi_call(
      MPI_Bcast(
        timestep_buffer, data_pairs[TIMESTEP_IDX].len, MPI_CHAR,
        data_pairs[TIMESTEP_IDX].rank, comm), comm);

    // check for consistency
    YAC_ASSERT_F(
      (b == NULL) || (b->timestep == NULL) ||
      !strcmp(b->timestep, timestep_buffer),
      "ERROR(yac_couple_config_field_merge): "
      "inconsistent timestep definition (field: \"%s\", \"%s\" != \"%s\")",
      b->name, b->timestep, timestep_buffer);

      // update timestep
      free((void*)(a->timestep));
      a->timestep = timestep_buffer;
  }

  // if at least one process has a valid metadata
  if (data_pairs[METADATA_IDX].len > 0) {

    // broadcast metadata
    char * metadata_buffer = xmalloc((size_t)data_pairs[METADATA_IDX].len);
    if (data_pairs[METADATA_IDX].rank == rank)
      strcpy(metadata_buffer, b->metadata);
    yac_mpi_call(
      MPI_Bcast(
        metadata_buffer, data_pairs[METADATA_IDX].len, MPI_CHAR,
        data_pairs[METADATA_IDX].rank, comm), comm);

    // check for consistency
    YAC_ASSERT_F(
      (b == NULL) || (b->metadata == NULL) ||
      !strcmp(b->metadata, metadata_buffer),
      "ERROR(yac_couple_config_field_merge): "
      "inconsistent metadata definition (field: \"%s\", \"%s\" != \"%s\")",
      b->name, b->metadata, metadata_buffer);

    // update metadata
    free(a->metadata);
    a->metadata = metadata_buffer;
  }

  // if at least one process has a valid fractional mask fallback value
  if (data_pairs[FRAC_MASK_IDX].len != 0) {

    // broadcast fractional mask fallback value
    double frac_mask_fallback_value;
    if (data_pairs[FRAC_MASK_IDX].rank == rank)
      frac_mask_fallback_value = b->frac_mask_fallback_value;
    yac_mpi_call(
      MPI_Bcast(
        &frac_mask_fallback_value, 1, MPI_DOUBLE,
        data_pairs[FRAC_MASK_IDX].rank, comm), comm);

    // check for consistency
    // (use memcmp for comparison, because it can be nan)
    YAC_ASSERT_F(
      (b == NULL) ||
      !YAC_FRAC_MASK_VALUE_IS_VALID(b->frac_mask_fallback_value) ||
      !memcmp(
        &b->frac_mask_fallback_value, &frac_mask_fallback_value,
        sizeof(frac_mask_fallback_value)),
      "ERROR(yac_couple_config_field_merge): "
      "inconsistent fractional mask fallback value definition "
      "(%lf != %lf, field: \"%s\", grid_idx: %zu)",
      b->frac_mask_fallback_value, frac_mask_fallback_value,
      b->name, b->grid_idx);

    // update fractional mask fallback value
    a->frac_mask_fallback_value = frac_mask_fallback_value;
  }


  // if at least one process has a valid collection size
  if (data_pairs[COLLECTION_SIZE_IDX].len > -1) {

    // check for consistency
    YAC_ASSERT_F(
      (b == NULL) || (b->collection_size == SIZE_MAX) ||
      (b->collection_size == (size_t)(data_pairs[COLLECTION_SIZE_IDX].len)),
      "ERROR(yac_couple_config_field_merge): "
      "inconsistent collection size definition "
      "(\"%zu\" != \"%d\", field: \"%s\")",
      b->collection_size, data_pairs[COLLECTION_SIZE_IDX].len, b->name);

    // update collection size
    a->collection_size = (size_t)(data_pairs[COLLECTION_SIZE_IDX].len);
  }
}

void yac_couple_config_field_free(struct yac_couple_config_field * field){
  free((void*)field->name);
  field->name = NULL;
  free((void*)field->timestep);
  field->timestep = NULL;
  free(field->metadata);
  field->metadata = NULL;
}

static void yac_couple_config_field_free_(void * field) {
  yac_couple_config_field_free(field);
}

static struct yac_dist_merge_vtable
  dist_merge_vtable_field =
    {.get_pack_size = yac_couple_config_field_get_pack_size,
     .pack = yac_couple_config_field_pack,
     .unpack = yac_couple_config_field_unpack,
     .compare = yac_couple_config_field_compare,
     .merge = yac_couple_config_field_merge,
     .free_data = yac_couple_config_field_free_};

void yac_couple_config_fields_merge(
  size_t * num_fields, struct yac_couple_config_field ** fields, MPI_Comm comm,
  size_t ** old_to_new_idx) {

  void * p_fields = *fields;
  yac_dist_merge(
    num_fields, &p_fields, sizeof(**fields),
    comm, &dist_merge_vtable_field, old_to_new_idx);
  *fields = p_fields;
}

struct yac_couple_config_field * yac_couple_config_field_find(
  size_t num_fields,
  struct yac_couple_config_field * fields,
  struct yac_couple_config_field const * field) {

  struct yac_couple_config_field * found_field = NULL;
  for (size_t i = 0; (i < num_fields) && (found_field == NULL); ++i) {
    if (!yac_couple_config_field_compare(fields + i, field)) {
      found_field = fields + i;
    }
  }

  return found_field;
}

int yac_couple_config_field_has_valid_definition(
  struct yac_couple_config_field const * field) {

  return
    (field->collection_size != SIZE_MAX) && (field->timestep != NULL);
}
