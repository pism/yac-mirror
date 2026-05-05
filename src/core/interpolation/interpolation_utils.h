// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERPOLATION_UTILS_H
#define INTERPOLATION_UTILS_H

#include <math.h>

#include <yaxt.h>

#include "utils_common.h"
#include "ppm/ppm_xfuncs.h"
#include "interpolation/interpolation_internal.h"
#include "interpolation/interp_grid_internal.h"

/**
 * \file interpolation_utils.h
 *
 * \brief Utility macros and functions for interpolation operators.
 * This file contains utility macros for target field computation in
 * interpolation operators, as well as internal functions for the direct
 * interpolation operator.
 *
 * @see \ref compute_tgt_field_macros "Target field computation macros"
 */

/**
 * \defgroup compute_tgt_field_macros Target field computation macros
 *
 * \section compute_tgt_field_macros_overview Overview
 *
 * In order to avoid code duplication, macros are used to generate the inner
 * loops of \ref compute_tgt_field_stencil and \ref compute_tgt_field_direct for the
 * different combinations of:
 * - Stencil-based (multiple sources per target, with optional explicit weights;
 *   naming: `STENCIL`) vs. direct copy
 *   (single source per target; naming: `DIRECT`)
 * - With vs. without fractional masking (naming: `FRAC` vs. `NOFRAC`)
 * - Explicit vs. implicit target indexing (`tgt_pos != NULL` vs. `tgt_pos == NULL`)
 * - Different post-processing scaling options (`SCALE` parameter of the macros)
 *
 * Since these loops are performance-critical, the macros are fully expanded and
 * parametrised by the relevant expressions (e.g. the weight expression, or the
 * target index expression) to avoid any branching or redundant computations
 * inside the loops. In addition, the loops are fully parallelised with OpenMP.
 *
 * \section compute_tgt_field_macros_dispatch Dispatch structure
 *
 * The main macro is \ref COMPUTE_FIELD, which dispatches between the
 * fractional masking and no-fractional-masking cases based on the validity of
 * `frac_mask_fallback_value`, and selects the appropriate scaling variant
 * based on the values of `scale_factor` and `scale_summand`.
 *
 * \subsection compute_tgt_field_macros_stencil Stencil-based (multiple sources per target)
 *
 * All target field computation macros for the stencil-based case
 * (\ref compute_tgt_field_stencil) have the prefix `COMPUTE_FIELD_STENCIL_`.
 *
 * Their call structure is as follows:
 *
 * \dot
 * digraph compute_tgt_field_stencil_macros {
 *   rankdir=TB;
 *   node [fontname="arial"];
 *   edge [fontname="arial"];
 *
 *   fn_wgt [label="compute_tgt_field_stencil", shape=box, style=filled, fillcolor=lightblue, URL="\ref compute_tgt_field_stencil"];
 *   CF  [label="COMPUTE_FIELD\n(dispatches frac masking + scaling)", shape=box, style=filled, fillcolor=lightyellow, URL="\ref COMPUTE_FIELD"];
 *   WF  [label="COMPUTE_FIELD_STENCIL_FRAC\n(dispatches weighting + target indexing)",   shape=box, URL="\ref COMPUTE_FIELD_STENCIL_FRAC"];
 *   WNF [label="COMPUTE_FIELD_STENCIL_NOFRAC\n(dispatches weighting + target indexing)",  shape=box, URL="\ref COMPUTE_FIELD_STENCIL_NOFRAC"];
 *   WFW  [label="COMPUTE_FIELD_STENCIL_FRAC_WGT",  shape=box, style=filled, fillcolor=lightgreen, URL="\ref COMPUTE_FIELD_STENCIL_FRAC_WGT"];
 *   WFNW [label="COMPUTE_FIELD_STENCIL_FRAC_NOWGT", shape=box, style=filled, fillcolor=lightgreen, URL="\ref COMPUTE_FIELD_STENCIL_FRAC_NOWGT"];
 *   WNF_ [label="COMPUTE_FIELD_STENCIL_NOFRAC_",  shape=box, style=filled, fillcolor=lightgreen, URL="\ref COMPUTE_FIELD_STENCIL_NOFRAC_"];
 *
 *   fn_wgt -> CF;
 *   CF  -> WF  [label="w/ frac masking"];
 *   CF  -> WNF [label="w/o frac masking"];
 *   WF  -> WFW  [label="weighted sum"];
 *   WF  -> WFNW [label="unweighted sum"];
 *   WNF -> WNF_ [label="weighted or unweighted sum"];
 * }
 * \enddot
 *
 * In case fractional masking is disabled, the same inner kernel is used for
 * both weighted and unweighted cases. For the unweighted case, the weight
 * expression is set to `1.0`. This reduces code duplication while producing
 * no relevant computation overhead.
 *
 * \subsection compute_tgt_field_macros_direct Direct copy (single source per target)
 *
 * All target field computation macros for the direct copy case
 * (\ref compute_tgt_field_direct) have the prefix `COMPUTE_FIELD_DIRECT_`.
 *
 * Their call structure is simpler than the stencil-based case since there is
 * no weight dispatch — target values are computed from single source values:
 *
 * \dot
 * digraph compute_tgt_field_macros {
 *   rankdir=TB;
 *   node [fontname="arial"];
 *   edge [fontname="arial"];
 *
 *   fn_nowgt [label="compute_tgt_field_direct", shape=box, style=filled, fillcolor=lightblue, URL="\ref compute_tgt_field_direct"];
 *   CF   [label="COMPUTE_FIELD\n(dispatches frac masking + scaling)",         shape=box, style=filled, fillcolor=lightyellow, URL="\ref COMPUTE_FIELD"];
 *   NWF  [label="COMPUTE_FIELD_DIRECT_FRAC",   shape=box, style=filled, fillcolor=lightgreen, URL="\ref COMPUTE_FIELD_DIRECT_FRAC"];
 *   NWNF [label="COMPUTE_FIELD_DIRECT_NOFRAC", shape=box, style=filled, fillcolor=lightgreen, URL="\ref COMPUTE_FIELD_DIRECT_NOFRAC"];
 *
 *   fn_nowgt -> CF;
 *   CF -> NWF  [label="w/ frac masking"];
 *   CF -> NWNF [label="w/o frac masking"];
 * }
 * \enddot
 * @{
 */

