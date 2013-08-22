#define VERBOSE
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

   int event_id[2];

  int model_time_step;
  int coupling_time_step;
  int lag;

  enum reduction_type time_operation;

  int i;
  int action;

  /* --------------- First event ------------------ */

  event_init ( &event_id[0] );

  model_time_step    = 30;
  coupling_time_step = 10;
  lag                = 0;
  time_operation     = TIME_AVERAGE;

  event_add ( event_id[0], model_time_step, coupling_time_step, lag, time_operation, "1850-01-01T00:00:00.000", "1850-01-01T00:01:00.000" );

#ifdef VERBOSE
  printf ("Event number %d \n", event_id[0]);
#endif

  /* --------------- Second event ----------------- */

  event_init ( &event_id[1] );

  model_time_step    = 20;
  coupling_time_step = 20;
  lag                = 0;
  time_operation     = TIME_AVERAGE;

  event_add ( event_id[1], model_time_step, coupling_time_step, lag, time_operation, "1850-01-01T00:00:00.000", "1850-01-01T00:01:00.000" );

#ifdef VERBOSE
  printf ("Event number %d \n", event_id[1]);
#endif

  /* --------------- Check what's inside ---------- */

  for ( i = 0; i < 3; i++ ) {
     event_update ( event_id[0] );
     action = event_check ( event_id[0] );
#ifdef VERBOSE
     if ( action == RESTART )
       printf ("event check: RESTART found %d \n", event_id[i], action);
#endif
  }

  for ( i = 0; i < 2; i++ )
     event_free ( event_id[i] );

  return TEST_EXIT_CODE;
}

