// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "string.h"

#include "point_selection.h"
#include "utils_core.h"
#include "yac_mpi_internal.h"
#include "geometry.h"

enum yac_point_selection_type {
  YAC_POINT_SELECTION_TYPE_EMPTY,
  YAC_POINT_SELECTION_TYPE_BND_CIRCLE,
};

struct yac_point_selection {
  enum yac_point_selection_type type;
  union {
    struct {
      struct {
        double lon, lat;
      } center;
      double inc_angle;
    } bnd_circle;
  } data;
};

struct yac_point_selection * yac_point_selection_bnd_circle_new(
  double center_lon, double center_lat, double inc_angle) {

  struct yac_point_selection * point_select =
    xmalloc(1 * sizeof(*point_select));

  point_select->type = YAC_POINT_SELECTION_TYPE_BND_CIRCLE;
  point_select->data.bnd_circle.center.lon = center_lon;
  point_select->data.bnd_circle.center.lat = center_lat;
  point_select->data.bnd_circle.inc_angle = inc_angle;

  return point_select;
}

struct yac_point_selection * yac_point_selection_copy(
  struct yac_point_selection const * point_select) {

  enum yac_point_selection_type type =
    (point_select != NULL)?point_select->type:YAC_POINT_SELECTION_TYPE_EMPTY;

  YAC_ASSERT(
    (type == YAC_POINT_SELECTION_TYPE_EMPTY) ||
    (type == YAC_POINT_SELECTION_TYPE_BND_CIRCLE),
    "ERROR(yac_point_selection_apply): invalid point selection type");

  struct yac_point_selection * point_select_copy;
  switch (type) {
    default:
    case(YAC_POINT_SELECTION_TYPE_EMPTY):
      point_select_copy = NULL;
      break;
    case(YAC_POINT_SELECTION_TYPE_BND_CIRCLE):
      point_select_copy =
        yac_point_selection_bnd_circle_new(
          point_select->data.bnd_circle.center.lon,
          point_select->data.bnd_circle.center.lat,
          point_select->data.bnd_circle.inc_angle);
      break;
  }

  return point_select_copy;
}

void yac_point_selection_delete(struct yac_point_selection * point_select) {

  free(point_select);
}

size_t yac_point_selection_get_pack_size(
  struct yac_point_selection const * point_select, MPI_Comm comm) {

  int int_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);

  enum yac_point_selection_type type =
    (point_select != NULL)?point_select->type:YAC_POINT_SELECTION_TYPE_EMPTY;

  YAC_ASSERT(
    (type == YAC_POINT_SELECTION_TYPE_EMPTY) ||
    (type == YAC_POINT_SELECTION_TYPE_BND_CIRCLE),
    "ERROR(yac_point_selection_get_pack_size): invalid point selection type");

  size_t pack_size = int_pack_size; // type

  switch (type) {
    default:
    case(YAC_POINT_SELECTION_TYPE_EMPTY):
      break;
    case(YAC_POINT_SELECTION_TYPE_BND_CIRCLE): {
      int dble_pack_size;
      yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dble_pack_size), comm);
      pack_size += dble_pack_size + // center lon
                   dble_pack_size + // center lat
                   dble_pack_size;  // inc angle
    };
  }

  return pack_size;
}

void yac_point_selection_pack(
  struct yac_point_selection const * point_select,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int int_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);

  int type =
    (point_select != NULL)?
      (int)(point_select->type):YAC_POINT_SELECTION_TYPE_EMPTY;

  yac_mpi_call(
    MPI_Pack(&type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  YAC_ASSERT(
    (type == YAC_POINT_SELECTION_TYPE_EMPTY) ||
    (type == YAC_POINT_SELECTION_TYPE_BND_CIRCLE),
    "ERROR(yac_point_selection_pack): invalid point selection type");

  switch (type) {
    default:
    case(YAC_POINT_SELECTION_TYPE_EMPTY):
      break;
    case(YAC_POINT_SELECTION_TYPE_BND_CIRCLE): {
      yac_mpi_call(
        MPI_Pack(
          &(point_select->data.bnd_circle.center.lon), 1, MPI_DOUBLE,
          buffer, buffer_size, position, comm), comm);
      yac_mpi_call(
        MPI_Pack(
          &(point_select->data.bnd_circle.center.lat), 1, MPI_DOUBLE,
          buffer, buffer_size, position, comm), comm);
      yac_mpi_call(
        MPI_Pack(
          &(point_select->data.bnd_circle.inc_angle), 1, MPI_DOUBLE,
          buffer, buffer_size, position, comm), comm);
    }
  }
}

struct yac_point_selection * yac_point_selection_unpack(
  void const * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int type;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &type, 1, MPI_INT, comm), comm);

  YAC_ASSERT(
    (type == YAC_POINT_SELECTION_TYPE_EMPTY) ||
    (type == YAC_POINT_SELECTION_TYPE_BND_CIRCLE),
    "ERROR(yac_point_selection_unpack): invalid point selection type");

  struct yac_point_selection * point_select =
    xmalloc(1 * sizeof(*point_select));

  point_select->type = (enum yac_point_selection_type)type;

  switch (type) {
    default:
    case(YAC_POINT_SELECTION_TYPE_EMPTY):
      free(point_select);
      point_select = NULL;
      break;
    case(YAC_POINT_SELECTION_TYPE_BND_CIRCLE): {
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(point_select->data.bnd_circle.center.lon), 1, MPI_DOUBLE, comm),
          comm);
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(point_select->data.bnd_circle.center.lat), 1, MPI_DOUBLE, comm),
          comm);
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(point_select->data.bnd_circle.inc_angle), 1, MPI_DOUBLE, comm),
          comm);
      break;
    }
  }

  return point_select;
}

