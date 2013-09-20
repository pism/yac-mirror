#define VERBOSE
/**
 * @file test_patch_recovery.c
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

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "grid.h"
#include "tests.h"
#include "utils.h"
#include "patch_recovery.h"
#include "geometry.h"

int main (void) {

  unsigned nbr_points;

  int i, n, gauss_order;

  double *abscissa;

  double *test_location;
  double *triangle_location; // location in real triangle
  double *quad_location;     // location in real quadrilateral

  double reference[3];

  struct grid_cell test_cell;

  double const epsilon = 1.0e-14;

  /* gauss integration points for triangles */

#ifdef VERBOSE
  printf ( "\n + + +  gauss integration points for triangles + + + \n\n");
#endif

  for ( gauss_order = 1; gauss_order < 7; ++gauss_order ) {

    abscissa = malloc ( gauss_order * sizeof(*abscissa) );

    linear_gauss_legendre ( gauss_order, abscissa );

#ifdef VERBOSE
    for ( i = 0; i < gauss_order; ++i )
      printf ( "gauss_order = %i : abscissa[%i] = %f \n", gauss_order, i, abscissa[i] );
    printf ( " ----------- \n");
#endif

    free(abscissa);
  }

  /* gauss integration points for quads */

  int const dim = 2;

#ifdef VERBOSE
  printf ( "\n + + +  gauss integration points for quads + + + \n\n");
#endif

  for ( gauss_order = 1; gauss_order < 7; ++gauss_order ) {

    abscissa = malloc ( dim * gauss_order * gauss_order * sizeof(*abscissa) ); 

    quad_2d_locations ( gauss_order, abscissa );

#ifdef VERBOSE
    for ( i = 0; i < gauss_order; ++i ) {
      for (int j = 0; j < gauss_order; ++j ) {
        printf ( "gauss_order = %i : %i %i abscissa = %f %f \n", gauss_order, i, j,
                 abscissa[(i*gauss_order+j)*dim], abscissa[(i*gauss_order+j)*dim+1] );
      }
    }
    printf ( " ----------- \n");
#endif
    free(abscissa);
  }

  /* transformation from reference to real world quadrilateral */

  test_cell.num_corners = 4;

  test_cell.coordinates_x = malloc( test_cell.num_corners * sizeof(*test_cell.coordinates_x) );
  test_cell.coordinates_y = malloc( test_cell.num_corners * sizeof(*test_cell.coordinates_y) );

  test_cell.coordinates_x[0] = 0.0; test_cell.coordinates_y[0] = 0.0;
  test_cell.coordinates_x[1] = 2.0; test_cell.coordinates_y[1] = 0.0;
  test_cell.coordinates_x[2] = 2.0; test_cell.coordinates_y[2] = 2.0;
  test_cell.coordinates_x[3] = 0.0; test_cell.coordinates_y[3] = 2.0;

  gauss_order = 3;
  nbr_points = gauss_order * gauss_order;

  quad_location = malloc ( dim * nbr_points * sizeof(*quad_location) );
  abscissa      = malloc ( dim * nbr_points * sizeof(*abscissa) );

  /* get the reference locations for a particular order */

  quad_2d_locations ( gauss_order, abscissa );

#ifdef VERBOSE
  printf ( "\n + + + transformation from reference to real world quadrilateral + + + \n\n");

  for ( i = 0; i < nbr_points; ++i )
    printf ( "reference quad vertices %f %f \n", abscissa[i*dim], abscissa[i*dim+1] );
#endif

  /* transformation of reference locations into the test cell
     resulting points are stored in quad_locations. */

  reference_to_quadrilateral ( nbr_points, test_cell, abscissa, quad_location );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i )
    printf ( "locations in reference %f %f \n", quad_location[i*dim], quad_location[i*dim+1] );
#endif

  free (abscissa);
  free (quad_location);

  free (test_cell.coordinates_x);
  free (test_cell.coordinates_y);

  /* some tests for triangle functions */

