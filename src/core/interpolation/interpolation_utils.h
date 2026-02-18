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
 * @brief Compute target field values optionally using weighted sums of
 *        source data and optionally applying
 *        \ref frac_mask_desc "fractional masking".
 *
 * This routine computes a target field based on the provided source data
 * and weights. This is basically a sparse-matrix-vector multiplication.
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
 * Each target point @p tgt_pos[i] is computed as a (weighted or unweighted)
 * sum of source values (from local or remote processes).
 *
 * @param[in]  src_fields               Local source field data.\n
 *                                      dimensions: [collection_size][num_src_fields][local_points].
 * @param[in]  src_frac_masks           Local source fractional mask.\n
 *                                      (same structure as @p src_fields;
 *                                       values are expected to be in the range
 *                                       of [0.0;1.0]).
 * @param[in]  remote_src_fields        Received source field contributions
 *                                      from other ranks\n
 *                                      dimensions: [collection_size][required_remote_points].\n
 *                                      Received source data of all fields of
 *                                      each collection is expected to be in a
 *                                      single contiguous buffer, therefore this
 *                                      argument is missing the "num_src_fields"
 *                                      dimension.
 * @param[in]  remote_src_frac_masks    Received fractional masks for
 *                                      remote source data\n
 *                                      (same structure as @p remote_src_fields).
 * @param[out] tgt_field                Target field values to be computed,
 *                                      array of dimension
 *                                      [collection_size][tgt_points].
 *
 * @param[in]  tgt_pos                  Indices of target points to be computed
 *                                      (length = @p tgt_count).
 * @param[in]  tgt_count                Number of target points to be computed.
 * @param[in]  prefix_num_src_per_tgt   Prefix-sum array encoding the number
 *                                      of source contributions per target.\n
 *                                      Length = @p tgt_count + 1\n
 *                                      Where:
 *                                      prefix_num_src_per_tgt[i+1] -
 *                                      prefix_num_src_per_tgt[i] gives the
 *                                      number of sources for i'th target point.
 * @param[in]  weights                  Interpolation weights for each
 *                                      source contribution. If NULL, all
 *                                      contributions are weighted equally
 *                                      (unweighted sum).
 * @param[in]  src_field_idx            Source field index for each
 *                                      contribution.\n
 *                                      `SIZE_MAX` indicates that the
 *                                      contribution originates from remote
 *                                      process gathered in @p remote_src_fields
 *                                      and @p remote_src_frac_masks
 * @param[in]  src_idx                  Source index within the chosen
 *                                      source field.\n
 *                                      In case of remote data
 *                                      (src_field_idx == SIZE_MAX), it is the
 *                                      index in the contiguous buffer containing
 *                                      received data for all source fields of
 *                                      a collection.
 * @param[in]  num_src_fields           Number of source fields.
 * @param[in]  collection_size          Number of field collections.
 * @param[in]  frac_mask_fallback_value Value to used, if the sum of fractional
 *                                      mask values of all source contributions
 *                                      for a target is 0.0.\n
 *                                      If it is \ref YAC_FRAC_MASK_NO_VALUE,
 *                                      no fractional masking will be applied.
 * @param[in]  scale_factor             Scaling factor applied to the final
 *                                      weighted sum.\n
 *                                      Not applied, if the
 *                                      @p frac_mask_fallback_value is assigned
 *                                      to a target.
 * @param[in]  scale_summand            Summand added to the scaled result.
 *                                      Not applied, if the
 *                                      @p frac_mask_fallback_value is assigned
 *                                      to a target.
 */
static inline void compute_tgt_field_wgt(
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

#define FRAC_MASK_TOL (1e-12)

#define COMPUTE_TGT_FIELD_WGT_FRAC_(TGT_POS, WEIGHT, SCALE) \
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
          } \
          curr_tgt_field[(TGT_POS)] = \
            (fabs(frac_weight_sum) > FRAC_MASK_TOL)? \
              (SCALE(result / frac_weight_sum)): \
              frac_mask_fallback_value; \
        } \
      } \
    } \
  }

#define COMPUTE_TGT_FIELD_WGT_NOFRAC_(TGT_POS, WEIGHT, SCALE) \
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

#define COMPUTE_TGT_FIELD_WGT(COMPUTE, SCALE) \
  { \
    if (weights != NULL) { \
      if (tgt_pos != NULL) COMPUTE(tgt_pos[i], weights[k], SCALE) \
      else                 COMPUTE(i, weights[k], SCALE) \
    } else { \
      if (tgt_pos != NULL) COMPUTE(tgt_pos[i], 1.0, SCALE) \
      else                 COMPUTE(i, 1.0, SCALE) \
    } \
  }

#define COMPUTE_TGT_FIELD_WGT_FRAC(SCALE) \
  COMPUTE_TGT_FIELD_WGT(COMPUTE_TGT_FIELD_WGT_FRAC_, SCALE)

