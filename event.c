#include <stdlib.h>
#include <stdio.h>
#include "utils.h"
#include "event.h"

/* ---------------------------------------------------------------------- */

void event_init_time ( struct event * event ) {

  event->julian.initial.day    = 0;
  event->julian.initial.second = 0;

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

  seconds_to_add = addtime.day*86400 + addtime.second;

  day_residuum = addtime.second / 86400;
  days_to_add = addtime.day + day_residuum;

  seconds_to_add = seconds_to_add - day_residuum * 86400 ;

  event->julian.current.day    = event->julian.current.day    + days_to_add;
  event->julian.current.second = event->julian.current.second + seconds_to_add;

  if ( event->julian.current.second > 86400 ) {
    event->julian.current.second = event->julian.current.second - 86400;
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

  event->is_initialised = 0;
  event->delta_time     = 0;
  event->time_step      = 0;
  event->elapsed_time   = 0;
  event->lag            = 0;

  event_init_time ( event );

  ++number_of_events;

}

/* ---------------------------------------------------------------------- */

void event_add ( int event_id,
                 int delta_time,
                 int time_step,
                 int lag ) {

  struct event * event;

  event = unique_id_to_pointer(event_id);

  /* check for free event handles is the existing list */

  if ( event->is_initialised != 0 ) {
    printf ("Event is not initialised. We have to stop.\n");
  }

  /* set the event */

  event->is_initialised = 1;

  if ( lag == 0 ) {

    event->delta_time     = delta_time;
    event->time_step      = time_step;
  }

  else {

    event->elapsed_time  = lag * time_step;
    event->lag           = lag;

  }

}

/* ---------------------------------------------------------------------- */

int event_check ( int event_id ) {

  struct event * event;
  struct timeFormat addtime;

  int action;

  event = unique_id_to_pointer(event_id);

  addtime.day    = 0;
  addtime.second = event->time_step;

  event_add_time ( event, addtime );

  event->elapsed_time = event->elapsed_time + event->time_step;

  if ( event->elapsed_time >= event->delta_time ) {
    action = 1;
    event->elapsed_time = 0;
  }
  else {
    action = 0;
  }

#ifdef DEBUG
  printf ("Event %d: current Julian date is set to %ld days and %ld seconds \n", 
          event_id, event->julian.current.day, event->julian.current.second );
#endif

  return action;
}


