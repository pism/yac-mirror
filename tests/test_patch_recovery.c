//#define VERBOSE
#include <stdlib.h>
#include <stdio.h>

#include "tests.h"
#include "patch_recovery.h"

int main (void) {

  int i, j, order;

  double *abscissa;
  double *weight;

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

  int dim = 2;

#ifdef VERBOSE
    printf ( " ========== \n");
#endif

  for ( order = 1; order < 7; ++order ) {

    abscissa = malloc ( dim * order * order * sizeof(*abscissa) ); 
    weight   = malloc (       order * order * sizeof(*weight) ); 

    quad_2d_weights ( order, abscissa, weight );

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

#ifdef VERBOSE
    printf ( " +++ tri +++ tri +++ tri +++ \n");
#endif


  static unsigned const nbr_gauss_points[7] = {1,3,4,6,7,12,13};

  for ( order = 1; order < 7; ++order ) {

    int nbr_points = nbr_gauss_points[order-1];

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

    int nbr_points = nbr_gauss_points[order-1];

    abscissa = malloc ( nodes * nbr_points * sizeof(*abscissa) );
    weight   = malloc (         nbr_points * sizeof(*weight)   );

    tri_2d_weights ( order, abscissa, weight );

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

  return TEST_EXIT_CODE;
}
