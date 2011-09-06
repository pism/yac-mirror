#include <stdlib.h>
#include <stdio.h>
#include "utils.h"

#define LEN 128

int main (void) {

   int a[LEN];
   int idx[LEN];
   int len;

   int i;

   len = LEN;

   for (i = 0; i < len; ++i) {
     a[i]   = len-i;
     idx[i] = i;
   }

   for (i = 0; i < len; ++i) {
     printf ("Sorted list is %i %i %i \n ", i, a[i], idx[i]); 
   }

   quicksort_index ( &a, len, &idx );

   for (i = 0; i < len; ++i) {
     printf ("Sorted list is %i %i %i \n ", i, a[i], idx[i]);
   }

   return EXIT_SUCCESS;
}
