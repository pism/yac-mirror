#include <stdlib.h>
#include <stdio.h>
#include "utils.h"

#include "utils.h"
#include "tests.h"

#include "utils.h"
#include "tests.h"

#include "utils.h"
#include "tests.h"

#define LEN 128

unsigned err_count = 0;

int main (void) {

   int a[LEN];
   int idx[LEN];
   int len;

   int i;

   len = LEN;

   for (i = 0; i < len; ++i) {
     a[i]   = len-i-1;
     idx[i] = i;
   }

#ifdef VERBOSE
   for (i = 0; i < len; ++i) {
     printf ("Unsorted list is i=%i  a[i]=%i idx[i]=%i\n ", i, a[i], idx[i]); 
   }
#endif

   quicksort_index ( a, len, idx );

   for (i = 0; i < len; ++i) {

     if ((i != a[i]) || (idx[i] != len-i-1)) INC_ERR;

#ifdef VERBOSE
     printf ("Sorted list is i=%i  a[i]=%i idx[i]=%i\n ", i, a[i], idx[i]);
#endif
   }

   return TEST_EXIT_CODE;
}
