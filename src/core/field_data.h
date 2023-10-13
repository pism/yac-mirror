/**
 * @file field_data.h
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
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

#ifndef FIELD_DATA_H
#define FIELD_DATA_H

#include "utils_common.h"

struct yac_field_data;

struct yac_field_data * yac_field_data_empty_new();
size_t yac_field_data_add_mask_nocpy(
  struct yac_field_data * field_data, int const * mask,
  char const * mask_name);
size_t yac_field_data_add_coordinates_nocpy(
  struct yac_field_data * field_data, yac_coordinate_pointer coordinates);
size_t yac_field_data_get_masks_count(struct yac_field_data * field_data);
int const * yac_field_data_get_mask_data(
  struct yac_field_data * field_data, size_t mask_idx);
void yac_field_data_set_mask_data(
  struct yac_field_data * field_data, size_t mask_idx, int * mask_data);
char const * yac_field_data_get_mask_name(
  struct yac_field_data * field_data, size_t mask_idx);
size_t yac_field_data_get_coordinates_count(struct yac_field_data * field_data);
yac_const_coordinate_pointer yac_field_data_get_coordinates_data(
  struct yac_field_data * field_data, size_t coordinates_idx);
void yac_field_data_set_coordinates_data(
  struct yac_field_data * field_data, size_t coordinates_idx,
  yac_coordinate_pointer coordinates_data);
void yac_field_data_delete(struct yac_field_data * field_data);

#endif // FIELD_DATA_H
