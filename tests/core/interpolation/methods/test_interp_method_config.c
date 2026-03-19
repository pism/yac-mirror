// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interpolation/methods/interp_method_config.h"
#include "interpolation/methods/interp_method_config_internal.h"
#include "tests.h"

static struct interp_method_config *interp_method_config_dummy_create(void);

int main(void) {
  struct interp_method_config *config =
    interp_method_config_dummy_create();
  if (!config) PUT_ERR("dummy_create failed");

  // Test vtable dispatch
  struct interp_method_config *copy = interp_method_config_copy(config);
  if (!copy) PUT_ERR("copy failed");

  if (interp_method_config_compare(config, copy) != 0)
    PUT_ERR("compare failed");
  if (interp_method_config_get_pack_size(config, MPI_COMM_NULL) != 0)
    PUT_ERR("get_pack_size failed");
  interp_method_config_pack(config, NULL, 0, NULL, MPI_COMM_NULL);
  interp_method_config_get(config, NULL);
  if (interp_method_config_generate(config) != NULL)
    PUT_ERR("generate should return NULL");

  interp_method_config_delete(copy);
  interp_method_config_delete(config);

  printf("interp_method_config dummy test passed.\n");
  return TEST_EXIT_CODE;
}

// Dummy vtable and constructor for test
static void dummy_delete(struct interp_method_config *config);
static struct interp_method_config *dummy_copy(
  struct interp_method_config const *config);
static int dummy_compare(const void *a, const void *b);
static size_t dummy_get_pack_size(
  struct interp_method_config const *config, MPI_Comm comm);
static void dummy_pack(
  struct interp_method_config const *config, void *buffer, int buffer_size,
  int *position, MPI_Comm comm);
static struct interp_method_config *dummy_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm);
static void dummy_get(
  struct interp_method_config const *config, void *out_struct);
static struct interp_method *dummy_generate(
  struct interp_method_config const *config);
static const struct interp_method_config_vtable dummy_vtable = {
  .delete = dummy_delete,
  .copy = dummy_copy,
  .compare = dummy_compare,
  .get_pack_size = dummy_get_pack_size,
  .pack = dummy_pack,
  .unpack = dummy_unpack,
  .get = dummy_get,
  .generate = dummy_generate
};
struct interp_method_config_dummy {
  struct interp_method_config_vtable const * vtable;
};
static struct interp_method_config *interp_method_config_dummy_create(void) {
  struct interp_method_config_dummy *config = malloc(sizeof(*config));
  config->vtable = &dummy_vtable;
  return (struct interp_method_config *)config;
}
static void dummy_delete(struct interp_method_config *config) {
  free((void*)config);
}
static struct interp_method_config *dummy_copy(
  struct interp_method_config const *config) {
  struct interp_method_config_dummy *copy = malloc(sizeof(*copy));
  copy->vtable = &dummy_vtable;
  return (struct interp_method_config*)copy;
}
static int dummy_compare(const void *a, const void *b) { return 0; }
static size_t dummy_get_pack_size(
  struct interp_method_config const *config, MPI_Comm comm) {return 0; }
static void dummy_pack(
  struct interp_method_config const *config, void *buffer, int buffer_size,
  int *position, MPI_Comm comm) {}
static struct interp_method_config *dummy_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm) { return NULL; }
static void dummy_get(
  struct interp_method_config const *config, void *out_struct) {}
static struct interp_method *dummy_generate(
  struct interp_method_config const *config) { return NULL; }