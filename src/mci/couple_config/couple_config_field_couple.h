// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef COUPLE_CONFIG_FIELD_COUPLE_H
#define COUPLE_CONFIG_FIELD_COUPLE_H

#include <stddef.h>

#include "couple_config_component.h"
#include "couple_config_field.h"
#include "couple_config_internal.h"
#include "yac.h"

/**
 * Describes a coupling between two fields in the coupling configuration.
 *
 * One field acts as source while another field acts as target.
 *
 * The configuration of the coupling between source and target is further
 * specified in this struct.
 */
struct yac_couple_config_field_couple {
  struct {
    size_t component_idx;
    size_t field_idx;
    int lag;
  } source, target;

  int mapping_on_source;
  struct yac_interp_stack_config * interp_stack;
  enum yac_reduction_type coupling_period_operation;
  char const * coupling_period;
  int enforce_write_weight_file;
  char const * weight_file_name;
  enum yac_weight_file_on_existing weight_file_on_existing;
  double scale_factor, scale_summand;
  char ** src_mask_names;
  size_t num_src_mask_names;
  char * tgt_mask_name;
  char * yaxt_exchanger_name;
  int use_raw_exchange;
  struct yac_collection_selection * collection_selection;
};

/**
 * Returns the vtable for field couples.
 */
struct yac_dist_merge_vtable yac_couple_config_field_couple_vtable();

/**
 * Get source component of a field couple.
 */
struct yac_couple_config_component *
  yac_couple_config_field_couple_get_source_component(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Get source field of a field couple.
 */
struct yac_couple_config_field *
  yac_couple_config_field_couple_get_source_field(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Check if source of a field couple matches given field and component names.
 */
int yac_couple_config_field_couple_has_source(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name);

/**
 * Get target component of a field couple.
 */
struct yac_couple_config_component *
  yac_couple_config_field_couple_get_target_component(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Get target field of a field couple.
 */
struct yac_couple_config_field *
  yac_couple_config_field_couple_get_target_field(
    struct yac_couple_config * couple_config,
    struct yac_couple_config_field_couple const * field_couple);

/**
 * Check if target of a field couple matches given field and component names.
 */
int yac_couple_config_field_couple_has_target(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name);

/**
 * Check if field couple matches given field and component names and return
 * field role.
 *
 * If any of the source/target fields of the couple is not DEFINED, the field
 * role is set to YAC_EXCHANGE_TYPE_NONE, even if the field couple matches the
 * given field and component names.
 */
int yac_couple_config_field_couple_get_field_role(
  struct yac_couple_config * couple_config,
  struct yac_couple_config_field_couple const * field_couple,
  char const * field_name, char const * grid_name, char const * component_name);

// Initializer for yac_couple_config_field_couple
void yac_couple_config_field_couple_init(
  struct yac_couple_config_field_couple * field_couple,
  size_t src_comp_idx, size_t src_field_idx, int src_lag,
  size_t tgt_comp_idx, size_t tgt_field_idx, int tgt_lag,
  const char * coupling_period, enum yac_reduction_type time_reduction,
  struct yac_interp_stack_config * interp_stack,
  int mapping_on_source, const char * weight_file_name, double scale_factor,
  double scale_summand,
  enum yac_weight_file_on_existing weight_file_on_existing,
  size_t num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name, const char * yaxt_exchanger_name,
  struct yac_collection_selection const * collection_selection,
  int use_raw_exchange);

#endif // COUPLE_CONFIG_FIELD_COUPLE_H