#ifdef VERBOSE
    printf ( "\n + + + tri + + + tri + + + tri + + + \n\n");
#endif

  for ( gauss_order = 1; gauss_order < 7; ++gauss_order ) {

    nbr_points = get_number_of_quadrature_points (gauss_order);

    abscissa = malloc ( 2* nbr_points * sizeof(*abscissa) );

    triangle_gauss_legendre ( gauss_order, abscissa );

#ifdef VERBOSE
    for ( i = 0; i < nbr_points; ++i )
      printf ( "a) gauss_order = %i : abscissa %f %f\n", gauss_order,
               abscissa[2*i], abscissa[2*i+1] );
    printf ( " ----------- \n");
#endif

    free(abscissa);
  }

  test_cell.num_corners = 3;

  for ( gauss_order = 1; gauss_order < 7; ++gauss_order ) {

    nbr_points = get_number_of_quadrature_points (gauss_order);

    abscissa = malloc ( test_cell.num_corners * nbr_points * sizeof(*abscissa) );

    tri_2d_locations ( gauss_order, nbr_points, abscissa );

#ifdef VERBOSE
    for ( i = 0; i < nbr_points; ++i ) {
      printf ( "b) gauss_order = %i : abscissa %f %f %f \n", gauss_order,
               abscissa[i*test_cell.num_corners],
               abscissa[i*test_cell.num_corners+1],
               abscissa[i*test_cell.num_corners+2] );
    }
    printf ( " ----------- \n");
#endif

    free(abscissa);
  }

  /* transformations between reference and real world triangle */

  test_cell.coordinates_x = malloc( test_cell.num_corners * sizeof(*test_cell.coordinates_x) );
  test_cell.coordinates_y = malloc( test_cell.num_corners * sizeof(*test_cell.coordinates_y) );

  test_cell.coordinates_x[0] = 0.0; test_cell.coordinates_y[0] = 0.0;
  test_cell.coordinates_x[1] = 0.0; test_cell.coordinates_y[1] = 2.0;
  test_cell.coordinates_x[2] = 3.0; test_cell.coordinates_y[2] = 4.0;

  gauss_order = 3;

  nbr_points = get_number_of_quadrature_points (gauss_order);

  triangle_location = malloc ( 2* nbr_points * sizeof(*triangle_location) );
  abscissa          = malloc ( 2* nbr_points * sizeof(*abscissa) );
  test_location     = malloc ( 2* nbr_points * sizeof(*test_location) );

  triangle_gauss_legendre ( gauss_order, abscissa );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i )
    printf ( "locations in reference %f %f \n", abscissa[i*dim], abscissa[i*dim+1] );
#endif

  reference_to_triangle ( nbr_points, test_cell, abscissa, triangle_location );

#ifdef VERBOSE
    printf ( " ... should be identical to \n" );
#endif

  triangle_to_reference ( nbr_points, test_cell, test_location, triangle_location );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i )
    printf ( "locations in reference %f %f \n", test_location[i*dim], test_location[i*dim+1] );
#endif

  for ( i = 0; i < 2*nbr_points; ++i )
    if ( fabs(abscissa[i]-test_location[i]) > epsilon )
      PUT_ERR("error in forward and backward transformation \n");

  free (test_location);
  free (abscissa);
  free (triangle_location);

  free (test_cell.coordinates_x);
  free (test_cell.coordinates_y);

  /* patch recovery test
     -------------------

   Tasks for patch recovery

   - get all elements needed for the current patch
   - (optional) get coordinates of Gauss integration points for each element in the patch (-> goes into P)
   - (optional) get the function values at each Gauss point in the current patch (-> part of b)
   - (optional) get coordinates of nodes for each element in the patch (-> goes into P)
   - (optional) get the value at each node in the current patch (-> part of b)
   - determine P by inserting (x,y) into the different contributions for P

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

     Alternative: constant value of 2.0 for each element

*/

