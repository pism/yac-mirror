// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <string.h>

#include "interpolation/methods/interp_method_internal.h"
#include "interpolation/methods/interp_method_config_internal.h"
#include "utils_core.h"
#include "ensure_array_size.h"
#include "interpolation/methods/interp_method_check.h"
#include "yac_mpi_common.h"
#include "yac_mpi_internal.h"

static size_t do_search_check(struct interp_method * method,
                              struct yac_interp_grid * interp_grid,
                              size_t * tgt_points, size_t count,
                              struct yac_interp_weights * weights,
                              int * interpolation_complete);
static void delete_check(struct interp_method * method);

static struct interp_method_vtable
  interp_method_check_vtable = {
    .do_search = do_search_check,
    .delete = delete_check};

struct interp_method_check {

  struct interp_method_vtable * vtable;
  func_do_search do_search_callback;
  void * do_search_user_data;
};

static size_t do_search_check (struct interp_method * method,
                               struct yac_interp_grid * interp_grid,
                               size_t * tgt_points, size_t count,
                               struct yac_interp_weights * weights,
                               int * interpolation_complete) {

  UNUSED(weights);
  UNUSED(interpolation_complete);

  struct interp_method_check * method_check =
    (struct interp_method_check *)method;

  yac_int * tgt_global_ids = xmalloc(count * sizeof(*tgt_global_ids));
  yac_coordinate_pointer tgt_coordinates =
    xmalloc(count * sizeof(*tgt_coordinates));

  yac_interp_grid_get_tgt_global_ids(
    interp_grid, tgt_points, count, tgt_global_ids);
  yac_interp_grid_get_tgt_coordinates(
    interp_grid, tgt_points, count, tgt_coordinates);

  if (method_check->do_search_callback != NULL)
    method_check->do_search_callback(
      tgt_global_ids, (yac_const_coordinate_pointer)tgt_coordinates, count,
      method_check->do_search_user_data);

  free(tgt_coordinates);
  free(tgt_global_ids);

  return 0;
}

struct interp_method * yac_interp_method_check_new(
  func_constructor constructor_callback,
  void * constructor_user_data,
  func_do_search do_search_callback,
  void * do_search_user_data) {

  struct interp_method_check * method = xmalloc(1 * sizeof(*method));

  method->vtable = &interp_method_check_vtable;
  method->do_search_callback = do_search_callback;
  method->do_search_user_data = do_search_user_data;

  if (constructor_callback != NULL)
    constructor_callback(constructor_user_data);

  return (struct interp_method*)method;
}

static void delete_check(struct interp_method * method) {
  free(method);
}

//------------------------------------------------------------------------------
// Structures and routines for callback function pointer handling
//------------------------------------------------------------------------------

/**
 * @brief Type of callback function for the check interpolation method.
 *
 * Used to distinguish between constructor and do_search callbacks in the
 * lookup table.
 */
enum callback_type {
  CONSTRUCTOR, /**< Constructor callback type */
  DO_SEARCH    /**< Do-search callback type */
};

/**
 * @brief Union for storing different callback function pointers.
 *
 * Allows storing either a constructor or do_search callback, or a
 * generic pointer.
 *
 * (Function pointers cannot safely cast to data pointer ("void*"). Casting
 *  into some other basic function pointers in order to avoid this union has
 *  caused issues in some special cases.)
 */
typedef union {
  func_constructor constructor; /**< Constructor callback function pointer */
  func_do_search do_search;     /**< Do-search callback function pointer */
  void *ptr;                    /**< Generic pointer for lookup */
} callback_union;

/**
 * @brief Callback pointer lookup table.
 *
 * Associates a callback function and user data with a unique key and
 * callback type.
 */
static struct {
  struct {
    callback_union callback; /**< Registered callback function */
    void * user_data;        /**< Associated user data */
  } value;
  enum callback_type type;   /**< Callback type (CONSTRUCTOR or DO_SEARCH) */
  char * key;                /**< Unique string identifier for the callback */
} * callback_lookup_table = NULL;
static size_t callback_lookup_table_array_size = 0;
static size_t callback_lookup_table_size = 0;

/**
 * @brief Register a callback function and user data for the check
 *        interpolation method.
 *
 * Adds a new entry to the callback lookup table, associating the callback and
 * user data with a unique key and callback type. Ensures that no duplicate
 * (key, type) pair exists.
 *
 * @param callback   Callback function pointer (union)
 * @param type       Callback type (CONSTRUCTOR or DO_SEARCH)
 * @param user_data  Pointer to user data to associate with the callback
 * @param key        Unique string identifier for the callback
 */
