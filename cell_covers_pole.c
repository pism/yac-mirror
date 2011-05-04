#include "math.h"
#include <stdlib.h>

unsigned cell_covers_pole (unsigned num_corners, double * const corners_lon, 
                                                 double * const corners_lat) {

   unsigned i;

   int sense;
   double angle;

   // test if any corner is directly on the pole
   for (i = 0; i < num_corners; ++i)
      if (fabs(corners_lat[i]) == 90.0) return 1;

   sense = 0;

   // for all edges

   for (i = 0; i < num_corners-1; ++i) {

      angle = corners_lon[i+1] - corners_lon[i];
      if (angle - (double)((int)((angle - 180.0)/360.0))*360.0 >= 0.0)
         ++sense;
      else 
         --sense;
   }

   angle = corners_lon[1] - corners_lon[num_corners];
   if (angle - (double)((int)((angle - 180.0)/360.0))*360.0 >= 0.0)
      ++sense;
   else 
      --sense;

   return abs(sense) == num_corners;
}
