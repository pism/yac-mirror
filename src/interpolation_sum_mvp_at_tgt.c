/**
 * @file interpolation_sum_mvp_at_tgt.c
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

#include "interpolation_sum_mvp_at_tgt.h"
#include "utils.h"
#include "yaxt.h"
#include "interpolation_utils.h"

static int yac_interpolation_sum_mvp_at_tgt_is_source(
  struct interpolation_type * interp);
static int yac_interpolation_sum_mvp_at_tgt_is_target(
  struct interpolation_type * interp);
static void yac_interpolation_sum_mvp_at_tgt_execute(
  struct interpolation_type * interp,
  double *** src_fields, double ** tgt_field,
  double scale_factor, double scale_summand);
static void yac_interpolation_sum_mvp_at_tgt_execute_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);
static void yac_interpolation_sum_mvp_at_tgt_execute_put(
  struct interpolation_type * interp, double *** src_fields,
  int is_target, double scale_factor, double scale_summand);
static void yac_interpolation_sum_mvp_at_tgt_execute_put_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks,
  int is_target, double frac_mask_fallback_value,
  double scale_factor, double scale_summand);
static void yac_interpolation_sum_mvp_at_tgt_execute_get(
  struct interpolation_type * interp, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);
static struct interpolation_type * yac_interpolation_sum_mvp_at_tgt_copy(
  struct interpolation_type * interp);
static void yac_interpolation_sum_mvp_at_tgt_delete(
  struct interpolation_type * interp);

static struct interpolation_type_vtable const interpolation_sum_mvp_at_tgt_vtable = {
  .is_source        = yac_interpolation_sum_mvp_at_tgt_is_source,
  .is_target        = yac_interpolation_sum_mvp_at_tgt_is_target,
  .execute          = yac_interpolation_sum_mvp_at_tgt_execute,
  .execute_frac     = yac_interpolation_sum_mvp_at_tgt_execute_frac,
  .execute_put      = yac_interpolation_sum_mvp_at_tgt_execute_put,
  .execute_put_frac = yac_interpolation_sum_mvp_at_tgt_execute_put_frac,
  .execute_get      = yac_interpolation_sum_mvp_at_tgt_execute_get,
  .copy             = yac_interpolation_sum_mvp_at_tgt_copy,
  .delete           = yac_interpolation_sum_mvp_at_tgt_delete,
};

struct interpolation_sum_mvp_at_tgt {

  struct interpolation_type_vtable const * vtable;

  size_t collection_size;
  int with_frac_mask;

  Xt_redist src_redist;
  Xt_request send_src_request;
  enum buffer_state src_send_buffer_state;
  double *** src_fields;
  double *** src_frac_masks;
  double ** src_send_buffer;
  double ** src_recv_buffer;
  double ** src_fields_buffer;
  size_t * src_send_buffer_sizes;
  size_t * src_recv_buffer_sizes;
  size_t * tgt_pos;
  size_t tgt_count;
  size_t * num_src_per_tgt;
  double * weights;
  size_t * src_field_idx;
  size_t * src_idx;
  size_t num_src_fields;
  int is_source;
  int is_target;
};

static struct interpolation_type * yac_interpolation_sum_mvp_at_tgt_new_(
  size_t collection_size, Xt_redist src_redist, size_t * src_send_buffer_sizes,
  size_t * src_recv_buffer_sizes, size_t * tgt_pos,  size_t tgt_count,
  size_t * num_src_per_tgt, double * weights, size_t * src_field_idx,
  size_t * src_idx, size_t num_src_fields, int with_frac_mask) {

  struct interpolation_sum_mvp_at_tgt * mvp_at_tgt =
    xmalloc(1 * sizeof(*mvp_at_tgt));

  size_t total_num_src = 0;
  for (size_t i = 0; i < tgt_count; ++i) total_num_src += num_src_per_tgt[i];

  mvp_at_tgt->vtable = &interpolation_sum_mvp_at_tgt_vtable;
  mvp_at_tgt->collection_size = collection_size;
  mvp_at_tgt->with_frac_mask = with_frac_mask;
  mvp_at_tgt->src_redist = src_redist;
  mvp_at_tgt->send_src_request = XT_REQUEST_NULL;
  mvp_at_tgt->src_send_buffer_state = BUFFER_UNUSED;
  mvp_at_tgt->src_send_buffer =
    interpolation_setup_src_buffer(
      src_send_buffer_sizes, num_src_fields,
      with_frac_mask?2*collection_size:collection_size);
  mvp_at_tgt->src_fields =
    xmalloc(collection_size * sizeof(*(mvp_at_tgt->src_fields)));
  for (size_t i = 0; i < collection_size; ++i)
    mvp_at_tgt->src_fields[i] = mvp_at_tgt->src_send_buffer + i * num_src_fields;
  if (with_frac_mask) {
    mvp_at_tgt->src_frac_masks =
      xmalloc(collection_size * sizeof(*(mvp_at_tgt->src_frac_masks)));
    for (size_t i = 0; i < collection_size; ++i)
      mvp_at_tgt->src_frac_masks[i] =
        mvp_at_tgt->src_send_buffer + (collection_size + i) * num_src_fields;
  } else {
    mvp_at_tgt->src_frac_masks = NULL;
  }
  mvp_at_tgt->src_recv_buffer =
    interpolation_setup_src_buffer(
      src_recv_buffer_sizes, num_src_fields,
      with_frac_mask?2*collection_size:collection_size);
  mvp_at_tgt->src_send_buffer_sizes =
    COPY_DATA(src_send_buffer_sizes, num_src_fields);
  mvp_at_tgt->src_fields_buffer =
    xmalloc((with_frac_mask?2*collection_size:collection_size) *
            num_src_fields * sizeof(*(mvp_at_tgt->src_fields_buffer)));
  for (size_t i = 0;
       i < (with_frac_mask?2*collection_size:collection_size) * num_src_fields;
       ++i) mvp_at_tgt->src_fields_buffer[i] = NULL;
  mvp_at_tgt->src_recv_buffer_sizes =
    COPY_DATA(src_recv_buffer_sizes, num_src_fields);
  mvp_at_tgt->tgt_pos = COPY_DATA(tgt_pos, tgt_count);
  mvp_at_tgt->tgt_count = tgt_count;
  mvp_at_tgt->num_src_per_tgt = COPY_DATA(num_src_per_tgt, tgt_count);
  mvp_at_tgt->weights =
    (weights != NULL)?COPY_DATA(weights, total_num_src):NULL;
  mvp_at_tgt->src_field_idx = COPY_DATA(src_field_idx, total_num_src);
  mvp_at_tgt->src_idx = COPY_DATA(src_idx, total_num_src);
  mvp_at_tgt->num_src_fields = num_src_fields;
  mvp_at_tgt->is_source =
    (src_redist != NULL) && (xt_redist_get_num_send_msg(src_redist) > 0);;
  mvp_at_tgt->is_target = tgt_count > 0;

  return (struct interpolation_type *)mvp_at_tgt;
}

struct interpolation_type * yac_interpolation_sum_mvp_at_tgt_new(
  size_t collection_size, Xt_redist * src_redists, size_t * tgt_pos,
  size_t tgt_count, size_t * num_src_per_tgt, double * weights,
  size_t * src_field_idx, size_t * src_idx,
  size_t num_src_fields, int with_frac_mask) {

  Xt_redist src_redist =
    combine_redists(
      src_redists, num_src_fields,
      with_frac_mask?2*collection_size:collection_size);
  if ((src_redist != NULL) &&
      (num_src_fields == 1) &&
      (collection_size == 1) &&
      !with_frac_mask)
    src_redist = xt_redist_copy(src_redist);

  // get send buffer sizes from src_redists
  size_t * src_send_buffer_sizes =
    get_buffer_sizes(
      src_redists, num_src_fields, xt_redist_get_send_buffer_size);
  // extend send buffer sizes for local source data if necessary
  for (size_t i = 0, offset = 0; i < tgt_count; ++i) {
    size_t curr_num_src = num_src_per_tgt[i];
    for (size_t j = 0; j < curr_num_src; ++j, ++offset) {
      size_t curr_src_field_idx = src_field_idx[offset];
      if (curr_src_field_idx == SIZE_MAX) continue;
      size_t curr_src_send_buffer_size =
        src_send_buffer_sizes[curr_src_field_idx];
      size_t curr_src_extent = (src_idx[offset] + 1) * sizeof(double);
      if (curr_src_send_buffer_size < curr_src_extent)
        src_send_buffer_sizes[curr_src_field_idx] = curr_src_extent;
    }
  }
  size_t * src_recv_buffer_sizes =
    get_buffer_sizes(
      src_redists, num_src_fields, xt_redist_get_recv_buffer_size);

  return
    yac_interpolation_sum_mvp_at_tgt_new_(
      collection_size, src_redist, src_send_buffer_sizes, src_recv_buffer_sizes,
      tgt_pos, tgt_count, num_src_per_tgt, weights, src_field_idx, src_idx,
      num_src_fields, with_frac_mask);
}

static int yac_interpolation_sum_mvp_at_tgt_is_source(
  struct interpolation_type * interp) {

  struct interpolation_sum_mvp_at_tgt * sum_mvp_at_tgt =
    (struct interpolation_sum_mvp_at_tgt *)interp;

  return sum_mvp_at_tgt->is_source;
}

static int yac_interpolation_sum_mvp_at_tgt_is_target(
  struct interpolation_type * interp) {

  struct interpolation_sum_mvp_at_tgt * sum_mvp_at_tgt =
    (struct interpolation_sum_mvp_at_tgt *)interp;

  return sum_mvp_at_tgt->is_target;
}

static void yac_interpolation_sum_mvp_at_tgt_execute(
  struct interpolation_type * interp,
  double *** src_fields, double ** tgt_field,
  double scale_factor, double scale_summand) {

  yac_interpolation_sum_mvp_at_tgt_execute_frac(
    interp, src_fields, NULL, tgt_field, YAC_FRAC_MASK_NO_VALUE,
    scale_factor, scale_summand);
}

static void yac_interpolation_sum_mvp_at_tgt_execute_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_sum_mvp_at_tgt * sum_mvp_at_tgt =
    (struct interpolation_sum_mvp_at_tgt *)interp;

  int with_frac_mask = frac_mask_fallback_value != YAC_FRAC_MASK_NO_VALUE;
  YAC_ASSERT_F(
    with_frac_mask == sum_mvp_at_tgt->with_frac_mask,
    "ERROR(yac_interpolation_sum_mvp_at_tgt_execute_frac) "
    "with_frac_mask does not match value provided to constructor\n"
    "(frac_mask_fallback_value = %lf with_frac_mask = %d "
    "with_frac_mask(constructor) %d)",
    frac_mask_fallback_value, with_frac_mask, sum_mvp_at_tgt->with_frac_mask)

  size_t collection_size = sum_mvp_at_tgt->collection_size;
  size_t num_src_fields = sum_mvp_at_tgt->num_src_fields;
  double ** temp_src_fields = sum_mvp_at_tgt->src_fields_buffer;
  double ** src_recv_buffer = sum_mvp_at_tgt->src_recv_buffer;
  if (sum_mvp_at_tgt->is_source) {
    for (size_t i = 0; i < collection_size; ++i)
      for (size_t j = 0; j < num_src_fields; ++j)
        temp_src_fields[i * num_src_fields + j] = src_fields[i][j];
    if (with_frac_mask)
      for (size_t i = 0; i < collection_size; ++i)
        for (size_t j = 0; j < num_src_fields; ++j)
          temp_src_fields
            [i * num_src_fields + j + collection_size * num_src_fields] =
            src_frac_masks[i][j];
  }

  // send source points to targets
  if (sum_mvp_at_tgt->src_redist != NULL)
    xt_redist_s_exchange(
      sum_mvp_at_tgt->src_redist,
      (int)((with_frac_mask?2:1) * num_src_fields * collection_size),
      (void const**)temp_src_fields, (void**)src_recv_buffer);

  compute_tgt_field_wgt(
    (double const * restrict **)src_fields,
    (double const * restrict **)(with_frac_mask?src_frac_masks:NULL),
    (double const * restrict *)src_recv_buffer,
    (double const * restrict *)(
      with_frac_mask?(src_recv_buffer + collection_size * num_src_fields):NULL),
    tgt_field, sum_mvp_at_tgt->tgt_pos, sum_mvp_at_tgt->tgt_count,
    sum_mvp_at_tgt->num_src_per_tgt, sum_mvp_at_tgt->weights,
    sum_mvp_at_tgt->src_field_idx, sum_mvp_at_tgt->src_idx,
    num_src_fields, collection_size, frac_mask_fallback_value,
    scale_factor, scale_summand);
}

static void yac_interpolation_sum_mvp_at_tgt_execute_put(
  struct interpolation_type * interp, double *** src_fields,
  int is_target, double scale_factor, double scale_summand) {

  yac_interpolation_sum_mvp_at_tgt_execute_put_frac(
    interp, src_fields, NULL, YAC_FRAC_MASK_NO_VALUE,
    is_target, scale_factor, scale_summand);
}

static void yac_interpolation_sum_mvp_at_tgt_execute_put_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, int is_target,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_sum_mvp_at_tgt * sum_mvp_at_tgt =
    (struct interpolation_sum_mvp_at_tgt *)interp;

  if (sum_mvp_at_tgt->src_redist != NULL) {

    check_put_comm_buffer_state(
      sum_mvp_at_tgt->src_send_buffer_state,
      "source field", "yac_interpolation_sum_mvp_at_tgt_execute_put_frac");

    int with_frac_mask = frac_mask_fallback_value != YAC_FRAC_MASK_NO_VALUE;
    YAC_ASSERT_F(
      with_frac_mask == sum_mvp_at_tgt->with_frac_mask,
      "ERROR(yac_interpolation_sum_mvp_at_tgt_execute_put_frac) "
      "with_frac_mask does not match value provided to constructor\n"
      "(frac_mask_fallback_value = %lf with_frac_mask = %d "
      "with_frac_mask(constructor) %d)",
      frac_mask_fallback_value, with_frac_mask, sum_mvp_at_tgt->with_frac_mask)

    // wait until previous put is completed
    if (sum_mvp_at_tgt->src_send_buffer_state == BUFFER_ACTIVE) {
      xt_request_wait(&(sum_mvp_at_tgt->send_src_request));
      sum_mvp_at_tgt->src_send_buffer_state = BUFFER_UNUSED;
    }

    size_t collection_size = sum_mvp_at_tgt->collection_size;
    size_t num_src_fields = sum_mvp_at_tgt->num_src_fields;
    size_t * src_send_buffer_sizes = sum_mvp_at_tgt->src_send_buffer_sizes;
    double ** src_send_buffer = sum_mvp_at_tgt->src_send_buffer;
    double ** src_recv_buffer = sum_mvp_at_tgt->src_recv_buffer;
    if (sum_mvp_at_tgt->is_source)
      for (size_t i = 0; i < collection_size; ++i)
        for (size_t j = 0; j < num_src_fields; ++j)
          memcpy(src_send_buffer[i * num_src_fields + j], src_fields[i][j],
                 src_send_buffer_sizes[j]);
    if (with_frac_mask) {
        for (size_t i = 0; i < collection_size; ++i)
          for (size_t j = 0; j < num_src_fields; ++j)
            memcpy(
              src_send_buffer
                [i * num_src_fields + j + collection_size * num_src_fields],
                src_frac_masks[i][j], src_send_buffer_sizes[j]);
    }

    // if the local process is only source and not a target
    if (!is_target) {
      xt_redist_a_exchange(
        sum_mvp_at_tgt->src_redist,
        (int)((with_frac_mask?2:1)*num_src_fields * collection_size),
        (const void **)src_send_buffer, (void**)src_recv_buffer,
        &(sum_mvp_at_tgt->send_src_request));
      sum_mvp_at_tgt->src_send_buffer_state = BUFFER_ACTIVE;
    } else {
      sum_mvp_at_tgt->src_send_buffer_state = BUFFER_WAIT;
    }
  }
}

static void yac_interpolation_sum_mvp_at_tgt_execute_get(
  struct interpolation_type * interp, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_sum_mvp_at_tgt * sum_mvp_at_tgt =
    (struct interpolation_sum_mvp_at_tgt*)interp;

  check_get_comm_buffer_state(
    sum_mvp_at_tgt->src_send_buffer_state, sum_mvp_at_tgt->is_source,
    "source field", "yac_interpolation_sum_mvp_at_tgt_execute_get");

  int with_frac_mask = frac_mask_fallback_value != YAC_FRAC_MASK_NO_VALUE;
  YAC_ASSERT_F(
    with_frac_mask == sum_mvp_at_tgt->with_frac_mask,
    "ERROR(yac_interpolation_sum_mvp_at_tgt_execute_get) "
    "with_frac_mask does not match value provided to constructor\n"
    "(frac_mask_fallback_value = %lf with_frac_mask = %d "
    "with_frac_mask(constructor) %d)",
    frac_mask_fallback_value, with_frac_mask, sum_mvp_at_tgt->with_frac_mask)

  size_t collection_size = sum_mvp_at_tgt->collection_size;
  size_t num_src_fields = sum_mvp_at_tgt->num_src_fields;
  double ** src_send_buffer = sum_mvp_at_tgt->src_send_buffer;
  double ** src_recv_buffer = sum_mvp_at_tgt->src_recv_buffer;

  // receive source field data
  if (sum_mvp_at_tgt->src_redist != NULL) {
    Xt_request request_src_field;
    xt_redist_a_exchange(
      sum_mvp_at_tgt->src_redist,
      (int)((with_frac_mask?2:1) * num_src_fields * collection_size),
      (const void **)src_send_buffer, (void**)src_recv_buffer,
      &request_src_field);
    xt_request_wait(&request_src_field);
    sum_mvp_at_tgt->src_send_buffer_state = BUFFER_UNUSED;
  }

  compute_tgt_field_wgt(
    (double const * restrict **)(sum_mvp_at_tgt->src_fields),
    (double const * restrict **)(
      with_frac_mask?sum_mvp_at_tgt->src_frac_masks:NULL),
    (double const * restrict *)src_recv_buffer,
    (double const * restrict *)(
      with_frac_mask?(src_recv_buffer + collection_size * num_src_fields):NULL),
    tgt_field, sum_mvp_at_tgt->tgt_pos, sum_mvp_at_tgt->tgt_count,
    sum_mvp_at_tgt->num_src_per_tgt,
    sum_mvp_at_tgt->weights, sum_mvp_at_tgt->src_field_idx,
    sum_mvp_at_tgt->src_idx, num_src_fields, collection_size,
    frac_mask_fallback_value, scale_factor, scale_summand);
}

static struct interpolation_type * yac_interpolation_sum_mvp_at_tgt_copy(
  struct interpolation_type * interp) {

  struct interpolation_sum_mvp_at_tgt * sum_mvp_at_tgt =
    (struct interpolation_sum_mvp_at_tgt*)interp;

  return
    yac_interpolation_sum_mvp_at_tgt_new_(
      sum_mvp_at_tgt->collection_size,
      (sum_mvp_at_tgt->src_redist != NULL)?
        xt_redist_copy(sum_mvp_at_tgt->src_redist):NULL,
      sum_mvp_at_tgt->src_send_buffer_sizes,
      sum_mvp_at_tgt->src_recv_buffer_sizes,
      sum_mvp_at_tgt->tgt_pos,  sum_mvp_at_tgt->tgt_count,
      sum_mvp_at_tgt->num_src_per_tgt, sum_mvp_at_tgt->weights,
      sum_mvp_at_tgt->src_field_idx, sum_mvp_at_tgt->src_idx,
      sum_mvp_at_tgt->num_src_fields, sum_mvp_at_tgt->with_frac_mask);
}

static void yac_interpolation_sum_mvp_at_tgt_delete(
  struct interpolation_type * interp) {

  if (interp == NULL) return;

  struct interpolation_sum_mvp_at_tgt * sum_mvp_at_tgt =
    (struct interpolation_sum_mvp_at_tgt*)interp;

  if (sum_mvp_at_tgt->src_redist != NULL)
    xt_redist_delete(sum_mvp_at_tgt->src_redist);
  xt_request_wait(&(sum_mvp_at_tgt->send_src_request));
  free(sum_mvp_at_tgt->tgt_pos);
  free(sum_mvp_at_tgt->src_fields);
  if (sum_mvp_at_tgt->src_frac_masks != NULL)
    free(sum_mvp_at_tgt->src_frac_masks);
  free(sum_mvp_at_tgt->src_send_buffer[0]);
  free(sum_mvp_at_tgt->src_send_buffer);
  free(sum_mvp_at_tgt->src_recv_buffer[0]);
  free(sum_mvp_at_tgt->src_recv_buffer);
  free(sum_mvp_at_tgt->src_fields_buffer);
  free(sum_mvp_at_tgt->src_send_buffer_sizes);
  free(sum_mvp_at_tgt->src_recv_buffer_sizes);
  free(sum_mvp_at_tgt->src_idx);
  free(sum_mvp_at_tgt->src_field_idx);
  free(sum_mvp_at_tgt->weights);
  free(sum_mvp_at_tgt->num_src_per_tgt);
  free(sum_mvp_at_tgt);
}