static void interp_method_check_add_callback(
  callback_union callback, enum callback_type type, void * user_data,
  char const * key) {

  // ensure that the lookup table does not already contain an entry with the
  // same key and type
  for (size_t i = 0; i < callback_lookup_table_size; ++i)
    YAC_ASSERT_F(
      strcmp(callback_lookup_table[i].key, key) ||
      (callback_lookup_table[i].type != type),
      "ERROR(interp_method_check_add_callback): "
      "key \"%s\" has been set for the same callback type (%d)",
      key, (int)type)

  ENSURE_ARRAY_SIZE(callback_lookup_table, callback_lookup_table_array_size,
                    callback_lookup_table_size + 1);

  callback_lookup_table[callback_lookup_table_size].key =
    xmalloc((strlen(key)+1) * sizeof(*key));
  strcpy(callback_lookup_table[callback_lookup_table_size].key, key);
  callback_lookup_table[callback_lookup_table_size].type = type;
  callback_lookup_table[callback_lookup_table_size].value.callback = callback;
  callback_lookup_table[callback_lookup_table_size].value.user_data = user_data;
  callback_lookup_table_size++;
}

/**
 * @brief Retrieve a registered callback and its user data by key and type.
 *
 * Searches the callback lookup table for an entry matching the given key and
 * callback type. If found, sets the callback and user_data pointers to the
 * registered values.
 *
 * @param key        Unique string identifier for the callback
 * @param callback   Output: union to receive the callback function pointer
 * @param type       Type of callback (CONSTRUCTOR or DO_SEARCH)
 * @param user_data  Output: pointer to receive the associated user data
 */
static void interp_method_get_callback(
  char const * key, callback_union * callback, enum callback_type type,
  void ** user_data) {

  // initialise return values
  callback->ptr = NULL;
  *user_data = NULL;

  // for all lookup table entries or until a match was found
  for (size_t i = 0;
      (i < callback_lookup_table_size) &&
      (callback->ptr == NULL) && (*user_data == NULL); ++i) {

    // if we found a matching lookup table entry
    // (matching key and callback type)
    if ((!strcmp(callback_lookup_table[i].key, key)) &&
        (callback_lookup_table[i].type == type)) {

      *callback = callback_lookup_table[i].value.callback;
      *user_data = callback_lookup_table[i].value.user_data;
    }
  }
}

void yac_interp_method_check_add_constructor_callback(
  func_constructor constructor_callback, void * user_data, char const * key) {

  callback_union cb;
  cb.constructor = constructor_callback;
  interp_method_check_add_callback(cb, CONSTRUCTOR, user_data, key);
}

void yac_interp_method_check_get_constructor_callback(
  char const * key, func_constructor * constructor_callback,
  void ** user_data) {

  callback_union cb;
  interp_method_get_callback(key, &cb, CONSTRUCTOR, user_data);
  *constructor_callback = cb.constructor;
}

void yac_interp_method_check_add_do_search_callback(
  func_do_search do_search_callback, void * user_data, char const * key) {

  callback_union cb;
  cb.do_search = do_search_callback;
  interp_method_check_add_callback(cb, DO_SEARCH, user_data, key);
}

void yac_interp_method_check_get_do_search_callback(
  char const * key, func_do_search * do_search_callback, void ** user_data) {

  callback_union cb;
  interp_method_get_callback(key, &cb, DO_SEARCH, user_data);
  *do_search_callback = cb.do_search;
}

void yac_interp_method_check_buf_free() {

  for (size_t i = 0; i < callback_lookup_table_size; ++i)
    free(callback_lookup_table[i].key);
  free(callback_lookup_table);
  callback_lookup_table = NULL;
  callback_lookup_table_array_size = 0;
  callback_lookup_table_size = 0;
}

// --- Modular config struct and vtable for CHECK method ---

/**
 * @brief Concrete implementation of \ref interp_method_config for the
 *        check method.
 *
 * The first entry must be a pointer to the vtable
 * (\ref interp_method_config_vtable `struct interp_method_config_vtable const *vtable;`).
 * This struct provides the method-specific configuration for the check
 * interpolation method.
 */
struct yac_interp_method_config_check {
  //!> vtable pointer, must be first entry
  struct interp_method_config_vtable const *vtable;
  //!> method-specific configuration
  struct yac_interp_method_check_config config;
};

static void interp_method_config_check_delete(
  struct interp_method_config *config) {
    free(config);
}

static struct interp_method_config *
interp_method_config_check_copy(const struct interp_method_config *config) {
  const struct yac_interp_method_config_check *src =
    (const struct yac_interp_method_config_check *)config;
  struct yac_interp_method_config_check *dst =
    xmalloc(sizeof(*dst));
  dst->vtable = src->vtable;
  dst->config = src->config;
  return (struct interp_method_config *)dst;
}

static int interp_method_config_check_compare(
  void const *a_, void const *b_) {
  struct yac_interp_method_config_check const *a =
    (struct yac_interp_method_config_check const *)a_;
  struct yac_interp_method_config_check const *b =
    (struct yac_interp_method_config_check const *)b_;
  // Compare check method configuration:
  // 1. constructor_key: identifies the constructor callback
  CHECK_STRING(config.constructor_key);
  // 2. do_search_key: identifies the do_search callback
  CHECK_STRING(config.do_search_key);
  return 0;
}

