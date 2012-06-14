#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "area.h"
#include "tests.h"

//#define VERBOSE

static void LLtoXYZ(double lon, double lat, struct vector_3d * p_out );

int main (void) {

   struct polygon * Quad;
   struct polygon * Tri;

   struct vector_3d * Tri_cart;
   struct vector_3d * Quad_cart;
   struct triangle_3d triangle;

   double area;
   unsigned i;

   Tri_cart  = malloc( 3 * sizeof(Tri_cart[0]) );
   Quad_cart = malloc( 4 * sizeof(Quad_cart[0]) );

   Quad = malloc( 4 * sizeof(Quad[0]) );
   Tri  = malloc( 3 * sizeof(Tri[0])  );

#ifdef VERBOSE
   puts ("----- calculating area -----");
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

   Quad[0].lon =  0.5;
   Quad[0].lat =  0.0;
   Quad[1].lon =  0.0;
   Quad[1].lat =  0.5;
   Quad[2].lon = -0.5;
   Quad[2].lat =  0.0;
   Quad[3].lon =  0.0;
   Quad[3].lat = -0.5;

   area = polygon_approx_area ( 4, Quad );
#ifdef VERBOSE
   printf ( "Approx area of quad     over Equator    is %f sqr Km \n", area );
#endif

   area = girards_area ( 4, Quad );
#ifdef VERBOSE
   printf ( "Girard area of quad     over Equator    is %f sqr Km \n", area );
#endif

   /* Triangle, half of the above Quad */

   Tri[0].lon = Quad[0].lon;
   Tri[0].lat = Quad[0].lat;
   Tri[1].lon = Quad[1].lon;
   Tri[1].lat = Quad[1].lat;
   Tri[2].lon = Quad[2].lon;
   Tri[2].lat = Quad[2].lat;

   area = polygon_approx_area ( 3, Tri );
#ifdef VERBOSE
   printf ( "Approx area of triangle over Equator    is %f sqr Km \n", area );
#endif

   area = girards_area ( 3, Tri );
#ifdef VERBOSE
   printf ( "Girard area of triangle over Equator    is %f sqr Km \n", area );
#endif

   /* do the conversion in radians */

   for ( i = 0; i < 3; i++ ) {
     Tri[i].lon *= rad;
     Tri[i].lat *= rad;
   }

   for ( i = 0; i < 3; i++ ) {
     LLtoXYZ ( Tri[i].lon, Tri[i].lat, &Tri_cart[i]);
   }

   triangle.x0 = Tri_cart[0];
   triangle.x1 = Tri_cart[1];
   triangle.x2 = Tri_cart[2];

   area = triangle_area (triangle) * EarthRadius * EarthRadius;

#ifdef VERBOSE
   printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

   area = polygon_area ( 3, Tri_cart) * EarthRadius * EarthRadius;

#ifdef VERBOSE
   printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

   /* do the conversion in radians */

   for ( i = 0; i < 4; i++ ) {
     Quad[i].lon *= rad;
     Quad[i].lat *= rad;
   }

   for ( i = 0; i < 4; i++ ) {
     LLtoXYZ ( Quad[i].lon, Quad[i].lat, &Quad_cart[i]);
   }
   area = polygon_area ( 4, Quad_cart) * EarthRadius * EarthRadius;

#ifdef VERBOSE
   printf ( "ICON   area of quad     over Equator    is %f sqr km\n", area );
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

   Quad[0].lon = -0.5;
   Quad[0].lat = -0.5;
   Quad[1].lon =  0.5;
   Quad[1].lat = -0.5;
   Quad[2].lon =  0.5;
   Quad[2].lat =  0.5;
   Quad[3].lon = -0.5;
   Quad[3].lat =  0.5;

   area = polygon_approx_area(4, Quad);

#ifdef VERBOSE
   printf ( "Approx area of quad     over Equator    is %f sqr Km \n", area );
#endif

   area = girards_area(4, Quad);

#ifdef VERBOSE
   printf ( "Girard area of quad     over Equator    is %f sqr Km \n", area );
#endif

   /* Half of the above Quad */

   Tri[0].lon = Quad[0].lon;
   Tri[0].lat = Quad[0].lat;
   Tri[1].lon = Quad[1].lon;
   Tri[1].lat = Quad[1].lat;
   Tri[2].lon = Quad[3].lon;
   Tri[2].lat = Quad[3].lat;

   area = polygon_approx_area(3, Tri);

#ifdef VERBOSE
   printf ( "Approx area of triangle over Equator    is %f sqr Km \n", area );
#endif

   area = girards_area(3, Tri);

#ifdef VERBOSE
   printf ( "Girard area of triangle over Equator    is %f sqr Km \n", area );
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

   Quad[0].lon =   0.0;
   Quad[0].lat =  89.5;
   Quad[1].lon =  90.0;
   Quad[1].lat =  89.5;
   Quad[2].lon =-180.0;
   Quad[2].lat =  89.5;
   Quad[3].lon = -90.0;
   Quad[3].lat =  89.5;

   area = polygon_approx_area(4, Quad);

#ifdef VERBOSE
   printf ( "Approx area of quad     over North Pole is %f sqr Km \n", area );
#endif

   area = girards_area(4, Quad);

#ifdef VERBOSE
   printf ( "Girard area of quad     over North Pole is %f sqr Km \n", area );
#endif

   /* do the conversion in radians */

   for ( i = 0; i < 4; i++ ) {
     Quad[i].lon *= rad;
     Quad[i].lat *= rad;
   }

   for ( i = 0; i < 4; i++ ) {
     LLtoXYZ ( Quad[i].lon, Quad[i].lat, &Quad_cart[i]);
   }
   area = polygon_area ( 4, Quad_cart) * EarthRadius * EarthRadius;

#ifdef VERBOSE
   printf ( "ICON   area of quad     over North Pole is %f sqr km\n", area );
#endif

   free(Quad);
   free(Tri);

   free(Quad_cart);
   free(Tri_cart);

   return TEST_EXIT_CODE;
}

/* ------------------------------------ */

static void LLtoXYZ(double lon, double lat, struct vector_3d * p_out ) {

      lat += Pi * 0.5;
      p_out->x[0] = sin(lat) * cos(lon);
      p_out->x[1] = sin(lat) * sin(lon);
      p_out->x[2] = cos(lat);
}