int yac_point_selection_compare(
  struct yac_point_selection const * a, struct yac_point_selection const * b) {

  enum yac_point_selection_type type_a =
    a?a->type:YAC_POINT_SELECTION_TYPE_EMPTY;
  enum yac_point_selection_type type_b =
    b?b->type:YAC_POINT_SELECTION_TYPE_EMPTY;

  int ret = (type_a > type_b) - (type_a < type_b);

  if (!ret) {

    YAC_ASSERT(
      (type_a == YAC_POINT_SELECTION_TYPE_EMPTY) ||
      (type_a == YAC_POINT_SELECTION_TYPE_BND_CIRCLE),
      "ERROR(yac_point_selection_compare): invalid point selection type");

    switch (type_a) {
      default:
      case(YAC_POINT_SELECTION_TYPE_EMPTY):
        ret = 0;
        break;
      case(YAC_POINT_SELECTION_TYPE_BND_CIRCLE): {
        ret = (a->data.bnd_circle.center.lon > b->data.bnd_circle.center.lon) -
              (a->data.bnd_circle.center.lon < b->data.bnd_circle.center.lon);
        if (!ret)
          ret =
            (a->data.bnd_circle.center.lat > b->data.bnd_circle.center.lat) -
            (a->data.bnd_circle.center.lat < b->data.bnd_circle.center.lat);
        if (!ret)
          ret =
            (a->data.bnd_circle.inc_angle > b->data.bnd_circle.inc_angle) -
            (a->data.bnd_circle.inc_angle < b->data.bnd_circle.inc_angle);
        break;
      }
    }
  }
  return ret;
}

void yac_point_selection_apply(
  struct yac_point_selection const * point_select,
  yac_const_coordinate_pointer point_coordinates, size_t * point_indices,
  size_t num_points, size_t ** selected_point_indices,
  size_t * num_selected_points) {

  enum yac_point_selection_type type =
    (point_select != NULL)?point_select->type:YAC_POINT_SELECTION_TYPE_EMPTY;

  YAC_ASSERT(
    (type == YAC_POINT_SELECTION_TYPE_EMPTY) ||
    (type == YAC_POINT_SELECTION_TYPE_BND_CIRCLE),
    "ERROR(yac_point_selection_apply): invalid point selection type");

  switch (type) {
    default:
    case(YAC_POINT_SELECTION_TYPE_EMPTY):
      *num_selected_points = 0;
      *selected_point_indices = NULL;
      break;
    case(YAC_POINT_SELECTION_TYPE_BND_CIRCLE): {

      // generate bounding bounding circle
      struct bounding_circle bnd_circle;
      LLtoXYZ(
        point_select->data.bnd_circle.center.lon,
        point_select->data.bnd_circle.center.lat,
        bnd_circle.base_vector);
      double sin_angle, cos_angle;
      compute_sin_cos(
        point_select->data.bnd_circle.inc_angle, &sin_angle, &cos_angle);
      bnd_circle.inc_angle = sin_cos_angle_new(sin_angle, cos_angle);
      bnd_circle.sq_crd = DBL_MAX;

      int * match_flag = xmalloc(num_points * sizeof(*match_flag));

      // determine matching points and count them
      size_t num_selected_points_ = 0;
      for (size_t i = 0; i < num_points; ++i)
        if ((match_flag[i] =
               yac_point_in_bounding_circle_vec(
                 (double*)(point_coordinates[point_indices[i]]), &bnd_circle)))
          ++num_selected_points_;

      // sort selected points to the end of the list
      size_t const num_remaining_points = num_points - num_selected_points_;
      for (size_t i = 0, j = num_points - num_selected_points_;
           i < num_remaining_points; ++i) {
        if (match_flag[i]) {
          for (; match_flag[j]; ++j);
          size_t temp_point_index = point_indices[i];
          point_indices[i] = point_indices[j];
          point_indices[j] = temp_point_index;
          ++j;
        }
      }
      free(match_flag);

      *selected_point_indices =
        xmalloc(num_selected_points_ * sizeof(**selected_point_indices));
      *num_selected_points = num_selected_points_;
      memcpy(
        *selected_point_indices,
        point_indices + num_points - num_selected_points_,
        num_selected_points_ * sizeof(*point_indices));
      break;
    }
  }
}
