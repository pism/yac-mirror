#include "cfortran.h"

FCALLSCSUB6 (bisection_search, BISECTION_SEARCH, bisection_search, DOUBLEV, INT, DOUBLEV, INT, INTV, LOGICALV)

/* Dann geht aber kein void *data und man muss Routinen für double und float implementieren was lästig ist. */

void bisection_search (double const * data, unsigned data_length, 
                       double const * axis_data, unsigned axis_length, 
                       int * position, int * found) {

   int upper, lower, middle;
   int i;

   double lower_bound, upper_bound, curr_item;

   int ascending_order;

   ascending_order = axis_data[0] < axis_data[axis_length-1];

   if (ascending_order) {
      lower_bound = axis_data[0];
      upper_bound = axis_data[axis_length-1];
   } else {
      upper_bound = axis_data[0];
      lower_bound = axis_data[axis_length-1];
   }

   for (i = 0; i < data_length; ++i) {

      lower = -1, upper = axis_length;

      curr_item = data[i];

      /*---------------------------------------------------------------------
       * test upper and lower bounds
       *---------------------------------------------------------------------*/

      if ( curr_item <= lower_bound || curr_item >= upper_bound ) {

         if ( curr_item == axis_data[0] ) {
            found[i]    = 1;
            position[i] = 0;

         } else if ( curr_item == axis_data[axis_length-1] ) {

            found[i]    = 1;
            position[i] = axis_length-1;

         } else if ( (curr_item < lower_bound) != ascending_order ) {

            found[i]    = 0;
            position[i] = upper;

         } else {

            found[i]    = 0;
            position[i] = lower;
         }

      } else {

         /*---------------------------------------------------------------------
          * bisectional search
          *---------------------------------------------------------------------*/

         while ( upper - lower > 1 ) {

            middle = ( upper + lower ) / 2;

            if ( ascending_order != (curr_item > axis_data[middle]) )
               upper = middle;
            else
               lower = middle;
         }

         found[i] = 1;
         position[i] = lower;

      } // ( curr_item <= lower_bound || curr_item >= upper_bound )

   } // i

}
