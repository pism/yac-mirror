//#define VERBOSE
#include <stdlib.h>
#include <stdio.h>

#include "tests.h"
#include "patch_recovery.h"

int main (void) {

  int i, n;

  double * abscissa;
  double * weight;

  for ( n = 1; n < 7; ++n ) {

    abscissa = malloc ( n * sizeof(*abscissa) );
    weight   = malloc ( n * sizeof(*weight  ) );

    linear_gauss_legendre ( n, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < n; ++i ) {
      printf ( "n = %i : abscissa[%i] = %f , weight[%i] = %f \n", n, i, abscissa[i], i, weight[i] );
    }
    printf ( " ----------- \n");
#endif

    free(abscissa);
    free (weight);

  }

   return TEST_EXIT_CODE;
}
