/**
 * @file interpolation_utils.c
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

#include <string.h>

#include "utils.h"
#include "interpolation.h"
#include "interpolation_utils.h"

static double ** allocate_buffer(
  size_t * buffer_sizes, size_t num_fields, size_t collection_size) {

  size_t total_buffer_size = 0;
  for (int i = 0; i < num_fields; ++i)
    total_buffer_size += buffer_sizes[i];
  double ** buffer_data =
    xmalloc(collection_size * num_fields * sizeof(*buffer_data));
  buffer_data[0] = xmalloc(collection_size * total_buffer_size);
  for (size_t i = 0, offset = 0; i < collection_size; ++i) {
    for (size_t j = 0; j < num_fields; offset += buffer_sizes[j++]) {
      buffer_data[i * num_fields + j] =
        (double*)((char*)(buffer_data[0]) + offset);
    }
  }
  return buffer_data;
}

void yac_interpolation_buffer_init(
  struct yac_interpolation_buffer * buffer, size_t * buffer_sizes,
  size_t num_fields, size_t collection_size) {

  buffer->buffer_sizes = buffer_sizes;
  buffer->buffer = allocate_buffer(buffer_sizes, num_fields, collection_size);
}

void yac_interpolation_buffer_copy(
  struct yac_interpolation_buffer * dest, struct yac_interpolation_buffer * src,
  size_t num_fields, size_t collection_size) {

  dest->buffer_sizes = COPY_DATA(src->buffer_sizes, num_fields);
  dest->buffer =
    allocate_buffer(src->buffer_sizes, num_fields, collection_size);
}

void yac_interpolation_buffer_free(struct yac_interpolation_buffer * buffer) {

  free(buffer->buffer[0]);
  free(buffer->buffer);
  free(buffer->buffer_sizes);
}

void yac_interpolation_exchange_init(
  struct yac_interpolation_exchange * exchange, Xt_redist redist) {

  exchange->redist = redist;
  exchange->request = XT_REQUEST_NULL;
  exchange->buffer_state = BUFFER_UNUSED;
}

void yac_interpolation_exchange_free(
  struct yac_interpolation_exchange * exchange) {

  if (exchange->redist != NULL) {
    xt_request_wait(&(exchange->request));
    xt_redist_delete(exchange->redist);
  }
}
