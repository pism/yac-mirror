/**
 * @file patch_recovery.c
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "geometry.h"
#include "utils.h"
#include "patch_recovery.h"

/* some static numbers */

static unsigned const nbr_gauss_points[8] = {1,1,3,4,6,7,12,13};

unsigned get_number_of_quadrature_points ( unsigned order ) {
  return nbr_gauss_points[order];
}

static unsigned const nbr_polynomial_coefficients[4] = {1,4,10,20};

unsigned get_nbr_polynomial_coefficients ( int order ) {
  return nbr_polynomial_coefficients[order];
}

/* Abscissa (and weights) for 2D elements */

void linear_gauss_legendre ( unsigned order, double * abscissa ) {

  double const epsilon = 1.0e-14; // relative precision 

  int i, j, m;

  double p1, p2, p3, pp, z, z1;

  /* roots are symmetric in the interval so we only have to find half of them */

  m = (order+1)/2;

  for ( i = 0; i < m; ++i ) {

    z = cos ( M_PI * ( i + 0.75 ) / ( order + 0.5 ) );

    /* Starting with the above approximation to the ith root,
       we enter the main loop of refinement by Newtons's method */

    do {

      p1 = 1.0;
      p2 = 0.0;

      for ( j = 0; j < order; ++j ) {
        p3 = p2;
        p2 = p1;
        p1 = (( 2.0 * j + 1.0  ) * z * p2 - j * p3 ) / ( j + 1 );
      }

      /* p1 is now the desired Legendre polynomial. We next compute pp,
         its derivative, by a standard relation involving also p2, the
         polynomial of one lower order */

      pp = order * ( z * p1 - p2 ) / ( z*z - 1.0 );
      z1 = z;
      z  = z1 - p1/pp;

    } while ( fabs(z-z1) > epsilon );

    /* Abscissa and its symmetric counterpart already scaled to [0,1] */

    abscissa[i]         = 0.5*(1.0-z);
    abscissa[order-1-i] = 0.5*(1.0+z);

    /* weights and their symmetric counterpart

    weight[i]         = 0.5 * (( 1.0 - z*z) * pp*pp );
    weight[order-1-i] = w[i];  */
  }

}

