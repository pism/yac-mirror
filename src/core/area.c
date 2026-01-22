// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <float.h>

#include "area.h"
#include "geometry.h"
#include "utils_core.h"
#include "ensure_array_size.h"

static inline double scalar_product(double a[], double b[]);

static inline struct sin_cos_angle
tri_area_quarter_angle(struct sin_cos_angle angle) {

  // the angle passed to this routine should be in the range [0;3*PI/4],
  // in case the angle is outside this, we have to assume that this is due to
  // numerical inaccuracy or
  // tri_area was called for a too big triangle...has to be really big...

  if (compare_angles(angle, SIN_COS_7_M_PI_4) >= 0) return SIN_COS_ZERO;
  else return quarter_angle(angle);
}

/** area of a spherical triangle based on L'Huilier's Theorem
  *
  * (http://mathworld.wolfram.com/LHuiliersTheorem.html)\n
  * (http://mathforum.org/library/drmath/view/65316.html)\n
  * (http://math.stackexchange.com/questions/9819/area-of-a-spherical-triangle)
  *
  * source code is taken from code by Robert Oehmke of Earth System Modeling
  * Framework (www.earthsystemmodeling.org)
  *
  * it has been extended by a more accurate computation of vector angles
  *
  * the license statement for this routine is as follows:
  * Earth System Modeling Framework
  * Copyright 2002-2013, University Corporation for Atmospheric Research,
  * Massachusetts Institute of Technology, Geophysical Fluid Dynamics
  * Laboratory, University of Michigan, National Centers for Environmental
  * Prediction, Los Alamos National Laboratory, Argonne National Laboratory,
  * NASA Goddard Space Flight Center.
  * Licensed under the University of Illinois-NCSA License.
  *
  * \remark all edges are on great circle
  */
static double tri_area_(
  struct sin_cos_angle angle_a,
  struct sin_cos_angle angle_b,
  struct sin_cos_angle angle_c) {

  if (compare_angles(angle_a, SIN_COS_LOW_TOL) < 0) return 0.0;
  if (compare_angles(angle_b, SIN_COS_LOW_TOL) < 0) return 0.0;
  if (compare_angles(angle_c, SIN_COS_LOW_TOL) < 0) return 0.0;

  double sin_sin = angle_a.sin * angle_b.sin;
  double sin_cos = angle_a.sin * angle_b.cos;
  double cos_sin = angle_a.cos * angle_b.sin;
  double cos_cos = angle_a.cos * angle_b.cos;

  double sin_sin_sin = sin_sin * angle_c.sin;
  double sin_sin_cos = sin_sin * angle_c.cos;
  double sin_cos_sin = sin_cos * angle_c.sin;
  double sin_cos_cos = sin_cos * angle_c.cos;
  double cos_sin_sin = cos_sin * angle_c.sin;
  double cos_sin_cos = cos_sin * angle_c.cos;
  double cos_cos_sin = cos_cos * angle_c.sin;
  double cos_cos_cos = cos_cos * angle_c.cos;

  double t_sin_a = sin_sin_sin - sin_cos_cos;
  double t_sin_b = cos_sin_cos + cos_cos_sin;
  double t_sin_c = sin_sin_sin + sin_cos_cos;
  double t_sin_d = cos_sin_cos - cos_cos_sin;
  double t_cos_a = cos_cos_cos - cos_sin_sin;
  double t_cos_b = sin_sin_cos + sin_cos_sin;
  double t_cos_c = cos_cos_cos + cos_sin_sin;
  double t_cos_d = sin_sin_cos - sin_cos_sin;

  struct sin_cos_angle t_angle[4] = {
    tri_area_quarter_angle(
      (struct sin_cos_angle){.sin = - t_sin_a + t_sin_b,
                             .cos = + t_cos_a - t_cos_b}),
    tri_area_quarter_angle(
      (struct sin_cos_angle){.sin = + t_sin_a + t_sin_b,
                             .cos = + t_cos_a + t_cos_b}),
    tri_area_quarter_angle(
      (struct sin_cos_angle){.sin = + t_sin_c - t_sin_d,
                             .cos = + t_cos_c + t_cos_d}),
    tri_area_quarter_angle(
      (struct sin_cos_angle){.sin = + t_sin_c + t_sin_d,
                             .cos = + t_cos_c - t_cos_d})};

  double t = (t_angle[0].sin*t_angle[1].sin*t_angle[2].sin*t_angle[3].sin) /
             (t_angle[0].cos*t_angle[1].cos*t_angle[2].cos*t_angle[3].cos);

  return 4.0 * atan(sqrt(fabs(t)));
}

static double tri_area(double u[3], double v[3], double w[3]) {

  return
    tri_area_(get_vector_angle_2(u,v),
              get_vector_angle_2(u,w),
              get_vector_angle_2(w,v));
}

