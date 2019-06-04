/**
 * @file interpolation.c
 *
 * @copyright Copyright  (C)  2019 Moritz Hanke <hanke@dkrz.de>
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

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <string.h>

#include "utils.h"
#include "interpolation.h"

struct t_rsh_wsb_rrf {
  Xt_redist redist_halo;
  size_t * halo_sizes;
  size_t tgt_count;
  double ** result_buffer;
  size_t * num_src_per_tgt;
  double * weights;
  size_t * src_field_idx;
  size_t * src_idx;
  size_t num_src_fields;
  double ** src_fields_buffer;
  Xt_redist redist_results;
  Xt_request request_results;
  int is_source;
  int is_target;
};

struct t_fixed {
  double value;
  size_t * pos;
  size_t count;
};

struct interpolation {

  struct t_rsh_wsb_rrf * rsh_wsb_rrf;

  struct t_fixed * fixed;
  size_t fixed_count;

  int is_source, is_target;
  size_t collection_size;
};

struct interpolation * yac_interpolation_new(size_t collection_size) {

  struct interpolation * interp = xmalloc(1 * sizeof(*interp));

  interp->rsh_wsb_rrf = NULL;
  interp->fixed = NULL;
  interp->fixed_count = 0;

  interp->is_source = 0;
  interp->is_target = 0;
  interp->collection_size = collection_size;

  return interp;
}

static struct t_fixed generate_fixed(
  double value, size_t count, size_t * pos) {

  struct t_fixed fixed;

  fixed.value = value;
  fixed.count = count;
  fixed.pos = xmalloc(count * sizeof(*fixed.pos));
  memcpy(fixed.pos, pos, count * sizeof(*pos));

  return fixed;
}

void yac_interpolation_add_fixed(
  struct interpolation * interp, double value, size_t count, size_t * pos) {

  interp->is_target |= (count > 0);
  interp->fixed =
    xrealloc(
      interp->fixed, (interp->fixed_count + 1) * sizeof(*(interp->fixed)));
  interp->fixed[interp->fixed_count] = generate_fixed(value, count, pos);
  interp->fixed_count++;
}

static struct t_rsh_wsb_rrf * generate_sum_rsh_wsb_rrf(
  Xt_redist redist_halo, size_t * halo_sizes, size_t tgt_count,
  size_t * num_src_per_tgt, double * weights, size_t * src_field_idx,
  size_t * src_idx, size_t num_src_fields, Xt_redist redist_results,
  size_t collection_size, int is_source, int is_target) {

  size_t total_num_src = 0;
  for (size_t i = 0; i < tgt_count; ++i) total_num_src += num_src_per_tgt[i];

  struct t_rsh_wsb_rrf * rsh_wsb_rrf = xmalloc(1 * sizeof(*(rsh_wsb_rrf)));
  rsh_wsb_rrf->request_results = XT_REQUEST_NULL;
  rsh_wsb_rrf->redist_halo = (redist_halo == NULL)?NULL:xt_redist_copy(redist_halo);
  rsh_wsb_rrf->halo_sizes =
    xmalloc(num_src_fields * sizeof(*halo_sizes));
  memcpy(rsh_wsb_rrf->halo_sizes, halo_sizes,
         num_src_fields * sizeof(*halo_sizes));
  rsh_wsb_rrf->tgt_count = tgt_count;
  rsh_wsb_rrf->result_buffer =
    xmalloc(collection_size * sizeof(*(rsh_wsb_rrf->result_buffer)));
  rsh_wsb_rrf->result_buffer[0] =
    xmalloc(
      collection_size * tgt_count * sizeof(*(rsh_wsb_rrf->result_buffer)));
  for (size_t i = 1; i < collection_size; ++i)
    rsh_wsb_rrf->result_buffer[i] =
      rsh_wsb_rrf->result_buffer[0] + i * tgt_count;
  rsh_wsb_rrf->num_src_per_tgt =
    xmalloc(tgt_count * sizeof(*num_src_per_tgt));
  memcpy(rsh_wsb_rrf->num_src_per_tgt, num_src_per_tgt,
         tgt_count * sizeof(*num_src_per_tgt));
  rsh_wsb_rrf->weights = xmalloc(total_num_src * sizeof(*weights));
  memcpy(rsh_wsb_rrf->weights, weights, total_num_src * sizeof(*weights));
  rsh_wsb_rrf->src_field_idx =
    xmalloc(total_num_src * sizeof(*src_field_idx));
  memcpy(rsh_wsb_rrf->src_field_idx, src_field_idx,
         total_num_src * sizeof(*src_field_idx));
  rsh_wsb_rrf->src_idx =
    xmalloc(total_num_src * sizeof(*src_idx));
  memcpy(rsh_wsb_rrf->src_idx, src_idx,
         total_num_src * sizeof(*src_idx));
  rsh_wsb_rrf->num_src_fields = num_src_fields;
  rsh_wsb_rrf->src_fields_buffer =
      xmalloc(2 * collection_size * num_src_fields *
              sizeof(*(rsh_wsb_rrf->src_fields_buffer)));
  size_t src_fields_buffer_size = 0;
  for (size_t i = 0; i < num_src_fields; ++i)
    src_fields_buffer_size += rsh_wsb_rrf->halo_sizes[i];
  rsh_wsb_rrf->src_fields_buffer[0] =
    xmalloc(collection_size * src_fields_buffer_size *
            sizeof(**(rsh_wsb_rrf->src_fields_buffer)));
  for (size_t i = 0, offset = 0; i < num_src_fields; ++i)
    for (size_t j = 0, curr_halo_size = rsh_wsb_rrf->halo_sizes[i];
         j < collection_size; ++j, offset += curr_halo_size)
      rsh_wsb_rrf->src_fields_buffer[i * collection_size + j] =
        rsh_wsb_rrf->src_fields_buffer[0] + offset;
  rsh_wsb_rrf->redist_results = (redist_results == NULL)?NULL:xt_redist_copy(redist_results);
  rsh_wsb_rrf->is_source = is_source;
  rsh_wsb_rrf->is_target = is_target;

  return rsh_wsb_rrf;
}

void yac_interpolation_add_weight_sum_rsh_wsb_rrf(
  struct interpolation * interp, Xt_redist * redist_halo_,
  size_t * halo_sizes, size_t tgt_count, size_t * num_src_per_tgt,
  double * weights, size_t * src_field_idx, size_t * src_idx,
  size_t num_src_fields, Xt_redist redist_results_,
  int is_source, int is_target) {

  Xt_redist redist_halo;
  Xt_redist redist_results;
  size_t collection_size = (size_t)(interp->collection_size);

  if (collection_size > 1) {

    Xt_redist * redist_buffer =
      xmalloc(collection_size * num_src_fields * sizeof(*redist_buffer));

    for (size_t i = 0; i < num_src_fields; ++i)
      for (size_t j = 0; j < collection_size; ++j)
        redist_buffer[i * collection_size + j] = redist_halo_[i];
    redist_halo =
      xt_redist_collection_new(
        redist_buffer, (int)(num_src_fields * collection_size), -1,
        xt_redist_get_MPI_Comm(*redist_halo_));

    for (size_t i = 0; i < collection_size; ++i)
      redist_buffer[i] = redist_results_;
    redist_results =
      xt_redist_collection_new(
        redist_buffer, (int)collection_size, -1,
        xt_redist_get_MPI_Comm(redist_results_));

    free(redist_buffer);

  } else {
    redist_halo = (redist_halo_ != NULL)?(*redist_halo_):(NULL);
    redist_results = (redist_results_ != NULL)?(redist_results_):(NULL);
  }

  interp->rsh_wsb_rrf =
    generate_sum_rsh_wsb_rrf(
      redist_halo, halo_sizes, tgt_count, num_src_per_tgt, weights,
      src_field_idx, src_idx, num_src_fields, redist_results, collection_size,
      is_source, is_target);
  interp->is_source |= is_source;
  interp->is_target |= is_target;

  if (collection_size > 1) {

    xt_redist_delete(redist_halo);
    xt_redist_delete(redist_results);
  }
}

struct interpolation * yac_interpolation_copy(struct interpolation * interp) {

  struct interpolation * interp_copy =
    yac_interpolation_new(interp->collection_size);

  if (interp->rsh_wsb_rrf != NULL) {
    interp_copy->rsh_wsb_rrf =
      generate_sum_rsh_wsb_rrf(
        interp->rsh_wsb_rrf->redist_halo, interp->rsh_wsb_rrf->halo_sizes,
        interp->rsh_wsb_rrf->tgt_count, interp->rsh_wsb_rrf->num_src_per_tgt,
        interp->rsh_wsb_rrf->weights, interp->rsh_wsb_rrf->src_field_idx,
        interp->rsh_wsb_rrf->src_idx, interp->rsh_wsb_rrf->num_src_fields,
        interp->rsh_wsb_rrf->redist_results, (size_t)(interp->collection_size),
        interp->rsh_wsb_rrf->is_source, interp->rsh_wsb_rrf->is_target);
    interp_copy->is_source |= interp->rsh_wsb_rrf->is_source;
    interp_copy->is_target |= interp->rsh_wsb_rrf->is_target;
  }

  if (interp->fixed != NULL) {
    interp_copy->fixed =
      xmalloc(interp->fixed_count * sizeof(*(interp_copy->fixed)));
    interp_copy->fixed_count = interp->fixed_count;
    for (size_t i = 0; i < interp->fixed_count; ++i) {
      interp_copy->fixed[i] =
        generate_fixed(
          interp->fixed[i].value, interp->fixed[i].count, interp->fixed[i].pos);
      interp_copy->is_target |= (interp->fixed[i].count > 0);
    }
  }

  return interp_copy;
}

// src_fields dimensions [field index]
//                       [collection_idx]
//                       [local_idx]
// tgt_field dimensions [collection_idx]
//                      [local_idx]
void yac_interpolation_execute(
  struct interpolation * interp, double *** src_fields, double ** tgt_field) {

  size_t collection_size = (size_t)(interp->collection_size);

  if (interp->rsh_wsb_rrf != NULL) {

    size_t num_src_fields = interp->rsh_wsb_rrf->num_src_fields;
    size_t send_offset = num_src_fields * collection_size;
    double ** temp_src_fields = interp->rsh_wsb_rrf->src_fields_buffer;
    for (size_t i = 0; i < num_src_fields; ++i)
      for (size_t j = 0; j < collection_size; ++j)
        temp_src_fields[i * collection_size + j + send_offset] =
          src_fields[i][j];

    // do halo exchange
    if (interp->rsh_wsb_rrf->redist_halo != NULL)
      xt_redist_s_exchange(
        interp->rsh_wsb_rrf->redist_halo, (int)num_src_fields,
        (void const**)(temp_src_fields + send_offset), (void**)temp_src_fields);

    size_t tgt_count = interp->rsh_wsb_rrf->tgt_count;
    size_t * num_src_per_tgt = interp->rsh_wsb_rrf->num_src_per_tgt;
    double * weights = interp->rsh_wsb_rrf->weights;
    size_t * src_field_idx = interp->rsh_wsb_rrf->src_field_idx;
    size_t * src_idx = interp->rsh_wsb_rrf->src_idx;
    double ** results = interp->rsh_wsb_rrf->result_buffer;

    // apply weights
    for (size_t l = 0; l < collection_size; ++l) {
      for (size_t i = 0, k = 0; i < tgt_count; ++i) {
        size_t curr_num_src_per_tgt = num_src_per_tgt[i];
        double result = 0.0;
        for (size_t j = 0; j < curr_num_src_per_tgt; ++j, ++k)
          result +=
            temp_src_fields[src_field_idx[k] * collection_size + l]
                           [src_idx[k]] * weights[k];
        results[l][i] = result;
      }
    }

    // redistribute results
    if (interp->rsh_wsb_rrf->redist_results != NULL)
      xt_redist_s_exchange(
        interp->rsh_wsb_rrf->redist_results, interp->collection_size,
        (const void **)results, (void **)tgt_field);
  }

  size_t const fixed_count = interp->fixed_count;
  for (size_t l = 0; l < collection_size; ++l) {
    for (size_t i = 0; i < fixed_count; ++i) {
      size_t count = interp->fixed[i].count;
      size_t * pos = interp->fixed[i].pos;
      double value = interp->fixed[i].value;
      for (size_t j = 0; j < count; ++j)
        tgt_field[l][pos[j]] = value;
    }
  }
}

// src_fields dimensions [field index]
//                       [collection_idx]
//                       [local_idx]
void yac_interpolation_execute_put(
  struct interpolation * interp, double *** src_fields) {

  // put cannot be called processes that are source and target
  if (interp->is_source && interp->is_target)
    yac_internal_abort_message(
      "ERROR(yac_interpolation_execute_put): put called on process, which is "
      "source and target", __FILE__, __LINE__);
  else
    if (!interp->is_source) return;

  size_t collection_size = (size_t)(interp->collection_size);

  if (interp->rsh_wsb_rrf != NULL) {

    // wait until previous put is completed
    xt_request_wait(&(interp->rsh_wsb_rrf->request_results));

    size_t num_src_fields = interp->rsh_wsb_rrf->num_src_fields;
    size_t send_offset = num_src_fields * collection_size;
    double ** temp_src_fields = interp->rsh_wsb_rrf->src_fields_buffer;
    for (size_t i = 0; i < num_src_fields; ++i)
      for (size_t j = 0; j < collection_size; ++j)
        temp_src_fields[i * collection_size + j + send_offset] =
          src_fields[i][j];

    // do halo exchange
    if (interp->rsh_wsb_rrf->redist_halo != NULL)
      xt_redist_s_exchange(
        interp->rsh_wsb_rrf->redist_halo, (int)num_src_fields,
        (void const**)(temp_src_fields + send_offset), (void**)temp_src_fields);

    size_t tgt_count = interp->rsh_wsb_rrf->tgt_count;
    size_t * num_src_per_tgt = interp->rsh_wsb_rrf->num_src_per_tgt;
    double * weights = interp->rsh_wsb_rrf->weights;
    size_t * src_field_idx = interp->rsh_wsb_rrf->src_field_idx;
    size_t * src_idx = interp->rsh_wsb_rrf->src_idx;
    double ** results = interp->rsh_wsb_rrf->result_buffer;

    // apply weights
    for (size_t l = 0; l < collection_size; ++l) {
      for (size_t i = 0, k = 0; i < tgt_count; ++i) {
        size_t curr_num_src_per_tgt = num_src_per_tgt[i];
        double result = 0.0;
        for (size_t j = 0; j < curr_num_src_per_tgt; ++j, ++k)
          result +=
            temp_src_fields[src_field_idx[k] * collection_size + l]
                           [src_idx[k]] * weights[k];
        results[l][i] = result;
      }
    }

    // redistribute results
    double ** dummy = xmalloc(collection_size * sizeof(*dummy));
    for (size_t i = 0; i < collection_size; ++i) dummy[i] = NULL;
    xt_redist_a_exchange(
      interp->rsh_wsb_rrf->redist_results, interp->collection_size,
      (const void **)results, (void **)dummy, &(interp->rsh_wsb_rrf->request_results));
    free(dummy);
  }
}

// tgt_field dimensions [collection_idx]
//                      [local_idx]
void yac_interpolation_execute_get(
  struct interpolation * interp, double ** tgt_field) {

  // get cannot be called processes that are source and target
  if (interp->is_source && interp->is_target)
    yac_internal_abort_message(
      "ERROR(yac_interpolation_execute_get): get called on process, which is "
      "source and target", __FILE__, __LINE__);
  else
    if (!interp->is_target) return;


  if (interp->rsh_wsb_rrf != NULL) {

    // redistribute results
    double ** dummy = xmalloc(interp->collection_size * sizeof(*dummy));
    for (size_t i = 0; i < interp->collection_size; ++i) dummy[i] = NULL;
    xt_redist_a_exchange(
      interp->rsh_wsb_rrf->redist_results, interp->collection_size,
      (const void **)dummy, (void **)tgt_field,
      &(interp->rsh_wsb_rrf->request_results));
    xt_request_wait(&(interp->rsh_wsb_rrf->request_results));
    free(dummy);
  }

  size_t collection_size = (size_t)(interp->collection_size);
  size_t const fixed_count = interp->fixed_count;
  for (size_t l = 0; l < collection_size; ++l) {
    for (size_t i = 0; i < fixed_count; ++i) {
      size_t count = interp->fixed[i].count;
      size_t * pos = interp->fixed[i].pos;
      double value = interp->fixed[i].value;
      for (size_t j = 0; j < count; ++j)
        tgt_field[l][pos[j]] = value;
    }
  }
}

void yac_interpolation_delete(struct interpolation * interp) {

  if (interp == NULL) return;

  if (interp->rsh_wsb_rrf != NULL) {
    xt_request_wait(&(interp->rsh_wsb_rrf->request_results));
    if (interp->rsh_wsb_rrf->redist_results != NULL)
      xt_redist_delete(interp->rsh_wsb_rrf->redist_results);
    free(interp->rsh_wsb_rrf->result_buffer[0]);
    free(interp->rsh_wsb_rrf->result_buffer);
    free(interp->rsh_wsb_rrf->src_idx);
    free(interp->rsh_wsb_rrf->src_field_idx);
    free(interp->rsh_wsb_rrf->weights);
    free(interp->rsh_wsb_rrf->num_src_per_tgt);
    free(interp->rsh_wsb_rrf->halo_sizes);
    if (interp->rsh_wsb_rrf->redist_halo != NULL)
      xt_redist_delete(interp->rsh_wsb_rrf->redist_halo);
    free(interp->rsh_wsb_rrf->src_fields_buffer[0]);
    free(interp->rsh_wsb_rrf->src_fields_buffer);
    free(interp->rsh_wsb_rrf);
  }

  for (size_t i = 0; i < interp->fixed_count; ++i)
    free(interp->fixed[i].pos);
  free(interp->fixed);
  free(interp);
}
