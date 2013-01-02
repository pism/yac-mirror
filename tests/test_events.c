/**
 * @file test_events.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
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
#include "tests.h"
#include "event.h"

int main (void) {

  int id;

  int event_id[2];

  int delta_time;
  int time_step;
  int lag;

  enum reduction_type time_operation;

  struct timeFormat current;
  struct timeFormat final;

  int i;
  int action;

  /* -------------- Basic settings ---------------- */

  current.day    = 0;
  current.second = 0;

  final.day      = 30;
  final.second   = 0;

  /* --------------- First event ------------------ */

  event_init ( &id );

  event_id[0] = id;

#ifdef VERBOSE
  printf ("Event number %d \n", event_id[0]);
#endif

  delta_time = 100;
  time_step  = 10;
  lag        = 0;
  time_operation = TIME_AVERAGE;

  event_add ( id, delta_time, time_step, lag, time_operation, current, final );

  /* --------------- Second event ----------------- */

  event_init ( &id );

  event_id[1] = id;

#ifdef VERBOSE
  printf ("Event number %d \n", event_id[1]);
#endif

  delta_time = 5000;
  time_step  = 1000;
  lag = 0;

  id = event_id[1];

  event_add ( id, delta_time, time_step, lag, time_operation, current, final );

  /* --------------- Check what's inside ---------- */

  id = event_id[0];

  for ( i = 0; i < 100; i++ ) {
    action = event_check ( id );
#ifdef VERBOSE
    printf ("event check no %d returns action %d \n", i, action);
#endif
  }

  return TEST_EXIT_CODE;
}

