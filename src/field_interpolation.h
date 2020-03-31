/**
 * @file field_interpolation.h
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

#ifndef FIELD_INTERPOLATION_H
#define FIELD_INTERPOLATION_H

#include "interpolation.h"

// is this really being used?
enum yac_field_interpolation_tgt_mask_handling {

   TGT_IGNORE_MASK, //!< ignores the mask (this is the default)
   TGT_NO_INTERP,   //!< masked target points will no be
                    //!< interpolated
};

struct field_interpolation * yac_field_interpolation_new(
  struct interpolation * interpolation, int is_source, int is_target);

// data dimensions [collection_idx]
//                 [subdomain_idx]
//                 [pointset_idx]
//                 [local_idx]
void yac_put_field(
  struct field_interpolation * interpolation,
  double **** data, int collection_size);

// data dimensions [collection_idx]
//                 [subdomain_idx]
//                 [local_idx]
void yac_get_field(
  struct field_interpolation * interpolation,
  double *** data, int collection_size);

// source data dimensions [collection_idx]
//                        [subdomain_idx]
//                        [pointset_idx]
//                        [local_idx]
// target data dimensions [collection_idx]
//                        [subdomain_idx]
//                        [local_idx]
void yac_exchange_field(
  struct field_interpolation * interpolation,
  double **** source_data, double *** target_data, int collection_size);

void yac_delete_field_interpolation(struct field_interpolation * interpolation);


#endif // FIELD_INTERPOLATION_H

