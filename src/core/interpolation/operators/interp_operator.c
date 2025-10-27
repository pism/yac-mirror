// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interpolation/operators/interp_operator_internal.h"

int yac_interp_operator_is_source(struct yac_interp_operator *interp) {
  return interp->vtable->is_source(interp);
}

int yac_interp_operator_is_target(struct yac_interp_operator *interp) {
  return interp->vtable->is_target(interp);
}

void yac_interp_operator_execute(
  struct yac_interp_operator *interp,
  double ***src_fields, double ***src_frac_masks,
  double **tgt_field, double frac_mask_fallback_value,
  double scale_factor, double scale_summand) {
  interp->vtable->execute(
    interp, src_fields, src_frac_masks, tgt_field,
    frac_mask_fallback_value, scale_factor, scale_summand);
}

void yac_interp_operator_execute_put(
  struct yac_interp_operator *interp,
  double ***src_fields, double ***src_frac_masks,
  int is_target, double frac_mask_fallback_value,
  double scale_factor, double scale_summand) {
  interp->vtable->execute_put(
    interp, src_fields, src_frac_masks, is_target,
    frac_mask_fallback_value, scale_factor, scale_summand);
}

void yac_interp_operator_execute_get(
  struct yac_interp_operator *interp,
  double **tgt_field, double frac_mask_fallback_value,
  double scale_factor, double scale_summand) {
  interp->vtable->execute_get(
    interp, tgt_field, frac_mask_fallback_value,
    scale_factor, scale_summand);
}

void yac_interp_operator_execute_get_async(
  struct yac_interp_operator *interp,
  double **tgt_field, double frac_mask_fallback_value,
  double scale_factor, double scale_summand) {
  interp->vtable->execute_get_async(
    interp, tgt_field, frac_mask_fallback_value,
    scale_factor, scale_summand);
}

enum YAC_INTERP_TEST_STATUS yac_interp_operator_execute_put_test(
  struct yac_interp_operator *interp) {
  return interp->vtable->execute_put_test(interp);
}

enum YAC_INTERP_TEST_STATUS yac_interp_operator_execute_get_test(
  struct yac_interp_operator *interp) {
  return interp->vtable->execute_get_test(interp);
}

void yac_interp_operator_execute_wait(struct yac_interp_operator *interp) {
  interp->vtable->execute_wait(interp);
}

struct yac_interp_operator *yac_interp_operator_copy(
  struct yac_interp_operator *interp) {
  return interp->vtable->copy(interp);
}

void yac_interp_operator_delete(struct yac_interp_operator *interp) {
  interp->vtable->delete(interp);
}
