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

static MPI_Datatype yac_get_coordinate_mpi_datatype(MPI_Comm comm) {

  MPI_Datatype coord_dt;
  yac_mpi_call(MPI_Type_contiguous(3, MPI_DOUBLE, &coord_dt), comm);
  yac_mpi_call(MPI_Type_commit(&coord_dt), comm);
  return coord_dt;
}

static void redistribute_interp_fields(
  struct interp_field const * interp_field, size_t num_fields,
  struct dist_grid * grid, MPI_Comm comm,
  struct interp_field * redist_interp_field) {

  int comm_size;
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  struct {
    int has_field;
    int has_mask;
    int location;
  } global_info[num_fields], local_info[num_fields];

  for (size_t i = 0; i < num_fields; ++i) {
    local_info[i].has_field = interp_field[i].coordinates != NULL;
    local_info[i].has_mask = interp_field[i].mask != NULL;
    local_info[i].location = (int)(interp_field[i].location);
  }

  yac_mpi_call(
    MPI_Allreduce(&local_info, &global_info, 3 * (int)num_fields,
                  MPI_INT, MPI_MAX, comm), comm);

  int location_flag[3] = {0, 0, 0};

  for (size_t i = 0; i < num_fields; ++i) {
    if (local_info[i].location != global_info[i].location)
      yac_internal_abort_message(
        "ERROR(redistribute_interp_field): location missmatch",
        __FILE__, __LINE__);
    redist_interp_field[i].location = interp_field[i].location;
    int has_field = global_info[i].has_field;
    int has_mask = global_info[i].has_mask;
    int idx;
    if (interp_field[i].location == CELL) idx = 0;
    else if (interp_field[i].location == CORNER) idx = 1;
    else if (interp_field[i].location == EDGE) idx = 2;
    else
      yac_internal_abort_message(
        "ERROR(redistribute_interp_fields): invalid location",
        __FILE__, __LINE__);
    location_flag[idx] = has_field || has_mask;
    if (!has_field) redist_interp_field[i].coordinates = NULL;
    if (!has_mask) redist_interp_field[i].mask = NULL;
  }

  if (!(location_flag[0] || location_flag[1] || location_flag[2])) return;

  Xt_xmap cell_xmap, vertex_xmap, edge_xmap;

  yac_dist_grid_get_exchange_map(
    grid, (location_flag[0])?&cell_xmap:NULL,
    (location_flag[1])?&vertex_xmap:NULL, (location_flag[2])?&edge_xmap:NULL);

  Xt_redist redists[2*num_fields];
  void * src_data[2*num_fields];
  void * tgt_data[2*num_fields];
  
  size_t num_redists = 0;

  MPI_Datatype coord_dt = yac_get_coordinate_mpi_datatype(comm);

  for (size_t i = 0; i < num_fields; ++i) {
    Xt_xmap xmap;
    if (interp_field[i].location == CELL) xmap = cell_xmap;
    else if (interp_field[i].location == CORNER) xmap = vertex_xmap;
    else if (interp_field[i].location == EDGE) xmap = edge_xmap;

    size_t field_size =
      yac_dist_grid_get_total_num_points(grid, interp_field[i].location);

    if (global_info[i].has_field) {
      redist_interp_field[i].coordinates =
        xmalloc(MAX(field_size, 1) *
        sizeof(*(redist_interp_field[i].coordinates)));
      redists[num_redists] = xt_redist_p2p_new(xmap, coord_dt);
      src_data[num_redists] = interp_field[i].coordinates;
      tgt_data[num_redists] = redist_interp_field[i].coordinates;
      num_redists++;
    }
    if (global_info[i].has_mask) {
      redist_interp_field[i].mask =
        xmalloc(MAX(field_size, 1) * sizeof(*(redist_interp_field[i].mask)));
      redists[num_redists] = xt_redist_p2p_new(xmap, MPI_INT);
      src_data[num_redists] = interp_field[i].mask;
      tgt_data[num_redists] = redist_interp_field[i].mask;
      num_redists++;
    }
  }

  if (location_flag[0]) xt_xmap_delete(cell_xmap);
  if (location_flag[1]) xt_xmap_delete(vertex_xmap);
  if (location_flag[2]) xt_xmap_delete(edge_xmap);
  yac_mpi_call(MPI_Type_free(&coord_dt), comm);

  Xt_redist redist =
    xt_redist_collection_new(redists, num_redists, 1, comm);

  xt_redist_s_exchange(redist, (int)num_redists,
                       (const void **)src_data, (void **)tgt_data);

  xt_redist_delete(redist);
  for (size_t i = 0; i < num_redists; ++i) xt_redist_delete(redists[i]);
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
  redistribute_interp_fields(
    &tgt_field, 1, yac_dist_grid_pair_get_dist_grid(grid_pair, tgt_grid_id),
    yac_dist_grid_pair_get_MPI_Comm(grid_pair), &interp_grid->tgt_field);
  interp_grid->num_src_fields = num_src_fields;
  redistribute_interp_fields(
    src_fields, num_src_fields,
    yac_dist_grid_pair_get_dist_grid(grid_pair, src_grid_id),
    yac_dist_grid_pair_get_MPI_Comm(grid_pair), interp_grid->src_fields);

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

void yac_interp_grid_get_src_points(
  struct interp_grid * interp_grid, size_t src_field_idx,
  size_t ** src_indices, size_t * count) {

  struct dist_grid * dist_grid =
    yac_dist_grid_pair_get_dist_grid(
      interp_grid->grid_pair, interp_grid->src_grid_id);
  yac_dist_grid_get_local_unmasked_points(
    dist_grid, interp_grid->src_fields[src_field_idx].location,
    interp_grid->src_fields[src_field_idx].mask,
    src_indices, count);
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

static yac_int const * get_src_grid_global_ids(
  struct interp_grid * interp_grid, size_t src_field_idx) {

  struct const_basic_grid_data * basic_grid_data =
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->src_grid_id));

  switch(interp_grid->src_fields[src_field_idx].location) {

    case(CELL): return basic_grid_data->cell_ids;
    case(CORNER): return basic_grid_data->vertex_ids;
    case(EDGE): return basic_grid_data->edge_ids;
    default:
      yac_internal_abort_message(
        "ERROR(get_src_grid_global_ids): invalide source location",
        __FILE__, __LINE__);
  };
  return NULL;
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
        "ERROR(get_tgt_grid_global_ids): invalide target location",
        __FILE__, __LINE__);
  };
  return NULL;
}

