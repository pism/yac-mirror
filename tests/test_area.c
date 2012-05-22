#include <stdlib.h>
#include <stdio.h>
#include "area.h"
#include "tests.h"

#undef VERBOSE

int main (void) {

   struct polygon * Quad;
   struct polygon * Tri;

   double area;
   unsigned i;

   Quad = malloc( 4 * sizeof(*Quad) );
   Tri  = malloc( 3 * sizeof(*Tri)  );

#ifdef VERBOSE
   puts ("----- calculating area -----");
#endif
   
   /* set the test data

             0.0 (lon)
             0.5 (lat)
             / \
            /   \
  -0.5     /     \  0.5
   0.0     \     /  0.0
            \   /
             \ /
            -0.0
            -0.5         
   */

   Quad[0].lon = +0.5;
   Quad[0].lat =  0.0;
   Quad[1].lon =  0.0;
   Quad[1].lat = +0.5;
   Quad[2].lon = -0.5;
   Quad[2].lat =  0.0;
   Quad[3].lon =  0.0;
   Quad[3].lat = -0.5;

   area = polygon_area(4, Quad);

#ifdef VERBOSE
   printf ( "Area of quad     over Equator is %f \n", area );
#endif

   /* Half of the above Quad */

   Tri[0].lon = +0.5;
   Tri[0].lat =  0.0;
   Tri[1].lon =  0.0;
   Tri[1].lat = +0.5;
   Tri[2].lon =  0.0;
   Tri[2].lat = -0.5;

   area = polygon_area(3, Tri);

#ifdef VERBOSE
   printf ( "Area of triangle over Equator is %f \n", area );
#endif

   /* set the test data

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

   Quad[0].lon = -0.5;
   Quad[0].lat = -0.5;
   Quad[1].lon =  0.5;
   Quad[1].lat = -0.5;
   Quad[2].lon =  0.5;
   Quad[2].lat =  0.5;
   Quad[3].lon = -0.5;
   Quad[3].lat =  0.5;

   area = polygon_area(4, Quad);

#ifdef VERBOSE
   printf ( "Area of quad     over Equator is %f \n", area );
#endif

   /* Half of the above Quad */

   Tri[0].lon = -0.5;
   Tri[0].lat = -0.5;
   Tri[1].lon =  0.5;
   Tri[1].lat = -0.5;
   Tri[2].lon = -0.5;
   Tri[2].lat =  0.5;

   area = polygon_area(3, Tri);

#ifdef VERBOSE
   printf ( "Area of triangle over Equator is %f \n", area );
#endif

   free(Quad);
   free(Tri);

   return TEST_EXIT_CODE;
}
