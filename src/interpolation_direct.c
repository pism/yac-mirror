/**
 * @file interpolation_direct.c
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

#include "interpolation_direct.h"
#include "utils.h"
#include "yaxt.h"
#include "interpolation_utils.h"

static int yac_interpolation_direct_is_source(
  struct interpolation_type * interp);
static int yac_interpolation_direct_is_target(
  struct interpolation_type * interp);
static void yac_interpolation_direct_execute(
  struct interpolation_type * interp,
  double *** src_fields, double ** tgt_field,
  double scale_factor, double scale_summand);
static void yac_interpolation_direct_execute_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);
static void yac_interpolation_direct_execute_put(
  struct interpolation_type * interp, double *** src_fields,
  int is_target, double scale_factor, double scale_summand);
static void yac_interpolation_direct_execute_put_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks,
  int is_target, double frac_mask_fallback_value,
  double scale_factor, double scale_summand);
static void yac_interpolation_direct_execute_get(
  struct interpolation_type * interp, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand);
static struct interpolation_type * yac_interpolation_direct_copy(
  struct interpolation_type * interp);
static void yac_interpolation_direct_delete(
  struct interpolation_type * interp);

static struct interpolation_type_vtable const interpolation_direct_vtable = {
  .is_source        = yac_interpolation_direct_is_source,
  .is_target        = yac_interpolation_direct_is_target,
  .execute          = yac_interpolation_direct_execute,
  .execute_frac     = yac_interpolation_direct_execute_frac,
  .execute_put      = yac_interpolation_direct_execute_put,
  .execute_put_frac = yac_interpolation_direct_execute_put_frac,
  .execute_get      = yac_interpolation_direct_execute_get,
  .copy             = yac_interpolation_direct_copy,
  .delete           = yac_interpolation_direct_delete,
};

struct interpolation_direct {

  struct interpolation_type_vtable const * vtable;

  size_t collection_size;

  Xt_redist redist;
  Xt_request request_redist;
  enum buffer_state src_send_buffer_state;
  size_t src_send_buffer_size;
  double ** src_send_buffer;
  double ** src_field_buffer;
  double ** dummy_recv_buffer;
  int is_source;
  int is_target;
};

static struct interpolation_type * yac_interpolation_direct_new_(
  size_t collection_size, Xt_redist redist, size_t src_send_buffer_size) {

  struct interpolation_direct * direct = xmalloc(1 * sizeof(*direct));

  direct->vtable = &interpolation_direct_vtable;
  direct->collection_size = collection_size;
  direct->redist = redist;
  direct->request_redist = XT_REQUEST_NULL;
  direct->src_send_buffer_state = BUFFER_UNUSED;
  direct->src_send_buffer_size = src_send_buffer_size;
  direct->src_send_buffer =
    interpolation_setup_src_buffer(&src_send_buffer_size, 1, collection_size);
  direct->src_field_buffer =
    xmalloc(collection_size * sizeof(*(direct->src_field_buffer)));
  direct->dummy_recv_buffer =
    xmalloc(collection_size * sizeof(*(direct->dummy_recv_buffer)));
  for (size_t i = 0; i < collection_size; ++i) {
    direct->src_field_buffer[i] = NULL;
    direct->dummy_recv_buffer[i] = NULL;
  }
  direct->is_source =
    (redist != NULL) && (xt_redist_get_num_send_msg(redist) > 0);
  direct->is_target =
    (redist != NULL) && (xt_redist_get_num_recv_msg(redist) > 0);

  return (struct interpolation_type *)direct;
}

struct interpolation_type * yac_interpolation_direct_new(
  size_t collection_size, Xt_redist redist_) {

  Xt_redist redist = NULL;
  size_t src_send_buffer_size = 0;

  if (redist_ != NULL) {

    src_send_buffer_size = xt_redist_get_send_buffer_size(redist_);

    if (collection_size > 1) {

      Xt_redist * redist_buffer =
        xmalloc(collection_size  * sizeof(*redist_buffer));

      for (size_t i = 0; i < collection_size; ++i)
        redist_buffer[i] = redist_;
      redist =
        xt_redist_collection_new(
          redist_buffer, (int)(collection_size), -1,
          xt_redist_get_MPI_Comm(redist_));
      free(redist_buffer);

    } else {
      redist = xt_redist_copy(redist_);
    }
  }

  return
    yac_interpolation_direct_new_(
      collection_size, redist, src_send_buffer_size);
}

static int yac_interpolation_direct_is_source(
  struct interpolation_type * interp) {

  struct interpolation_direct * direct = (struct interpolation_direct *)interp;

  return direct->is_source;
}

static int yac_interpolation_direct_is_target(
  struct interpolation_type * interp) {

  struct interpolation_direct * direct = (struct interpolation_direct *)interp;

  return direct->is_target;
}

static void yac_interpolation_direct_execute(
  struct interpolation_type * interp,
  double *** src_fields, double ** tgt_field,
  double scale_factor, double scale_summand) {

  yac_interpolation_direct_execute_frac(
    interp, src_fields, NULL, tgt_field, YAC_FRAC_MASK_NO_VALUE,
    scale_factor, scale_summand);
}

static void yac_interpolation_direct_execute_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_direct * direct =
    (struct interpolation_direct *)interp;

  double ** src_send_buffer;
  if (direct->is_source) {

    if ((frac_mask_fallback_value != YAC_FRAC_MASK_NO_VALUE) ||
        (scale_factor != 1.0) || (scale_summand != 0.0)) {

      if (direct->redist != NULL) {

        YAC_ASSERT(
          direct->src_send_buffer_state != BUFFER_WAIT,
          "ERROR(yac_interpolation_direct_execute_frac): "
          "source field buffer has not yet been communicated to target")

        // wait until previous put is completed
        if (direct->src_send_buffer_state == BUFFER_ACTIVE) {
          xt_request_wait(&(direct->request_redist));
          direct->src_send_buffer_state = BUFFER_UNUSED;
        }
      }

      src_send_buffer = direct->src_send_buffer;

      compute_tgt_field(
        (double const * restrict **)src_fields,
        (double const * restrict **)src_frac_masks, src_send_buffer,
        &(direct->src_send_buffer_size), 1,
        direct->collection_size, frac_mask_fallback_value,
        scale_factor, scale_summand);

    } else {

      src_send_buffer = direct->src_field_buffer;
      for (size_t i = 0; i < direct->collection_size; ++i)
        src_send_buffer[i] = src_fields[i][0];

    }
  } else {
    src_send_buffer = direct->dummy_recv_buffer;
  }

  double ** dummy_recv_buffer = direct->dummy_recv_buffer;
  if (direct->is_target)
    for (size_t i = 0; i < direct->collection_size; ++i)
      dummy_recv_buffer[i] = tgt_field[i];

  // send source points to the target processes
  if (direct->is_source || direct->is_target)
    xt_redist_s_exchange(
      direct->redist, direct->collection_size,
      (const void **)src_send_buffer, (void **)dummy_recv_buffer);
}

static void yac_interpolation_direct_execute_put(
  struct interpolation_type * interp, double *** src_fields,
  int is_target, double scale_factor, double scale_summand) {

  yac_interpolation_direct_execute_put_frac(
    interp, src_fields, NULL, YAC_FRAC_MASK_NO_VALUE,
    is_target, scale_factor, scale_summand);
}

static void yac_interpolation_direct_execute_put_frac(
  struct interpolation_type * interp,
  double *** src_fields, double *** src_frac_masks, int is_target,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_direct * direct =
    (struct interpolation_direct *)interp;

  if (direct->is_source) {

    if (direct->redist != NULL) {

      check_put_comm_buffer_state(
        direct->src_send_buffer_state,
        "source field", "yac_interpolation_execute_put_direct");

      // wait until previous put is completed
      if (direct->src_send_buffer_state == BUFFER_ACTIVE) {
        xt_request_wait(&(direct->request_redist));
        direct->src_send_buffer_state = BUFFER_UNUSED;
      }

      double ** src_send_buffer = direct->src_send_buffer;

      compute_tgt_field(
        (double const * restrict **)src_fields,
        (double const * restrict **)src_frac_masks, src_send_buffer,
        &(direct->src_send_buffer_size), 1,
        direct->collection_size, frac_mask_fallback_value,
        scale_factor, scale_summand);

      // if the local process is only source and not a target
      if (!is_target) {

        xt_redist_a_exchange(
          direct->redist, direct->collection_size,
          (const void **)src_send_buffer,
          (void **)direct->dummy_recv_buffer,
          &(direct->request_redist));
        direct->src_send_buffer_state = BUFFER_ACTIVE;
      } else {
        direct->src_send_buffer_state = BUFFER_WAIT;
      }
    }
  }
}

static void yac_interpolation_direct_execute_get(
  struct interpolation_type * interp, double ** tgt_field,
  double frac_mask_fallback_value, double scale_factor, double scale_summand) {

  struct interpolation_direct * direct = (struct interpolation_direct*)interp;

  if (!direct->is_target) return;

  check_get_comm_buffer_state(
    direct->src_send_buffer_state, direct->is_source,
    "source field", "yac_interpolation_direct_execute_get");

  // redistribute source data
  xt_redist_a_exchange(
    direct->redist, direct->collection_size,
    (const void **)(direct->src_send_buffer),
    (void **)tgt_field, &(direct->request_redist));
  xt_request_wait(&(direct->request_redist));
  direct->src_send_buffer_state = BUFFER_UNUSED;
}

static struct interpolation_type * yac_interpolation_direct_copy(
  struct interpolation_type * interp) {

  struct interpolation_direct * direct = (struct interpolation_direct*)interp;

  return
    yac_interpolation_direct_new_(
      direct->collection_size,
      (direct->redist != NULL)?xt_redist_copy(direct->redist):NULL,
      direct->src_send_buffer_size);
}

static void yac_interpolation_direct_delete(
  struct interpolation_type * interp) {

  if (interp == NULL) return;

  struct interpolation_direct * direct = (struct interpolation_direct*)interp;

  if (direct->redist != NULL) xt_redist_delete(direct->redist);
  xt_request_wait(&(direct->request_redist));
  free(direct->src_send_buffer[0]);
  free(direct->src_send_buffer);
  free(direct->src_field_buffer);
  free(direct->dummy_recv_buffer);
  free(direct);
}
