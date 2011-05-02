#include <stdlib.h>
#include <stdio.h>
#include "coupham.h"

int main (void) {

   unsigned const axis_length = 511;
   unsigned const data_length = 8;

   double axis_data[axis_length];
   double search_data[data_length];

   int position[data_length], found[data_length];

   unsigned i;

   // set the test data
   search_data[0] = -0.5;
   search_data[1] =  0.0;
   search_data[2] =  0.5;
   search_data[3] = 40;
   search_data[4] = 250.5;
   search_data[5] = (double)(axis_length-1) - 0.5;
   search_data[6] = (double)(axis_length-1);
   search_data[7] = (double)(axis_length-1) + 0.5;

   puts ("----- ascending axis data -----");
   
   // generate the axis data
   for (i = 0; i < axis_length; ++i) {

      axis_data[i] = (double)i;
   }

   bisection_search(search_data, data_length, axis_data, axis_length, position, found);

   for (i = 0; i < data_length; ++i) {
      if (found[i])
         printf("%6.1f in box %3d : %6.1f - %6.1f %c\n", search_data[i], position[i], axis_data[position[i]], axis_data[position[i]+1], found[i]?'T':'F');
      else
         printf("%6.1f                              F\n", search_data[i]);
   }

   puts ("----- descending axis data -----");

   // generate the axis data
   for (i = 0; i < axis_length; ++i) {

      axis_data[i] = (double)(axis_length-1-i);
   }

   bisection_search(search_data, data_length, axis_data, axis_length, position, found);

   for (i = 0; i < data_length; ++i) {
      if (found[i])
         printf("%6.1f in box %3d : %6.1f - %6.1f %c\n", search_data[i], position[i], axis_data[position[i]], axis_data[position[i]+1], found[i]?'T':'F');
      else
         printf("%6.1f                              F\n", search_data[i]);
   }

   return (EXIT_SUCCESS);
}