#define NUM_CELLS 13

  double fscale = 0.1; // scaling of field values
  double cscale = 1.0; // scaling of coordinate space

  unsigned nbr_sampling_points;

  unsigned static num_cells = NUM_CELLS;

  double node_coordinates[2*(NUM_CELLS-1)] = { 1.0, 0.0, 3.0, 0.0, 5.0, 0.0,
                                               0.0, 2.0, 2.0, 2.0, 4.0, 2.0, 6.0, 2.0, 
                                               1.0, 4.0, 3.0, 4.0, 5.0, 4.0,
                                               2.0, 6.0, 4.0, 6.0 };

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

  /* double cell_value[NUM_CELLS] = { 2.0, 2.0, 2.0, 2.0, 2.0,
                                  2.0, 2.0, 2.0, 2.0, 2.0,
                                  2.0, 2.0, 2.0 }; */

  struct grid_cell cell[NUM_CELLS];
  int ci;

  for ( i = 0; i < 2*(num_cells-1); ++i ) node_coordinates[i] *= cscale;
  for ( i = 0; i < num_cells; ++i ) cell_value[i] *= fscale;

  for ( i = 0; i < num_cells; ++i ) {

    cell[i].num_corners   = 3;
    cell[i].coordinates_x = malloc (3 * sizeof(*cell[i].coordinates_x));
    cell[i].coordinates_y = malloc (3 * sizeof(*cell[i].coordinates_y));

    for ( n = 0; n < 3; ++n ) {
      ci = connectivity[i*3+n];
      cell[i].coordinates_x[n] = node_coordinates[ci*2+0];
      cell[i].coordinates_y[n] = node_coordinates[ci*2+1];
    }
  }

  double * target_location = malloc ( 3 * sizeof(*target_location) );

  target_location[0] = cscale * 3.0;
  target_location[1] = cscale * 2.0;

  unsigned gauss_order_min = 0;
  unsigned gauss_order_max = 0;

  unsigned poly_order_min = 0;
  unsigned poly_order_max = 0;

  double test;
  double error_min;
  double error_max;
  double error_rel;

  unsigned polynom_order;

  /* Get Gauss integration points on the reference triangle and transform them to the patch elements */

#ifdef VERBOSE
  printf ("\n + + + + + + + Patch Recovery Test + + + + + + + + \n\n");