/* ----------------------------------- */

static inline int compute_norm_vector(double a[], double b[], double norm[]) {

  crossproduct_kahan(a, b, norm);

  double scale = sqrt(norm[0]*norm[0] + norm[1]*norm[1] + norm[2]*norm[2]);

  if (scale <= yac_angle_tol) return 1;

  scale = 1.0 / scale;

  norm[0] *= scale;
  norm[1] *= scale;
  norm[2] *= scale;

  return 0;
}

static inline double XYZtoLon(double a[3]) {
  return atan2(a[1] , a[0]);
}

static double lat_edge_correction_(
  double base_vec[3], double a[3], double b[3], double * middle_lat) {

  //-------------------------------------------------------------------
  // compute the area that is enclosed between a great circle edges and
  // a lat circle edge using that go through the points a and b
  //-------------------------------------------------------------------

  double const tol = 1e-8;

  YAC_ASSERT(
    fabs(a[2]-b[2]) <= tol,
    "ERROR(lat_edge_correction_): "
    "latitude of both corners is not identical")

  double h = fabs(a[2]);

  // if we are at the equator or at a pole -> area is zero
  if (h < tol || fabs(1.0 - h) < tol) return 0.0;

  // compute the norm vector of the plane going through a and b
  // (if the angle between a and b is to small to compute a norm vector, then
  //  the area is negligible)
  double norm_ab[3];
  if (compute_norm_vector(a, b, norm_ab)) return 0.0;

  // compute the area of a triangle consisting of the lat edge and
  // the reference pole
  double lat_area = fabs((1.0 - h) * get_angle(XYZtoLon(a), XYZtoLon(b)));

  // compute the same area, but use a gc edge instead of a lat edge
  double pole[3] = {0, 0, (a[2] >= 0.0)?1.0:-1.0};
  double gc_area = tri_area(a, b, pole);

  // the difference between the two triangle areas is the area enclosed
  // between the points a and b using a lat and a gc edge
  double correction = MAX(lat_area - gc_area, 0.0);

  //-------------------------------------------------------------------
  // now we have to decide whether this correction needs to be added or
  // subtracted
  //-------------------------------------------------------------------

  // compute the middle point of the lat edge
  middle_lat[0] = a[0]+b[0];
  middle_lat[1] = a[1]+b[1];
  middle_lat[2] = a[2];
  double scale = sqrt(middle_lat[0]*middle_lat[0]+middle_lat[1]*middle_lat[1]);
  YAC_ASSERT(fabs(scale) >= 1e-18, "internal error")
  scale = sqrt(1.0 - a[2]*a[2]) / scale;
  middle_lat[0] *= scale;
  middle_lat[1] *= scale;

  // compute the cosine between norm vector and the base vector
  // --> their sign indicates the ordering of vertices
  double scalar_base = scalar_product(norm_ab, base_vec);

  int negative_correction_flag;

  // if the base point is on the same plane as a and b
  if (fabs(scalar_base) < 1e-11) {

    // compute the norm vector of the lat edge middle point and the associated
    // pole
    // (if the angle between lat edge middle point and the pols is to small to
    //  compute a norm vector, then the area is negligible)
    double norm_middle[3];
    if (compute_norm_vector(middle_lat, pole, norm_middle)) return 0.0;

    double scalar_a = scalar_product(norm_middle, a);
    negative_correction_flag = scalar_a <= 0;

  } else {

    // compute the cosine between the edge norm vector and the lat edge middle
    // point
    double scalar_middle_lat = scalar_product(norm_ab, middle_lat);
    negative_correction_flag = scalar_middle_lat >= 0;
  }

  return negative_correction_flag?-correction:correction;
}

static double lat_edge_correction(
  double base_vec[3], double a[3], double b[3]) {

  double middle_lat[3];
  return lat_edge_correction_(base_vec, a, b, middle_lat);
}