//------------------------------------------------------------------------------
// Post-processing scale macros applied to the final result.
//------------------------------------------------------------------------------

//! No scaling: \f$f(x) = x\f$
#define NO_SCALING(RESULT) (RESULT)
//! Multiplicative scaling: \f$f(x) = a * x\f$
#define MULT(RESULT) ((RESULT) * scale_factor)
//! Additive scaling: \f$f(x) = x + b\f$
#define ADD(RESULT) ((RESULT) + scale_summand)
//! Combined multiplicative and additive scaling: \f$f(x) = a * x + b\f$
#define MULT_ADD(RESULT) ((RESULT) * scale_factor + scale_summand)

/**
 * Tolerance for the frac-weighted weight sum below which the fallback
 * value is used instead.
 */
#define FRAC_MASK_TOL (1e-12)

//------------------------------------------------------------------------------
// Inner kernels for target field computation
//------------------------------------------------------------------------------

/**
 * Weighted + fractional masking.
 *
 * For each target point, the kernel accumulates:
 * \f[
 *   result = \sum_i (F_{s,i} f_i w_i), \qquad
 *   fws = \sum_i (f_i w_i), \qquad
 *   ws = \sum_i w_i.
 * \f]
 *
 * It then writes:
 * \f[
 *   F_t =
 *   \begin{cases}
 *     result / fws \cdot ws, & |fws| > \text{FRAC\_MASK\_TOL}, \\
 *     fallback, & \text{otherwise}.
 *   \end{cases}
 * \f]
 * where \f$fallback\f$ is `frac_mask_fallback_value`.
 *
 * If \f$f_i = 1\f$ for all \f$i\f$, this reduces to:
 * \f[
 *   F_t = \sum_i (F_{s,i} w_i),
 * \f]
 * including cases with \f$\sum_i w_i \ne 1\f$ (e.g. conservative
 * interpolation at boundary cells with partial source coverage).
 *
 * @remark `src_field_data` is expected to hold \f$F_{s,i} f_i\f$
 *         (field pre-multiplied by the fractional mask);
 *         `frac_mask_data` holds \f$f_i\f$.
 */
