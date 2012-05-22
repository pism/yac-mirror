#include <math.h>
#include <stdlib.h>
#include <float.h>

#include "area.h"

double area ( unsigned const N , struct polygon * vertex) {

  int i;
  double SUM = 0.0;
  double Area;

  for ( i = 0; i < N; i++ ) {
    SUM = SUM + ( vertex[(i+1)%N].lon - vertex[(i-1)%N].lon ) * sin(rad*vertex[i%N].lat);
  }
  Area = -EarthRadius2 * rad * SUM;
  return Area;
}
