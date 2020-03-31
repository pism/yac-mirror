/**
 * @file field_interpolation.c
 *
 * @copyright Copyright  (C)  2019 Moritz Hanke <hanke@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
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

#include "field_interpolation.h"

static void field_interpolation_put(
  struct field_interpolation * interpolation, double **** data,
  int collection_size);
static void field_interpolation_get(
  struct field_interpolation * interpolation, double *** data,
  int collection_size);
static void field_interpolation_exchange(
  struct field_interpolation * interpolation, double **** source_data,
  double *** target_data, int collection_size);
static void field_interpolation_delete(
  struct field_interpolation * interpolation);

static struct field_interpolation_vtable
  field_interpolation_vtable_ =
    {.put = field_interpolation_put,
     .get = field_interpolation_get,
     .exchange = field_interpolation_exchange,
     .delete = field_interpolation_delete};

struct field_interpolation_ {

   struct field_interpolation_vtable * vtable;
   struct interpolation * interpolation;
   int is_source, is_target;
   unsigned ref_count;
};

struct field_interpolation * yac_field_interpolation_new(
  struct interpolation * interpolation, int is_source, int is_target) {

  struct field_interpolation_ * field_interpolation =
    xmalloc(1 * sizeof(*field_interpolation));

  field_interpolation->vtable = &field_interpolation_vtable_;
  field_interpolation->interpolation = yac_interpolation_copy(interpolation);
  field_interpolation->is_source = is_source;
  field_interpolation->is_target = is_target;
  field_interpolation->ref_count = (is_source != 0) + (is_target != 0);

  return (struct field_interpolation *)field_interpolation;
}

// data dimensions [collection_idx]
//                 [subdomain_idx]
//                 [pointset_idx]
//                 [local_idx]
static void field_interpolation_put(
  struct field_interpolation * interpolation_, double **** data,
  int collection_size) {

  struct field_interpolation_ * interpolation =
    (struct field_interpolation_ *)interpolation_;

  double ** src_fields = xmalloc((size_t)collection_size * sizeof(*src_fields));

  // we currently only allow one subdomain and one pointset
  for (int i = 0; i < collection_size; ++i) src_fields[i] = data[i][0][0];

  // src_fields dimensions [field index]
  //                       [collection_idx]
  //                       [local_idx]
  yac_interpolation_execute_put(interpolation->interpolation, &src_fields);

  free(src_fields);
}

// data dimensions [collection_idx]
//                 [subdomain_idx]
//                 [local_idx]
static void field_interpolation_get(
  struct field_interpolation * interpolation_, double *** data,
  int collection_size) {

  struct field_interpolation_ * interpolation =
    (struct field_interpolation_ *)interpolation_;

  double ** tgt_fields = xmalloc((size_t)collection_size * sizeof(*tgt_fields));

  // we currently only allow one subdomain
  for (int i = 0; i < collection_size; ++i) tgt_fields[i] = data[i][0];

  yac_interpolation_execute_get(interpolation->interpolation, tgt_fields);

  free(tgt_fields);
}

// source data dimensions [collection_idx]
//                        [subdomain_idx]
//                        [pointset_idx]
//                        [local_idx]
// target data dimensions [collection_idx]
//                        [subdomain_idx]
//                        [local_idx]
static void field_interpolation_exchange(
  struct field_interpolation * interpolation_, double **** source_data,
  double *** target_data, int collection_size) {

  struct field_interpolation_ * interpolation =
    (struct field_interpolation_ *)interpolation_;

  double ** src_fields = xmalloc((size_t)collection_size * sizeof(*src_fields));
  double ** tgt_fields = xmalloc((size_t)collection_size * sizeof(*tgt_fields));

  for (int i = 0; i < collection_size; ++i) {
    // we currently only allow one subdomain and one pointset
    src_fields[i] = source_data[i][0][0];
    // we currently only allow one subdomain
    tgt_fields[i] = target_data[i][0];
  }

  yac_interpolation_execute(
    interpolation->interpolation, &src_fields, tgt_fields);

  free(tgt_fields);
  free(src_fields);
}

static void field_interpolation_delete(
  struct field_interpolation * interpolation) {

  struct field_interpolation_ * interpolation_ =
    (struct field_interpolation_*)interpolation;

  if (--(interpolation_->ref_count)) return;

  yac_interpolation_delete(interpolation_->interpolation);
  free(interpolation_);
}
