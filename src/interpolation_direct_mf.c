/**
 * @file interpolation_direct_mf.c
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
#include "interpolation_direct_mf.h"
#include "utils.h"
#include "core/ppm_xfuncs.h"
#include "yaxt.h"

static int yac_interpolation_direct_mf_is_source(
  struct interpolation_type * interp);
static int yac_interpolation_direct_mf_is_target(
  struct interpolation_type * interp);
static void yac_interpolation_direct_mf_execute(
  struct interpolation_type * interp,
  double *** src_fields, double ** tgt_field,
  double scale_factor, double scale_summand);
static void yac_interpolation_direct_mf_execute_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);
static void yac_interpolation_direct_mf_execute_put(
  struct interpolation_type * interp, double *** src_fields,
  int is_target, double scale_factor, double scale_summand);
static void yac_interpolation_direct_mf_execute_put_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks,
  int is_target, double frac_mask_fallback_value,
  double scale_factor, double scale_summand);
static void yac_interpolation_direct_mf_execute_get(
  struct interpolation_type * interp, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);
static struct interpolation_type * yac_interpolation_direct_mf_copy(
  struct interpolation_type * interp);
static void yac_interpolation_direct_mf_delete(
  struct interpolation_type * interp);

static struct interpolation_type_vtable const interpolation_direct_mf_vtable = {
  .is_source        = yac_interpolation_direct_mf_is_source,
  .is_target        = yac_interpolation_direct_mf_is_target,
  .execute          = yac_interpolation_direct_mf_execute,
  .execute_frac     = yac_interpolation_direct_mf_execute_frac,
  .execute_put      = yac_interpolation_direct_mf_execute_put,
  .execute_put_frac = yac_interpolation_direct_mf_execute_put_frac,
  .execute_get      = yac_interpolation_direct_mf_execute_get,
  .copy             = yac_interpolation_direct_mf_copy,
  .delete           = yac_interpolation_direct_mf_delete,
};

struct interpolation_direct_mf {

  struct interpolation_type_vtable const * vtable;

  size_t collection_size;

  Xt_redist redist;
  Xt_request request_redist;
  enum buffer_state src_send_buffer_state;
  size_t * src_send_buffer_sizes;
  double ** src_send_buffer;
  double ** src_field_buffer;
  double ** dummy_recv_buffer;
  size_t num_src_fields;
  int is_source;
  int is_target;
};

static struct interpolation_type * yac_interpolation_direct_mf_new_(
  size_t collection_size, Xt_redist redist, size_t * src_send_buffer_sizes,
  size_t num_src_fields) {

  struct interpolation_direct_mf * direct_mf = xmalloc(1 * sizeof(*direct_mf));

  direct_mf->vtable = &interpolation_direct_mf_vtable;
  direct_mf->collection_size = collection_size;
  direct_mf->redist = redist;
  direct_mf->request_redist = XT_REQUEST_NULL;
  direct_mf->src_send_buffer_state = BUFFER_UNUSED;
  direct_mf->src_send_buffer_sizes = src_send_buffer_sizes;
  direct_mf->src_send_buffer =
    interpolation_setup_src_buffer(
      src_send_buffer_sizes, num_src_fields, collection_size);
  direct_mf->src_field_buffer =
    xmalloc(num_src_fields * collection_size *
            sizeof(*(direct_mf->src_field_buffer)));
  direct_mf->dummy_recv_buffer =
    xmalloc(num_src_fields * collection_size *
            sizeof(*(direct_mf->dummy_recv_buffer)));
  for (size_t i = 0; i < num_src_fields * collection_size; ++i) {
    direct_mf->src_field_buffer[i] = NULL;
    direct_mf->dummy_recv_buffer[i] = NULL;
  }
  direct_mf->num_src_fields = num_src_fields;
  direct_mf->is_source =
    (redist != NULL) && (xt_redist_get_num_send_msg(redist) > 0);
  direct_mf->is_target =
    (redist != NULL) && (xt_redist_get_num_recv_msg(redist) > 0);

  return (struct interpolation_type *)direct_mf;
}

struct interpolation_type * yac_interpolation_direct_mf_new(
  size_t collection_size, Xt_redist * redists, size_t num_src_fields) {

  Xt_redist redist = combine_redists(redists, num_src_fields, collection_size);

  if ((redist != NULL) && (collection_size == 1) && (num_src_fields == 1))
    redist = xt_redist_copy(redist);

  size_t * src_send_buffer_sizes =
    get_buffer_sizes(redists, num_src_fields, xt_redist_get_send_buffer_size);

  return
    yac_interpolation_direct_mf_new_(
      collection_size, redist, src_send_buffer_sizes, num_src_fields);
}

static int yac_interpolation_direct_mf_is_source(
  struct interpolation_type * interp) {

  struct interpolation_direct_mf * direct_mf =
    (struct interpolation_direct_mf *)interp;

  return direct_mf->is_source;
}

static int yac_interpolation_direct_mf_is_target(
  struct interpolation_type * interp) {

  struct interpolation_direct_mf * direct_mf =
    (struct interpolation_direct_mf *)interp;

  return direct_mf->is_target;
}

static void yac_interpolation_direct_mf_execute(
  struct interpolation_type * interp,
  double *** src_fields, double ** tgt_field,
  double scale_factor, double scale_summand) {

  yac_interpolation_direct_mf_execute_frac(
    interp, src_fields, NULL, tgt_field, YAC_FRAC_MASK_NO_VALUE,
    scale_factor, scale_summand);
}

static void yac_interpolation_direct_mf_execute_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_direct_mf * direct_mf =
    (struct interpolation_direct_mf *)interp;

  double ** src_send_buffer;
  size_t collection_size = direct_mf->collection_size;
  size_t num_src_fields = direct_mf->num_src_fields;
  if (direct_mf->is_source) {

    if ((frac_mask_fallback_value != YAC_FRAC_MASK_NO_VALUE) ||
        (scale_factor != 1.0) || (scale_summand != 0.0)) {

      if (direct_mf->redist != NULL) {

        YAC_ASSERT(
          direct_mf->src_send_buffer_state != BUFFER_WAIT,
          "ERROR(yac_interpolation_direct_mf_execute_frac): "
          "source field buffer has not yet been communicated to target")

        // wait until previous put is completed
        if (direct_mf->src_send_buffer_state == BUFFER_ACTIVE) {
          xt_request_wait(&(direct_mf->request_redist));
          direct_mf->src_send_buffer_state = BUFFER_UNUSED;
        }
      }

      src_send_buffer = direct_mf->src_send_buffer;

      compute_tgt_field(
        (double const * restrict **)src_fields,
        (double const * restrict **)src_frac_masks, src_send_buffer,
        direct_mf->src_send_buffer_sizes, num_src_fields,
        collection_size, frac_mask_fallback_value,
        scale_factor, scale_summand);

    } else {

      src_send_buffer = direct_mf->src_field_buffer;
      for (size_t i = 0; i < collection_size; ++i)
        for (size_t j = 0; j < num_src_fields; ++j)
          src_send_buffer[i * num_src_fields + j] = src_fields[i][j];
    }
  } else {
    src_send_buffer = direct_mf->dummy_recv_buffer;
  }

  double ** dummy_recv_buffer = direct_mf->dummy_recv_buffer;
  if (direct_mf->is_target)
    for (size_t i = 0; i < collection_size; ++i)
      for (size_t j = 0; j < num_src_fields; ++j)
        dummy_recv_buffer[i * num_src_fields + j] = tgt_field[i];

  // send source points to the target processes
  if (direct_mf->is_source || direct_mf->is_target)
    xt_redist_s_exchange(
      direct_mf->redist, collection_size * num_src_fields,
      (const void **)src_send_buffer, (void **)dummy_recv_buffer);
}

static void yac_interpolation_direct_mf_execute_put(
  struct interpolation_type * interp, double *** src_fields,
  int is_target, double scale_factor, double scale_summand) {

  yac_interpolation_direct_mf_execute_put_frac(
    interp, src_fields, NULL, YAC_FRAC_MASK_NO_VALUE,
    is_target, scale_factor, scale_summand);
}

static void yac_interpolation_direct_mf_execute_put_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, int is_target,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_direct_mf * direct_mf =
    (struct interpolation_direct_mf *)interp;

  if (direct_mf->is_source) {

    if (direct_mf->redist != NULL) {

      check_put_comm_buffer_state(
        direct_mf->src_send_buffer_state,
        "source field", "yac_interpolation_direct_mf_execute_put_frac");

      // wait until previous put is completed
      if (direct_mf->src_send_buffer_state == BUFFER_ACTIVE) {
        xt_request_wait(&(direct_mf->request_redist));
        direct_mf->src_send_buffer_state = BUFFER_UNUSED;
      }

      double ** src_send_buffer = direct_mf->src_send_buffer;

      compute_tgt_field(
        (double const * restrict **)src_fields,
        (double const * restrict **)src_frac_masks, src_send_buffer,
        direct_mf->src_send_buffer_sizes, direct_mf->num_src_fields,
        direct_mf->collection_size, frac_mask_fallback_value,
        scale_factor, scale_summand);

      // if the local process is only source and not a target
      if (!is_target) {

        xt_redist_a_exchange(
          direct_mf->redist,
          direct_mf->collection_size * direct_mf->num_src_fields,
          (const void **)src_send_buffer,
          (void **)(direct_mf->dummy_recv_buffer),
          &(direct_mf->request_redist));
        direct_mf->src_send_buffer_state = BUFFER_ACTIVE;
      } else {
        direct_mf->src_send_buffer_state = BUFFER_WAIT;
      }
    }
  }
}

static void yac_interpolation_direct_mf_execute_get(
  struct interpolation_type * interp, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_direct_mf * direct_mf =
    (struct interpolation_direct_mf*)interp;

  if (!direct_mf->is_target) return;

  check_get_comm_buffer_state(
    direct_mf->src_send_buffer_state, direct_mf->is_source,
    "source field", "yac_interpolation_direct_mf_execute_get");

  double ** dummy_recv_buffer = direct_mf->dummy_recv_buffer;
  size_t collection_size = direct_mf->collection_size;
  size_t num_src_fields = direct_mf->num_src_fields;
  for (size_t i = 0; i < collection_size; ++i)
    for (size_t j = 0; j < num_src_fields; ++j)
      dummy_recv_buffer[i * num_src_fields + j] = tgt_field[i];

  // redistribute source data
  xt_redist_a_exchange(
    direct_mf->redist,
    collection_size * direct_mf->num_src_fields,
    (const void **)(direct_mf->src_send_buffer),
    (void **)dummy_recv_buffer, &(direct_mf->request_redist));
  xt_request_wait(&(direct_mf->request_redist));
  direct_mf->src_send_buffer_state = BUFFER_UNUSED;
}

static struct interpolation_type * yac_interpolation_direct_mf_copy(
  struct interpolation_type * interp) {

  struct interpolation_direct_mf * direct_mf =
    (struct interpolation_direct_mf*)interp;

  size_t * src_send_buffer_sizes =
    xmalloc(
      direct_mf->num_src_fields * sizeof(*src_send_buffer_sizes));
  memcpy(src_send_buffer_sizes, direct_mf->src_send_buffer_sizes,
         direct_mf->num_src_fields * sizeof(*src_send_buffer_sizes));

  return
    yac_interpolation_direct_mf_new_(
      direct_mf->collection_size,
      (direct_mf->redist != NULL)?xt_redist_copy(direct_mf->redist):NULL,
      src_send_buffer_sizes, direct_mf->num_src_fields);
}

static void yac_interpolation_direct_mf_delete(
  struct interpolation_type * interp) {

  if (interp == NULL) return;

  struct interpolation_direct_mf * direct_mf =
    (struct interpolation_direct_mf*)interp;

    if (direct_mf->redist != NULL)
      xt_redist_delete(direct_mf->redist);
    xt_request_wait(&(direct_mf->request_redist));
    free(direct_mf->src_send_buffer[0]);
    free(direct_mf->src_send_buffer);
    free(direct_mf->src_send_buffer_sizes);
    free(direct_mf->src_field_buffer);
    free(direct_mf->dummy_recv_buffer);
    free(direct_mf);
}
