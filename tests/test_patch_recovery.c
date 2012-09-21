//#define VERBOSE
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "tests.h"
#include "patch_recovery.h"

int main (void) {

  unsigned nbr_points;

  int i, j, order;

  double *abscissa;
  double *weight;

  double *reference_location;
  double *test_location;
  double *triangle_location;
  double *quad_location;

  double *node;

  double const epsilon = 1.0e-14;

  for ( order = 1; order < 7; ++order ) {

    abscissa = malloc ( order * sizeof(*abscissa) );
    weight   = malloc ( order * sizeof(*weight) );

    linear_gauss_legendre ( order, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < order; ++i ) {
      printf ( "order = %i : weight[%i] = %f, abscissa[%i] = %f \n", order, i, weight[i], i, abscissa[i] );
    }
    printf ( " ----------- \n");
#endif

    free(abscissa);
    free(weight);
  }

  int const dim = 2;

#ifdef VERBOSE
    printf ( " ========== \n");
#endif

  for ( order = 1; order < 7; ++order ) {

    abscissa = malloc ( dim * order * order * sizeof(*abscissa) ); 
    weight   = malloc (       order * order * sizeof(*weight) ); 

    quad_2d_locs_n_weights ( order, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < order; ++i ) {
      for ( j = 0; j < order; ++j ) {
        printf ( "order = %i : %i %i weight = %f, abscissa = %f %f \n", order, i, j,
                 weight[i*order+j], abscissa[(i*order+j)*dim], abscissa[(i*order+j)*dim+1] );
      }
    }
    printf ( " ----------- \n");
#endif
    free(abscissa);
    free(weight);
  }


  /* Test for transformations between reference and real world quadrilateral */

  node = malloc(8 * sizeof(*node));

  node[0] = 0.0; node[1] = 0.0;
  node[2] = 2.0; node[3] = 0.0;
  node[4] = 2.0; node[5] = 2.0;
  node[6] = 0.0; node[7] = 2.0;

  nbr_points = 4;

  order = 3;
  nbr_points = order * order;

  quad_location      = malloc ( dim * nbr_points * sizeof(*quad_location) );
  test_location      = malloc ( dim * nbr_points * sizeof(*test_location) );
  reference_location = malloc ( dim * nbr_points * sizeof(*reference_location) );
  weight             = malloc (       nbr_points * sizeof(*weight) );

  quad_2d_locs_n_weights ( order, reference_location, weight );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i ) {
    printf ( "locations in reference %f %f \n", reference_location[i*dim], reference_location[i*dim+1] );
  }
#endif

  reference_to_quadrilateral ( nbr_points, node, reference_location, quad_location );

  // quadrilateral_to_reference ( nbr_points, node, test_location, quad_location );

#ifdef VERBOSE
  printf ( " ================= \n");
  for ( i = 0; i < nbr_points; ++i ) {
    printf ( "locations in reference %f %f \n", test_location[i*dim], test_location[i*dim+1] );
  }
#endif

  free (reference_location);
  free (quad_location);
  free (test_location);
  free (weight);
  free (node);

#ifdef VERBOSE
    printf ( " +++ tri +++ tri +++ tri +++ \n");
#endif

  for ( order = 1; order < 7; ++order ) {

    nbr_points = get_number_of_quadrature_points (order);

    abscissa = malloc ( 2* nbr_points * sizeof(*abscissa) );
    weight   = malloc (    nbr_points * sizeof(*weight  ) );

    triangle_2d_gauss_legendre ( order, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < nbr_points; ++i ) {
      printf ( "order = %i : weight = %f, abscissa %f %f\n", order,
               weight[i], abscissa[2*i], abscissa[2*i+1] );
    }
    printf ( " ----------- \n");
#endif

    free(abscissa);
    free(weight);
  }

#ifdef VERBOSE
    printf ( " ========== \n");
#endif

  int const nodes = 3;

  for ( order = 1; order < 7; ++order ) {

    nbr_points = get_number_of_quadrature_points (order);

    abscissa = malloc ( nodes * nbr_points * sizeof(*abscissa) );
    weight   = malloc (         nbr_points * sizeof(*weight)   );

    tri_2d_locs_n_weights ( order, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < nbr_points; ++i ) {
      printf ( "order = %i : weight = %f, abscissa %f %f %f \n", order, weight[i],
               abscissa[i*nodes],
               abscissa[i*nodes+1],
               abscissa[i*nodes+2] );
    }
    printf ( " ----------- \n");
#endif

    free(abscissa);
    free(weight);

  }

  /* Test for transformations between reference and real world triangle */

  node = malloc(6 * sizeof(*node));
  *node = (0.0, 0.0, 0.0, 2.0, 3.0, 4.0);

  order = 3;

  nbr_points = get_number_of_quadrature_points (order);

  triangle_location  = malloc ( 2* nbr_points * sizeof(*triangle_location) );
  reference_location = malloc ( 2* nbr_points * sizeof(*reference_location) );
  test_location      = malloc ( 2* nbr_points * sizeof(*test_location) );
  weight             = malloc (    nbr_points * sizeof(*weight) );

  triangle_2d_gauss_legendre ( order, reference_location, weight );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i ) {
    printf ( "locations in reference %f %f \n", reference_location[i*dim], reference_location[i*dim+1] );
  }
#endif

  reference_to_triangle ( nbr_points, node, reference_location, triangle_location );

  triangle_to_reference ( nbr_points, node, test_location, triangle_location );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i ) {
    printf ( "locations in reference %f %f \n", test_location[i*dim], test_location[i*dim+1] );
  }
#endif

  for ( i = 0; i < 2*nbr_points; ++i ) {
    if ( fabs(reference_location[i]-test_location[i]) > epsilon )
      PUT_ERR("error in forward and backward transformation \n");
  }

  free (test_location);
  free (reference_location);
  free (triangle_location);
  free (weight);
  free (node);

  return TEST_EXIT_CODE;
}
