// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <limits.h>

#include "couple_config_couple.h"
#include "couple_config_field_couple.h"

#include "utils_common.h"
#include "dist_merge.h"
#include "yac_mpi_common.h"

static size_t yac_couple_config_get_couple_pack_size(
  void * couple_, MPI_Comm comm) {

  UNUSED(couple_);

  int component_indices_pack_size;
  yac_mpi_call(
    MPI_Pack_size(2, MPI_INT, comm, &component_indices_pack_size), comm);

  return (size_t)component_indices_pack_size;
}

static void yac_couple_config_pack_couple(
  void * couple_, void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  struct yac_couple_config_couple * couple =
    (struct yac_couple_config_couple *)couple_;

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
}

static void yac_couple_config_unpack_couple(
  void * buffer, int buffer_size, int * position, void * couple_,
  MPI_Comm comm) {

  struct yac_couple_config_couple * couple =
    (struct yac_couple_config_couple *)couple_;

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
  couple->num_field_couples = 0;
  couple->field_couples = NULL;
}

static int yac_couple_config_couple_compare(
  void const * a_, void const * b_) {
  struct yac_couple_config_couple const * a = a_;
  struct yac_couple_config_couple const * b = b_;
  int ret;
  ret = (a->component_indices[0] > b->component_indices[0]) -
        (a->component_indices[0] < b->component_indices[0]);
  if (ret) return ret;
  return (a->component_indices[1] > b->component_indices[1]) -
         (a->component_indices[1] < b->component_indices[1]);
}

static void merge_field_couples(
  size_t * num_field_couples,
  struct yac_couple_config_field_couple ** field_couples, MPI_Comm comm) {

  struct yac_dist_merge_vtable vtable = yac_couple_config_field_couple_vtable();

  void * p_field_couples = *field_couples;
  yac_dist_merge(
    num_field_couples, &p_field_couples, sizeof(**field_couples),
    comm, &vtable, NULL);
  *field_couples = p_field_couples;
}

static void yac_couple_config_couple_merge(
  void * a_, void * b_, MPI_Comm comm) {

  struct yac_couple_config_couple * a = a_;
  struct yac_couple_config_couple * b = b_;

  if (b) {
    a->num_field_couples = b->num_field_couples;
    a->field_couples = b->field_couples;
    b->num_field_couples = 0;
    b->field_couples = NULL;
  }

  // distribute and merge field couples
  merge_field_couples(&(a->num_field_couples), &(a->field_couples), comm);
}

static void yac_couple_config_couple_free(void * couple_) {

  struct yac_dist_merge_vtable vtable = yac_couple_config_field_couple_vtable();

  struct yac_couple_config_couple * couple = couple_;
  for (size_t i = 0; i < couple->num_field_couples; ++i) {
    struct yac_couple_config_field_couple * field_couple = couple->field_couples + i;
    vtable.free_data(field_couple);
  }
  free(couple->field_couples);
  couple->field_couples = NULL;
  couple->num_field_couples = 0;
}

struct yac_dist_merge_vtable
  dist_merge_vtable_couple =
    {.get_pack_size = yac_couple_config_get_couple_pack_size,
     .pack = yac_couple_config_pack_couple,
     .unpack = yac_couple_config_unpack_couple,
     .compare = yac_couple_config_couple_compare,
     .merge = yac_couple_config_couple_merge,
     .free_data = yac_couple_config_couple_free};

struct yac_dist_merge_vtable yac_couple_config_couple_vtable() {
  return dist_merge_vtable_couple;
}