#endif

  /* Set reference point */

  reference[0] = node_coordinates[4*2];
  reference[1] = node_coordinates[4*2+1];
  reference[2] = 0.0;

  error_min = 9999999.9;
  error_max = -9999999.9;

  for ( gauss_order = 0; gauss_order < 8; ++gauss_order ) {
    for ( polynom_order = 0; polynom_order < 4; ++polynom_order ) {

      if ( gauss_order > 0 ) {

        nbr_points = get_number_of_quadrature_points (gauss_order);

        abscissa = malloc ( 2* nbr_points * sizeof(*abscissa) );

        nbr_sampling_points = num_cells * nbr_points;

        triangle_gauss_legendre ( gauss_order, abscissa );
      }

      else

        nbr_sampling_points = num_cells - 1;

      /* Get the gauss integration points (triangle_location)
         and values (gauss_values) at each integration point
         for each cell in the patch.

         For simplicity we first assume that we have a P0 element,
         i.e. the value is constant of the whole element. */

      double *gauss_values = malloc ( nbr_sampling_points * sizeof(*gauss_values) );

      triangle_location = malloc ( 2 * nbr_sampling_points * sizeof(*triangle_location) );

      if ( gauss_order == 0 ) {
         // for more clarity this should better be the cell centers
        for ( i = 0; i < nbr_sampling_points; ++ i ) {
          triangle_location[i*2+0] = node_coordinates[i*2];
          triangle_location[i*2+1] = node_coordinates[i*2+1];
          gauss_values[i] = cell_value[i];
        }
      }
      else {
        for ( i = 0; i < num_cells; ++ i ) {
          reference_to_triangle ( nbr_points, cell[i], abscissa, &triangle_location[i*2*nbr_points] );
          for ( n = 0; n < nbr_points; ++n ) {
            gauss_values[i*nbr_points+n] = cell_value[i];
          }
        }
      }

      /*                                  Minimise Pa = b

      Construct matrix P

      1st order polynomial f(x,y) = a0 + a1 * x + a2 * y
      2nd order polynomial f(x,y) = a0 + a1 * x + a2 * y + a3 * xy + a4 * x^2 + a5 * y^2
      3rd order polynomial f(x,y) = a0 + a1 * x + a2 * y + ...                         + ... + y^3

      */

      unsigned nbr_coeff = 2 * polynom_order + pow(2, polynom_order-1);
 
      nbr_coeff = MAX(1,(int)nbr_coeff);

      /* Determine Polynomial terms P for each integration point */

      /* FIXME: the following MAX is only a temporary fix for the underlying problem

      P = malloc ( nbr_sampling_points*MAX(10,nbr_coeff) * sizeof(*P) );

      However, with the following the size of P is sufficient for set_polynomial_terms.
      Even valgrind does not get annoyed. */

      double *P = malloc ( nbr_sampling_points*nbr_coeff * sizeof(*P) );

      set_2d_polynomial_terms ( polynom_order, nbr_sampling_points, triangle_location, reference, P );

      /* Determine unknown coefficients a of P */

      double *a = malloc ( nbr_coeff * sizeof(*a) );

      /* P is fixed over time and can be stored for each patch as
         long as the grid does not change during the time of integration.

         The gauss_values are the current values of the interpolation
         source field at a particular time step and does change with time!

         So do the a's.

         Is there a clever way to administer the patches ?

         During the interpolation this is what we have to do:
 
 
         1st) Get the new a's

         Attention: P and gauss_values get overwritten!

      */

      get_polynomial_coefficients ( nbr_sampling_points, nbr_coeff, P, gauss_values, a );

      /* 2nd) Get the P for the target point */

      /* FIXME: the following MAX is only a temporary fix for the underlying problem

      target_pterm    = malloc ( MAX(10,nbr_coeff) * sizeof(*target_pterm) );

      However, with the following the size of target_pterm  is sufficient for set_polynomial_terms
      Even valgrind does not get annoyed. */

      double *target_pterm    = malloc ( 2 * nbr_coeff * sizeof(*target_pterm) );

      set_2d_polynomial_terms ( polynom_order, 1, target_location, reference, target_pterm );

      /* 3rd) Get the new value at the target point */

      double value = patch_value ( nbr_coeff, target_pterm, a );

      error_rel = fabs(value-cell_value[7]) / cell_value[7] * 100.0;
#ifdef VERBOSE
      printf ("Gauss order %i, Polynom order %i : rel. error %f percent\n", gauss_order, polynom_order, error_rel );
#endif
      test = MIN(error_min,error_rel) ;

      if ( test < error_min ) {
        error_min = test;
        gauss_order_min = gauss_order;
        poly_order_min  = polynom_order;
      }

      test = MAX(error_max,error_rel);

      if ( test > error_max ) {
        error_max = test;
        gauss_order_max = gauss_order;
        poly_order_max  = polynom_order;
      }

      if ( error_rel > 10.0 ) {
        for ( i = 0; i < nbr_coeff; ++i )
          printf ( "Polynom coefficients Pa[%i] = %f * %f \n", i, target_pterm[i], a[i] );
          printf ("value at test point %f %f is %f\n", target_location[0], target_location[1], value );
        PUT_ERR("error in patch recovery, rel error too large \n");
      }

      free(target_pterm);

      free(gauss_values);
      free(P);
      free(a);

      free(triangle_location);

      if ( gauss_order > 0 ) free(abscissa);
    }
  }

#ifdef VERBOSE
  printf ("maximum rel. error: %f percent with gauss order %i and polynom order %i\n", error_max, gauss_order_max, poly_order_max );
  printf ("minimum rel. error: %f percent with gauss order %i and polynom order %i\n", error_min, gauss_order_min, poly_order_min );
