#include <math.h>
#include <stdlib.h>
#include <float.h>

#include "area.h"

/* ----------------------------------- */

double polygon_area ( unsigned const N , struct polygon * vertex) {

  int i;
  double SUM = 0.0;
  double area;

  for ( i = 0; i < N; i++ ) {
    SUM = SUM + ( vertex[(i+1)%N].lon - vertex[(i-1)%N].lon ) * sin(rad*vertex[i%N].lat);
  }
  area = -EarthRadius2 * rad * SUM;
  return area;
}

/* ----------------------------------- */

double triangle_area ( struct triangle_3d triangle ) {

  /* adapted from the ICON code, mo_base_geometry.f90
     originally written by Luis Kornblueh, MPI-M. */
 
  int i;

  double area;
  double s12, s23, s31;
  double ca1, ca2, ca3;
  double a1, a2, a3;

  struct vector_3d u12, u23, u31;

  /* First, compute cross products Uij = Vi x Vj. */

  u12 = cross_product (triangle.x0, triangle.x1);
  u23 = cross_product (triangle.x1, triangle.x2);
  u31 = cross_product (triangle.x2, triangle.x0);

  /*  Normalize Uij to unit vectors. */

  s12 = scalar_product ( u12, u12 );
  s23 = scalar_product ( u23, u23 );
  s31 = scalar_product ( u31, u31 );

  /* Test for a degenerated triangle associated with collinear vertices. */

  if ( s12 == 0.0 && 
       s23 == 0.0 &&
       s31 == 0.0 ) {

    area = 0.0;
    return area;
  }

  s12 = sqrt(s12);
  s23 = sqrt(s23);
  s31 = sqrt(s31);

  for ( i = 0; i < 3; i++ ) {
    u12.x[i] = u12.x[i]/s12;
    u23.x[i] = u23.x[i]/s23;
    u31.x[i] = u31.x[i]/s31;
  }

  /*  Compute interior angles Ai as the dihedral angles between planes:

      CA1 = cos(A1) = -<U12,U31>
      CA2 = cos(A2) = -<U23,U12>
      CA3 = cos(A3) = -<U31,U23>

  */

  ca1 = -u12.x[0]*u31.x[0]-u12.x[1]*u31.x[1]-u12.x[2]*u31.x[2];
  ca2 = -u23.x[0]*u12.x[0]-u23.x[1]*u12.x[1]-u23.x[2]*u12.x[2];
  ca3 = -u31.x[0]*u23.x[0]-u31.x[1]*u23.x[1]-u31.x[2]*u23.x[2];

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

  area = a1+a2+a3-Pi;

  if ( area < 0.0 ) area = 0.0;

  return area;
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