void triangle_gauss_legendre ( unsigned order, double * abscissa ) {

  if ( order == 1 ) {
    abscissa[0]  =  0.33333333333333333;
    abscissa[1]  =  0.33333333333333333;
  }
  else if ( order == 2 ) {
    abscissa[0]  =  0.16666666666666667;
    abscissa[1]  =  0.16666666666666667;
    abscissa[2]  =  0.66666666666666667;
    abscissa[3]  =  0.16666666666666667;
    abscissa[4]  =  0.16666666666666667;
    abscissa[5]  =  0.66666666666666667;
  }
  else if ( order == 3 ) {
    abscissa[0]  =  0.33333333333333333;
    abscissa[1]  =  0.33333333333333333;
    abscissa[2]  =  0.20000000000000000;
    abscissa[3]  =  0.20000000000000000;
    abscissa[4]  =  0.60000000000000000;
    abscissa[5]  =  0.20000000000000000;
    abscissa[6]  =  0.20000000000000000;
    abscissa[7]  =  0.60000000000000000;
  }
  else if ( order == 4 ) {
    abscissa[0]  =  0.091576213509771;
    abscissa[1]  =  0.091576213509771;
    abscissa[2]  =  0.816847572980459;
    abscissa[3]  =  0.091576213509771;
    abscissa[4]  =  0.091576213509771;
    abscissa[5]  =  0.816847572980459;
    abscissa[6]  =  0.445948490915965;
    abscissa[7]  =  0.445948490915965;
    abscissa[8]  =  0.108103018168070;
    abscissa[9]  =  0.445948490915965;
    abscissa[10] =  0.445948490915965;
    abscissa[11] =  0.108103018168070;
  }
  else if ( order == 5 ) {
    abscissa[0]  =  0.333333333333333;
    abscissa[1]  =  0.333333333333333;
    abscissa[2]  =  0.101286507323456;
    abscissa[3]  =  0.101286507323456;
    abscissa[4]  =  0.797426985353087;
    abscissa[5]  =  0.101286507323456;
    abscissa[6]  =  0.101286507323456;
    abscissa[7]  =  0.797426985353087;
    abscissa[8]  =  0.470142064105115;
    abscissa[9]  =  0.470142064105115;
    abscissa[10] =  0.059715871789770;
    abscissa[11] =  0.470142064105115;
    abscissa[12] =  0.470142064105115;
    abscissa[13] =  0.059715871789770;
  }
  else if ( order == 6 ) {
    abscissa[0]  =  0.063089014491502;
    abscissa[1]  =  0.063089014491502;
    abscissa[2]  =  0.873821971016996;
    abscissa[3]  =  0.063089014491502;
    abscissa[4]  =  0.063089014491502;
    abscissa[5]  =  0.873821971016996;
    abscissa[6]  =  0.249286745170910;
    abscissa[7]  =  0.249286745170910;
    abscissa[8]  =  0.501426509658179;
    abscissa[9]  =  0.249286745170910;
    abscissa[10] =  0.249286745170910;
    abscissa[11] =  0.501426509658179;
    abscissa[12] =  0.310352451033785;
    abscissa[13] =  0.053145049844816;
    abscissa[14] =  0.053145049844816;
    abscissa[15] =  0.310352451033785;
    abscissa[16] =  0.636502499121399;
    abscissa[17] =  0.053145049844816;
    abscissa[18] =  0.053145049844816;
    abscissa[19] =  0.636502499121399;
    abscissa[20] =  0.636502499121399;
    abscissa[21] =  0.310352451033785;
    abscissa[22] =  0.310352451033785;
    abscissa[23] =  0.636502499121399;
  }
  else if ( order == 7 ) {
    abscissa[0]  =  0.333333333333333;
    abscissa[1]  =  0.333333333333333;
    abscissa[2]  =  0.260345966079038;
    abscissa[3]  =  0.260345966079038;
    abscissa[4]  =  0.479308067841923;
    abscissa[5]  =  0.260345966079038;
    abscissa[6]  =  0.260345966079038;
    abscissa[7]  =  0.479308067841923;
    abscissa[8]  =  0.065130102902216;
    abscissa[9]  =  0.065130102902216;
    abscissa[10] =  0.869739794195568;
    abscissa[11] =  0.065130102902216;
    abscissa[12] =  0.065130102902216;
    abscissa[13] =  0.869739794195568;
    abscissa[14] =  0.312865496004874;
    abscissa[15] =  0.048690315425316;
    abscissa[16] =  0.048690315425316;
    abscissa[17] =  0.312865496004874;
    abscissa[18] =  0.638444188569809;
    abscissa[19] =  0.048690315425316;
    abscissa[20] =  0.048690315425316;
    abscissa[21] =  0.638444188569809;
    abscissa[22] =  0.638444188569809;
    abscissa[23] =  0.312865496004874;
    abscissa[24] =  0.312865496004874;
    abscissa[25] =  0.638444188569809;
  }
  else {
    printf ( "Quadrature of order %i not available on triangles.\n", order );
    abort_message ( "ERROR: Quadrature of order not available on triangles", __FILE__, __LINE__ );
  }

}

/* ------------- unit quadrilateral --------------- */

void quad_2d_locations ( unsigned order, double * abscissa ) {

  unsigned i, j;
  double absc[order];
  // double *w;
 
  unsigned const dim = 2;

  linear_gauss_legendre ( order, absc );

  for ( i = 0; i < order; ++i ) {
    for ( j = 0; j < order; ++j ) {
      abscissa[(i*order+j)*dim]   = absc[i];
      abscissa[(i*order+j)*dim+1] = absc[j];
      // weights[i*order+j]           = w[i]*w[j];
    }
  }
}

