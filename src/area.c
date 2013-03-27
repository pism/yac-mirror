/**
 * @file area.c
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
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <float.h>

#include "area.h"
#include "clipping.h"
#include "grid.h"

const double area_tol = 1e-7;

static void LLtoXYZ(double lon, double lat, struct vector_3d * p_out );

static double scalar_product ( struct vector_3d a, struct vector_3d b );

static struct vector_3d cross_product ( struct vector_3d a, struct vector_3d b );

static double inner_angle ( double plat, double plon, double qlon, double qlat );

static double partial_area ( struct point vertexc, struct point vertexf, struct point vertexb );

/* ----------------------------------- */

double polygon_approx_area ( struct polygon polygon ) {

  /* adopted from Robert.G. Chamberlain and William.H. Duquette */

  int m, M;
  double SUM = 0.0;
  double area;

  M = polygon.M;

  for ( m = 0; m < M; m++ ) {
    SUM += ( polygon.vertex[(m+2)%M].lon - polygon.vertex[m].lon ) * sin(polygon.vertex[(m+1)%M].lat);
  }

  area = -EarthRadius2 * SUM;

  return area;
}

/* ----------------------------------- */

double triangle_area ( struct polygon polygon ) {

  /* taken from the ICON code, mo_base_geometry.f90
     provided by Luis Kornblueh, MPI-M. */

  int m;
  int M;

  double area;
  double s01, s12, s20;
  double ca1, ca2, ca3;
  double a1, a2, a3;

  struct triangle_3d triangle;
  struct vector_3d u01, u12, u20;
  struct vector_3d p[3];

  M = polygon.M;

  if ( M != 3 ) {
    printf ("Only for triangles!\n");
    return -1;
  }

  /* Convert into cartesian coordinates */

  for ( m = 0; m < M; m++ ) {
    LLtoXYZ ( polygon.vertex[m].lon, polygon.vertex[m].lat, &p[m]);
  }

  triangle.x0 = p[0];
  triangle.x1 = p[1];
  triangle.x2 = p[2];

  /* First, compute cross products Uij = Vi x Vj. */

  u01 = cross_product (triangle.x0, triangle.x1);
  u12 = cross_product (triangle.x1, triangle.x2);
  u20 = cross_product (triangle.x2, triangle.x0);

  /*  Normalize Uij to unit vectors. */

  s01 = scalar_product ( u01, u01 );
  s12 = scalar_product ( u12, u12 );
  s20 = scalar_product ( u20, u20 );

  /* Test for a degenerated triangle associated with collinear vertices. */

  if ( s01 == 0.0 &&
       s12 == 0.0 &&
       s20 == 0.0 ) {

    area = 0.0;
    return area;
  }

  s01 = sqrt(s01);
  s12 = sqrt(s12);
  s20 = sqrt(s20);

  for ( m = 0; m < M; m++ ) {
    u01.x[m] = u01.x[m]/s01;
    u12.x[m] = u12.x[m]/s12;
    u20.x[m] = u20.x[m]/s20;
  }

  /*  Compute interior angles Ai as the dihedral angles between planes:

      CA1 = cos(A1) = -<U01,U20>
      CA2 = cos(A2) = -<U12,U01>
      CA3 = cos(A3) = -<U20,U12>

  */

  ca1 = -u01.x[0]*u20.x[0]-u01.x[1]*u20.x[1]-u01.x[2]*u20.x[2];
  ca2 = -u12.x[0]*u01.x[0]-u12.x[1]*u01.x[1]-u12.x[2]*u01.x[2];
  ca3 = -u20.x[0]*u12.x[0]-u20.x[1]*u12.x[1]-u20.x[2]*u12.x[2];

  if ( ca1 < -1.0 ) ca1 = -1.0;
  if ( ca1 >  1.0 ) ca1 =  1.0;
  if ( ca2 < -1.0 ) ca2 = -1.0;
  if ( ca2 >  1.0 ) ca2 =  1.0;
  if ( ca3 < -1.0 ) ca3 = -1.0;
  if ( ca3 >  1.0 ) ca3 =  1.0;

  a1 = acos(ca1);
  a2 = acos(ca2);
  a3 = acos(ca3);

  /*  Compute areas = a1 + a2 + a3 - pi.

      here for a unit sphere: */

  area = ( a1+a2+a3-M_PI ) * EarthRadius * EarthRadius;

  if ( area < 0.0 ) area = 0.0;

  return area;
}

/* ----------------------------------- */

