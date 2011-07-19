#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   double clon[5], clat[5];

   unsigned i;

   for (i = 0; i < 5; ++i) clat[i] = 88;

   clon[0] =  10;
   clon[1] =  70;
   clon[2] = 130;
   clon[3] = 190;
   clon[4] = 250;

   if (!cell_covers_pole(5, clon, clat))
      printf("an error occured in line %d\n", __LINE__);
   else
      puts("test was successful");

   clat[0] = 88.0; clon[0] =  50.0;
   clat[1] = 88.0; clon[1] =  70.0;
   clat[2] = 89.0; clon[2] =  75.0;
   clat[3] = 89.5; clon[3] =  60.0;
   clat[4] = 89.0; clon[4] =  45.0;

   if (cell_covers_pole(5, clon, clat))
      fprintf(stderr,"an error occured in line %d\n", __LINE__);
   else
      puts("test was successful");

   clat[0] = -10; clon[0] =  300;
   clat[1] = -10; clon[1] =   60; // 420
   clat[2] =  10; clon[2] =   60; // 420
   clat[3] =  10; clon[3] =  300;

   if (cell_covers_pole(4, clon, clat))
      fprintf(stderr,"an error occured in line %d\n", __LINE__);
   else
      puts("test was successful");

   return (EXIT_SUCCESS);
}
