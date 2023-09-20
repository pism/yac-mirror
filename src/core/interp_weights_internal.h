/**
 * @file interp_weights_internal.h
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

#ifndef INTERP_WEIGHTS_INTERNAL_H
#define INTERP_WEIGHTS_INTERNAL_H

#include "interp_weights.h"
#include "interpolation_internal.h"
#include "dist_grid_internal.h"

/**
 * adds targets that are to get a fixed value
 * @param[in] weights     interpolation weights
 * @param[in] tgts        targets that get a fixed value
 * @param[in] fixed_value fixed value that is to be assigned to
 *                        the provided targets
 */
void yac_interp_weights_add_fixed(
  struct yac_interp_weights * weights, struct remote_points * tgts,
  double fixed_value);

/**
 * adds targets that are to get a weighted sum of source values
 * @param[in] weights         interpolation weights
 * @param[in] tgts            targets that get the sum
 * @param[in] num_src_per_tgt number of sources per target
 * @param[in] srcs            sources
 * @param[in] w               weights
 */
void yac_interp_weights_add_wsum(
  struct yac_interp_weights * weights, struct remote_points * tgts,
  size_t * num_src_per_tgt, struct remote_point * srcs, double * w);

/**
 * adds targets that are to get a sum of source values
 * @param[in] weights         interpolation weights
 * @param[in] tgts            targets that get the weighted sum
 * @param[in] num_src_per_tgt number of sources per target
 * @param[in] srcs            sources
 */
void yac_interp_weights_add_sum(
  struct yac_interp_weights * weights, struct remote_points * tgts,
  size_t * num_src_per_tgt, struct remote_point * srcs);

/**
 * adds targets that are to get single source values
 * @param[in] weights interpolation weights
 * @param[in] tgts    targets that get the value of a selected source point
 * @param[in] srcs    sources
 */
void yac_interp_weights_add_direct(
  struct yac_interp_weights * weights, struct remote_points * tgts,
  struct remote_point * srcs);

/**
 * adds targets that are to get a weighted sum of source values
 * @param[in] weights                   interpolation weights
 * @param[in] tgts                      targets that get the weighted sum
 * @param[in] num_src_per_field_per_tgt number of sources per target per
 *                                      source field
 * @param[in] srcs_per_field            sources per source field
 * @param[in] w                         weights
 * @param[in] num_src_fields            number of input source fields
 * @remark num_src_per_field_per_tgt is a 1-D Array with the
 *         following data layout:\n
 *         num_src_per_field_per_tgt[tgts->count][num_src_fields]
 */
void yac_interp_weights_add_wsum_mf(
  struct yac_interp_weights * weights, struct remote_points * tgts,
  size_t * num_src_per_field_per_tgt, struct remote_point ** srcs_per_field,
  double * w, size_t num_src_fields);

/**
 * adds targets that are to get a sum of source values
 * @param[in] weights                   interpolation weights
 * @param[in] tgts                      targets that get the sum
 * @param[in] num_src_per_field_per_tgt number of sources per target per
 *                                      source field
 * @param[in] srcs_per_field            sources per source field
 * @param[in] num_src_fields            number of input source fields
 * @remark num_src_per_field_per_tgt is a 1-D Array with the
 *         following data layout:\n
 *         num_src_per_field_per_tgt[tgts->count][num_src_fields]
 */
void yac_interp_weights_add_sum_mf(
  struct yac_interp_weights * weights, struct remote_points * tgts,
  size_t * num_src_per_field_per_tgt, struct remote_point ** srcs_per_field,
  size_t num_src_fields);

/**
 * adds targets that are to get single source values
 * @param[in] weights           interpolation weights
 * @param[in] tgts              targets that get the value of a selected
 *                              source point
 * @param[in] src_field_indices source field indices of selected source point
 * @param[in] srcs_per_field    sources per source field
 * @param[in] num_src_fields    number of input source fields
 */
void yac_interp_weights_add_direct_mf(
  struct yac_interp_weights * weights, struct remote_points * tgts,
  size_t * src_field_indices, struct remote_point ** srcs_per_field,
  size_t num_src_fields);

/**
 * adds targets whose stencil is the weighted sum of the copies of
 * existing stencils
 * @param[in] weights              interpolation weights
 * @param[in] tgts                 targets that get the weightes sum
 * @param[in] num_stencils_per_tgt number of stencils per target
 * @param[in] stencil_indices      indices of the stencils to be copied
 * @param[in] stencil_ranks        ranks of the processs owning the respective
 *                                 stencil
 * @param[in] w                    weights
 * @remark this call is collective
 */
void yac_interp_weights_wcopy_weights(
  struct yac_interp_weights * weights, struct remote_points * tgts,
  size_t * num_stencils_per_tgt, size_t * stencil_indices,
  int * stencil_ranks, double * w);

/**
 * returns the MPI communicator used by weights
 * @param[in] weights interpololation weights
 * @return MPI communicator used by weights
 */
MPI_Comm yac_interp_weights_get_comm(struct yac_interp_weights * weights);

#endif // INTERP_WEIGHTS_INTERNAL_H

