#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <float.h>

#include "area.h"
#include "clipping.h"
#include "grid.h"

static void LLtoXYZ(double lon, double lat, struct vector_3d * p_out );

static double scalar_product ( struct vector_3d a, struct vector_3d b );

static struct vector_3d cross_product ( struct vector_3d a, struct vector_3d b );

static double inner_angle ( double plat, double plon, double qlon, double qlat );

static double partial_area ( struct point vertexc, struct point vertexf, struct point vertexb );

/* ----------------------------------- */

double polygon_approx_area ( struct polygon polygon ) {

  /* adopted from Robert.G. Chamberlain and William.H. Duquette */

  int n, N;
  double SUM = 0.0;
  double area;

  N = polygon.N;

  for ( n = 0; n < N; n++ ) {
    SUM += ( polygon.vertex[(n+2)%N].lon - polygon.vertex[n].lon ) * sin(rad*polygon.vertex[(n+1)%N].lat);
  }

  area = -EarthRadius2 * rad * SUM;

  return area;
}

/* ----------------------------------- */

double triangle_area ( struct polygon polygon ) {

  /* taken from the ICON code, mo_base_geometry.f90
     provided by Luis Kornblueh, MPI-M. */
 
  int n;
  int N;

  double area;
  double s01, s12, s20;
  double ca1, ca2, ca3;
  double a1, a2, a3;

  struct triangle_3d triangle;
  struct vector_3d u01, u12, u20;
  struct vector_3d p[3];

  N = polygon.N;

  if ( N != 3 ) {
    printf ("Only for triangles!\n");
    return -1;
  }

  /* Convert into cartesian coordiantes */

  for ( n = 0; n < N; n++ ) {
    LLtoXYZ ( polygon.vertex[n].lon*rad, polygon.vertex[n].lat*rad, &p[n]);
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

  for ( n = 0; n < N; n++ ) {
    u01.x[n] = u01.x[n]/s01;
    u12.x[n] = u12.x[n]/s12;
    u20.x[n] = u20.x[n]/s20;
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

  area = ( a1+a2+a3-Pi ) * EarthRadius * EarthRadius;

  if ( area < 0.0 ) area = 0.0;

  return area;
}

/* ----------------------------------- */

double polygon_area ( struct polygon polygon ) {

  /* generalised version based on the ICON code, mo_base_geometry.f90
     provided by Luis Kornblueh, MPI-M. */
 
  int N; // number of vertices
  int n; // loop index over number of vertices N
  int i; // loop index over the three dimensions

  double area;
  double * s;
  double * ca;
  double * a;

  struct vector_3d * p;
  struct vector_3d * u;

  N = polygon.N;

  p  = malloc ( N * sizeof(p[0]) );
  u  = malloc ( N * sizeof(u[0]) );
  s  = malloc ( N * sizeof(s[0]) );
  a  = malloc ( N * sizeof(a[0]) );
  ca = malloc ( N * sizeof(ca[0]) );

  /* Convert into cartesian coordiantes */

  for ( n = 0; n < N; n++ ) {
    LLtoXYZ ( polygon.vertex[n].lon*rad, polygon.vertex[n].lat*rad, &p[n]);
  }

  /* First, compute cross products Uij = Vi x Vj. */

  for ( n = 0; n < N; n++ ) {
    u[n] = cross_product ( p[n], p[(n+1)%N] );
  }

  /*  Normalize Uij to unit vectors. */

  area = 0.0;

  for ( n = 0; n < N; n++ ) {
    s[n] = scalar_product ( u[n], u[n] );
    area += s[n];
  }

  /* Test for a degenerated polygon associated with collinear vertices. */

  if ( area == 0.0 ) return area;

  for ( n = 0; n < N; n++ ) {
    s[n] = sqrt(s[n]);
  }

  for ( n = 0; n < N; n++ ) {
    for ( i = 0; i < 3; i++ ) {
      u[n].x[i] = u[n].x[i]/s[n];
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
  
  for ( n = 0; n < N; n++ ) {
    ca[n] = - scalar_product ( u[n], u[(n+1)%N] );
    if ( ca[n] < -1.0 ) ca[n] = -1.0;
    if ( ca[n] >  1.0 ) ca[n] =  1.0;
    a[n] = acos(ca[n]);
  }

  /*  Compute areas = a1 + a2 + a3 - (N-2) * pi.

      here for a unit sphere: */

  area = - (double) (N-2) * Pi;

  for ( n = 0; n < N; n++ ) {
    area += a[n];
  }

  area *= EarthRadius * EarthRadius;

  if ( area < 0.0 ) area = 0.0;

  free(p);
  free(u);
  free(s);
  free(a);
  free(ca);

  return area;
}

/* ----------------------------------- */

double girards_area ( struct polygon polygon  ) {

  /* Bevis and Cambareri, 1987 */
 
  int N;
  int n;

  double area;

  double * theta;

  N = polygon.N;

  theta = malloc ( N * sizeof(theta[0]) );

  switch (N) {

  case (3):
    {
      for ( n = 0; n < N; n++ ) {
        theta[n] = partial_area ( polygon.vertex[n], polygon.vertex[(n+1)%N], polygon.vertex[(n+2)%N] );
      }
    }
    break;

  default:

    for ( n = 0; n < N; n++ ) {
      theta[n] = partial_area ( polygon.vertex[(n+1)%N], polygon.vertex[(n+2)%N], polygon.vertex[n] );
    }
  };

  /*  Sum up partial areas */

  area = - (double) (N-2) * Pi;

  for ( n = 0; n < N; n++ ) {
    area += theta[n];
  }

  /* Area on Sphere with radius EarthRadius */

  area *= EarthRadius * EarthRadius;

  free ( theta );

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

  if ( theta < 0.0 ) theta = theta + Pi + Pi;

  return theta;
}

/* ----------------------------------- */

double inner_angle ( double plat, double plon, double qlat, double qlon ) {

  double t = sin((qlon-plon)*rad)*cos(qlat*rad);

  double b = sin(qlat*rad)*cos(plat*rad)
           - cos(qlat*rad)*sin(plat*rad) * cos((qlon-plon)*rad);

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

  lat += Pi * 0.5;
  p_out->x[0] = sin(lat) * cos(lon);
  p_out->x[1] = sin(lat) * sin(lon);
  p_out->x[2] = cos(lat);
}