// Returns the MPI pack size for a check config
static size_t interp_method_config_check_get_pack_size(
  struct interp_method_config const *config, MPI_Comm comm) {
  const struct yac_interp_method_config_check *config_check =
    (const struct yac_interp_method_config_check *)config;
  size_t constructor_key_pack_size = yac_string_get_pack_size(
    "interp_method_config_check_get_pack_size",
    config_check->config.constructor_key, comm, 0);
  size_t do_search_key_pack_size = yac_string_get_pack_size(
    "interp_method_config_check_get_pack_size",
    config_check->config.do_search_key, comm, 0);
  return constructor_key_pack_size + do_search_key_pack_size;
}

// Packs a check config into a buffer
static void interp_method_config_check_pack(
  struct interp_method_config const *config,
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  const struct yac_interp_method_config_check *config_check =
    (const struct yac_interp_method_config_check *)config;
  yac_string_pack(
    "interp_method_config_check_pack",
    config_check->config.constructor_key,
    buffer, buffer_size, position, comm, 0);
  yac_string_pack(
    "interp_method_config_check_pack",
    config_check->config.do_search_key,
    buffer, buffer_size, position, comm, 0);
}

// Returns a pointer to the internal config struct (const)
static void const *interp_method_config_check_get(
  struct interp_method_config const *config) {
  const struct yac_interp_method_config_check *config_check =
    (const struct yac_interp_method_config_check *)config;
  return &config_check->config;
}

// Gets interpolation method typed_config_hcsbb_get_type(
static enum yac_interpolation_list interp_method_config_check_get_type() {
  return YAC_CHECK;
}

static struct interp_method * interp_method_config_check_generate(
  struct interp_method_config const *config) {
  const struct yac_interp_method_config_check *config_check =
    (const struct yac_interp_method_config_check *)config;
  func_constructor constructor_callback = NULL;
  void *constructor_user_data = NULL;
  func_do_search do_search_callback = NULL;
  void *do_search_user_data = NULL;
  yac_interp_method_check_get_constructor_callback(
    config_check->config.constructor_key,
    &constructor_callback, &constructor_user_data);
  yac_interp_method_check_get_do_search_callback(
    config_check->config.do_search_key,
    &do_search_callback, &do_search_user_data);
  return yac_interp_method_check_new(
    constructor_callback, constructor_user_data,
    do_search_callback, do_search_user_data);
}

static struct interp_method_config_vtable interp_method_config_vtable_check = {
  .delete = interp_method_config_check_delete,
  .copy = interp_method_config_check_copy,
  .compare = interp_method_config_check_compare,
  .get_pack_size = interp_method_config_check_get_pack_size,
  .pack = interp_method_config_check_pack,
  .get = interp_method_config_check_get,
  .get_type = interp_method_config_check_get_type,
  .generate = interp_method_config_check_generate
};

struct interp_method_config * yac_interp_method_config_check_new(
  struct yac_interp_method_check_config const *config) {
  struct yac_interp_method_config_check * config_check =
    xmalloc(1 * sizeof(*config_check));
  config_check->vtable = &interp_method_config_vtable_check;
  // Copy struct, then ensure strings are copied and null-terminated
  config_check->config = *config;
  YAC_ASSERT(
    memchr(
      config_check->config.constructor_key, '\0',
      YAC_MAX_ROUTINE_NAME_LENGTH),
    "ERROR(yac_interp_method_config_check_new): "
    "constructor_key must be null-terminated");
  YAC_ASSERT(
    memchr(
      config_check->config.do_search_key, '\0',
      YAC_MAX_ROUTINE_NAME_LENGTH),
    "ERROR(yac_interp_method_config_check_new): "
    "do_search_key must be null-terminated");
  return (struct interp_method_config *)config_check;
}

// Unpacks a check config from a buffer
struct interp_method_config *interp_method_config_check_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  struct yac_interp_method_config_check *config_check =
    xmalloc(sizeof(*config_check));
  config_check->vtable = &interp_method_config_vtable_check;
  yac_string_n_unpack(
    "interp_method_config_check_unpack",
    buffer, buffer_size, position, config_check->config.constructor_key,
    YAC_MAX_ROUTINE_NAME_LENGTH, comm);
  yac_string_n_unpack(
    "interp_method_config_check_unpack",
    buffer, buffer_size, position, config_check->config.do_search_key,
    YAC_MAX_ROUTINE_NAME_LENGTH, comm);
  YAC_ASSERT(
    memchr(
      config_check->config.constructor_key, '\0',
      YAC_MAX_ROUTINE_NAME_LENGTH),
    "ERROR(interp_method_config_check_unpack): "
    "constructor_key is not null-terminated");
  YAC_ASSERT(
    memchr(
      config_check->config.do_search_key, '\0',
      YAC_MAX_ROUTINE_NAME_LENGTH),
    "ERROR(interp_method_config_check_unpack): "
    "do_search_key is not null-terminated");
  // set vtable pointer here if needed
  return (struct interp_method_config *)config_check;
}