void reference_to_xy_quadrilateral ( unsigned nbr_points, struct grid_cell cell,
                                     double * reference_location,
                                     double * transformed_location ) {
  unsigned i, n;
  static unsigned const dim = 2;

  double const xsi[4] = {-1.0,  1.0, 1.0, -1.0 };
  double const eta[4] = {-1.0, -1.0, 1.0,  1.0 };

  for ( i = 0; i < nbr_points; ++i ) {

    transformed_location[i*dim+0] = 0.0;
    transformed_location[i*dim+1] = 0.0;

    for ( n = 0; n < cell.num_corners; ++ n ) {

      transformed_location[i*dim+0] += 0.25
        * ( 1 + xsi[n] * reference_location[i*dim+0] )
        * ( 1 + eta[n] * reference_location[i*dim+1] ) * cell.coordinates_x[n];

      transformed_location[i*dim+1] += 0.25
        * ( 1 + xsi[n] * reference_location[i*dim+0] )
        * ( 1 + eta[n] * reference_location[i*dim+1] ) * cell.coordinates_y[n];
    }
  }  
}

void reference_to_xyz_quadrilateral ( unsigned gauss_order, struct grid_cell cell,
                                      double * reference_location,
                                      double * transformed_location ) {

   static unsigned const dim2 = 2;
   static unsigned const dim3 = 3;

   static unsigned nbr_lowerhalf = 0;
   static unsigned nbr_upperhalf = 0;

   struct grid_cell trianglecell;

   double reference_3Dlocation[3*gauss_order*gauss_order];
   double buffer_3d[3*gauss_order*gauss_order];

   unsigned i, j;

   trianglecell.num_corners = 3;

   trianglecell.coordinates_x = malloc( trianglecell.num_corners * sizeof(*trianglecell.coordinates_x) );
   trianglecell.coordinates_y = malloc( trianglecell.num_corners * sizeof(*trianglecell.coordinates_y) );

   trianglecell.coordinates_x[0] = cell.coordinates_x[0]; trianglecell.coordinates_y[0] = cell.coordinates_y[0];
   trianglecell.coordinates_x[1] = cell.coordinates_x[1]; trianglecell.coordinates_y[1] = cell.coordinates_y[1];
   trianglecell.coordinates_x[2] = cell.coordinates_x[2]; trianglecell.coordinates_y[2] = cell.coordinates_y[2];

   nbr_lowerhalf = 0;

   for ( i = 0; i < gauss_order; ++i ) {
      for (j = 0; j < gauss_order; ++j ) {
         if ( reference_location[(i*gauss_order+j)*dim2]+reference_location[(i*gauss_order+j)*dim2+1] <= 1.0 ) {
            reference_3Dlocation[nbr_lowerhalf*dim3+0] = reference_location[(i*gauss_order+j)*dim2];
            reference_3Dlocation[nbr_lowerhalf*dim3+1] = reference_location[(i*gauss_order+j)*dim2+1];
            reference_3Dlocation[nbr_lowerhalf*dim3+2] = 0.0;
            ++nbr_lowerhalf;
         }
      }
   }

  reference_to_xyz_triangle ( nbr_lowerhalf, trianglecell, reference_3Dlocation, buffer_3d );

  for ( i = 0; i < 3*nbr_lowerhalf; ++i )
     transformed_location[i] = buffer_3d[i];

  trianglecell.coordinates_x[0] = cell.coordinates_x[2]; trianglecell.coordinates_y[0] = cell.coordinates_y[2];
  trianglecell.coordinates_x[1] = cell.coordinates_x[3]; trianglecell.coordinates_y[1] = cell.coordinates_y[3];
  trianglecell.coordinates_x[2] = cell.coordinates_x[0]; trianglecell.coordinates_y[2] = cell.coordinates_y[0];

  nbr_upperhalf = 0;

  for ( i = 0; i < gauss_order; ++i ) {
     for (j = 0; j < gauss_order; ++j ) {
        if ( reference_location[(i*gauss_order+j)*dim2]+reference_location[(i*gauss_order+j)*dim2+1] < 1.0 ) {
           reference_3Dlocation[nbr_upperhalf*dim3+0] = reference_location[(i*gauss_order+j)*dim2];
           reference_3Dlocation[nbr_upperhalf*dim3+1] = reference_location[(i*gauss_order+j)*dim2+1];
           reference_3Dlocation[nbr_upperhalf*dim3+2] = 0.0;
           ++nbr_upperhalf;
        }
     }
  }

  reference_to_xyz_triangle ( nbr_upperhalf, trianglecell, reference_3Dlocation, buffer_3d );

  for ( i = 0; i < 3*nbr_upperhalf; ++i )
     transformed_location[3*nbr_lowerhalf+i] = buffer_3d[i];

  if ( nbr_lowerhalf+nbr_upperhalf != gauss_order*gauss_order )
     abort_message ( "ERROR: Quadrature points do not match", __FILE__, __LINE__ );

  free (trianglecell.coordinates_x);
  free (trianglecell.coordinates_y);
}