#define COMPUTE_FIELD_STENCIL_FRAC_WGT(TGT_POS, WEIGHT, SCALE) \
  { \
    for (size_t l = 0; l < collection_size; ++l) { \
      double const * restrict * curr_local_field_data = \
        src_fields?src_fields[l]:NULL; \
      double const * restrict * curr_local_frac_mask_data = \
        src_frac_masks?src_frac_masks[l]:NULL; \
      double const * restrict curr_remote_field_data = \
        remote_src_fields[l * num_src_fields]; \
      double const * restrict curr_remote_frac_mask_data = \
        remote_src_frac_masks[l * num_src_fields]; \
      double * restrict curr_tgt_field = tgt_field[l]; \
      YAC_OMP_PARALLEL \
      { \
        YAC_OMP_FOR \
        for (size_t i = 0; i < tgt_count; ++i) { \
          double result = 0.0; \
          double frac_weight_sum = 0.0; \
          double weight_sum = 0.0; \
          size_t const k_bound = prefix_num_src_per_tgt[i+1]; \
          for (size_t k = prefix_num_src_per_tgt[i]; k < k_bound; ++k) { \
            double const * restrict frac_mask_data; \
            double const * restrict src_field_data; \
            if (src_field_idx[k] == SIZE_MAX) { \
              frac_mask_data = curr_remote_frac_mask_data; \
              src_field_data = curr_remote_field_data; \
            } else { \
              frac_mask_data = \
                curr_local_frac_mask_data[src_field_idx[k]]; \
              src_field_data = curr_local_field_data[src_field_idx[k]]; \
            } \
            result += src_field_data[src_idx[k]] * (WEIGHT); \
            frac_weight_sum += frac_mask_data[src_idx[k]] * (WEIGHT); \
            weight_sum += (WEIGHT); \
          } \
          curr_tgt_field[(TGT_POS)] = \
            (fabs(frac_weight_sum) > FRAC_MASK_TOL)? \
              (SCALE(result / frac_weight_sum * weight_sum)): \
              frac_mask_fallback_value; \
        } \
      } \
    } \
  }

/**
 * Unweighted + fractional masking (implicit \f$w_i = 1\f$).
 *
 * For each target point, the kernel accumulates:
 * \f[
 *   result = \sum_i (F_{s,i} f_i), \qquad
 *   fws = \sum_i f_i, \qquad
 *   N = \#\{i\}.
 * \f]
 *
 * It then writes:
 * \f[
 *   F_t =
 *   \begin{cases}
 *     result / fws \cdot N, & |fws| > \text{FRAC\_MASK\_TOL}, \\
 *     fallback, & \text{otherwise}.
 *   \end{cases}
 * \f]
 * where \f$fallback\f$ is `frac_mask_fallback_value`.
 *
 * @remark `src_field_data` is expected to hold \f$F_{s,i} f_i\f$
 *         (field pre-multiplied by the fractional mask);
 *         `frac_mask_data` holds \f$f_i\f$.
 */
#define COMPUTE_FIELD_STENCIL_FRAC_NOWGT(TGT_POS, SCALE) \
  { \
    for (size_t l = 0; l < collection_size; ++l) { \
      double const * restrict * curr_local_field_data = \
        src_fields?src_fields[l]:NULL; \
      double const * restrict * curr_local_frac_mask_data = \
        src_frac_masks?src_frac_masks[l]:NULL; \
      double const * restrict curr_remote_field_data = \
        remote_src_fields[l * num_src_fields]; \
      double const * restrict curr_remote_frac_mask_data = \
        remote_src_frac_masks[l * num_src_fields]; \
      double * restrict curr_tgt_field = tgt_field[l]; \
      YAC_OMP_PARALLEL \
      { \
        YAC_OMP_FOR \
        for (size_t i = 0; i < tgt_count; ++i) { \
          double result = 0.0; \
          double frac_weight_sum = 0.0; \
          size_t const k_start = prefix_num_src_per_tgt[i]; \
          size_t const k_bound = prefix_num_src_per_tgt[i+1]; \
          for (size_t k = k_start; k < k_bound; ++k) { \
            double const * restrict frac_mask_data; \
            double const * restrict src_field_data; \
            if (src_field_idx[k] == SIZE_MAX) { \
              frac_mask_data = curr_remote_frac_mask_data; \
              src_field_data = curr_remote_field_data; \
            } else { \
              frac_mask_data = \
                curr_local_frac_mask_data[src_field_idx[k]]; \
              src_field_data = curr_local_field_data[src_field_idx[k]]; \
            } \
            result += src_field_data[src_idx[k]]; \
            frac_weight_sum += frac_mask_data[src_idx[k]]; \
          } \
          double const weight_sum = (double)(k_bound - k_start); \
          curr_tgt_field[(TGT_POS)] = \
            (fabs(frac_weight_sum) > FRAC_MASK_TOL)? \
              (SCALE(result / frac_weight_sum * weight_sum)): \
              frac_mask_fallback_value; \
        } \
      } \
    } \
  }

/**
 * No fractional masking: plain weighted or unweighted sum.
 *
 * For each target point, the kernel accumulates:
 * \f[
 *   result = \sum_i (F_{s,i} w_i).
 * \f]
 * with \f$w_i =\f$ `weights[k]` in the weighted case and
 * \f$w_i = 1\f$ in the unweighted case.
 *
 * It then writes:
 * \f[
 *   F_t = result.
 * \f]
 * followed by the configured post-processing scale operation
 * `SCALE(result)`.
 */
