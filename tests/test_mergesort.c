/**
 * @file test_mergesort.c
 *
 * @copyright Copyright  (C)  2014 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *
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
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include "utils.h"
#include "tests.h"

struct test_struct {

  double dummy;
  int idx;
  double dummy_;
};

static int compare_test_struct(const void * a, const void * b) {

  int idx_a = ((struct test_struct *)a)->idx;
  int idx_b = ((struct test_struct *)b)->idx;

  return ((idx_a) > (idx_b)) - ((idx_a) < (idx_b));
}

int main (void) {

  {
    struct test_struct a[128];
    struct test_struct ref[128];
    int len = sizeof(a)/sizeof(a[0]);

    for (int i = 0; i < len; ++i) {
      a[i].dummy = -1;
      a[i].dummy_ = -1;
      ref[i].dummy = -1;
      ref[i].dummy_ = -1;
    }

    for (int i = 0; i < len; ++i) {
      a[i].idx = i;
      ref[i].idx = i;
    }

    qsort(ref, len, sizeof(ref[0]), compare_test_struct);
    yac_mergesort(a, len, sizeof(ref[0]), compare_test_struct);

    for (int i = 0; i < len; ++i)
      if (a[i].idx != ref[i].idx)
        INC_ERR;
  }

  {
    struct test_struct a[128];
    struct test_struct ref[128];

    int len = sizeof(a)/sizeof(a[0]);
    for (int i = 0; i < len; ++i) {
      a[i].dummy = -1;
      a[i].dummy_ = -1;
      ref[i].dummy = -1;
      ref[i].dummy_ = -1;
    }

    for (int i = 0; i < len; ++i) {
      a[i].idx = len - i;
      ref[i].idx = len - i;
    }

    qsort(ref, len, sizeof(ref[0]), compare_test_struct);
    yac_mergesort(a, len, sizeof(ref[0]), compare_test_struct);

    for (int i = 0; i < len; ++i)
      if (a[i].idx != ref[i].idx)
        INC_ERR;
  }

  {
    struct test_struct a[128];
    struct test_struct ref[128];

    int len = sizeof(a)/sizeof(a[0]);
    for (int i = 0; i < len; ++i) {
      a[i].dummy = -1;
      a[i].dummy_ = -1;
      ref[i].dummy = -1;
      ref[i].dummy_ = -1;
    }

    for (int i = 0; i < len; ++i) {
      a[i].idx = i;
      ref[i].idx = i;
    }
    for (int i = 32; i < 64; ++i) {
      a[i].idx = 63 - i;
      ref[i].idx = 63 - i;
    }
    for (int i = 96; i < 128; ++i) {
      a[i].idx = 127 - i;
      ref[i].idx = 127 - i;
    }

    qsort(ref, len, sizeof(ref[0]), compare_test_struct);
    yac_mergesort(a, len, sizeof(ref[0]), compare_test_struct);

    for (int i = 0; i < len; ++i)
      if (a[i].idx != ref[i].idx)
        INC_ERR;
  }

  {
    struct test_struct a[128];
    struct test_struct ref[128];

    int len = sizeof(a)/sizeof(a[0]);
    for (int i = 0; i < len; ++i) {
      a[i].dummy = -1;
      a[i].dummy_ = -1;
      ref[i].dummy = -1;
      ref[i].dummy_ = -1;
    }

    for (int i = 0; i < len; ++i) {
      a[i].idx = 127 - i;
      ref[i].idx = 127 - i;
    }
    for (int i = 32; i < 64; ++i) {
      a[i].idx = i;
      ref[i].idx = i;
    }
    for (int i = 96; i < 128; ++i) {
      a[i].idx = i;
      ref[i].idx = i;
    }

    qsort(ref, len, sizeof(ref[0]), compare_test_struct);
    yac_mergesort(a, len, sizeof(ref[0]), compare_test_struct);

    for (int i = 0; i < len; ++i)
      if (a[i].idx != ref[i].idx)
        INC_ERR;
  }

  for (int i = 0; i < 10; ++i) {

    struct test_struct a[128];
    struct test_struct ref[128];

    int len = sizeof(a)/sizeof(a[0]);
    for (int i = 0; i < len; ++i) {
      a[i].dummy = -1;
      a[i].dummy_ = -1;
      ref[i].dummy = -1;
      ref[i].dummy_ = -1;
    }

    for (int i = 0; i < len; ++i) {
      ref[i].idx = a[i].idx = rand();
    }

    qsort(ref, len, sizeof(ref[0]), compare_test_struct);
    yac_mergesort(a, len, sizeof(ref[0]), compare_test_struct);

    for (int i = 0; i < len; ++i)
      if (a[i].idx != ref[i].idx)
        INC_ERR;
  }

   return TEST_EXIT_CODE;
}
