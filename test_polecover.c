#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   double clon[5], clat[5];

   unsigned i;

   for (i = 0; i < 5; ++i) clat[i] = 88;

   clon[1] =  10;
   clon[2] =  70;
   clon[3] = 130;
   clon[4] = 190;
   clon[5] = 250;

   if (!cell_covers_pole(5, clon, clat))
      printf("an error occured in line %d\n", __LINE__);
   else
      puts("test was successful");

   clat[1] = 88.0; clon[1] =  50.0;
   clat[2] = 88.0; clon[2] =  70.0;
   clat[3] = 89.0; clon[3] =  75.0;
   clat[4] = 89.5; clon[4] =  60.0;
   clat[5] = 89.0; clon[5] =  45.0;

   if (cell_covers_pole(5, clon, clat))
      printf("an error occured in line %d\n", __LINE__);
   else
      puts("test was successful");

   return (EXIT_SUCCESS);
}