double polygon_area ( struct polygon polygon ) {

  /* generalised version based on the ICON code, mo_base_geometry.f90
     provided by Luis Kornblueh, MPI-M. */

  int M; // number of vertices
  int m; // loop index over number of vertices M
  int i; // loop index over the three dimensions

  double area;
  double * s;
  double * ca;
  double * a;

  struct vector_3d * p;
  struct vector_3d * u;

  M = polygon.M;

  p  = malloc ( M * sizeof(p[0]) );
  u  = malloc ( M * sizeof(u[0]) );
  s  = malloc ( M * sizeof(s[0]) );
  a  = malloc ( M * sizeof(a[0]) );
  ca = malloc ( M * sizeof(ca[0]) );

  /* Convert into cartesian coordinates */

  for ( m = 0; m < M; m++ ) {
    LLtoXYZ ( polygon.vertex[m].lon, polygon.vertex[m].lat, &p[m]);
  }

  /* First, compute cross products Uij = Vi x Vj. */

  for ( m = 0; m < M; m++ ) {
    u[m] = cross_product ( p[m], p[(m+1)%M] );
  }

  /*  Normalize Uij to unit vectors. */

  area = 0.0;

  for ( m = 0; m < M; m++ ) {
    s[m] = scalar_product ( u[m], u[m] );
    area += s[m];
  }

  /* Test for a degenerated polygon associated with collinear vertices. */

  if ( area != 0.0 ) {

    for ( m = 0; m < M; m++ ) {
      s[m] = sqrt(s[m]);
    }

    for ( m = 0; m < M; m++ ) {
      for ( i = 0; i < 3; i++ ) {
        u[m].x[i] = u[m].x[i]/s[m];
      }
    }

    /*  Compute interior angles Ai as the dihedral angles between planes
        by using the definition of the scalar product

                    ab = |a| |b| cos (phi)

        As a and b are already normalised this reduces to

                    ab = cos (phi)

        There is no explanation so far for the - in the loop below.
        But otherwise we don't get the correct results for triangles
        and polygons. Must have something to do with the theorem.

     */

    for ( m = 0; m < M; m++ ) {
      ca[m] = - scalar_product ( u[m], u[(m+1)%M] );
      if ( ca[m] < -1.0 ) ca[m] = -1.0;
      if ( ca[m] >  1.0 ) ca[m] =  1.0;
      a[m] = acos(ca[m]);
    }

    /*  Compute areas = a1 + a2 + a3 - (M-2) * pi.

        here for a unit sphere: */

    area = - (double) (M-2) * M_PI;

    for ( m = 0; m < M; m++ ) {
      area += a[m];
    }

    area *= EarthRadius * EarthRadius;

    if ( area < 0.0 ) area = 0.0;
  }

  free(p);
  free(u);
  free(s);
  free(a);
  free(ca);

  return area;
}

/* ----------------------------------- */

double girards_area ( struct polygon polygon  ) {

  /* Bevis and Cambareri, 1987

     this algorithm provides wrong results if one
     of the inner angles becomes less than 1e-18 rad

     (R. Redler, M. Hanke 2013)
  */

  const double tol = 1e-18;

  int M;
  int m;

  double area;

  double * theta;

  M = polygon.M;

  theta = malloc ( M * sizeof(theta[0]) );

  switch (M) {

  case (0):

    area = 0.0;
    break;

  case (3):
    {
      for ( m = 0; m < M; m++ ) {
        theta[m] = partial_area ( polygon.vertex[m], polygon.vertex[(m+1)%M], polygon.vertex[(m+2)%M] );
        if ( theta[m] < tol ) {
           area = 0.0;
           return area;
        }
      }
    }
    break;

  default:

    for ( m = 0; m < M; m++ ) {
      theta[m] = partial_area ( polygon.vertex[(m+1)%M], polygon.vertex[(m+2)%M], polygon.vertex[m] );
      if ( theta[m] < tol ) {
         area = 0.0;
         return area;
      }
    }
    break;
  };

  /*  Sum up partial areas */

  if ( M > 2 ) {
    area = - (double) (M-2) * M_PI;
    for ( m = 0; m < M; m++ ) {
      area += theta[m];
    }
  }

  /* Area on Sphere with radius EarthRadius */

  area *= EarthRadius * EarthRadius;

  free ( theta );

  // if ( area < 0.0 ) area = 0.0;

  if ( area < 0.0 ) area = polygon3d_area ( polygon );

  return area;
}

/* ----------------------------------- */

/* polygon3d_area(): compute the area of a 3D planar polygon

   Input:  Point N = a normal vector of the polygon's plane

   after http://geomalgorithms.com/a01-_area.html */

