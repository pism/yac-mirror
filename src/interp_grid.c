/**
 * @file interp_grid.c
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

#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <yaxt.h>

#include "dist_grid.h"
#include "dist_grid_utils.h"
#include "interp_grid.h"
#include "geometry.h"
#include "yac_mpi.h"
#include "utils.h"
#include "sphere_part.h"

struct interp_grid {
  int src_grid_id, tgt_grid_id;
  struct dist_grid_pair * grid_pair;
  struct interp_field tgt_field;
  size_t num_src_fields;
  struct interp_field src_fields[];
};

size_t get_redist_field_size(
  struct dist_grid * grid, enum yac_location location) {

  struct const_basic_grid_data * grid_data =
    yac_dist_grid_get_basic_grid_data(grid);

  switch ((int)location) {
    case(CELL): return grid_data->num_cells;
    case(CORNER): return grid_data->num_vertices;
    case(EDGE): return grid_data->num_edges;
    default:
      yac_internal_abort_message(
        "ERROR(get_redist_field_size): invalid location", __FILE__, __LINE__);
  };
  return 0;
}

static struct interp_field redistribute_interp_field(
  struct interp_field const interp_field, struct dist_grid * grid,
  MPI_Comm comm) {

  size_t redist_field_size =
    get_redist_field_size(grid, interp_field.location);

  struct {
    int has_field;
    int has_mask;
    int location;
  } global_info, local_info;
  local_info.has_field = interp_field.coordinates != NULL;
  local_info.has_mask = interp_field.mask != NULL;
  local_info.location = (int)(interp_field.location);

  yac_mpi_call(
    MPI_Allreduce(&local_info, &global_info, 3, MPI_INT, MPI_MAX, comm), comm);

  if (local_info.location != global_info.location)
    yac_internal_abort_message(
      "ERROR(redistribute_interp_field): location missmatch",
      __FILE__, __LINE__);

  struct interp_field redist_interp_field;
  redist_interp_field.location = interp_field.location;

  if (global_info.has_field) {
    // make sure that coordinates are not NULL
    redist_interp_field.coordinates =
      xmalloc(
        MAX(redist_field_size, 1) * sizeof(*(redist_interp_field.coordinates)));
    Xt_redist redist_coordinate =
      yac_dist_grid_get_redist_coord(grid, interp_field.location);
    xt_redist_s_exchange1(
      redist_coordinate, interp_field.coordinates,
      redist_interp_field.coordinates);
  } else redist_interp_field.coordinates = NULL;

  if (global_info.has_mask) {
    // make sure that mask is not NULL
    redist_interp_field.mask =
      xmalloc(MAX(redist_field_size, 1) * sizeof(*(redist_interp_field.mask)));
    Xt_redist redist_mask =
      yac_dist_grid_get_redist_int(grid, interp_field.location);
    xt_redist_s_exchange1(
      redist_mask, interp_field.mask, redist_interp_field.mask);
  } else redist_interp_field.mask = NULL;

  return redist_interp_field;
}

struct interp_grid * yac_interp_grid_new(
  struct dist_grid_pair * grid_pair, int src_grid_id, int tgt_grid_id,
  size_t num_src_fields, struct interp_field const * src_fields,
  struct interp_field const tgt_field) {

  struct interp_grid * interp_grid =
    xmalloc(1 * sizeof(*interp_grid) + num_src_fields * sizeof(*src_fields));

  interp_grid->src_grid_id = src_grid_id;
  interp_grid->tgt_grid_id = tgt_grid_id;
  interp_grid->grid_pair = grid_pair;
  interp_grid->tgt_field =
    redistribute_interp_field(
      tgt_field, yac_dist_grid_pair_get_dist_grid(grid_pair, tgt_grid_id),
      yac_dist_grid_pair_get_MPI_Comm(grid_pair));
  interp_grid->num_src_fields = num_src_fields;
  for (size_t i = 0; i < num_src_fields; ++i)
    interp_grid->src_fields[i] =
      redistribute_interp_field(
        src_fields[i],
        yac_dist_grid_pair_get_dist_grid(grid_pair, src_grid_id),
        yac_dist_grid_pair_get_MPI_Comm(grid_pair));

  return interp_grid;
}

void yac_interp_grid_get_src_cell(
  struct interp_grid * interp_grid, size_t src_cell_idx,
  struct grid_cell * cell) {

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->src_grid_id);
  yac_dist_grid_get_grid_cell(dist_grid, src_cell_idx, cell);
}

void yac_interp_grid_get_tgt_points(
  struct interp_grid * interp_grid, size_t ** tgt_indices, size_t * count) {

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->tgt_grid_id);
  yac_dist_grid_get_local_unmasked_points(
    dist_grid, interp_grid->tgt_field.location, interp_grid->tgt_field.mask,
    tgt_indices, count);
}

struct remote_point * yac_interp_grid_get_src_remote_points(
  struct interp_grid * interp_grid, size_t src_field_idx,
  size_t * src_points, size_t count) {

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->src_grid_id);

  return
    yac_dist_grid_get_remote_points(
      dist_grid, interp_grid->src_fields[src_field_idx].location,
      src_points, count);
}

void yac_intep_grid_src_global_to_local(
  struct interp_grid * interp_grid, size_t src_field_idx,
  yac_int * src_global_ids, size_t count, size_t * src_local_ids) {

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->src_grid_id);

  return
    yac_dist_grid_global_to_local(
      dist_grid, interp_grid->src_fields[src_field_idx].location,
      src_global_ids, count, src_local_ids,
      interp_grid->num_src_fields, interp_grid->src_fields);
}

struct remote_point * yac_interp_grid_get_tgt_remote_points(
  struct interp_grid * interp_grid, size_t * tgt_points, size_t count) {

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->tgt_grid_id);

  return
    yac_dist_grid_get_remote_points(
      dist_grid, interp_grid->tgt_field.location, tgt_points, count);
}

static yac_int const * get_tgt_grid_global_ids(
  struct interp_grid * interp_grid) {

  struct const_basic_grid_data * basic_grid_data =
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->tgt_grid_id));

  switch(interp_grid->tgt_field.location) {

    case(CELL): return basic_grid_data->cell_ids;
    case(CORNER): return basic_grid_data->vertex_ids;
    case(EDGE): return basic_grid_data->edge_ids;
    default:
      yac_internal_abort_message(
        "ERROR(do_search_fixed): invalide target location",
        __FILE__, __LINE__);
  };
  return NULL;
}

static const_coordinate_pointer get_tgt_grid_coordinates(
  struct interp_grid * interp_grid) {

  // if the target field has coordinates
  if (interp_grid->tgt_field.coordinates != NULL)
    return (const_coordinate_pointer)(interp_grid->tgt_field.coordinates);
  // if the target field is not defined on the corners (for the corners we can
  // use the corners of the target grid)
  else if (interp_grid->tgt_field.location != CORNER) {
    yac_internal_abort_message(
      "ERROR(get_tgt_grid_coordinates): no target field coordinates defined and"
      " target field is not defined on the corners of the target grid",
      __FILE__, __LINE__);
    return NULL;
  }

  struct const_basic_grid_data * basic_grid_data =
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->tgt_grid_id));

  return basic_grid_data->vertex_coordinates;
}

static size_t get_tgt_grid_global_id_count(struct interp_grid * interp_grid) {

  return
    yac_dist_grid_get_local_count(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->tgt_grid_id),
      interp_grid->tgt_field.location);
}

enum yac_location yac_interp_grid_get_tgt_field_location(
  struct interp_grid * interp_grid) {

  return interp_grid->tgt_field.location;
}

void yac_interp_grid_get_tgt_global_ids(
  struct interp_grid * interp_grid, size_t * tgt_points, size_t count,
  yac_int * tgt_global_ids) {

  yac_int const * grid_global_ids = get_tgt_grid_global_ids(interp_grid);

  for (size_t i = 0; i < count; ++i)
    tgt_global_ids[i] = grid_global_ids[tgt_points[i]];
}

void yac_interp_grid_get_tgt_coordinates(
  struct interp_grid * interp_grid, size_t * tgt_points, size_t count,
  coordinate_pointer tgt_coordinates) {

  const_coordinate_pointer grid_coordinates =
    get_tgt_grid_coordinates(interp_grid);

  for (size_t i = 0; i < count; ++i)
    for (int j = 0; j < 3; ++j)
      tgt_coordinates[i][j] = grid_coordinates[tgt_points[i]][j];
}

size_t yac_interp_grid_get_num_src_fields(struct interp_grid * interp_grid) {

  return interp_grid->num_src_fields;
}

enum yac_location yac_interp_grid_get_src_field_location(
  struct interp_grid * interp_grid, size_t src_field_idx) {

  if ((src_field_idx < 0) || (src_field_idx >= interp_grid->num_src_fields))
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_get_src_field_location): invalid src_field_idx",
      __FILE__, __LINE__);

  return interp_grid->src_fields[src_field_idx].location;
}

const_coordinate_pointer yac_interp_grid_get_src_field_coords(
  struct interp_grid * interp_grid, size_t src_field_idx) {

  if ((src_field_idx < 0) || (src_field_idx >= interp_grid->num_src_fields))
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_get_src_field_coords): invalid src_field_idx",
      __FILE__, __LINE__);

  // if the source field has coordinates
  if (interp_grid->src_fields[src_field_idx].coordinates != NULL)
    return
      (const_coordinate_pointer)
        (interp_grid->src_fields[src_field_idx].coordinates);
  // if the source field is defined on the corners (for the corners we can
  // use the corners of the target grid)
  else if (interp_grid->src_fields[src_field_idx].location == CORNER) {
    struct const_basic_grid_data * basic_grid_data =
      yac_dist_grid_get_basic_grid_data(
        yac_dist_grid_pair_get_dist_grid(
          interp_grid->grid_pair, interp_grid->src_grid_id));

    return basic_grid_data->vertex_coordinates;
  } else {
    return NULL;
  }
}

const_coordinate_pointer yac_interp_grid_get_tgt_field_coords(
  struct interp_grid * interp_grid) {

  // if the target field has coordinates
  if (interp_grid->tgt_field.coordinates != NULL)
    return (const_coordinate_pointer)(interp_grid->tgt_field.coordinates);
  // if the target field is defined on the corners (
  // use the corners of the target grid)
  else if (interp_grid->tgt_field.location == CORNER) {
    struct const_basic_grid_data * basic_grid_data =
      yac_dist_grid_get_basic_grid_data(
        yac_dist_grid_pair_get_dist_grid(
          interp_grid->grid_pair, interp_grid->tgt_grid_id));

    return basic_grid_data->vertex_coordinates;
  } else {
    return NULL;
  }
}

const_int_pointer yac_interp_grid_get_src_field_mask(
  struct interp_grid * interp_grid, size_t src_field_idx) {

  if ((src_field_idx < 0) || (src_field_idx >= interp_grid->num_src_fields))
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_get_src_field_mask): invalid src_field_idx",
      __FILE__, __LINE__);

  return interp_grid->src_fields[src_field_idx].mask;
}

void yac_interp_grid_do_points_search(
  struct interp_grid * interp_grid, coordinate_pointer search_coords,
  size_t count, size_t * src_cells) {

  yac_dist_grid_pair_do_point_search(
    interp_grid->grid_pair, interp_grid->src_grid_id, search_coords, count,
    src_cells, interp_grid->num_src_fields, interp_grid->src_fields);
}

void yac_interp_grid_do_nnn_search(
  struct interp_grid * interp_grid, coordinate_pointer search_coords,
  size_t count, size_t n, size_t * src_cells) {

  if (interp_grid->num_src_fields != 1)
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_do_nnn_search): invalid number of source fields",
      __FILE__, __LINE__);

  yac_dist_grid_pair_do_nnn_search(
    interp_grid->grid_pair, interp_grid->src_grid_id, search_coords, count,
    src_cells, n, interp_grid->src_fields);
}

void yac_interp_grid_do_bnd_circle_search_src(
  struct interp_grid * interp_grid, const_bounding_circle_pointer bnd_circles,
  size_t count, size_t ** src_cells, size_t * num_src_per_tgt) {

  if (interp_grid->num_src_fields != 1)
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_do_bnd_circle_search_src): "
      "invalid number of source fields", __FILE__, __LINE__);

  if (interp_grid->src_fields[0].location != CELL)
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_do_bnd_circle_search_src): "
      "invalid source field location; has to be CELL", __FILE__, __LINE__);

  yac_dist_grid_pair_do_bnd_circle_search(
    interp_grid->grid_pair, interp_grid->src_grid_id, bnd_circles, count,
    src_cells, num_src_per_tgt, interp_grid->src_fields);
}

void yac_interp_grid_do_bnd_circle_search_tgt(
  struct interp_grid * interp_grid, const_bounding_circle_pointer bnd_circles,
  size_t count, size_t ** tgt_cells, size_t * num_tgt_per_src) {

  if (interp_grid->tgt_field.location != CELL)
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_do_bnd_circle_search_tgt): "
      "invalid target field location; has to be CELL", __FILE__, __LINE__);

  yac_dist_grid_pair_do_bnd_circle_search(
    interp_grid->grid_pair, interp_grid->tgt_grid_id, bnd_circles, count,
    tgt_cells, num_tgt_per_src, &(interp_grid->tgt_field));
}

struct remote_point_infos * yac_interp_grid_determine_remote_point_infos_src(
  struct interp_grid * interp_grid, size_t src_field_idx,
  size_t count, yac_int * src_global_ids) {

  if (src_field_idx >= interp_grid->num_src_fields)
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_determine_remote_point_infos_src): "
      "invalid source field index", __FILE__, __LINE__);

  return
    yac_dist_grid_determine_remote_point_infos(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->src_grid_id),
      interp_grid->src_fields[src_field_idx].location, count,
      src_global_ids);
}

struct remote_point_infos * yac_interp_grid_determine_remote_point_infos_tgt(
  struct interp_grid * interp_grid, size_t count, yac_int * tgt_global_ids) {

  return
    yac_dist_grid_determine_remote_point_infos(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->tgt_grid_id),
      interp_grid->tgt_field.location, count, tgt_global_ids);
}

void yac_interp_grid_determine_local_pos_src(
    struct interp_grid * interp_grid, size_t src_field_idx,
    yac_int * src_global_ids, size_t count, size_t * src_idx) {

  if (src_field_idx >= interp_grid->num_src_fields)
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_determine_local_pos_src): invalid source field index",
      __FILE__, __LINE__);

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->src_grid_id);
  enum yac_location location = interp_grid->src_fields[src_field_idx].location;
  yac_dist_grid_determine_local_pos(
    dist_grid, location, src_global_ids, count, src_idx);
}

Xt_redist yac_interp_grid_generate_redist_src_get(
  struct interp_grid * interp_grid, size_t src_field_idx,
  yac_int * src_global_ids, size_t count) {

  if (src_field_idx >= interp_grid->num_src_fields)
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_determine_local_pos_src): invalid source field index",
      __FILE__, __LINE__);

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->src_grid_id);
  enum yac_location location = interp_grid->src_fields[src_field_idx].location;

  return
    yac_dist_grid_generate_redist_get_double(
      dist_grid, location, src_global_ids, count);
}

Xt_redist yac_interp_grid_generate_redist_tgt_put(
  struct interp_grid * interp_grid,
  struct remote_point_infos * tgt_infos, size_t count) {

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->tgt_grid_id);
  enum yac_location location = interp_grid->tgt_field.location;

  return
    yac_dist_grid_generate_redist_put_double(
      dist_grid, location, tgt_infos, count);
}

MPI_Comm yac_interp_grid_get_MPI_Comm(struct interp_grid * interp_grid) {

  return yac_dist_grid_pair_get_MPI_Comm(interp_grid->grid_pair);
}

struct const_basic_grid_data * yac_interp_grid_get_basic_grid_data_src(
  struct interp_grid * interp_grid) {

  return
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->src_grid_id));
}

struct const_basic_grid_data * yac_interp_grid_get_basic_grid_data_tgt(
  struct interp_grid * interp_grid) {

  return
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->tgt_grid_id));
}

void yac_interp_grid_get_src_cell_neighbours(
  struct interp_grid * interp_grid, size_t * src_cells, size_t count,
  size_t * neighbours) {

  yac_dist_grid_pair_get_cell_neighbours(
    interp_grid->grid_pair, interp_grid->src_grid_id, src_cells, count,
    neighbours, interp_grid->num_src_fields, interp_grid->src_fields);
}

void yac_interp_field_free(struct interp_field interp_field) {

  free(interp_field.coordinates);
  free(interp_field.mask);
}

void yac_interp_grid_delete(struct interp_grid * interp_grid) {

  if (interp_grid == NULL) return;

  yac_interp_field_free(interp_grid->tgt_field);
  for (size_t i = 0; i < interp_grid->num_src_fields; ++i)
    yac_interp_field_free(interp_grid->src_fields[i]);

  free(interp_grid);
}
