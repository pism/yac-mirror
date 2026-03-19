// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interp_method_config.h"
#include "interp_method_config_internal.h"
#include <stdlib.h>

struct interp_method_config {
  struct interp_method_config_vtable const *vtable;
  // method-specific config data follows (opaque)
};

void interp_method_config_delete(struct interp_method_config *config) {
  if (config && config->vtable && config->vtable->delete)
    config->vtable->delete(config);
}

struct interp_method_config *interp_method_config_copy(
    const struct interp_method_config *config) {
  if (config && config->vtable && config->vtable->copy)
    return config->vtable->copy(config);
  return NULL;
}

int interp_method_config_compare(
    const struct interp_method_config *a,
    const struct interp_method_config *b) {
  if (a && b && a->vtable && b->vtable && a->vtable->compare)
    return a->vtable->compare(a, b);
  return 0;
}

size_t interp_method_config_get_pack_size(
    const struct interp_method_config *config, MPI_Comm comm) {
  if (config && config->vtable && config->vtable->get_pack_size)
    return config->vtable->get_pack_size(config, comm);
  return 0;
}

void interp_method_config_pack(
    const struct interp_method_config *config,
    void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  if (config && config->vtable && config->vtable->pack)
    config->vtable->pack(config, buffer, buffer_size, position, comm);
}

struct interp_method_config *interp_method_config_unpack(
    void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  // This must be dispatched by method type externally
  return NULL;
}

void interp_method_config_get(
    const struct interp_method_config *config, void *out_struct) {
  if (config && config->vtable && config->vtable->get)
    config->vtable->get(config, out_struct);
}

struct interp_method *interp_method_config_generate(
    const struct interp_method_config *config) {
  if (config && config->vtable && config->vtable->generate)
    return config->vtable->generate(config);
  return NULL;
}
