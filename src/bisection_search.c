#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

void bisection_search (double const * data, unsigned data_length, 
                       double const * axis_data, unsigned axis_length, 
                       int * restrict position, int * restrict found,
                       double period) {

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

      if (period > 0.0) {

         while (curr_item < lower_bound) curr_item += period;
         while (curr_item > upper_bound) curr_item -= period;
      }

      /*---------------------------------------------------------------------
       * test upper and lower bounds
       *---------------------------------------------------------------------*/

      if ( curr_item <= lower_bound || curr_item >= upper_bound ) {

         if ( curr_item == axis_data[0] ) {
            found[i]    = 1;
            position[i] = 0;

         } else if ( curr_item == axis_data[axis_length-1] ) {

            found[i]    = 1;
            position[i] = axis_length-2;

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

/*---------------------------------------------------------------------
 * bisectional search on integer
 *---------------------------------------------------------------------*/

void bisection_search_int ( int const * data, unsigned data_length,
                            int const * axis_data, unsigned axis_length,
                            int * restrict position, int * restrict found) {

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

    /* ---------------------------------------------------------------------
       test upper and lower bounds
       ---------------------------------------------------------------------*/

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

      /* ---------------------------------------------------------------------
	 bisectional search
	 ---------------------------------------------------------------------*/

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

  } // for (i = 0; i < data_length; ++i)
}


/*---------------------------------------------------------------------
 * exact location on integer array using bisectional search
 *---------------------------------------------------------------------*/

void location ( int const * data, unsigned data_length,
                int const * axis_data, unsigned axis_length,
                int * restrict position, int * restrict found) {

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

    /* ---------------------------------------------------------------------
       test upper and lower bounds
       ---------------------------------------------------------------------*/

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

      /* ---------------------------------------------------------------------
	 bisectional search
	 ---------------------------------------------------------------------*/

      while ( upper - lower > 1 ) {

	middle = ( upper + lower ) / 2;

	if ( ascending_order != (curr_item > axis_data[middle]) )
	  upper = middle;
	else
	  lower = middle;
      }

      found[i] = 1;
      if (ascending_order) {
	position[i] = upper;
      }
      else {
	position[i] = lower;
      }
    } // ( curr_item <= lower_bound || curr_item >= upper_bound )

  } // for (i = 0; i < data_length; ++i)
}