/* ------------ unit triangle ------------- */

void tri_2d_locations ( unsigned order, unsigned nbr_points, double * locations ) {

  unsigned i;
  static unsigned const nbr_nodes = 3;

  double x[26]; // 2 time maximum of "static unsigned const nbr_gauss_points[8]"

  triangle_gauss_legendre ( order, x );

  for ( i = 0; i < nbr_points; ++i ) {
    locations[i*nbr_nodes]   = x[i*2];                    // alpha
    locations[i*nbr_nodes+1] = x[i*2+1];                  // beta
    locations[i*nbr_nodes+2] = 1.0 - x[i*2] - x[i*2+1];   // gamma
    // weights[i] = 2.0 * w[i];
  }
}

void reference_to_xyz_triangle ( unsigned nbr_points, struct grid_cell cell,
                                 double * reference_location,
                                 double * transformed_location ) {
  unsigned i;
  static unsigned const dim = 3;

  double a_[3], b_[3], d_[3];

  LLtoXYZ( cell.coordinates_x[0], cell.coordinates_y[0], a_);
  LLtoXYZ( cell.coordinates_x[1], cell.coordinates_y[1], b_);
  LLtoXYZ( cell.coordinates_x[2], cell.coordinates_y[2], d_);

  for ( i = 0; i < nbr_points; ++i ) {

    transformed_location[i*dim]   = ( a_[0] - d_[0] ) * reference_location[i*dim]
                                  + ( b_[0] - d_[0] ) * reference_location[i*dim+1]
                                  -           d_[0]   * reference_location[i*dim+2]
                                  +           d_[0];

    transformed_location[i*dim+1] = ( a_[1] - d_[1] ) * reference_location[i*dim]
                                  + ( b_[1] - d_[1] ) * reference_location[i*dim+1]
                                  -           d_[1]   * reference_location[i*dim+2]
                                  +           d_[1];

    transformed_location[i*dim+2] = ( a_[2] - d_[2] ) * reference_location[i*dim]
                                  + ( b_[2] - d_[2] ) * reference_location[i*dim+1]
                                  -           d_[2]   * reference_location[i*dim+2]
                                  +           d_[2];
  }
}

void xyz_triangle_to_reference ( unsigned nbr_points,  struct grid_cell cell,
                                 double * reference_location,
                                 double * transformed_location ) {
  unsigned i, j;
  static unsigned const dim = 3;

  double a_[3], b_[3], d_[3];

  LLtoXYZ( cell.coordinates_x[0], cell.coordinates_y[0], a_);
  LLtoXYZ( cell.coordinates_x[1], cell.coordinates_y[1], b_);
  LLtoXYZ( cell.coordinates_x[2], cell.coordinates_y[2], d_);

  double A[3*3] = { a_[0] - d_[0] , b_[0] - d_[0] , -d_[0],
                    a_[1] - d_[1] , b_[1] - d_[1] , -d_[1],
                    a_[2] - d_[2] , b_[2] - d_[2] , -d_[2] };

  inverse ( (double *) A, dim );

  for ( i = 0; i < nbr_points; ++i )
     for ( j = 0; j < dim; ++j )
        reference_location[i*dim+j] = A[j*dim+0] * ( transformed_location[i*dim+0] - d_[0] )
                                    + A[j*dim+1] * ( transformed_location[i*dim+1] - d_[1] )
                                    + A[j*dim+2] * ( transformed_location[i*dim+2] - d_[2] );
}

