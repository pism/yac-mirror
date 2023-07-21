/**
 * @file interpolation_sum_mvp_at_src.c
 *
 * @copyright Copyright  (C)  2023 Moritz Hanke <hanke@dkrz.de>
 *                                 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <string.h>

#include "interpolation_sum_mvp_at_src.h"
#include "utils.h"
#include "yaxt.h"
#include "interpolation_utils.h"

static int yac_interpolation_sum_mvp_at_src_is_source(
  struct interpolation_type * interp);
static int yac_interpolation_sum_mvp_at_src_is_target(
  struct interpolation_type * interp);
static void yac_interpolation_sum_mvp_at_src_execute(
  struct interpolation_type * interp,
  double *** src_fields, double ** tgt_field,
  double scale_factor, double scale_summand);
static void yac_interpolation_sum_mvp_at_src_execute_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);
static void yac_interpolation_sum_mvp_at_src_execute_put(
  struct interpolation_type * interp, double *** src_fields,
  int is_target, double scale_factor, double scale_summand);
static void yac_interpolation_sum_mvp_at_src_execute_put_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks,
  int is_target, double frac_mask_fallback_value,
  double scale_factor, double scale_summand);
static void yac_interpolation_sum_mvp_at_src_execute_get(
  struct interpolation_type * interp, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);
static struct interpolation_type * yac_interpolation_sum_mvp_at_src_copy(
  struct interpolation_type * interp);
static void yac_interpolation_sum_mvp_at_src_delete(
  struct interpolation_type * interp);

static struct interpolation_type_vtable const interpolation_sum_mvp_at_src_vtable = {
  .is_source        = yac_interpolation_sum_mvp_at_src_is_source,
  .is_target        = yac_interpolation_sum_mvp_at_src_is_target,
  .execute          = yac_interpolation_sum_mvp_at_src_execute,
  .execute_frac     = yac_interpolation_sum_mvp_at_src_execute_frac,
  .execute_put      = yac_interpolation_sum_mvp_at_src_execute_put,
  .execute_put_frac = yac_interpolation_sum_mvp_at_src_execute_put_frac,
  .execute_get      = yac_interpolation_sum_mvp_at_src_execute_get,
  .copy             = yac_interpolation_sum_mvp_at_src_copy,
  .delete           = yac_interpolation_sum_mvp_at_src_delete,
};

struct interpolation_sum_mvp_at_src {

  struct interpolation_type_vtable const * vtable;

  size_t collection_size;
  int with_frac_mask;

  Xt_redist halo_redist;
  size_t * halo_sizes;
  double ** halo_buffers;
  size_t tgt_count;
  enum buffer_state result_buffer_state;
  double ** result_buffer;
  size_t * num_src_per_tgt;
  double * weights;
  size_t * src_field_idx;
  size_t * src_idx;
  size_t num_src_fields;
  double ** src_fields_buffer;
  Xt_redist result_redist;
  Xt_request result_request;
  int is_source;
  int is_target;
};

static struct interpolation_type * yac_interpolation_sum_mvp_at_src_new_(
  size_t collection_size, Xt_redist halo_redist, size_t * halo_sizes,
  size_t tgt_count, size_t * num_src_per_tgt, double * weights,
  size_t * src_field_idx, size_t * src_idx, size_t num_src_fields,
  Xt_redist result_redist, int with_frac_mask) {

  struct interpolation_sum_mvp_at_src * mvp_at_src =
    xmalloc(1 * sizeof(*mvp_at_src));

  size_t total_num_src = 0;
  for (size_t i = 0; i < tgt_count; ++i) total_num_src += num_src_per_tgt[i];

  mvp_at_src->vtable = &interpolation_sum_mvp_at_src_vtable;
  mvp_at_src->collection_size = collection_size;
  mvp_at_src->with_frac_mask = with_frac_mask;
  mvp_at_src->result_request = XT_REQUEST_NULL;
  mvp_at_src->halo_redist = halo_redist;
  mvp_at_src->halo_sizes = halo_sizes;
  mvp_at_src->halo_buffers =
    interpolation_setup_src_buffer(
      halo_sizes, num_src_fields,
      with_frac_mask?2*collection_size:collection_size);
  mvp_at_src->tgt_count = tgt_count;
  size_t result_buffer_size = tgt_count * sizeof(*(mvp_at_src->result_buffer));
  mvp_at_src->result_buffer_state = BUFFER_UNUSED;
  mvp_at_src->result_buffer =
    interpolation_setup_src_buffer(&result_buffer_size, 1, collection_size);
  mvp_at_src->num_src_per_tgt = COPY_DATA(num_src_per_tgt, tgt_count);
  mvp_at_src->weights =
    (weights != NULL)?COPY_DATA(weights, total_num_src):NULL;
  mvp_at_src->src_field_idx = COPY_DATA(src_field_idx, total_num_src);
  mvp_at_src->src_idx = COPY_DATA(src_idx, total_num_src);
  mvp_at_src->num_src_fields = num_src_fields;
  mvp_at_src->src_fields_buffer =
    xmalloc(
      (with_frac_mask?2*collection_size:collection_size) * num_src_fields *
      sizeof(*(mvp_at_src->src_fields_buffer)));
  mvp_at_src->result_redist = result_redist;
  mvp_at_src->is_source =
    (halo_redist != NULL) ||
    ((result_redist != NULL) &&
     (xt_redist_get_num_send_msg(result_redist) > 0));
  mvp_at_src->is_target =
    (result_redist != NULL) &&
    (xt_redist_get_num_recv_msg(result_redist) > 0);

  return (struct interpolation_type *)mvp_at_src;
}

struct interpolation_type * yac_interpolation_sum_mvp_at_src_new(
  size_t collection_size, Xt_redist * halo_redists,
  size_t tgt_count, size_t * num_src_per_tgt, double * weights,
  size_t * src_field_idx, size_t * src_idx,
  size_t num_src_fields, Xt_redist result_redist_, int with_frac_mask) {

  Xt_redist halo_redist =
    combine_redists(
      halo_redists, num_src_fields,
      with_frac_mask?2*collection_size:collection_size);
  if ((halo_redist != NULL) &&
      (num_src_fields == 1) &&
      (collection_size == 1) &&
      !with_frac_mask)
    halo_redist = xt_redist_copy(halo_redist);

  Xt_redist result_redist =
    combine_redists(&result_redist_, 1, collection_size);
  if ((result_redist != NULL) && (collection_size == 1))
    result_redist = xt_redist_copy(result_redist);

  size_t * halo_sizes =
    get_buffer_sizes(
      halo_redists, num_src_fields, xt_redist_get_recv_buffer_size);

  return
    yac_interpolation_sum_mvp_at_src_new_(
      collection_size, halo_redist, halo_sizes, tgt_count, num_src_per_tgt,
      weights, src_field_idx, src_idx, num_src_fields, result_redist,
      with_frac_mask);
}

static int yac_interpolation_sum_mvp_at_src_is_source(
  struct interpolation_type * interp) {

  struct interpolation_sum_mvp_at_src * sum_mvp_at_src =
    (struct interpolation_sum_mvp_at_src *)interp;

  return sum_mvp_at_src->is_source;
}

static int yac_interpolation_sum_mvp_at_src_is_target(
  struct interpolation_type * interp) {

  struct interpolation_sum_mvp_at_src * sum_mvp_at_src =
    (struct interpolation_sum_mvp_at_src *)interp;

  return sum_mvp_at_src->is_target;
}

static void yac_interpolation_sum_mvp_at_src_execute(
  struct interpolation_type * interp,
  double *** src_fields, double ** tgt_field,
  double scale_factor, double scale_summand) {

  yac_interpolation_sum_mvp_at_src_execute_frac(
    interp, src_fields, NULL, tgt_field, YAC_FRAC_MASK_NO_VALUE,
    scale_factor, scale_summand);
}

static void yac_interpolation_sum_mvp_at_src_execute_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_sum_mvp_at_src * sum_mvp_at_src =
    (struct interpolation_sum_mvp_at_src *)interp;

  double ** results = sum_mvp_at_src->result_buffer;

  if (sum_mvp_at_src->is_source) {

    int with_frac_mask = frac_mask_fallback_value != YAC_FRAC_MASK_NO_VALUE;
    YAC_ASSERT_F(
      with_frac_mask == sum_mvp_at_src->with_frac_mask,
      "ERROR(yac_interpolation_sum_mvp_at_src_execute_frac) "
      "with_frac_mask does not match value provided to constructor\n"
      "(frac_mask_fallback_value = %lf with_frac_mask = %d "
      "with_frac_mask(constructor) %d)",
      frac_mask_fallback_value, with_frac_mask, sum_mvp_at_src->with_frac_mask)

    size_t num_src_fields = sum_mvp_at_src->num_src_fields;
    size_t collection_size = sum_mvp_at_src->collection_size;
    double ** temp_src_fields = sum_mvp_at_src->src_fields_buffer;
    double ** halo_buffers = sum_mvp_at_src->halo_buffers;
    for (size_t i = 0; i < collection_size; ++i)
      for (size_t j = 0; j < num_src_fields; ++j)
        temp_src_fields[i * num_src_fields + j] = src_fields[i][j];
    if (with_frac_mask)
      for (size_t i = 0; i < collection_size; ++i)
        for (size_t j = 0; j < num_src_fields; ++j)
          temp_src_fields[
            i * num_src_fields + j + collection_size * num_src_fields] =
              src_frac_masks[i][j];

    // do halo exchange
    if (sum_mvp_at_src->halo_redist != NULL)
      xt_redist_s_exchange(
        sum_mvp_at_src->halo_redist,
        (int)((with_frac_mask?2:1) * collection_size * num_src_fields),
        (void const**)temp_src_fields, (void**)halo_buffers);

    compute_tgt_field_wgt(
      (double const * restrict **)src_fields,
      (double const * restrict **)(with_frac_mask?src_frac_masks:NULL),
      (double const * restrict *)halo_buffers,
      (double const * restrict *)(
        with_frac_mask?(halo_buffers + collection_size * num_src_fields):NULL),
      results, NULL, sum_mvp_at_src->tgt_count, sum_mvp_at_src->num_src_per_tgt,
      sum_mvp_at_src->weights, sum_mvp_at_src->src_field_idx, sum_mvp_at_src->src_idx,
      num_src_fields, collection_size, frac_mask_fallback_value,
      scale_factor, scale_summand);
  }

  double * dummy = NULL;
  if (!sum_mvp_at_src->is_target) tgt_field = &dummy;

  // redistribute results
  if (sum_mvp_at_src->result_redist != NULL)
    xt_redist_s_exchange(
      sum_mvp_at_src->result_redist, sum_mvp_at_src->collection_size,
      (const void **)results, (void **)tgt_field);
}

static void yac_interpolation_sum_mvp_at_src_execute_put(
  struct interpolation_type * interp, double *** src_fields,
  int is_target, double scale_factor, double scale_summand) {

  yac_interpolation_sum_mvp_at_src_execute_put_frac(
    interp, src_fields, NULL, YAC_FRAC_MASK_NO_VALUE,
    is_target, scale_factor, scale_summand);
}

static void yac_interpolation_sum_mvp_at_src_execute_put_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, int is_target,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_sum_mvp_at_src * sum_mvp_at_src =
    (struct interpolation_sum_mvp_at_src *)interp;

  check_put_comm_buffer_state(
    sum_mvp_at_src->result_buffer_state,
    "result", "yac_interpolation_sum_mvp_at_src_execute_put_frac");

  // wait until previous put is completed
  if (sum_mvp_at_src->result_buffer_state == BUFFER_ACTIVE) {
    xt_request_wait(&(sum_mvp_at_src->result_request));
    sum_mvp_at_src->result_buffer_state = BUFFER_UNUSED;
  }

  int with_frac_mask = frac_mask_fallback_value != YAC_FRAC_MASK_NO_VALUE;
  YAC_ASSERT_F(
    with_frac_mask == sum_mvp_at_src->with_frac_mask,
    "ERROR(yac_interpolation_sum_mvp_at_src_execute_put_frac) "
    "with_frac_mask does not match value provided to constructor\n"
    "(frac_mask_fallback_value = %lf with_frac_mask = %d "
    "with_frac_mask(constructor) %d)",
    frac_mask_fallback_value, with_frac_mask, sum_mvp_at_src->with_frac_mask)

  size_t num_src_fields = sum_mvp_at_src->num_src_fields;
  size_t collection_size = sum_mvp_at_src->collection_size;
  double ** temp_src_fields = sum_mvp_at_src->src_fields_buffer;
  double ** halo_buffers = sum_mvp_at_src->halo_buffers;
  for (size_t i = 0; i < collection_size; ++i)
    for (size_t j = 0; j < num_src_fields; ++j)
      temp_src_fields[i * num_src_fields + j] = src_fields[i][j];
  if (with_frac_mask) {
    for (size_t i = 0; i < collection_size; ++i)
      for (size_t j = 0; j < num_src_fields; ++j)
        temp_src_fields[
          i * num_src_fields + j + collection_size * num_src_fields] =
            src_frac_masks[i][j];
  }

  // do halo exchange
  if (sum_mvp_at_src->halo_redist != NULL)
    xt_redist_s_exchange(
      sum_mvp_at_src->halo_redist,
      (int)((with_frac_mask?2:1) * collection_size * num_src_fields),
      (void const**)temp_src_fields, (void**)halo_buffers);

  double ** results = sum_mvp_at_src->result_buffer;

  compute_tgt_field_wgt(
    (double const * restrict **)src_fields,
    (double const * restrict **)(with_frac_mask?src_frac_masks:NULL),
    (double const * restrict *)halo_buffers,
    (double const * restrict *)(
      with_frac_mask?(halo_buffers + collection_size * num_src_fields):NULL),
    results, NULL, sum_mvp_at_src->tgt_count, sum_mvp_at_src->num_src_per_tgt,
    sum_mvp_at_src->weights, sum_mvp_at_src->src_field_idx, sum_mvp_at_src->src_idx,
    num_src_fields, collection_size, frac_mask_fallback_value,
    scale_factor, scale_summand);

  // if the local process is only source and not a target
  if (!is_target) {
    // redistribute results
    double ** dummy = xmalloc(collection_size * sizeof(*dummy));
    for (size_t i = 0; i < collection_size; ++i) dummy[i] = NULL;
    xt_redist_a_exchange(
      sum_mvp_at_src->result_redist, collection_size,
      (const void **)results, (void **)dummy,
      &(sum_mvp_at_src->result_request));
    free(dummy);
    sum_mvp_at_src->result_buffer_state = BUFFER_ACTIVE;
  } else {
    sum_mvp_at_src->result_buffer_state = BUFFER_WAIT;
  }
}

static void yac_interpolation_sum_mvp_at_src_execute_get(
  struct interpolation_type * interp, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_sum_mvp_at_src * sum_mvp_at_src =
    (struct interpolation_sum_mvp_at_src*)interp;

  check_get_comm_buffer_state(
    sum_mvp_at_src->result_buffer_state, sum_mvp_at_src->is_source,
    "result", "yac_interpolation_sum_mvp_at_src_execute_get");

  // redistribute results
  xt_redist_a_exchange(
    sum_mvp_at_src->result_redist, sum_mvp_at_src->collection_size,
    (const void **)(sum_mvp_at_src->result_buffer),
    (void **)tgt_field, &(sum_mvp_at_src->result_request));
  xt_request_wait(&(sum_mvp_at_src->result_request));
  sum_mvp_at_src->result_buffer_state = BUFFER_UNUSED;
}

static struct interpolation_type * yac_interpolation_sum_mvp_at_src_copy(
  struct interpolation_type * interp) {

  struct interpolation_sum_mvp_at_src * sum_mvp_at_src =
    (struct interpolation_sum_mvp_at_src*)interp;

  return
    yac_interpolation_sum_mvp_at_src_new_(
      sum_mvp_at_src->collection_size,
      (sum_mvp_at_src->halo_redist != NULL)?
        xt_redist_copy(sum_mvp_at_src->halo_redist):NULL,
      COPY_DATA(sum_mvp_at_src->halo_sizes, sum_mvp_at_src->num_src_fields),
      sum_mvp_at_src->tgt_count, sum_mvp_at_src->num_src_per_tgt,
      sum_mvp_at_src->weights, sum_mvp_at_src->src_field_idx,
      sum_mvp_at_src->src_idx, sum_mvp_at_src->num_src_fields,
      (sum_mvp_at_src->result_redist != NULL)?
        xt_redist_copy(sum_mvp_at_src->result_redist):NULL,
      sum_mvp_at_src->with_frac_mask);
}

static void yac_interpolation_sum_mvp_at_src_delete(
  struct interpolation_type * interp) {

  if (interp == NULL) return;

  struct interpolation_sum_mvp_at_src * sum_mvp_at_src =
    (struct interpolation_sum_mvp_at_src*)interp;

  xt_request_wait(&(sum_mvp_at_src->result_request));
  if (sum_mvp_at_src->result_redist != NULL)
    xt_redist_delete(sum_mvp_at_src->result_redist);
  free(sum_mvp_at_src->result_buffer[0]);
  free(sum_mvp_at_src->result_buffer);
  free(sum_mvp_at_src->src_idx);
  free(sum_mvp_at_src->src_field_idx);
  free(sum_mvp_at_src->weights);
  free(sum_mvp_at_src->num_src_per_tgt);
  if (sum_mvp_at_src->halo_redist != NULL)
    xt_redist_delete(sum_mvp_at_src->halo_redist);
  free(sum_mvp_at_src->halo_buffers[0]);
  free(sum_mvp_at_src->halo_buffers);
  free(sum_mvp_at_src->halo_sizes);
  free(sum_mvp_at_src->src_fields_buffer);
  free(sum_mvp_at_src);
}