#define COMPUTE_FIELD_STENCIL_NOFRAC_(TGT_POS, WEIGHT, SCALE) \
  { \
    for (size_t l = 0; l < collection_size; ++l) { \
      double const * restrict * curr_local_field_data = \
        src_fields?src_fields[l]:NULL; \
      double const * restrict curr_remote_field_data = \
        remote_src_fields[l * num_src_fields]; \
      double * restrict curr_tgt_field = tgt_field[l]; \
      YAC_OMP_PARALLEL \
      { \
        YAC_OMP_FOR \
        for (size_t i = 0; i < tgt_count; ++i) { \
          double result = 0.0; \
          size_t const k_bound = prefix_num_src_per_tgt[i+1]; \
          for (size_t k = prefix_num_src_per_tgt[i]; k < k_bound; ++k) { \
            double const * restrict src_field_data; \
            if (src_field_idx[k] == SIZE_MAX) { \
              src_field_data = curr_remote_field_data; \
            } else { \
              src_field_data = curr_local_field_data[src_field_idx[k]]; \
            } \
            result += src_field_data[src_idx[k]] * (WEIGHT); \
          } \
          curr_tgt_field[(TGT_POS)] = SCALE(result); \
        } \
      } \
    } \
  }

/**
 * Direct copy with fractional masking.
 *
 * For each collection \f$l\f$, source field \f$j\f$, and target index
 * \f$k\f$, this kernel writes:
 * \f[
 *   F_t(l,j,k) =
 *   \begin{cases}
 *     \operatorname{SCALE}\!\left(\dfrac{F_s(l,j,k)}{f(l,j,k)}\right),
 *       & |f(l,j,k)| > \text{FRAC\_MASK\_TOL}, \\
 *     fallback, & \text{otherwise},
 *   \end{cases}
 * \f]
 * where \f$f(l,j,k)\f$ is `src_frac_masks[i][j][k]` and
 * \f$fallback\f$ is `frac_mask_fallback_value`.
 *
 * @remark `src_fields` is expected to contain \f$F_s \cdot f\f$
 *         (pre-multiplied by the fractional mask), so division by
 *         \f$f\f$ reconstructs \f$F_s\f$ before applying `SCALE`.
 */
#define COMPUTE_FIELD_DIRECT_FRAC(SCALE) \
  { \
    for (size_t i = 0; i < collection_size; ++i) { \
      for (size_t j = 0; j < num_src_fields; ++j) { \
        memcpy(tgt_field[i * num_src_fields + j],  \
                src_fields[i][j], tgt_buffer_sizes[j]); \
        size_t const tgt_count = \
          tgt_buffer_sizes[j] / sizeof(***src_fields); \
        YAC_OMP_PARALLEL \
        { \
          YAC_OMP_FOR \
          for (size_t k = 0; k < tgt_count; ++k) { \
            if (fabs(src_frac_masks[i][j][k]) > FRAC_MASK_TOL) \
              tgt_field[i * num_src_fields + j][k] = \
                SCALE( \
                  tgt_field[i * num_src_fields + j][k] / \
                  src_frac_masks[i][j][k]); \
            else \
              tgt_field[i * num_src_fields + j][k] = \
                frac_mask_fallback_value; \
          } \
        } \
      } \
    } \
  }

/**
 * Direct copy without fractional masking.
 *
 * For each collection \f$l\f$, source field \f$j\f$, and target index
 * \f$k\f$, this kernel performs:
 * \f[
 *   F_t(l,j,k) = \operatorname{SCALE}(F_s(l,j,k)).
 * \f]
 *
 * Implementation-wise, the full field is copied first and then the scaling
 * operation is applied element-wise in parallel.
 */
#define COMPUTE_FIELD_DIRECT_NOFRAC(SCALE) \
  { \
    for (size_t i = 0; i < collection_size; ++i) { \
      for (size_t j = 0; j < num_src_fields; ++j) { \
        memcpy(tgt_field[i * num_src_fields + j],  \
                src_fields[i][j], tgt_buffer_sizes[j]); \
        size_t const tgt_count = \
          tgt_buffer_sizes[j] / sizeof(***src_fields); \
        YAC_OMP_PARALLEL \
        { \
          YAC_OMP_FOR \
          for (size_t k = 0; k < tgt_count; ++k) \
            tgt_field[i * num_src_fields + j][k] = \
              SCALE(tgt_field[i * num_src_fields + j][k]); \
        } \
      } \
    } \
  }

//------------------------------------------------------------------------------
// Master dispatch macros for target field computation
//------------------------------------------------------------------------------

/**
 * Stencil-based target field computation with fractional masking.
 *
 * This macro dispatches between the weighted and unweighted cases, as well as
 * between explicit and implicit target indexing.
 */