void set_polynomial_terms ( unsigned order, unsigned nbr_rows, double * coordinates, double * reference, double *P ) {

  unsigned i;

  for ( i = 0; i < nbr_rows; ++i )
      P[0*nbr_rows+i] = 1.0;

  if ( order == 0 ) return;

  if ( nbr_rows > 65536 ) abort_message("internal ERROR: to much memory required", __FILE__, __LINE__);

  double x[nbr_rows], y[nbr_rows], z[nbr_rows];

  for ( i = 0; i < nbr_rows; ++i ) {
    x[i] = coordinates[i*3+0] - reference[0];
    y[i] = coordinates[i*3+1] - reference[1];
    z[i] = coordinates[i*3+2] - reference[2];
  }

  for ( i = 0; i < nbr_rows; ++i ) {
      P[1*nbr_rows+i] = x[i];
      P[2*nbr_rows+i] = y[i];
      P[3*nbr_rows+i] = z[i];
  }

  if ( order > 1 ) {
    for ( i = 0; i < nbr_rows; ++i ) {
      P[4*nbr_rows+i] = x[i] * x[i];
      P[5*nbr_rows+i] = y[i] * y[i];
      P[6*nbr_rows+i] = z[i] * z[i];
      P[7*nbr_rows+i] = x[i] * y[i];
      P[8*nbr_rows+i] = x[i] * z[i];
      P[9*nbr_rows+i] = y[i] * z[i];
    }
  }

  if ( order > 2 ) {
    for ( i = 0; i < nbr_rows; ++i ) {
      P[10*nbr_rows+i] = x[i] * x[i] * x[i];
      P[11*nbr_rows+i] = y[i] * y[i] * y[i];
      P[12*nbr_rows+i] = z[i] * z[i] * z[i];
      P[13*nbr_rows+i] = x[i] * x[i] * y[i];
      P[14*nbr_rows+i] = x[i] * x[i] * z[i];
      P[15*nbr_rows+i] = y[i] * y[i] * x[i];
      P[16*nbr_rows+i] = y[i] * y[i] * z[i];
      P[17*nbr_rows+i] = z[i] * z[i] * x[i];
      P[18*nbr_rows+i] = z[i] * z[i] * y[i];
      P[19*nbr_rows+i] = x[i] * y[i] * z[i];
    }
  }
}

void get_polynomial_coefficients ( unsigned nbr_points, unsigned nbr_coeff, double *P, double *b, double*a ) {

  int i, info;

  int lwork = nbr_points * 64;
  int nrhs  = 1;

  /* int lwork = MIN(nbr_coeff, nbr_points) * 64;
     work = malloc ( lwork * sizeof(*work) ); */

  double work[nbr_points*64];

  dgels_ ( "No transpose", &nbr_points, &nbr_coeff, &nrhs, P, &nbr_points, b, &nbr_points, work, &lwork, &info);

  memcpy ( a , b, nbr_coeff * sizeof(*b) );

}

void patch_P0weights ( unsigned nbr_points, unsigned nbr_coeff, unsigned nbr_cells, unsigned nbr_gausspoints, double *Pt, double *PT, double *weight ) {

  unsigned i, n, k;
  unsigned mi, mj;
  unsigned ni, ki;
  unsigned info;

  double value = 0.0;

  double P[nbr_coeff*nbr_points];
  double Minv[nbr_coeff*nbr_coeff];
  double MinvPT[nbr_coeff*nbr_points];

  transposed ( PT, P, nbr_coeff, nbr_points );

  for ( k = 0; k < nbr_coeff; ++k )
    for ( n = 0; n < nbr_coeff; ++n )
       Minv[k*nbr_coeff+n] = 0;

  /* calculate elements (mi,mj) of M as sum over all n points */

  for ( mi = 0; mi < nbr_coeff; ++mi )
     for ( mj = 0; mj < nbr_coeff; ++mj )
         for ( n = 0; n < nbr_points; ++n )
            Minv[mi*nbr_coeff+mj] += PT[mi*nbr_points+n]*P[n*nbr_coeff+mj];

  inverse ( Minv, nbr_coeff );

  for ( n = 0; n < nbr_points; ++n )
     for ( k = 0; k < nbr_coeff; ++k )
        MinvPT[n*nbr_coeff+k] = 0;

  for ( n = 0; n < nbr_points; ++n )
     for ( mi = 0; mi < nbr_coeff; ++mi )
        for ( mj = 0; mj < nbr_coeff; ++mj )
            MinvPT[n*nbr_coeff+mi] += Minv[mi*nbr_coeff+mj] * PT[mj*nbr_points+n];

  for ( n = 0; n < nbr_cells; ++n ) {
     weight[n] = 0.0;
     for ( i = 0; i < nbr_gausspoints; ++i )
        for ( k = 0; k < nbr_coeff; ++k )
           weight[n] += Pt[k] * MinvPT[(n*nbr_gausspoints+i)*nbr_coeff+k];
  }
}

