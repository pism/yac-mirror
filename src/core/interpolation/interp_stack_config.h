// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_STACK_CONFIG_H
#define INTERP_STACK_CONFIG_H

#include "methods/interp_method.h"
#include "methods/interp_method_avg.h"
#include "methods/interp_method_check.h"
#include "methods/interp_method_conserv.h"
#include "methods/interp_method_creep.h"
#include "methods/interp_method_ncc.h"
#include "methods/interp_method_nnn.h"
#include "methods/interp_method_dnn.h"
#include "methods/interp_method_fixed.h"
#include "methods/interp_method_file.h"
#include "methods/interp_method_hcsbb.h"
#include "methods/interp_method_spmap.h"
#include "methods/interp_method_callback.h"

// YAC PUBLIC HEADER START

struct yac_interp_stack_config;
struct yac_interp_method_config;

/**
 * @brief Allocate a new empty interpolation stack configuration object.
 * @return Pointer to a new yac_interp_stack_config object.
 */
struct yac_interp_stack_config * yac_interp_stack_config_new();

/**
 * @brief Free an interpolation stack configuration object.
 * @param[inout] interp_stack_config Pointer to the object to delete.
 */
void yac_interp_stack_config_delete(
  struct yac_interp_stack_config * interp_stack_config);

/**
 * @brief Create a deep copy of an interpolation stack configuration.
 * @param[in] interp_stack Pointer to the object to copy.
 * @return Pointer to the copied object.
 */
struct yac_interp_stack_config * yac_interp_stack_config_copy(
  struct yac_interp_stack_config * interp_stack);

/**
 * @brief Get the number of interpolation methods in the stack.
 * @param[in] interp_stack Pointer to the stack configuration.
 * @return Number of methods in the stack.
 */
size_t yac_interp_stack_config_get_size(
  struct yac_interp_stack_config * interp_stack);

/**
 * @brief Add an interpolation method configuration to the end of the stack.
 * @param[inout] interp_stack_config Pointer to the stack configuration.
 * @param[in] method_config Pointer to the method configuration to add.
 */
void yac_interp_stack_config_add(
  struct yac_interp_stack_config * interp_stack_config,
  struct yac_interp_method_config * method_config);

/**
 * @brief Get a method configuration from the stack by index.
 * @param[in] interp_stack Pointer to the stack configuration.
 * @param[in] interp_stack_idx Index of the method configuration.
 * @return Pointer to the method configuration (const).
 */
struct yac_interp_method_config const * yac_interp_stack_config_get(
  struct yac_interp_stack_config * interp_stack,
  size_t interp_stack_idx);

/**
 * @brief Compare two interpolation stack configurations.
 * @param[in] a Pointer to the first object.
 * @param[in] b Pointer to the second object.
 * @retval <0 if a orders before b
 * @retval  0 if a and b are considered equal
 * @retval >0 if a orders after b
 */
int yac_interp_stack_config_compare(void const * a, void const * b);

/**
 * @brief Generate a NULL-terminated array of interpolation methods from the
 *        stack configuration.
 * @param[in] interp_stack Pointer to the stack configuration.
 * @return Array of interp_method pointers.
 */
struct interp_method ** yac_interp_stack_config_generate(
  struct yac_interp_stack_config * interp_stack);

/**
 * @brief Get the size required to pack the stack configuration for MPI.
 * @param[in] interp_stack Pointer to the stack configuration.
 * @param[in] comm MPI communicator.
 * @return Size in bytes.
 */
size_t yac_interp_stack_config_get_pack_size(
  struct yac_interp_stack_config * interp_stack, MPI_Comm comm);

/**
 * @brief Pack the stack configuration into a buffer for MPI communication.
 * @param[in] interp_stack Pointer to the stack configuration.
 * @param[inout] buffer Buffer to pack into.
 * @param[in] buffer_size Size of the buffer.
 * @param[inout] position Position in the buffer (updated).
 * @param[in] comm MPI communicator.
 */
void yac_interp_stack_config_pack(
  struct yac_interp_stack_config * interp_stack,
  void * buffer, int buffer_size, int * position, MPI_Comm comm);

/**
 * @brief Unpack a stack configuration from a buffer (MPI communication).
 * @param[in] buffer Buffer to unpack from.
 * @param[in] buffer_size Size of the buffer.
 * @param[inout] position Position in the buffer (updated).
 * @param[in] comm MPI communicator.
 * @return Pointer to the unpacked stack configuration.
 */
struct yac_interp_stack_config * yac_interp_stack_config_unpack(
  void * buffer, int buffer_size, int * position, MPI_Comm comm);

union yac_interp_stack_config_entry;

