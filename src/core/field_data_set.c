/**
 * @file field_data_set.c
 *
 * @copyright Copyright  (C)  2023 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 *         Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 *             Thomas Jahns <jahns@dkrz.de>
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

#include "ppm/core.h"
#include "field_data_set.h"

struct yac_field_data_set {
  struct yac_field_data * cell;
  struct yac_field_data * vertex;
  struct yac_field_data * edge;
};

struct yac_field_data_set *
  yac_field_data_set_new(
    struct yac_field_data * cell_field_data,
    struct yac_field_data * vertex_field_data,
    struct yac_field_data * edge_field_data) {

  struct yac_field_data_set * field_data_set =
    xmalloc(1 * sizeof(*field_data_set));

  field_data_set->cell = cell_field_data;
  field_data_set->vertex = vertex_field_data;
  field_data_set->edge = edge_field_data;

  return field_data_set;
}

struct yac_field_data_set * yac_field_data_set_empty_new() {

  return
    yac_field_data_set_new(
      yac_field_data_empty_new(),
      yac_field_data_empty_new(),
      yac_field_data_empty_new());
}

struct yac_field_data * yac_field_data_set_get_field_data(
  struct yac_field_data_set * field_data_set, enum yac_location location) {

  YAC_ASSERT(
    (location == YAC_LOC_CELL) ||
    (location == YAC_LOC_CORNER) ||
    (location == YAC_LOC_EDGE),
    "ERROR(yac_field_data_set_get_field_data): invalid location")

  switch (location) {
    default:
    case (YAC_LOC_CELL): return field_data_set->cell;
    case (YAC_LOC_CORNER): return field_data_set->vertex;
    case (YAC_LOC_EDGE): return field_data_set->edge;
  };
}

size_t yac_field_data_set_add_mask_nocpy(
  struct yac_field_data_set * field_data_set,
  enum yac_location location, int const * mask,
  char const * mask_name) {

  return
    yac_field_data_add_mask_nocpy(
      yac_field_data_set_get_field_data(
        field_data_set, location), mask, mask_name);
}

size_t yac_field_data_set_add_mask(
  struct yac_field_data_set * field_data_set,
  enum yac_location location, int const * mask,
  size_t count, char const * mask_name) {

  int * mask_cpy = xmalloc(count * sizeof(*mask_cpy));
  memcpy(mask_cpy, mask, count * sizeof(*mask));

  char * mask_name_cpy =
    (mask_name != NULL)?strdup(mask_name):NULL;

  return
    yac_field_data_set_add_mask_nocpy(
      field_data_set, location, mask_cpy,
      mask_name_cpy);
}

size_t yac_field_data_set_add_coordinates_nocpy(
  struct yac_field_data_set * field_data_set,
  enum yac_location location, yac_coordinate_pointer coordinates) {

  return
    yac_field_data_add_coordinates_nocpy(
      yac_field_data_set_get_field_data(
        field_data_set, location), coordinates);
}

size_t yac_field_data_set_add_coordinates(
  struct yac_field_data_set * field_data_set,
  enum yac_location location, yac_coordinate_pointer coordinates,
  size_t count) {

  yac_coordinate_pointer coordinates_cpy =
    xmalloc(count * sizeof(*coordinates_cpy));
  memcpy(coordinates_cpy, coordinates, count * sizeof(*coordinates));

  return
    yac_field_data_set_add_coordinates_nocpy(
      field_data_set, location, coordinates_cpy);
}

void yac_field_data_set_delete(struct yac_field_data_set * field_data_set) {
  yac_field_data_delete(field_data_set->cell);
  yac_field_data_delete(field_data_set->vertex);
  yac_field_data_delete(field_data_set->edge);
  free(field_data_set);
}
