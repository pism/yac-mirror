/**
 * @file explore_patch_recovery.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
 *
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
 *
 */

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_RESET   "\x1b[0m"

#define GNOMONIC

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "grid.h"
#include "tests.h"
#include "utils.h"
#include "patch_recovery.h"

static void boldOn() {
  char ESC=27;
  printf("%c[1m",ESC);  /* turn on bold */
}

static void Off() {
  char ESC=27;
  printf("%c[0m",ESC);  /* reset all */
}

int main (void) {

  unsigned nbr_points;

  int i, n, m, gauss_order;
  int count;

  int gauss_order_start   = 1;  // min allowed 0
  int gauss_order_end     = 7;  // max allowed 7
  int polynom_order_start = 1;  // min allowed 0
  int polynom_order_end   = 3;  // max allowed 3

  double *reference_location;      // location in reference element

  double *triangle_location; // location in real triangle
  double reference[3];

  /* patch recovery test
     -------------------

     Here we explore the whole range of Gauss integration points and polynomial.

     There is a significant reduction in the error when moving away from the node
     to the Gauss points, i.e. from Gauss order 0 to order 1. This improves significantly
     if we take the average of all sourrounding cells for a particular node.
     In this case we can exactly reproduce the linear function.

     The constant 0 order polynomial does not work at all. The error remains
     constant and high for all sets of Gauss points.

     When moving to Gauss points, linear and quadratic fits give best
     results. There is no benefit in using a higher order of Gauss points.
     Best results are already obtained with order 1 Gauss points, i.e. one Gauss point
     in the centre of each element. This is no surprise as this seems
     to best fit the P0-type elements that we consider here. The 2nd order
     polynomial fit outperforms the linear one. It is not clear why
     the 3rd order polynomial gives (1 order magnitude) worse results.

     Here we consider a whole set of target points which all are located
     inside triangle 7. For individual points a much smaller error can be
     obtained with a combination which differs from the one finally selected
     (marked in green) based on the results for the whole set.

   Define a patch of triangles 


     |     Element numbers are given in the middle of the triangles
     |     Node number are given at each node
     | 
     6                     10________11
     |                    /\        /\
     |                   /  \  11  /  \
     |                  /    \    /    \
     |                 /  10  \  /  12  \
     4                7________\8________9
     |               /\        /\        /\
     |              /  \  6   /  \  8   /  \
     |             /    \    /    \    /    \
     |            /  5   \  /  7   \  /  9   \
     2           3________\4________\5________6
     |           \        /\        /\        /
     |            \  0   /  \  2   /  \  4   /
     |             \    /    \    /    \    /
     |              \  /  1   \  /  3   \  /
     0               \0________\1________\2
     |
     |_________________________________________________  
                0         2         4          6

     Element number 7 is the center element around which
     the test patch is constructed.

     Elements 1, 0, 5         with value 2.0
     Elements 2, 3, 6,  7, 10 with value 3.0
     Elements 4, 8, 9, 11, 12 with value 4.0

     For the test function we assume a constat linear increase
     in the direction normal to edge 0-3 from 1.5 along edge 0-3
     to 2.5 along edge 1-4-7 to 3.5 along edge 2-5-8-10 and
     4.5 along 6-9-11 .

     Alternative: constant value of 2.0 for each element

*/

#define NUM_CELLS 13

  double fscale = 1.0; // scaling of field values
#ifndef GNOMONIC
  double cscale = 1.0; // scaling of coordinate space
#endif

  unsigned nbr_sampling_points;

  unsigned static num_cells = NUM_CELLS;

  double node_coordinates_lon[NUM_CELLS-1] = { 1.0, 3.0, 5.0,
                                               0.0, 2.0, 4.0, 6.0, 
                                               1.0, 3.0, 5.0,
                                               2.0, 4.0 };

  double node_coordinates_lat[NUM_CELLS-1] = { 0.0, 0.0, 0.0,
                                               2.0, 2.0, 2.0, 2.0, 
                                               4.0, 4.0, 4.0,
                                               6.0, 6.0 };

  unsigned connectivity[3*NUM_CELLS] = { 0,  4,  3,
                                         0,  1,  4,
                                         1,  5,  4,
                                         1,  2,  5,
                                         2,  6,  5,
                                         3,  4,  7,
                                         4,  8,  7,
                                         4,  5,  8,
                                         5,  9,  8,
                                         5,  6,  9,
                                         7,  8, 10,
                                         8, 11, 10,
                                         8,  9, 11 };

  /* Define values at the center of the triangles */

  double cell_value[NUM_CELLS] = { 2.0, 2.0, 3.0, 3.0, 4.0,
                                   2.0, 3.0, 3.0, 4.0, 4.0,
                                   3.0, 4.0, 4.0 };

  double node_value[NUM_CELLS-1] = { 1.5, 2.5, 3.5,
                                     1.5, 2.5, 3.5, 4.5,
                                     2.5, 3.5, 4.5,
                                     3.5, 4.5 };

  /* double cell_value[NUM_CELLS] = { 2.0, 2.0, 2.0, 2.0, 2.0,
                                  2.0, 2.0, 2.0, 2.0, 2.0,
                                  2.0, 2.0, 2.0 }; */

  struct grid_cell cell[NUM_CELLS];

#ifdef GNOMONIC

  double gnomonic_lon[NUM_CELLS-1];
  double gnomonic_lat[NUM_CELLS-1];

  double center_lon =  node_coordinates_lon[4];
  double center_lat =  node_coordinates_lat[4];

  gnomonic_projection ( num_cells-1, center_lon, center_lat,
                        node_coordinates_lon, node_coordinates_lat,
                        gnomonic_lon, gnomonic_lat );
  
  for ( i = 0; i < num_cells-1; ++i ) node_coordinates_lon[i] = gnomonic_lon[i];
  for ( i = 0; i < num_cells-1; ++i ) node_coordinates_lat[i] = gnomonic_lat[i];

#else

  for ( i = 0; i < num_cells-1; ++i ) node_coordinates_lon[i] *= cscale;
  for ( i = 0; i < num_cells-1; ++i ) node_coordinates_lat[i] *= cscale;

#endif

  for ( i = 0; i < num_cells; ++i ) cell_value[i] *= fscale;

  for ( i = 0; i < num_cells; ++i ) {

    cell[i].num_corners   = 3;
    cell[i].coordinates_x = malloc (3 * sizeof(*cell[i].coordinates_x));
    cell[i].coordinates_y = malloc (3 * sizeof(*cell[i].coordinates_y));

    for ( n = 0; n < 3; ++n ) {
      int ci = connectivity[i*3+n];
      cell[i].coordinates_x[n] = node_coordinates_lon[ci];
      cell[i].coordinates_y[n] = node_coordinates_lat[ci];
    }
  }

  struct point *target_location;
  target_location = malloc ( 1 * sizeof(*target_location) );

  unsigned gauss_order_min = 0;
  unsigned gauss_order_max = 0;

  unsigned poly_order_min = 0;
  unsigned poly_order_max = 0;

  double test;
  double ref_value;

  double error_min =  999.0;
  double error_max = -999.0;
  double error_rel;

  double error[8][4];
  double rms_error[8][4];
  double rms;

  double dx, dy;

  unsigned polynom_order;

  /* reference origin for the patch */

  reference[0] = node_coordinates_lon[4];
  reference[1] = node_coordinates_lat[4];

  for ( gauss_order = gauss_order_start; gauss_order <= gauss_order_end; ++gauss_order ) {
    for ( polynom_order = polynom_order_start; polynom_order <= polynom_order_end; ++polynom_order ) {
      error[gauss_order][polynom_order] = 0.0;
    }
  }

  for ( gauss_order = gauss_order_start; gauss_order <= gauss_order_end; ++gauss_order ) {
    for ( polynom_order = polynom_order_start; polynom_order <= polynom_order_end; ++polynom_order ) {

      if ( gauss_order > 0 ) {

        /* Get Gauss integration points on the reference triangle
           and transform them to the patch elements */

        nbr_points = get_number_of_quadrature_points (gauss_order);

        reference_location = malloc ( 2* nbr_points * sizeof(*reference_location) );

        nbr_sampling_points = num_cells * nbr_points;

        triangle_gauss_legendre ( gauss_order, reference_location );
      }

      else

        nbr_sampling_points = num_cells - 1;

      /* Get coordinates and function values on each sampling point

      For simplicity we first assume that we have a P0 element,
      i.e. the value is constant of the whole element. */

      double *gauss_values;
      gauss_values = malloc ( nbr_sampling_points * sizeof*(gauss_values) );

      triangle_location = malloc ( 2* nbr_sampling_points * sizeof(*triangle_location) );

      if ( gauss_order == 0 ) {
        for ( i = 0; i < nbr_sampling_points; ++ i ) {
          triangle_location[i*nbr_sampling_points+0] = node_coordinates_lon[i];
          triangle_location[i*nbr_sampling_points+1] = node_coordinates_lat[i];
          gauss_values[i] = node_value[i];
        }
      }
      else {
        for ( i = 0; i < num_cells; ++ i ) {
          reference_to_triangle ( nbr_points, cell[i], reference_location, &triangle_location[i*nbr_points] );
          for ( n = 0; n < nbr_points; ++n ) {
            gauss_values[i*nbr_points+n] = cell_value[i];
          }
        }
      }

      /*                                  Minimize Pa = b

      Construct matrix P

      1st order polynomial f(x,y) = a0 + a1 * x + a2 * y
      2nd order polynomial f(x,y) = a0 + a1 * x + a2 * y + a3 * xy + a4 * x� + a5 * y�
      3rd order polynomial f(x,y) = a0 + a1 * x + a2 * y + ...                         + ... + y�

      As we are finally working on the sphere we may to extend this to 3D

      1st order polynomial f(x,y) = a0 + a1 * x + a2 * y + a3 * z
      2nd order polynomial f(x,y) = a0 + a1 * x + a2 * y + a3 * z + a4 * xy + a5* xz + a6 * yz + a7 * x� + a8 * y� + a9 * z�
      3rd order polynomial f(x,y) = a0 + a1 * x + a2 * y + a3 * z +  ...  + ai * z�

      */

      unsigned nbr_coeff = 2 * polynom_order + pow(2, polynom_order-1);
 
      nbr_coeff = MAX(1,nbr_coeff);

      /* Polynomial terms P and unkwown coefficients a */

      double*P;
      P = malloc ( nbr_sampling_points*nbr_coeff * sizeof(*P) );

      set_2d_polynomial_terms ( polynom_order, nbr_sampling_points, triangle_location, reference, P );

      double*a;
      a = malloc ( nbr_coeff * sizeof(*a) );

      /* P is fixed over time and can be stored for each patch as
         long as the grid does notchange during the time of integration.
         The gauss_values are the current values of the interpolation
         source field at a particular time step and does chenge with time.

         So do the a's.

         Is there a clever way to administer the patches ?

         During the interpolation this is what we have to do:

         1st) Get the new a's

         Attention: P and gauss_values get overwritten!

      */

      get_polynomial_coefficients ( nbr_sampling_points, nbr_coeff, P, gauss_values, a );

      /* 2nd) Get the P for the target point */

      count = 0;
      double *target_pterm;
      target_pterm = malloc ( nbr_coeff * sizeof(*target_pterm) );

      int ndim = 10;
      int mdim = 10;

      dx = 2.0/ndim;
      dy = 2.0/ndim;

      /* Here we now loop over a whole set of target points all of which are located inside source element 7 */

      rms = 0.0;

      for ( n = 0; n <= ndim; ++n ) {
        for ( m = 0; m <= mdim; ++m ) {

          if ( abs(n-ndim/2)*dx + 0.5*m*dy <= 1.0 ) {

            target_location[0].lon = 3.0 + (n-ndim/2)*dx;
            target_location[0].lat = 2.0 + m*dy;

            /* the reference value to compare with has the following characteristics:

                 1.5  2.0  2.5  3.0
               1.0  1.5  2.0  2.5  3.0
                 1.0  1.5  2.0  2.5  3.0
                   1.0  1.5  2.0  2.5  3.0
                     1.0  1.5  2.0  2.5  3.0
                       1.0  1.5  2.0  2.5  3.0
                         1.0  1.5  2.0  2.5 
            */

            ref_value = fscale * ( 1.0 + 0.5 * target_location[0].lon + 0.25 * target_location[0].lat );

#ifdef GNOMONIC

            double *target_lon = malloc(1*sizeof(double));
            double *target_lat = malloc(1*sizeof(double));

            target_lon[0] = target_location[0].lon;
            target_lat[0] = target_location[0].lat;

            gnomonic_projection ( 1, center_lon, center_lat,
                                  target_lon, target_lat,
                                  gnomonic_lon, gnomonic_lat );

            free(target_lon);
            free(target_lat);

            target_location[0].lon = gnomonic_lon[0];
            target_location[0].lat = gnomonic_lat[0];
#else
            target_location[0].lon *= cscale;
            target_location[0].lat *= cscale;
#endif
            set_2d_polynomial_terms ( polynom_order, 1, target_location, reference, target_pterm );

            /* 3rd) Get the interpolated value for the target point */

            double value = patch_value ( nbr_coeff, target_pterm, a );

            error_rel = fabs(value-ref_value) / ref_value * 100.0;

            error[gauss_order][polynom_order] += error_rel;
            rms += (value-ref_value) * (value-ref_value);
            count++;

            //printf ("lon lat: %f %f, ref_value %f value %f\n",
            //      target_location[0].lon, target_location[0].lat, ref_value, value);
          }
        }
      }
      error[gauss_order][polynom_order] /= count;
      rms /= count;

      rms_error[gauss_order][polynom_order] = sqrt(rms);

      free(target_pterm);

      free(gauss_values);
      free(P);
      free(a);

      free(triangle_location);

      if ( gauss_order > 0 ) free(reference_location);
    }
  }

  /* Analyse error results */

  for ( gauss_order = gauss_order_start; gauss_order <= gauss_order_end; ++gauss_order ) {
    for ( polynom_order = polynom_order_start; polynom_order <= polynom_order_end; ++polynom_order ) {

      test = MIN(error_min,error[gauss_order][polynom_order]) ;

      if ( test < error_min ) {
        error_min = test;
        gauss_order_min = gauss_order;
        poly_order_min  = polynom_order;
      }

      test = MAX(error_max,error[gauss_order][polynom_order]);

      if ( test > error_max ) {
        error_max = test;
        gauss_order_max = gauss_order;
        poly_order_max  = polynom_order;
      }
    }
  }

  printf ("%i points considered\n", count);

  for ( polynom_order = polynom_order_start; polynom_order <= polynom_order_end; ++polynom_order ) {
    for ( gauss_order = gauss_order_start; gauss_order <= gauss_order_end; ++gauss_order ) {
      if ( gauss_order == gauss_order_min && polynom_order == poly_order_min )
        printf (ANSI_COLOR_GREEN
                "mean error for gauss order %i with polynomial fit of degree %i is %f per cent, rms error %f" ANSI_COLOR_RESET "\n",
                gauss_order, polynom_order, error[gauss_order][polynom_order], rms_error[gauss_order][polynom_order] );
      else if ( gauss_order == gauss_order_max && polynom_order == poly_order_max )
        printf (ANSI_COLOR_RED
                "mean error for gauss order %i with polynomial fit of degree %i is %f per cent, rms error %f"ANSI_COLOR_RESET "\n",
                gauss_order, polynom_order, error[gauss_order][polynom_order], rms_error[gauss_order][polynom_order]);
      else
        printf ("mean error for gauss order %i with polynomial fit of degree %i is %f per cent, rms error %f\n",
                gauss_order, polynom_order, error[gauss_order][polynom_order], rms_error[gauss_order][polynom_order]);
    }
  }

  free(target_location);

  for ( i = 0; i < num_cells; ++ i ) {
    free(cell[i].coordinates_x);
    free(cell[i].coordinates_y);
  }

  return TEST_EXIT_CODE;
}


