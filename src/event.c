/**
 * @file event.c
 *
 * @copyright Copyright  (C)  2013 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Rene Redler <rene.redler@mpimet.mpg.de>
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
 */

#include <stdlib.h>
#include <stdio.h>
#include "utils.h"
#include "event.h"

#define SECONDS_PER_DAY 86400

int yac_number_of_events;

/* ---------------------------------------------------------------------- */

void event_init_time ( struct event * event ) {

  event->julian.final.day      = 0;
  event->julian.final.second   = 0;

  event->julian.current.day    = 0;
  event->julian.current.second = 0;

}

/* ---------------------------------------------------------------------- */

void event_add_time ( struct event * event, struct timeFormat addtime ) {

  long days_to_add;
  long seconds_to_add;
  long day_residuum;

  seconds_to_add = addtime.day*SECONDS_PER_DAY + addtime.second;

  day_residuum = addtime.second / SECONDS_PER_DAY;
  days_to_add = addtime.day + day_residuum;

  seconds_to_add = seconds_to_add - day_residuum * SECONDS_PER_DAY ;

  event->julian.current.day    = event->julian.current.day    + days_to_add;
  event->julian.current.second = event->julian.current.second + seconds_to_add;

  if ( event->julian.current.second > SECONDS_PER_DAY ) {
    event->julian.current.second = event->julian.current.second - SECONDS_PER_DAY;
    ++event->julian.current.day;
  }

}

/* ---------------------------------------------------------------------- */

void event_init ( int * event_id ) {

  struct event * event;

  /* allocate memory for one event */

  event = malloc(1 * sizeof (*event));

  /* get a handle to the event */

  *event_id = pointer_to_unique_id(event);

  /* initialise the struct */

  event->is_set          = 0;
  event->coupling_period = 0;
  event->time_step       = 0;
  event->elapsed_time    = 0;
  event->lag             = 0;
  event->time_operation  = INSTANT;

  event_init_time ( event );

  ++yac_number_of_events;

}

/* ---------------------------------------------------------------------- */

void event_free ( int event_id ) {
  struct event * event;
  event = unique_id_to_pointer(event_id);
  free(event);
  --yac_number_of_events;
}

/* ---------------------------------------------------------------------- */

void event_add ( int event_id,
                 int coupling_period,
                 int time_step,
                 int lag,
                 enum reduction_type time_operation, 
                 struct timeFormat current,
                 struct timeFormat final ) {

  struct event * event;
  struct timeFormat addtime;

  event = unique_id_to_pointer(event_id);

  /* check for free event handles is the existing list */

  if ( event->is_set != 0 )
    printf ("Event is not initialised. We should better stop here.\n");

  /* set the event triggering parameters */

  event->is_set          = 1;
  event->coupling_period = coupling_period;
  event->time_step       = time_step;
  event->lag             = lag;
  event->time_operation  = time_operation;

  event->julian.current.day    = current.day;
  event->julian.current.second = current.second;

  event->julian.final.day      = final.day;
  event->julian.final.second   = final.second;

  if ( lag < 0 )
    printf ("The lag has to be greater than zero. We should better stop here.\n");

  /* add lag times delta(t) to the current date such that we can detect
     a restart event which has to be performed lag times delta(t) before
     the final date is reached. */

  if ( lag != 0 ) {
    addtime.day    = 0;
    addtime.second = lag * event->time_step;
    event_add_time ( event, addtime );
  }

}

/* ---------------------------------------------------------------------- */

int event_check ( int event_id ) {

  struct event * event;
  struct timeFormat addtime;

  /* Return value action:
     --------------------

     action = 0 : no action to be performed
     action = 1 : coupling action required
     action = 2 : restart file needs to be written

     -------------------------------------------------------------------- */

  int action;

  /* Get the event form the handle */

  event = unique_id_to_pointer(event_id);

  /* Increment the current time */

  addtime.day    = 0;
  addtime.second = event->time_step;

  event_add_time ( event, addtime );

#ifdef DEBUG
  printf ("Event %d: current Julian date is set to %ld days and %ld seconds \n", 
          event_id, event->julian.current.day, event->julian.current.second );
#endif


  /* Reset trigger */

  event->action = NONE;

  /* Detect a restart event */

  if ( ( event->julian.current.day    >  event->julian.final.day    ) ||
      (( event->julian.current.day    == event->julian.final.day    ) &&
       ( event->julian.current.second >= event->julian.final.second ))) {

    event->action = RESTART;

  }

  /* Detect a coupling event */

  event->elapsed_time = event->elapsed_time + event->time_step;

  if ( event->elapsed_time >= event->coupling_period ) {
    if ( event->action == RESTART ) {
      event->action = CHECKPOINT;
    } else {
    event->action = COUPLING;
    }
    event->elapsed_time = 0;
  }

  action = (int) event->action;

  return action;
}

/* ----------------------------------------- */

int get_event_lag ( int event_id ) {

  struct event * event;

  /* Get the event form the handle */

  event = unique_id_to_pointer(event_id);

  return event->lag;
}

/* ----------------------------------------- */

int get_event_time_step ( int event_id ) {

  struct event * event;

  /* Get the event form the handle */

  event = unique_id_to_pointer(event_id);

  return event->time_step;
}

/* ----------------------------------------- */

int get_event_elapsed_time ( int event_id ) {

  struct event * event;

  /* Get the event form the handle */

  event = unique_id_to_pointer(event_id);

  return event->elapsed_time;
}

/* ----------------------------------------- */

int get_event_coupling_period ( int event_id ) {

  struct event * event;

  /* Get the event form the handle */

  event = unique_id_to_pointer(event_id);

  return event->coupling_period;
}

/* ----------------------------------------- */

int get_event_time_operation ( int event_id ) {

  struct event * event;

  /* Get the event form the handle */

  event = unique_id_to_pointer(event_id);

  return event->time_operation;
}