#define COMPUTE_FIELD_STENCIL_FRAC(SCALE) \
  { \
    if (weights != NULL) { \
      if (tgt_pos != NULL) \
        COMPUTE_FIELD_STENCIL_FRAC_WGT(tgt_pos[i], weights[k], SCALE) \
      else \
        COMPUTE_FIELD_STENCIL_FRAC_WGT(i, weights[k], SCALE) \
    } else { \
      if (tgt_pos != NULL) \
        COMPUTE_FIELD_STENCIL_FRAC_NOWGT(tgt_pos[i], SCALE) \
      else \
        COMPUTE_FIELD_STENCIL_FRAC_NOWGT(i, SCALE) \
    } \
  }

/**
 * Stencil-based target field computation without fractional masking.
 *
 * This macro dispatches between the weighted and unweighted cases, as well as
 * between explicit and implicit target indexing.
 */
#define COMPUTE_FIELD_STENCIL_NOFRAC(SCALE) \
  { \
    if (weights != NULL) { \
      if (tgt_pos != NULL) \
        COMPUTE_FIELD_STENCIL_NOFRAC_(tgt_pos[i], weights[k], SCALE) \
      else \
        COMPUTE_FIELD_STENCIL_NOFRAC_(i, weights[k], SCALE) \
    } else { \
      if (tgt_pos != NULL) \
        COMPUTE_FIELD_STENCIL_NOFRAC_(tgt_pos[i], 1.0, SCALE) \
      else \
        COMPUTE_FIELD_STENCIL_NOFRAC_(i, 1.0, SCALE) \
    } \
  }

/**
 * Main dispatch:
 * Determines whether to apply fractional masking based on the validity of
 * `frac_mask_fallback_value`, and then selects the appropriate scaling variant
 * based on the values of `scale_factor` and `scale_summand`.
 * @param COMPUTE_FIELD_FRAC   Macro for the fractional masking case.
 * @param COMPUTE_FIELD_NOFRAC Macro for the no-fractional-masking case.
 */
#define COMPUTE_FIELD(COMPUTE_FIELD_FRAC, COMPUTE_FIELD_NOFRAC) \
  { \
    if (YAC_FRAC_MASK_VALUE_IS_VALID(frac_mask_fallback_value)) { \
      if (scale_factor == 1.0) { \
        if (scale_summand == 0.0) COMPUTE_FIELD_FRAC(NO_SCALING) \
        else                      COMPUTE_FIELD_FRAC(ADD) \
      } else { \
        if (scale_summand == 0.0) COMPUTE_FIELD_FRAC(MULT) \
        else                      COMPUTE_FIELD_FRAC(MULT_ADD) \
      } \
    } else { \
      if (scale_factor == 1.0) { \
        if (scale_summand == 0.0) COMPUTE_FIELD_NOFRAC(NO_SCALING) \
        else                      COMPUTE_FIELD_NOFRAC(ADD) \
      } else { \
        if (scale_summand == 0.0) COMPUTE_FIELD_NOFRAC(MULT) \
        else                      COMPUTE_FIELD_NOFRAC(MULT_ADD) \
      } \
    } \
  }

/** @} */ // end of compute_tgt_field_macros group

