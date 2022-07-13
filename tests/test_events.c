//#define VERBOSE
/**
 * @file test_events.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdlib.h>
#include <stdio.h>
#include "tests.h"
#include "event.h"
#include "utils.h"

int main (void) {

  struct event * events[2];

  enum yac_action_type ref_action[2][12] =
    {{ NONE, NONE, COUPLING, NONE, NONE, COUPLING,
       NONE, NONE, COUPLING, NONE, NONE, RESTART},
     { NONE, COUPLING, NONE, COUPLING, NONE, COUPLING,
       NONE, COUPLING, NONE, COUPLING, NONE, RESTART}};

  calendarType set_calendar = getCalendarType ();
  calendarType my_calendar  = PROLEPTIC_GREGORIAN;

  initCalendar(my_calendar);

  if ( set_calendar == CALENDAR_NOT_SET )
     initCalendar(my_calendar);
  else {
    YAC_ASSERT(
      set_calendar == my_calendar,
      "ERROR: different calendars in use! Reconfigure model setup.")
  }

  /* --------------- First event ------------------ */

  events[0] = yac_event_new ();

  {

    int model_time_step    = 5000;
    int coupling_time_step = 15000;
    void * model_time_step_Ptr = &model_time_step;
    void * coupling_time_step_Ptr = &coupling_time_step;

    int lag = 0;
    enum yac_reduction_type time_operation = TIME_AVERAGE;
    enum yac_time_unit_type time_unit = C_MILLISECOND;

    yac_event_add ( events[0], model_time_step_Ptr, coupling_time_step_Ptr,
        time_unit, lag, time_operation,
                    "1850-01-01T00:00:00",
                    "1850-01-01T00:01:00");
  }

  /* --------------- Second event ----------------- */

  events[1] = yac_event_new ();

  {
    char * model_time_step_iso = "PT30M";
    char * coupling_time_step_iso = "PT60M";

    void * model_time_step_Ptr = model_time_step_iso;
    void * coupling_time_step_Ptr = coupling_time_step_iso;

    int lag = 0;
    enum yac_reduction_type time_operation = TIME_AVERAGE;
    enum yac_time_unit_type time_unit = C_ISO_FORMAT;

    yac_event_add ( events[1], model_time_step_Ptr, coupling_time_step_Ptr,
                   time_unit, lag, time_operation,
                   "1850-01-01T00:00:00",
                   "1850-01-01T06:00:00");
  }

  /* --------------- Check what's inside ---------- */

#ifdef VERBOSE
  printf ( " ------------------------------------------------------ \n" );
#endif

  /* Event 0 : 60 seconds run time, 5 seconds per time step -> 12 time steps*/

  for ( int i = 0; i < 12; i++ ) {
     yac_event_update ( events[0] );
     enum yac_action_type curr_action = yac_event_check ( events[0] );
#ifdef VERBOSE
     if ( curr_action == COUPLING )
       printf ("event check: time for coupling for event 0 \n");
     if ( curr_action == RESTART )
       printf ("event check: time for restart for event  0 \n");
#endif
     if ( curr_action != ref_action[0][i] ) PUT_ERR("wrong action\n");
  }

  /* Event 1 : 6 hours run time, 1800 seconds per time step -> 12 time steps*/

#ifdef VERBOSE
  printf ( " ------------------------------------------------------ \n" );
#endif

  for ( int i = 0; i < 12; i++ ) {
     yac_event_update ( events[1] );
     enum yac_action_type curr_action = yac_event_check ( events[1] );
#ifdef VERBOSE
     if ( curr_action == COUPLING )
       printf ("event check: time for coupling for event 1 \n");
     if ( curr_action == RESTART )
       printf ("event check: time for restart for event  1 \n");
#endif
     if ( curr_action != ref_action[1][i] ) PUT_ERR("wrong action\n");
  }

  for ( int i = 0; i < 2; i++ )
     yac_event_delete ( events[i] );

  freeCalendar();

  return TEST_EXIT_CODE;
}