#define COMPUTE_TGT_FIELD_WGT_NOFRAC(SCALE) \
  COMPUTE_TGT_FIELD_WGT(COMPUTE_TGT_FIELD_WGT_NOFRAC_, SCALE)

#define NO_SCALING(RESULT) (RESULT)
#define MULT(RESULT) ((RESULT) * scale_factor)
#define ADD(RESULT) ((RESULT) + scale_summand)
#define MULT_ADD(RESULT) ((RESULT) * scale_factor + scale_summand)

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

  COMPUTE_FIELD(COMPUTE_TGT_FIELD_WGT_FRAC, COMPUTE_TGT_FIELD_WGT_NOFRAC)

#undef COMPUTE_TGT_FIELD_WGT
#undef COMPUTE_TGT_FIELD_WGT_FRAC
#undef COMPUTE_TGT_FIELD_WGT_NOFRAC
#undef COMPUTE_TGT_FIELD_WGT_FRAC_
#undef COMPUTE_TGT_FIELD_WGT_NOFRAC_
}

static inline void compute_tgt_field(
  double const * restrict ** src_fields,
  double const * restrict ** src_frac_masks,
  double * restrict * tgt_field,
  size_t * restrict tgt_buffer_sizes,
  size_t num_src_fields, size_t collection_size,
  double frac_mask_fallback_value,
  double scale_factor, double scale_summand)  {

#define COMPUTE_TGT_FIELD_FRAC(SCALE) \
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

#define COMPUTE_TGT_FIELD_NOFRAC(SCALE) \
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

  COMPUTE_FIELD(COMPUTE_TGT_FIELD_FRAC, COMPUTE_TGT_FIELD_NOFRAC)

#undef COMPUTE_TGT_FIELD_NOFRAC
#undef COMPUTE_TGT_FIELD_FRAC
}

#undef MULT_ADD
#undef ADD
#undef MULT
#undef NO_SCALING
#undef COMPUTE_FIELD
#undef FRAC_MASK_TOL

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

// Validation macros for interp_grid operations

#define CHECK_INTERP_GRID_SRC_FIELD_IDX_VALID(INTERP_GRID, SRC_FIELD_IDX, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    (INTERP_GRID)->num_src_fields != 0, \
    "ERROR(" #ROUTINE_NAME "): Number of source fields is 0. " \
    "(source grid: %s; target grid: %s)", \
    (INTERP_GRID)->src_grid_name, (INTERP_GRID)->tgt_grid_name) \
  YAC_ASSERT_F( \
    (SRC_FIELD_IDX) < (INTERP_GRID)->num_src_fields, \
    "ERROR(" #ROUTINE_NAME "): invalid src_field_idx. " \
    "Got %zu, expected < %zu (source grid: %s; target grid: %s)", \
    (SRC_FIELD_IDX), (INTERP_GRID)->num_src_fields, \
    (INTERP_GRID)->src_grid_name, (INTERP_GRID)->tgt_grid_name)

#define CHECK_INTERP_GRID_SRC_FIELD_LOCATION_CORNER_CELL_EDGE(INTERP_GRID, LOCATION, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    ((LOCATION) == YAC_LOC_CORNER) || \
    ((LOCATION) == YAC_LOC_CELL) || \
    ((LOCATION) == YAC_LOC_EDGE), \
    "ERROR(" #ROUTINE_NAME "): Expected source fields " \
    "defined as CORNER, CELL, or EDGE (source grid: %s; " \
    "source field location: %s; target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_INTERP_GRID_NUM_SRC_FIELDS_SINGLE(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) != 0, \
    "ERROR(" #ROUTINE_NAME "): Number of source fields is 0. " \
    "(source grid: %s; target grid: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID)) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) == 1, \
    "ERROR(" #ROUTINE_NAME "): Invalid number of source fields. " \
    "Got %zu, expected 1. " \
    "(source grid: %s; source field location: %s; target grid: %s; " \
    "target field location: %s)", \
    yac_interp_grid_get_num_src_fields(INTERP_GRID), \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_INTERP_GRID_SRC_FIELD_IS_CELL(INTERP_GRID, SRC_FIELD_IDX, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    (INTERP_GRID)->src_fields[SRC_FIELD_IDX].location == YAC_LOC_CELL, \
    "ERROR(" #ROUTINE_NAME "): Expected source fields " \
    "defined as CELL (source grid: %s; source field location: %s; " \
    "target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_INTERP_GRID_TGT_FIELD_IS_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    (INTERP_GRID)->tgt_field.location == YAC_LOC_CELL, \
    "ERROR(" #ROUTINE_NAME "): Expected target fields " \
    "defined as CELL (source grid: %s; source field location: %s; " \
    "target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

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