/**
 * @brief Compute target field values using stencil-based summation of source
 *        data (sparse-matrix-vector multiply), optionally applying
 *        \ref frac_mask_desc "fractional masking" and scaling.
 *
 * This routine accumulates contributions from multiple source points per
 * target point using a prefix-sum encoded stencil.
 *
 * If no weights are provided, all source contributions are weighted equally
 * (unweighted sum).
 *
 * This routine can also optionally apply
 * \ref frac_mask_desc "fractional masking" and scaling.
 *
 * The user has to provide the locally available source field. All source field
 * data required from other processes has to be gathered by the user beforehand
 * and provided in the dedicated buffers.
 *
 * @param[in]  src_fields               Local source field data.\n
 *                                      dimensions: [collection_size][num_src_fields][local_points].\n
 *                                      When fractional masking is enabled,
 *                                      each value must already be
 *                                      pre-multiplied by the corresponding
 *                                      fractional mask value
 *                                      (i.e. `Fs_i * f_i`, not `Fs_i`).
 * @param[in]  src_frac_masks           Local source fractional mask.\n
 *                                      (same structure as `src_fields`;
 *                                       values are expected to be in the range
 *                                       of `[0.0;1.0]`;
 *                                       ignored when
 *                                       `frac_mask_fallback_value` is
 *                                       \ref YAC_FRAC_MASK_NO_VALUE).
 * @param[in]  remote_src_fields        Received source field contributions
 *                                      from other ranks\n
 *                                      dimensions: [collection_size][required_remote_points].\n
 *                                      Received source data of all fields of
 *                                      each collection is expected to be in a
 *                                      single contiguous buffer, therefore this
 *                                      argument is missing the "num_src_fields"
 *                                      dimension.\n
 *                                      Same pre-multiplication requirement as
 *                                      `src_fields` applies.
 * @param[in]  remote_src_frac_masks    Received fractional masks for
 *                                      remote source data\n
 *                                      (same structure as `remote_src_fields`;
 *                                       values are expected to be in the range
 *                                       of [0.0;1.0];
 *                                       ignored when
 *                                       `frac_mask_fallback_value` is
 *                                       \ref YAC_FRAC_MASK_NO_VALUE).
 * @param[out] tgt_field                Output buffers.
 *                                      dimensions: [collection_size][tgt_points].
 * @param[in]  tgt_pos                  Indices of target points to be computed
 *                                      (`length = tgt_count`).
 * @param[in]  tgt_count                Number of target points to be computed.
 * @param[in]  prefix_num_src_per_tgt   Prefix-sum array encoding the number
 *                                      of source contributions per target.\n
 *                                      `Length = tgt_count + 1`\n
 *                                      Where:
 *                                      `prefix_num_src_per_tgt[i+1] -
 *                                      prefix_num_src_per_tgt[i]` gives the
 *                                      number of sources for i'th target point.
 * @param[in]  weights                  Interpolation weights for each
 *                                      source contribution. If NULL, all
 *                                      contributions are weighted equally
 *                                      (unweighted sum).
 * @param[in]  src_field_idx            Source field index for each
 *                                      contribution.\n
 *                                      `SIZE_MAX` indicates that the
 *                                      contribution originates from remote
 *                                      process gathered in `remote_src_fields`
 *                                      and `remote_src_frac_masks`
 * @param[in]  src_idx                  Source index within the chosen
 *                                      source field.\n
 *                                      In case of remote data
 *                                      (`src_field_idx == SIZE_MAX`), it is the
 *                                      index in the contiguous buffer containing
 *                                      received data for all source fields of
 *                                      a collection.
 * @param[in]  num_src_fields           Number of source fields.
 * @param[in]  collection_size          Number of field collections.
 * @param[in]  frac_mask_fallback_value Fallback value, which is applied to a
 *                                      target point if the sum of associated
 *                                      fractional mask values is below
 *                                      \ref FRAC_MASK_TOL, i.e. effectively
 *                                      zero.\n
 *                                      Pass \ref YAC_FRAC_MASK_NO_VALUE to
 *                                      disable fractional masking.
 * @param[in]  scale_factor             Scaling factor applied to the final
 *                                      weighted sum.\n
 *                                      Not applied, if the
 *                                      `frac_mask_fallback_value` is assigned
 *                                      to a target.
 * @param[in]  scale_summand            Summand added to the scaled result.
 *                                      Not applied, if the
 *                                      `frac_mask_fallback_value` is assigned
 *                                      to a target.
 */
static inline void compute_tgt_field_stencil(
  double const * restrict ** src_fields,
  double const * restrict ** src_frac_masks,
  double const * restrict * remote_src_fields,
  double const * restrict * remote_src_frac_masks,
  double * restrict * tgt_field,
  size_t const * restrict tgt_pos,
  size_t tgt_count, size_t const * restrict prefix_num_src_per_tgt,
  double const * restrict weights,
  size_t const * restrict src_field_idx,
  size_t const * restrict src_idx,
  size_t num_src_fields, size_t collection_size,
  double frac_mask_fallback_value,
  double scale_factor, double scale_summand) {

  // return if there is nothing to do
  if (tgt_count == 0) return;

  // Generate code for target field computation
  COMPUTE_FIELD(COMPUTE_FIELD_STENCIL_FRAC, COMPUTE_FIELD_STENCIL_NOFRAC)
}