#endif

#ifdef VERBOSE
  printf ("\n + + + + + + + Patch Recovery Test in 3D + + + + + + + + \n\n");
#endif

  /* Convert above cell coordinates into rad */

  for ( i = 0; i < num_cells; ++i ) {
    for ( n = 0; n < 3; ++n ) {
      ci = connectivity[i*3+n];
      cell[i].coordinates_x[n] *= rad;
      cell[i].coordinates_y[n] *= rad;
    }
  }

  /* Set reference coordinate in 3D Cartesian */

  LLtoXYZ( node_coordinates[4*2]*rad, node_coordinates[4*2+1]*rad, reference );

  /* Set target location in 3D Cartesian */

  LLtoXYZ( target_location[0]*rad, target_location[1]*rad, target_location );

  error_min = 9999999.9;
  error_max = -9999999.9;

  for ( gauss_order = 0; gauss_order < 8; ++gauss_order ) {
    for ( polynom_order = 0; polynom_order < 4; ++polynom_order ) {

      if ( gauss_order > 0 ) {

        nbr_points = get_number_of_quadrature_points (gauss_order);

        abscissa = malloc ( 2 * nbr_points * sizeof(*abscissa) );

        nbr_sampling_points = num_cells * nbr_points;

        triangle_gauss_legendre ( gauss_order, abscissa );
      }

      else

        nbr_sampling_points = num_cells - 1;

      /* Get the gauss integration points (triangle_location)
         and values (gauss_values) at each integration point
         for each cell in the patch.

         For simplicity we first assume that we have a P0 element,
         i.e. the value is constant of the whole element. */

      double *gauss_values = malloc ( nbr_sampling_points * sizeof(*gauss_values) );

      triangle_location = malloc ( 3 * nbr_sampling_points * sizeof(*triangle_location) );

      if ( gauss_order == 0 ) {
         // for more clarity this should better be the cell centers
        for ( i = 0; i < nbr_sampling_points; ++ i ) {
          LLtoXYZ( node_coordinates[i*2]*rad, node_coordinates[i*2+1]*rad, &triangle_location[i*3] );
          gauss_values[i] = cell_value[i];
        }
      }

      else {

        double * abscissa_3d = malloc ( 3 * nbr_points * sizeof(*abscissa) );

        for ( i = 0; i < nbr_points; ++ i ) {
           abscissa_3d[i*3+0] = abscissa[i*2+0];
           abscissa_3d[i*3+1] = abscissa[i*2+1];
           abscissa_3d[i*3+2] = 0.0;
        }

        for ( i = 0; i < num_cells; ++ i ) {
          reference_to_triangle_3D ( nbr_points, cell[i], abscissa_3d, &triangle_location[i*3*nbr_points] );
          for ( n = 0; n < nbr_points; ++n )
            gauss_values[i*nbr_points+n] = cell_value[i];
        }
        free (abscissa_3d);
      }

      /*                                  Minimise Pa = b

      Construct matrix P

      1st order polynomial f(x,y) = a0 + a1 * x + a2 * y + a3 * z
      2nd order polynomial f(x,y) = a0 + a1 * x + a2 * y + a3 * z + a4 * xy + a5* xz + a6 * yz + a7 * x^2 + a8 * y^2 + a9 * z^2
      3rd order polynomial f(x,y) = a0 + a1 * x + a2 * y + a3 * z +  ...  + ai * z^3

      */

      unsigned nbr_coeff;

      if ( polynom_order == 0 )
         nbr_coeff = 1;
      else if ( polynom_order == 1 )
         nbr_coeff = 4;
      else if ( polynom_order == 2 )
         nbr_coeff = 10;
      else if ( polynom_order == 3 )
         nbr_coeff = 20;

      if ( nbr_sampling_points >= nbr_coeff ) {

         /* Determine Polynomial terms P for each integration point */

         /* FIXME: the following MAX is only a temporary fix for the underlying problem

         P = malloc ( nbr_sampling_points*MAX(10,nbr_coeff) * sizeof(*P) );

         However, with the following the size of P is sufficient for set_polynomial_terms.
         Even valgrind does not get annoyed. */

         double *P = malloc ( nbr_sampling_points*nbr_coeff * sizeof(*P) );

         set_3d_polynomial_terms ( polynom_order, nbr_sampling_points, triangle_location, reference, P );

         /* Determine unknown coefficients a of P

            P is fixed over time and can be stored for each patch as
            long as the grid does not change during the time of integration.

         The gauss_values are the current values of the interpolation
         source field at a particular time step and does change with time!

         So do the a's.

         Is there a clever way to administer the patches ?

         During the interpolation this is what we have to do:

         1st) Get the new a's

         Attention: P and gauss_values get overwritten!

          */

         double *a = malloc ( nbr_coeff * sizeof(*a) );

         get_polynomial_coefficients ( nbr_sampling_points, nbr_coeff, P, gauss_values, a );

         /* 2nd) Get the P for the target point */

         /* FIXME: the following MAX is only a temporary fix for the underlying problem

         target_pterm    = malloc ( MAX(10,nbr_coeff) * sizeof(*target_pterm) );

         However, with the following the size of target_pterm  is sufficient for set_polynomial_terms
         Even valgrind does not get annoyed. */

         double *target_pterm = malloc ( nbr_coeff * sizeof(*target_pterm) );

         set_3d_polynomial_terms ( polynom_order, 1, target_location, reference, target_pterm );

         /* 3rd) Get the new value at the target point */

         double value = patch_value ( nbr_coeff, target_pterm, a );

         error_rel = fabs(value-cell_value[7]) / cell_value[7] * 100.0;
#ifdef VERBOSE
         printf ("Gauss order %i, Polynom order %i : rel. error %f percent\n", gauss_order, polynom_order, error_rel );
#endif
         test = MIN(error_min,error_rel) ;

         if ( test < error_min ) {
            error_min = test;
            gauss_order_min = gauss_order;
            poly_order_min  = polynom_order;
         }

         test = MAX(error_max,error_rel);

         if ( test > error_max ) {
            error_max = test;
            gauss_order_max = gauss_order;
            poly_order_max  = polynom_order;
         }

         if ( error_rel > 100000.0 ) {
            for ( i = 0; i < nbr_coeff; ++i )
               printf ( "Polynom coefficients Pa[%i] = %f * %f \n", i, target_pterm[i], a[i] );
            printf ("value at test point %f %f %f is %f\n", target_location[0], target_location[1], target_location[2], value );
            PUT_ERR("error in patch recovery, rel error too large \n");
         }

         free(target_pterm);
         free(P);
         free(a);

      }

      free(gauss_values);
      free(triangle_location);

      if ( gauss_order > 0 ) free(abscissa);
    }
  }

#ifdef VERBOSE
  printf ("maximum rel. error: %f percent with gauss order %i and polynom order %i\n", error_max, gauss_order_max, poly_order_max );
  printf ("minimum rel. error: %f percent with gauss order %i and polynom order %i\n", error_min, gauss_order_min, poly_order_min );
#endif

  free(target_location);

  for ( i = 0; i < num_cells; ++ i ) {
    free(cell[i].coordinates_x);
    free(cell[i].coordinates_y);
  }

  /* --------------- Test of gnomonic projection --------------------------- */

  double center_lon   =  -100.0*rad;  // center longitude
  double center_lat   =    40.0*rad;  // center latitude
  double point_lon[1] = {-110.0*rad}; // point longitude
  double point_lat[1] =   {30.0*rad}; // point latitude

  double x[1];
  double y[1];

  gnomonic_projection ( 1, center_lon, center_lat,
                           point_lon, point_lat, x, y );
#ifdef VERBOSE
  printf ("gnomonic projection point %f %f to %f %f \n", point_lon[0]*deg, point_lat[0]*deg, x[0], y[0]);
#endif

  return TEST_EXIT_CODE;
}
