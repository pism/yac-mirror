/**
 * @file quicksort.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#include <stdlib.h>

#include "utils.h"

/**
  * Non-recursive stack version of Quicksort
  *
  *   ... from N. Wirth's Pascal Book, 'Algorithms + Data Structures = Programms'.
  *       by Alan Miller ( 19 Jul 1995 )
  *
  *  taken from:
  * - http://www.nag.com/nagware/examples.asp
  * - http://www.nag.com/nagware/Examples/nur.f90
  *
  *  see also:
  * - http://en.wikipedia.org/wiki/Quicksort
  *
  * @param[in,out]  a            data to be sorted
  * @param[in]      n            length of data
  * @param[out]     idx          old index of sorted returned a
  *
 **/

void yac_quicksort_index ( int * a, int n, int * idx) {

  int pointer_inc = 64;
  int pointer_size;

  int * stackl;
  int * stackr;

  int i, j, k, l, r, s;
  int ww;
  int w, x;

  /*  Initialization */

  pointer_size = pointer_inc;

  stackl = xmalloc ( pointer_size * sizeof(stackl[0]) );
  stackr = xmalloc ( pointer_size * sizeof(stackr[0]) );

  s = 0;
  stackl[0] = 0;
  stackr[0] = n-1;

  /*  Start sorting
            
  ... keep taking the top request from the stack until s = 0.

  */

  while  ( s > -1 ) {

    l = stackl[s];
    r = stackr[s];
    s = s - 1;

    /* ... keep splitting a[l], ... ,a[r] until l>= r. */

    while ( l < r ) {

      i = l;
      j = r;
      k = (l+r) / 2;
      x = a[k];

      /* Search from lower end */

      for (;;) {
        for (;;) {
          if ( a[i] < x ) {
            i = i + 1;
          }
          else break;
        }

        /* Search from upper end */

        for (;;) {
          if ( x < a[j] ) {
            j = j - 1;
          }
          else break;
        }

        /* Swap positions i & j */

        if ( i <= j ) {

        w      = a[i];
        a[i]   = a[j];        
        a[j]   = w;

        if (idx != NULL) {
           ww     = idx[i];
           idx[i] = idx[j];
           idx[j] = ww;
        }

        i = i + 1;
        j = j - 1;

        if ( i > j ) break;
      }
      else break;
      }

      if ( j-l >= r-i ) {

      if ( l < j ) {

      if ( s > pointer_size ) {
        pointer_size = pointer_size + pointer_inc;
        stackl = xrealloc (stackl, pointer_size * sizeof(stackl[0]) );
        stackr = xrealloc (stackr, pointer_size * sizeof(stackr[0]) );
      }

      s = s + 1;
      stackl[s] = l;
      stackr[s] = j;

      }

      l = i;

      }

      else {

      if ( i < r ) {

      if ( s > pointer_size ) {
        pointer_size = pointer_size + pointer_inc;
        stackl = xrealloc (stackl, pointer_size * sizeof(stackl[0]) );
        stackr = xrealloc (stackr, pointer_size * sizeof(stackr[0]) );
      }

      s = s + 1;
      stackl[s] = i;
      stackr[s] = r;

      }

      r = j;

      }

    } /* ( l < r ) */

  } /* ( s /= 0 ) */

  free(stackl);
  free(stackr);
}