static const_coordinate_pointer get_src_grid_coordinates(
  struct interp_grid * interp_grid, size_t src_field_idx) {

  // if the source field has coordinates
  if (interp_grid->src_fields[src_field_idx].coordinates != NULL)
    return
      (const_coordinate_pointer)
        (interp_grid->src_fields[src_field_idx].coordinates);
  // if the source field is not defined on the corners (for the corners we can
  // use the corners of the target grid)
  else if (interp_grid->src_fields[src_field_idx].location != CORNER) {
    yac_internal_abort_message(
      "ERROR(get_src_grid_coordinates): no source field coordinates defined and"
      " source field is not defined on the corners of the source grid",
      __FILE__, __LINE__);
    return NULL;
  }

  struct const_basic_grid_data * basic_grid_data =
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->src_grid_id));

  return basic_grid_data->vertex_coordinates;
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

enum yac_location yac_interp_grid_get_tgt_field_location(
  struct interp_grid * interp_grid) {

  return interp_grid->tgt_field.location;
}

void yac_interp_grid_get_src_global_ids(
  struct interp_grid * interp_grid, size_t * src_points, size_t count,
  size_t src_field_idx, yac_int * src_global_ids) {

  yac_int const * grid_global_ids =
    get_src_grid_global_ids(interp_grid, src_field_idx);

  for (size_t i = 0; i < count; ++i)
    src_global_ids[i] = grid_global_ids[src_points[i]];
}

void yac_interp_grid_get_tgt_global_ids(
  struct interp_grid * interp_grid, size_t * tgt_points, size_t count,
  yac_int * tgt_global_ids) {

  yac_int const * grid_global_ids = get_tgt_grid_global_ids(interp_grid);

  for (size_t i = 0; i < count; ++i)
    tgt_global_ids[i] = grid_global_ids[tgt_points[i]];
}