static double lat_edge_correction_info(
  double base_vec[3], double a[3], double b[3],
  double * barycenter, double sign) {

  double middle_lat[3];
  double correction = lat_edge_correction_(base_vec, a, b, middle_lat);

  if (correction == 0.0) return 0.0;

  double middle_gc[3] = {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
  normalise_vector(middle_gc);

  double temp_barycenter[3] =
    {middle_lat[0] + middle_gc[0],
     middle_lat[1] + middle_gc[1],
     middle_lat[2] + middle_gc[2]};
  normalise_vector(temp_barycenter);

  barycenter[0] += temp_barycenter[0] * correction * sign;
  barycenter[1] += temp_barycenter[1] * correction * sign;
  barycenter[2] += temp_barycenter[2] * correction * sign;

  return correction * sign;
}

 /*
  * source code is originally based on code by Robert Oehmke of Earth System Modeling
  * Framework (www.earthsystemmodeling.org)
  *
  * it has be extended to support YAC data structures and two types of
  * grid cell edges (great circle and circle of latitude)
  *
  */
double yac_grid_cell_area (struct yac_grid_cell cell) {

  size_t M = cell.num_corners;

  if (M < 2) return 0.0;

  int lat_flag = 0;

  for (size_t i = 0; i < M; i++)
    lat_flag |= cell.edge_type[i] == YAC_LAT_CIRCLE_EDGE;

  if (M == 3 && !lat_flag)
    return tri_area(cell.coordinates_xyz[0],
                    cell.coordinates_xyz[1],
                    cell.coordinates_xyz[2]);

  // sum areas around cell
  double area = 0.0;

  for (size_t i = 2; i < M; ++i) {

    double tmp_area = tri_area(cell.coordinates_xyz[0],
                               cell.coordinates_xyz[i-1],
                               cell.coordinates_xyz[i]);

    double norm[3];

    if (compute_norm_vector(cell.coordinates_xyz[i-1],
                            cell.coordinates_xyz[i], norm)) continue;

    double scalar_base = scalar_product(norm, cell.coordinates_xyz[0]);

    if (scalar_base > 0) area += tmp_area;
    else area -= tmp_area;
  }

  // if there is at least one latitude circle edge
  if (lat_flag) {

    for (size_t i = 0; i < M; ++i) {

      if (cell.edge_type[i] == YAC_LAT_CIRCLE_EDGE) {

        size_t i_ = (i+1)%cell.num_corners;

        area += lat_edge_correction(cell.coordinates_xyz[0],
                                    cell.coordinates_xyz[i],
                                    cell.coordinates_xyz[i_]);
      }
    }
  }

  return fabs(area);
}

static double tri_area_info(
  double ref[3], double a[3], double b[3],
  double * barycenter, double sign) {

  double * corners[3] = {b, ref, a};
  double cross[3][3];
  struct sin_cos_angle angles[3];
  int zero_angle_flag = 0;
  for (int i = 0, j = 2; i < 3; j = i++) {
    crossproduct_kahan(corners[j], corners[i], cross[i]);
    angles[i] =
      sin_cos_angle_new(sqrt(cross[i][0]*cross[i][0] +
                             cross[i][1]*cross[i][1] +
                             cross[i][2]*cross[i][2]),
                       scalar_product(corners[j], corners[i]));
    zero_angle_flag |= angles[i].sin == 0.0;
  }

  if (zero_angle_flag) return 0.0;

  double area = tri_area_(angles[0], angles[1], angles[2]);

  // the barycenter of the triangle is given by the sum edge norm vector
  // scaled by half of the associated edge length
  // This approach is exact for spherical triangles. The weighted normalized
  // sum of the triangle vertices works for the planar triangle.
  for (int i = 0; i < 3; ++i) {
    double scale = 0.5 * compute_angle(angles[i]) / angles[i].sin * sign;
    for (int j = 0; j < 3; ++j)
      barycenter[j] += cross[i][j] * scale;
  }

  if (scalar_product(ref, cross[0]) < 0.0) area = -area;

  return area * sign;
}

double yac_grid_cell_area_info(
  struct yac_grid_cell cell, double * barycenter, double sign) {

  size_t M = cell.num_corners;

  if (M < 2) return 0.0;

  int lat_flag = 0;

  for (size_t i = 0; i < M; i++)
    lat_flag |= cell.edge_type[i] == YAC_LAT_CIRCLE_EDGE;

  if (M == 3 && !lat_flag)
    return tri_area_info(cell.coordinates_xyz[0],
                         cell.coordinates_xyz[1],
                         cell.coordinates_xyz[2],
                         barycenter, sign);

  // sum areas around cell
  double area = 0.0;

  for (size_t i = 2; i < M; ++i) {
    area +=
      tri_area_info(
        cell.coordinates_xyz[0],
        cell.coordinates_xyz[i-1],
        cell.coordinates_xyz[i],
        barycenter, sign);
  }

  // if there is at least one latitude circle edge
  if (lat_flag) {

    for (size_t i = 0; i < M; ++i) {

      if (cell.edge_type[i] == YAC_LAT_CIRCLE_EDGE) {

        size_t i_ = (i+1)%cell.num_corners;

        area += lat_edge_correction_info(
          cell.coordinates_xyz[0],
          cell.coordinates_xyz[i],
          cell.coordinates_xyz[i_],
          barycenter, sign);
      }
    }
  }

  return area;
}

/* ----------------------------------- */

static inline double scalar_product(double a[], double b[]) {
  return (a[0] * b[0] + a[1] * b[1] + a[2] * b[2]);
}

/* ----------------------------------- */