double patch_P0value ( unsigned nbr_cells, double *PtMinvPT, double *fi ) {

   unsigned n;
   double value = 0.0;

   for ( n = 0; n < nbr_cells; ++n ) value += PtMinvPT[n] * fi[n];

   return value;
}

double patch_value_alt1 ( unsigned nbr_points, unsigned nbr_coeff, double *Pt, double *PT, double *fi ) {

  unsigned i, k, n, info;
  double value = 0.0;

  double P[nbr_points*nbr_coeff];
  double PTPinv[nbr_coeff*nbr_coeff];
  double PTPinv_PT[nbr_coeff*nbr_points];
  double PTf[nbr_coeff];
  double PTPinv_PTf[nbr_coeff];

  transposed ( PT, P, nbr_coeff, nbr_points );

  info = mmdotprod ( PT, nbr_coeff, nbr_points, P, nbr_points, nbr_coeff, PTPinv, nbr_coeff, nbr_coeff );

  inverse ( PTPinv, nbr_coeff );

  for ( k = 0; k < nbr_coeff; ++k ) {
    PTf[k] = 0.0;
    for ( n = 0; n < nbr_points; ++n )
       PTf[k] += PT[k*nbr_points+n]*fi[n];
  }

  for ( k = 0; k < nbr_coeff; ++k ) {
     PTPinv_PTf[k] = 0.0;
     for ( n = 0; n < nbr_coeff; ++n )
        PTPinv_PTf[k] += PTPinv[k*nbr_coeff+n] * PTf[n];
  }

  for ( k = 0; k < nbr_coeff; ++k )
     value += Pt[k] * PTPinv_PTf[k];

  return value;
}

double patch_value_alt2 ( unsigned nbr_coeff, double *P, double *a ) {

  unsigned n;
  double value = 0.0;

  for ( n = 0; n < nbr_coeff; ++n ) value += P[n] * a[n];

  return value;
}

void inverse ( double* A, int n ) {

   int ipiv[n+1];
   int info;
   int lwork = n*n;

   if ( n > 512 ) abort_message("internal ERROR: to much memory required", __FILE__, __LINE__);

   double work[lwork];

   dgetrf_ ( &n, &n, A, &n, ipiv, &info );
   dgetri_ ( &n, A, &n, ipiv, work, &lwork, &info );

}

void transposed ( double* A, double* B, int M, int N ) {

  int m, n;

  for ( n = 0; n < N; ++n )
    for ( m = 0; m < M; ++m )
      B[n*M+m] = A[m*N+n];

}

int mmdotprod ( double* A, int d_a1, int d_a2, double* B, int d_b1, int d_b2,  double* C, int d_c1, int d_c2 ) {

  /* to be replaced by

     void BLAS_dgemm( enum blas_order_type order, enum blas_transpose_type transa,
                      enum blas_transpose_type transb, int m, int n, int k,
                      SCALAR_IN alpha, const ARRAY a, int lda, const ARRAY b,
                      int ldb, SCALAR_IN beta, ARRAY c, int ldc );

     http://en.wikipedia.org/wiki/General_Matrix_Multiply

  */

  int i, j, k;

  if ( d_a2 != d_b1 ) return -1;
  if ( d_c1 != d_a1 ) return -2;
  if ( d_c2 != d_b2 ) return -3;

  for ( i = 0; i < d_a1; ++i ) {
    for ( j = 0; j < d_b2; j++ ) {
       C[i*d_a1+j] = 0.0;
       for ( k = 0; k < d_a2; k++ )
          C[i*d_a1+j] += A[i*d_a2+k]*B[k*d_b2+j];
    }
  }

  return 0;

}