/**
 * @brief Copy source field values to target buffers, optionally applying
 *        \ref frac_mask_desc "fractional masking" and scaling.
 *
 * This is the direct (1-to-1, no stencil) variant of
 * \ref compute_tgt_field_stencil. It is used for interpolation operators that
 * perform a point-to-point copy (e.g. direct and raw-exchange operators). This
 * routine will copy the source field values into a buffer whose contents will
 * then be directly copied to the target field buffers, without any further
 * processing on the target side. In case scaling and/or fractional masking is
 * requested, the source field values will be pre-processed before being
 * copied to the send buffer.
 *
 * @param[in]  src_fields               Local source field data.\n
 *                                      dimensions: [collection_size][num_src_fields][points].\n
 *                                      When fractional masking is enabled, each
 *                                      value must already be pre-multiplied
 *                                      by the corresponding fractional mask
 *                                      value (i.e. `Fs_i * f_i`, not `Fs_i`).
 * @param[in]  src_frac_masks           Local source fractional mask.\n
 *                                      (same structure as `src_fields`;
 *                                       values are expected to be in the range
 *                                       of `[0.0;1.0]`;
 *                                       ignored when
 *                                       `frac_mask_fallback_value` is
 *                                       \ref YAC_FRAC_MASK_NO_VALUE).
 * @param[out] tgt_field                Output buffers.
 *                                      dimensions: [collection_size * num_src_fields][points].
 * @param[in]  tgt_buffer_sizes         Byte size of each target field buffer
 *                                      (`length = num_src_fields`).
 * @param[in]  num_src_fields           Number of source fields.
 * @param[in]  collection_size          Number of field collections.
 * @param[in]  frac_mask_fallback_value Fallback value, which is applied to a
 *                                      target point if the sum of associated
 *                                      fractional mask values is below
 *                                      \ref FRAC_MASK_TOL, i.e. effectively
 *                                      zero.\n
 *                                      Pass \ref YAC_FRAC_MASK_NO_VALUE to
 *                                      disable fractional masking.
 * @param[in]  scale_factor             Multiplicative scaling factor.\n
 *                                      Not applied, if the
 *                                      `frac_mask_fallback_value` is assigned
 *                                      to a target.
 * @param[in]  scale_summand            Additive scaling summand.\n
 *                                      Not applied, if the
 *                                      `frac_mask_fallback_value` is assigned
 *                                      to a target.
 */
static inline void compute_tgt_field_direct(
  double const * restrict ** src_fields,
  double const * restrict ** src_frac_masks,
  double * restrict * tgt_field,
  size_t * restrict tgt_buffer_sizes,
  size_t num_src_fields, size_t collection_size,
  double frac_mask_fallback_value,
  double scale_factor, double scale_summand)  {

  // Generate code for target field computation
  COMPUTE_FIELD(COMPUTE_FIELD_DIRECT_FRAC, COMPUTE_FIELD_DIRECT_NOFRAC)
}

// Cleanup target field computation macros to avoid pollution of the
// global namespace.
#undef COMPUTE_FIELD_STENCIL_FRAC
#undef COMPUTE_FIELD_STENCIL_NOFRAC
#undef COMPUTE_FIELD_STENCIL_FRAC_WGT
#undef COMPUTE_FIELD_STENCIL_FRAC_NOWGT
#undef COMPUTE_FIELD_STENCIL_NOFRAC_
#undef COMPUTE_FIELD_DIRECT_NOFRAC
#undef COMPUTE_FIELD_DIRECT_FRAC
#undef MULT_ADD
#undef ADD
#undef MULT
#undef NO_SCALING
#undef COMPUTE_FIELD
#undef FRAC_MASK_TOL

/**
 * @brief Assert that a local `with_frac_mask` flag is consistent with the
 *        `frac_mask_fallback_value` that was passed to the constructor.
 *
 * This macro is intended to be placed at the top of execute callbacks that
 * carry a pre-checked `with_frac_mask` member.  It guards against cases
 * where a different fallback value is supplied at execution time than was
 * used when the operator was constructed.
 *
 * @param ROUTINE  String literal used in the error message.
 */
#define CHECK_WITH_FRAC_MASK(ROUTINE) \
  YAC_ASSERT_F( \
    with_frac_mask == \
    YAC_FRAC_MASK_VALUE_IS_VALID(frac_mask_fallback_value), \
    "ERROR(%s) " \
    "with_frac_mask does not match value provided to constructor\n" \
    "(frac_mask_fallback_value = %lf with_frac_mask = %d " \
    "with_frac_mask(constructor) %d)", (ROUTINE), \
    frac_mask_fallback_value, \
    frac_mask_fallback_value != YAC_FRAC_MASK_NO_VALUE, with_frac_mask)

// -----------------------------------------------------------------------
// Base assertion macros for interp_grid operations
// -----------------------------------------------------------------------

#define YAC_INTERP_GRID_ASSERT_F(INTERP_GRID, ROUTINE_NAME, EXP, FMT, ...) \
  YAC_ASSERT_F( \
    (EXP), "ERROR(" #ROUTINE_NAME "): " FMT " " \
    "(source grid: %s; target grid: %s)", \
    __VA_ARGS__, \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID))

#define YAC_INTERP_GRID_ASSERT(INTERP_GRID, ROUTINE_NAME, EXP, MSG) \
  YAC_INTERP_GRID_ASSERT_F(INTERP_GRID, ROUTINE_NAME, EXP, MSG "%s", "")

