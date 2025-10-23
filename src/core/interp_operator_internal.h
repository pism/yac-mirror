// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_INTERP_OPERATOR_INTERNAL_H
#define YAC_INTERP_OPERATOR_INTERNAL_H

#include "interp_operator.h"

/**
 * @brief Virtual function table for interpolation operators.
 *
 * This structure defines the set of operations that all interpolation
 * operators must implement. Used internally for polymorphic behavior.
 */
struct yac_interp_operator_vtable {
  int (*is_source)(struct yac_interp_operator *interp);
  int (*is_target)(struct yac_interp_operator *interp);
  void (*execute)(
    struct yac_interp_operator *interp,
    double ***src_fields, double ***src_frac_masks,
    double **tgt_field, double frac_mask_fallback_value,
    double scale_factor, double scale_summand);
  void (*execute_put)(
    struct yac_interp_operator *interp,
    double ***src_fields, double ***src_frac_masks,
    int is_target, double frac_mask_fallback_value,
    double scale_factor, double scale_summand);
  void (*execute_get)(
    struct yac_interp_operator *interp,
    double **tgt_field, double frac_mask_fallback_value,
    double scale_factor, double scale_summand);
  void (*execute_get_async)(
    struct yac_interp_operator *interp,
    double **tgt_field, double frac_mask_fallback_value,
    double scale_factor, double scale_summand);
  enum YAC_INTERP_TEST_STATUS (*execute_put_test)(
    struct yac_interp_operator *interp);
  enum YAC_INTERP_TEST_STATUS (*execute_get_test)(
    struct yac_interp_operator *interp);
  void (*execute_wait)(struct yac_interp_operator *interp);
  struct yac_interp_operator *(*copy)(
    struct yac_interp_operator *interp);
  void (*delete)(struct yac_interp_operator *interp);
};

/**
 * @brief Abstract interpolation operator type.
 *
 * Acts as a base class for all concrete interpolation operators.
 * Polymorphic behavior is provided via the vtable.
 */
struct yac_interp_operator {
  const struct yac_interp_operator_vtable *vtable;
};

#endif // YAC_INTERP_OPERATOR_INTERNAL_H
