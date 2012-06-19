#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "clipping.h"
#include "area.h"
#include "tests.h"

//#define VERBOSE

int main (void) {

  struct polygon Quad;
  struct polygon Tri;

  double area;

  Quad.vertex = malloc( 4 * sizeof(Quad.vertex[0]) );
  Tri.vertex  = malloc( 3 * sizeof(Tri.vertex[0])  );

  Quad.M = 4;
  Tri.M  = 3;

#ifdef VERBOSE
  puts ("----- calculating area -----\n");
#endif
   
  /* set the test data over the Equator

             0.0 (lon)
             0.5 (lat)
             / \
            /   \
  -0.5     /     \  0.5
   0.0     \     /  0.0
            \   /
             \ /
             0.0
            -0.5         
  */

  Quad.vertex[0].lon =  0.5;
  Quad.vertex[0].lat =  0.0;
  Quad.vertex[1].lon =  0.0;
  Quad.vertex[1].lat =  0.5;
  Quad.vertex[2].lon = -0.5;
  Quad.vertex[2].lat =  0.0;
  Quad.vertex[3].lon =  0.0;
  Quad.vertex[3].lat = -0.5;

  area = polygon_approx_area ( Quad );
#ifdef VERBOSE
  printf ( "Approx area of quad     over Equator    is %f sqr Km \n", area );
#endif

  area = girards_area ( Quad );
#ifdef VERBOSE
  printf ( "Girard area of quad     over Equator    is %f sqr Km \n", area );
#endif

  area = polygon_area ( Quad );
#ifdef VERBOSE
  printf ( "ICON   area of quad     over Equator    is %f sqr km\n", area );
#endif

  /* Triangle, half of the above Quad */

  Tri.vertex[0].lon = Quad.vertex[0].lon;
  Tri.vertex[0].lat = Quad.vertex[0].lat;
  Tri.vertex[1].lon = Quad.vertex[1].lon;
  Tri.vertex[1].lat = Quad.vertex[1].lat;
  Tri.vertex[2].lon = Quad.vertex[2].lon;
  Tri.vertex[2].lat = Quad.vertex[2].lat;

  area = polygon_approx_area ( Tri );
#ifdef VERBOSE
  printf ( "Approx area of triangle over Equator    is %f sqr Km \n", area );
#endif

  area = girards_area ( Tri );
#ifdef VERBOSE
  printf ( "Girard area of triangle over Equator    is %f sqr Km \n", area );
#endif

  area = triangle_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

  area = polygon_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

  /* set the test data over the Equator

  -0.5               0.5 (lon)
  0.5  -----------  0.5 (lat)
       |         |
       |         |
       |         |
       |         |
       |         |
  -0.5  -----------  0.5
  -0.5              -0.5

  */

  Quad.vertex[0].lon = -0.5;
  Quad.vertex[0].lat = -0.5;
  Quad.vertex[1].lon =  0.5;
  Quad.vertex[1].lat = -0.5;
  Quad.vertex[2].lon =  0.5;
  Quad.vertex[2].lat =  0.5;
  Quad.vertex[3].lon = -0.5;
  Quad.vertex[3].lat =  0.5;

  area = polygon_approx_area ( Quad );
#ifdef VERBOSE
  printf ( "Approx area of quad     over Equator    is %f sqr Km \n", area );
#endif

  area = girards_area ( Quad );
#ifdef VERBOSE
  printf ( "Girard area of quad     over Equator    is %f sqr Km \n", area );
#endif

  area = polygon_area ( Quad );
#ifdef VERBOSE
  printf ( "ICON   area of quad     over Equator    is %f sqr km\n", area );
#endif


  /* Half of the above Quad */

  Tri.vertex[0].lon = Quad.vertex[0].lon;
  Tri.vertex[0].lat = Quad.vertex[0].lat;
  Tri.vertex[1].lon = Quad.vertex[1].lon;
  Tri.vertex[1].lat = Quad.vertex[1].lat;
  Tri.vertex[2].lon = Quad.vertex[3].lon;
  Tri.vertex[2].lat = Quad.vertex[3].lat;

  area = polygon_approx_area ( Tri );
#ifdef VERBOSE
  printf ( "Approx area of triangle over Equator    is %f sqr Km \n", area );
#endif

  area = girards_area ( Tri );
#ifdef VERBOSE
  printf ( "Girard area of triangle over Equator    is %f sqr Km \n", area );
#endif

  area = triangle_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

  area = polygon_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

  /* set the test data over the North Pole

  90.0                0.0 (lon)
  89.5  -----------  89.5 (lat)
        |         |
        |         |
        |    x    |
        |         |
        |         |
  180.0  ----------- 270.0
  89.5               89.5

  */

  Quad.vertex[0].lon =   0.0;
  Quad.vertex[0].lat =  89.5;
  Quad.vertex[1].lon =  90.0;
  Quad.vertex[1].lat =  89.5;
  Quad.vertex[2].lon =-180.0;
  Quad.vertex[2].lat =  89.5;
  Quad.vertex[3].lon = -90.0;
  Quad.vertex[3].lat =  89.5;

  area = polygon_approx_area ( Quad );
#ifdef VERBOSE
  printf ( "Approx area of quad     over North Pole is %f sqr Km \n", area );
#endif

  area = girards_area ( Quad );
#ifdef VERBOSE
  printf ( "Girard area of quad     over North Pole is %f sqr Km \n", area );
#endif

  area = polygon_area ( Quad );
#ifdef VERBOSE
  printf ( "ICON   area of quad     over North Pole is %f sqr km\n", area );
#endif

  free(Quad.vertex);
  free(Tri.vertex);

  return TEST_EXIT_CODE;
}