void yac_interp_stack_config_add_average(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_avg_weight_type reduction_type, int partial_coverage);
void yac_interp_stack_config_add_ncc(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_ncc_weight_type type, int partial_coverage);
void yac_interp_stack_config_add_dnn(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_dnn_weight_type type,
  enum yac_interp_dnn_search_distance_type search_distance_type,
  double search_distance, double scale);
void yac_interp_stack_config_add_nnn(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_nnn_weight_type type, size_t n,
  double max_search_distance, double scale);
void yac_interp_stack_config_add_rbf(
  struct yac_interp_stack_config * interp_stack_config,
  size_t n, double max_search_distance, double scale);
void yac_interp_stack_config_add_conservative(
  struct yac_interp_stack_config * interp_stack_config,
  int order, int enforced_conserv, int partial_coverage,
  enum yac_interp_method_conserv_normalisation normalisation);
void yac_interp_stack_config_add_spmap(
  struct yac_interp_stack_config * interp_stack_config,
  double spread_distance, double max_search_distance,
  enum yac_interp_spmap_weight_type weight_type,
  enum yac_interp_spmap_scale_type scale_type,
  double src_sphere_radius, char const * src_filename,
  char const * src_varname, int src_min_global_id,
  double tgt_sphere_radius, char const * tgt_filename,
  char const * tgt_varname, int tgt_min_global_id);
void yac_interp_stack_config_add_spmap_ext(
  struct yac_interp_stack_config * interp_stack_config,
  struct yac_interp_spmap_config * default_config,
  struct yac_spmap_overwrite_config ** overwrite_configs);
void yac_interp_stack_config_add_hcsbb(
  struct yac_interp_stack_config * interp_stack_config);
void yac_interp_stack_config_add_user_file(
  struct yac_interp_stack_config * interp_stack_config,
  char const * filename, enum yac_interp_file_on_missing_file on_missing_file,
  enum yac_interp_file_on_success on_success);
void yac_interp_stack_config_add_fixed(
  struct yac_interp_stack_config * interp_stack_config, double value);
void yac_interp_stack_config_add_check(
  struct yac_interp_stack_config * interp_stack_config,
  char const * constructor_key, char const * do_search_key);
void yac_interp_stack_config_add_creep(
  struct yac_interp_stack_config * interp_stack_config, int creep_distance);
void yac_interp_stack_config_add_user_callback(
  struct yac_interp_stack_config * interp_stack_config,
  char const * func_compute_weights_key);

union yac_interp_stack_config_entry const *
  yac_interp_stack_config_get_entry(
    struct yac_interp_stack_config * interp_stack,
    size_t interp_stack_idx);

enum yac_interpolation_list yac_interp_stack_config_entry_get_type(
  union yac_interp_stack_config_entry const * interp_stack_entry);

void yac_interp_stack_config_entry_get_average(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_avg_weight_type * reduction_type,
  int * partial_coverage);
void yac_interp_stack_config_entry_get_ncc(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_ncc_weight_type * type, int * partial_coverage);
void yac_interp_stack_config_entry_get_dnn(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_dnn_weight_type * type,
  enum yac_interp_dnn_search_distance_type * search_distance_type,
  double * search_distance, double * scale);
void yac_interp_stack_config_entry_get_nnn(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_nnn_weight_type * type, size_t * n,
  double * max_search_distance, double * scale);
void yac_interp_stack_config_entry_get_rbf(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  size_t * n, double * max_search_distance, double * scale);
void yac_interp_stack_config_entry_get_conservative(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  int * order, int * enforced_conserv, int * partial_coverage,
  enum yac_interp_method_conserv_normalisation * normalisation);
void yac_interp_stack_config_entry_get_spmap(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  double * spread_distance, double * max_search_distance,
  enum yac_interp_spmap_weight_type * weight_type,
  enum yac_interp_spmap_scale_type * scale_type,
  double * src_sphere_radius, char const ** src_filename,
  char const ** src_varname, int * src_min_global_id,
  double * tgt_sphere_radius, char const ** tgt_filename,
  char const ** tgt_varname, int * tgt_min_global_id);
void yac_interp_stack_config_entry_get_spmap_ext(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  struct yac_interp_spmap_config const ** default_config,
  struct yac_spmap_overwrite_config const *** overwrite_configs);
void yac_interp_stack_config_entry_get_user_file(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** filename,
  enum yac_interp_file_on_missing_file * on_missing_file,
  enum yac_interp_file_on_success * on_success);
void yac_interp_stack_config_entry_get_fixed(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  double * value);
void yac_interp_stack_config_entry_get_check(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** constructor_key, char const ** do_search_key);
void yac_interp_stack_config_entry_get_creep(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  int * creep_distance);
void yac_interp_stack_config_entry_get_user_callback(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** func_compute_weights_key);

// YAC PUBLIC HEADER STOP

#endif // INTERP_STACK_CONFIG_H