#define YAC_INTERP_GRID_FIELD_ASSERT_F(INTERP_GRID, ROUTINE_NAME, EXP, FMT, ...) \
  YAC_ASSERT_F( \
    (EXP), "ERROR(" #ROUTINE_NAME "): " FMT " " \
    "(source grid: %s; source field location: %s; " \
    "target grid: %s; target field location: %s)", \
    __VA_ARGS__, \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define YAC_INTERP_GRID_FIELD_ASSERT(INTERP_GRID, ROUTINE_NAME, EXP, MSG) \
  YAC_INTERP_GRID_FIELD_ASSERT_F(INTERP_GRID, ROUTINE_NAME, EXP, MSG "%s", "")

// -----------------------------------------------------------------------
// Validation macros for interp_grid operations
// -----------------------------------------------------------------------

// Helper macro to check if source fields exist
#define CHECK_INTERP_GRID_HAS_SRC_FIELDS(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_ASSERT( \
    INTERP_GRID, ROUTINE_NAME, \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) != 0, \
    "Number of source fields is 0.")

#define CHECK_INTERP_GRID_SRC_FIELD_IDX_VALID(INTERP_GRID, SRC_FIELD_IDX, ROUTINE_NAME) \
  CHECK_INTERP_GRID_HAS_SRC_FIELDS(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_ASSERT_F( \
    INTERP_GRID, ROUTINE_NAME, (SRC_FIELD_IDX) < yac_interp_grid_get_num_src_fields(INTERP_GRID), \
    "invalid src_field_idx. Got %zu, expected < %zu", \
    (size_t)(SRC_FIELD_IDX), yac_interp_grid_get_num_src_fields(INTERP_GRID))

#define CHECK_INTERP_GRID_SRC_FIELD_LOCATION_CORNER_CELL_EDGE(INTERP_GRID, LOCATION, ROUTINE_NAME) \
  CHECK_INTERP_GRID_HAS_SRC_FIELDS(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_FIELD_ASSERT( \
    INTERP_GRID, ROUTINE_NAME, \
    ((LOCATION) == YAC_LOC_CORNER) || \
    ((LOCATION) == YAC_LOC_CELL) || \
    ((LOCATION) == YAC_LOC_EDGE), \
    "Expected source fields defined as CORNER, CELL, or EDGE")

#define CHECK_INTERP_GRID_NUM_SRC_FIELDS_SINGLE(INTERP_GRID, ROUTINE_NAME) \
  CHECK_INTERP_GRID_HAS_SRC_FIELDS(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_FIELD_ASSERT_F( \
    INTERP_GRID, ROUTINE_NAME, \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) == 1, \
    "Invalid number of source fields. Got %zu, expected 1.", \
    yac_interp_grid_get_num_src_fields(INTERP_GRID))

#define CHECK_INTERP_GRID_SRC_FIELD_IS_CELL(INTERP_GRID, SRC_FIELD_IDX, ROUTINE_NAME) \
  CHECK_INTERP_GRID_SRC_FIELD_IDX_VALID(INTERP_GRID, SRC_FIELD_IDX, ROUTINE_NAME) \
  YAC_INTERP_GRID_FIELD_ASSERT( \
    INTERP_GRID, ROUTINE_NAME, \
    yac_interp_grid_get_src_field_location(INTERP_GRID, SRC_FIELD_IDX) == YAC_LOC_CELL, \
    "Expected source fields defined as CELL")

#define CHECK_INTERP_GRID_TGT_FIELD_IS_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_INTERP_GRID_FIELD_ASSERT( \
    INTERP_GRID, ROUTINE_NAME, \
    yac_interp_grid_get_tgt_field_location(INTERP_GRID) == YAC_LOC_CELL, \
    "Expected target fields defined as CELL")

// -----------------------------------------------------------------------
// Interpolation buffer helpers
// -----------------------------------------------------------------------

enum yac_interpolation_buffer_type {
  SEND_BUFFER,
  RECV_BUFFER,
};

struct yac_interpolation_buffer {

  double ** buffer;
  size_t * buffer_sizes;
};

struct yac_interpolation_buffer yac_interpolation_buffer_init(
  Xt_redist * redists, size_t num_fields, size_t collection_size,
  enum yac_interpolation_buffer_type type);

struct yac_interpolation_buffer yac_interpolation_buffer_init_2(
  Xt_redist * redists, size_t * min_buffer_sizes, size_t num_fields,
  size_t collection_size, enum yac_interpolation_buffer_type type);

struct yac_interpolation_buffer yac_interpolation_buffer_copy(
  struct yac_interpolation_buffer buffer, size_t num_fields,
  size_t collection_size);

void yac_interpolation_buffer_free(struct yac_interpolation_buffer * buffer);

#endif // INTERPOLATION_UTILS_H