void yac_interp_grid_get_src_coordinates(
  struct interp_grid * interp_grid, size_t * src_points, size_t count,
  size_t src_field_idx, coordinate_pointer src_coordinates) {

  const_coordinate_pointer grid_coordinates =
    get_src_grid_coordinates(interp_grid, src_field_idx);

  for (size_t i = 0; i < count; ++i)
    for (int j = 0; j < 3; ++j)
      src_coordinates[i][j] = grid_coordinates[src_points[i]][j];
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

const_yac_int_pointer yac_interp_grid_get_src_field_global_ids(
  struct interp_grid * interp_grid, size_t src_field_idx) {

  if ((src_field_idx < 0) || (src_field_idx >= interp_grid->num_src_fields))
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_get_src_field_global_ids): invalid src_field_idx",
      __FILE__, __LINE__);

  struct const_basic_grid_data * basic_grid_data =
    yac_dist_grid_get_basic_grid_data(
      yac_dist_grid_pair_get_dist_grid(
        interp_grid->grid_pair, interp_grid->src_grid_id));

  switch (interp_grid->src_fields[src_field_idx].location) {
    case (CORNER): return basic_grid_data->vertex_ids;
    case (CELL): return basic_grid_data->cell_ids;
    case (EDGE): return basic_grid_data->edge_ids;
    default:
      yac_internal_abort_message(
        "ERROR(yac_interp_grid_get_src_field_global_ids): "
        "invalid source field location", __FILE__, __LINE__);
      return NULL;
  };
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

void yac_interp_grid_do_points_search_gc(
  struct interp_grid * interp_grid, coordinate_pointer search_coords,
  size_t count, size_t * src_cells) {

  yac_dist_grid_pair_do_point_search_gc(
    interp_grid->grid_pair, interp_grid->src_grid_id, search_coords, count,
    src_cells, interp_grid->num_src_fields, interp_grid->src_fields);
}

void yac_interp_grid_do_nnn_search_src(
  struct interp_grid * interp_grid, coordinate_pointer search_coords,
  size_t count, size_t n, size_t * src_points) {

  if (interp_grid->num_src_fields != 1)
    yac_internal_abort_message(
      "ERROR(yac_interp_grid_do_nnn_search_src): invalid number of source fields",
      __FILE__, __LINE__);

  yac_dist_grid_pair_do_nnn_search(
    interp_grid->grid_pair, interp_grid->src_grid_id, search_coords, count,
    src_points, n, interp_grid->src_fields);
}

void yac_interp_grid_do_nnn_search_tgt(
  struct interp_grid * interp_grid, coordinate_pointer search_coords,
  size_t count, size_t n, size_t * tgt_points) {

  yac_dist_grid_pair_do_nnn_search(
    interp_grid->grid_pair, interp_grid->tgt_grid_id, search_coords, count,
    tgt_points, n, &(interp_grid->tgt_field));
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

void yac_interp_grid_get_aux_grid_cells_src(
  struct interp_grid * interp_grid, size_t * vertices, size_t count,
  size_t ** cells, int * num_cells_per_vertex) {

  yac_dist_grid_pair_get_aux_grid_cells(
  interp_grid->grid_pair, interp_grid->src_grid_id, vertices, count,
  cells, num_cells_per_vertex, interp_grid->src_fields);
}

void yac_interp_grid_get_aux_grid_src(
  struct interp_grid * interp_grid, size_t * cells, size_t count,
  size_t ** vertex_to_cell, size_t ** vertex_to_cell_offsets,
  int ** num_cells_per_vertex) {

  yac_dist_grid_pair_get_aux_grid(
    interp_grid->grid_pair, interp_grid->src_grid_id, cells, count,
    vertex_to_cell, vertex_to_cell_offsets, num_cells_per_vertex,
    interp_grid->src_fields);
}

void yac_interp_grid_relocate_src_tgt_pairs(
  struct interp_grid * interp_grid, int to_tgt_owner,
  size_t src_field_idx, size_t ** src_points,
  size_t ** tgt_points, size_t * count) {

  yac_dist_grid_pair_relocate_point_pairs(
    interp_grid->grid_pair, !to_tgt_owner,
    interp_grid->src_grid_id, src_points,
    interp_grid->src_fields[src_field_idx].location,
    interp_grid->src_fields, interp_grid->num_src_fields,
    interp_grid->tgt_grid_id, tgt_points,
    interp_grid->tgt_field.location,
    &(interp_grid->tgt_field), 1, count);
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
