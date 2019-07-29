/**
 * @file quicksort_template.h
 *
 * @copyright Copyright  (C)  2019 Moritz Hanke <hanke@dkrz.de>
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

#define STACK_SIZE_INC (64)

void YAC_QSORT_NAME(
  YAC_QSORT_ARRAY_TYPE * a, size_t n, YAC_QSORT_INDEX_TYPE * idx) {

  if (n < 2) return;

  /*  Initialization */

  size_t max_stack_size = STACK_SIZE_INC;

  struct {
    size_t l, r;
  } * stack = xmalloc(max_stack_size * sizeof(*stack));

  size_t stack_size = 1;
  stack[0].l = 0;
  stack[0].r = n-1;

  /*  Start sorting
            
  ... keep taking the top request from the stack until stack_size = 0.

  */

  while  ( stack_size > 0 ) {

    stack_size--;
    size_t l = stack[stack_size].l;
    size_t r = stack[stack_size].r;

    /* ... keep splitting a[l], ... ,a[r] until l>= r. */

    while ( l < r ) {

      size_t i = l;
      size_t j = r;
      YAC_QSORT_ARRAY_TYPE x = a[(l+r+1) / 2];

      do {

        /* Search from lower end */
        while(a[i] < x) i++;

        /* Search from upper end */
        while(x < a[j]) j--;

        if (i > j) break;

        /* Swap positions i & j */

        YAC_QSORT_ARRAY_TYPE temp_a = a[i];
        a[i] = a[j];
        a[j] = temp_a;

        if (idx != NULL) {
           YAC_QSORT_INDEX_TYPE temp_idx = idx[i];
           idx[i] = idx[j];
           idx[j] = temp_idx;
        }

        i++;
        j--;

      } while (i < j);

      if ( j-l >= r-i ) {

        if ( l < j ) {

          if ( stack_size >= max_stack_size ) {
            max_stack_size += STACK_SIZE_INC;
            stack = xrealloc(stack, max_stack_size * sizeof(*stack));
          }

          stack[stack_size].l = l;
          stack[stack_size].r = j;
          stack_size++;

        }

        l = i;

      } else {

        if ( i < r ) {

          if ( stack_size >= max_stack_size ) {
            max_stack_size += STACK_SIZE_INC;
            stack = xrealloc(stack, max_stack_size * sizeof(*stack));
          }

          stack[stack_size].l = i;
          stack[stack_size].r = r;
          stack_size++;
        }

        r = j;
      }
    } /* ( l < r ) */
  } /* ( stack_size /= 0 ) */

  free(stack);
}
#undef STACK_SIZE_INC