double polygon3d_area( struct polygon polygon )
{
   int M;

   M = polygon.M;
   if (M < 3) return 0;  // a degenerate polygon

   double area = 0;
   double an, ax, ay, az; // abs value of normal and its coords

   int  coord;           // coord to ignore: 1=x[1], 2=x[2], 3=x[3]
   int  i, j, k;         // loop indices

   struct vector_3d * V;
   struct vector_3d Norm;
   struct vector_3d edge1, edge2;

   V  = malloc ( M * sizeof(V[0]) );

   // transform into cartesian coordinates on the Earth surface
   for ( i = 0; i < M; i++ ) {
      LLtoXYZ ( polygon.vertex[i].lon, polygon.vertex[i].lat, &V[i]);
      V[i].x[0] *= EarthRadius;
      V[i].x[1] *= EarthRadius;
      V[i].x[2] *= EarthRadius;
   }
   // compute normal vector

   edge1.x[0] = V[0].x[0] - V[1].x[0];
   edge1.x[1] = V[0].x[1] - V[1].x[1];
   edge2.x[0] = V[1].x[0] - V[2].x[0];
   edge2.x[1] = V[1].x[1] - V[2].x[1];

   Norm = cross_product ( edge1, edge2 );

   // select largest abs coordinate to ignore for projection
   ax = (Norm.x[0]>0 ? Norm.x[0] : -Norm.x[0]);    // abs x-coord
   ay = (Norm.x[1]>0 ? Norm.x[1] : -Norm.x[1]);    // abs y-coord
   az = (Norm.x[2]>0 ? Norm.x[2] : -Norm.x[2]);    // abs z-coord

   coord = 3;                    // ignore z-coord x[2]
   if (ax > ay) {
       if (ax > az) coord = 1;   // ignore x-coord x[0]
   }
   else if (ay > az) coord = 2;  // ignore y-coord x[1]

   // compute area of the 2D projection
   for (i=1, j=2, k=0; i<M; i++, j++, k++) {
        switch (coord) {
          case 1:
            area += (V[i%M].x[1] * (V[j%M].x[2] - V[k%M].x[2]));
            continue;
          case 2:
            area += (V[i%M].x[0] * (V[j%M].x[2] - V[k%M].x[2]));
            continue;
          case 3:
            area += (V[i%M].x[0] * (V[j%M].x[1] - V[k%M].x[1]));
            continue;
        }
    }
    switch (coord) {    // wrap-around term
      case 1:
        area += (V[0].x[1] * (V[1].x[2] - V[M-1].x[2]));
        break;
      case 2:
        area += (V[0].x[0] * (V[1].x[2] - V[M-1].x[2]));
        break;
      case 3:
        area += (V[0].x[0] * (V[1].x[1] - V[M-1].x[1]));
        break;
    }

    // scale to get area before projection
    an = sqrt( ax*ax + ay*ay + az*az); // length of normal vector
    switch (coord) {
      case 1:
        area *= (an / (2*ax));
        break;
      case 2:
        area *= (an / (2*ay));
        break;
      case 3:
        area *= (an / (2*az));
    }

    free (V);
    // printf (" plane polygon area is %8.1e\n", area);
    return area;
}

/* ----------------------------------- */

double partial_area ( struct point vertexc, struct point vertexf, struct point vertexb ) {

  double theta;
  double angle_f;
  double angle_b;

  angle_f = inner_angle ( vertexc.lat, vertexc.lon, vertexf.lat, vertexf.lon );
  angle_b = inner_angle ( vertexc.lat, vertexc.lon, vertexb.lat, vertexb.lon );

  theta = angle_b - angle_f;

  if ( theta < 0.0 ) theta = theta + M_PI + M_PI;

  return theta;
}

/* ----------------------------------- */

double inner_angle ( double plat, double plon, double qlat, double qlon ) {

  double t = sin((qlon-plon))*cos(qlat);

  double b = sin(qlat)*cos(plat)
           - cos(qlat)*sin(plat) * cos((qlon-plon));

  return atan2(b,t);
}

/* ----------------------------------- */

double scalar_product ( struct vector_3d a, struct vector_3d b ) {
  return ( a.x[0] * b.x[0] + a.x[1] * b.x[1] + a.x[2] * b.x[2] );
}

/* ----------------------------------- */

struct vector_3d cross_product ( struct vector_3d a, struct vector_3d b ) {
  struct vector_3d cross;
  cross.x[0] = a.x[1]*b.x[2] - a.x[2]*b.x[1];
  cross.x[1] = a.x[2]*b.x[0] - a.x[0]*b.x[2];
  cross.x[2] = a.x[0]*b.x[1] - a.x[1]*b.x[0];
  return cross;
}

/* ----------------------------------- */

static void LLtoXYZ(double lon, double lat, struct vector_3d * p_out ) {

  lat += M_PI_2;
  p_out->x[0] = sin(lat) * cos(lon);
  p_out->x[1] = sin(lat) * sin(lon);
  p_out->x[2] = cos(lat);
}
